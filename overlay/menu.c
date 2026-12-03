#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/menu_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(MenuData, base) == 0, "Menu must embed Panel at offset 0");

#define MENU_DEFAULT_WIDTH    220.0f
#define MENU_ITEM_HEIGHT      28.0f
#define MENU_SEPARATOR_HEIGHT 9.0f
#define MENU_PAD_X            6.0f
#define MENU_PAD_Y            6.0f
#define MENU_BG_RGBA          0x22262EFFu
#define MENU_BORDER_RGBA      0x3B4252FFu
#define MENU_ROW_NORMAL_RGBA  0x22262EFFu
#define MENU_ROW_HOVER_RGBA   0x353C49FFu
#define MENU_ROW_PRESS_RGBA   0x434C5EFFu
#define MENU_TEXT_RGBA        0xECEFF4FFu
#define MENU_DISABLED_RGBA    0x6C7380FFu
#define MENU_SEP_RGBA         0x3B4252FFu

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Menu ============================================================================
 * Cross-platform in-window action menu overlay inheriting Panel at offset 0
 * (PANEL_KIND_MENU). Renders item rows as child Buttons and dividers as child
 * Panels, mounts into Frame_overlay with outside-click dismissal, and routes
 * item clicks to caller MenuActionFn callbacks.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Menu (overlay/menu.c)
 * ============================================================================
 * In-window popup menu overlay with items, shortcuts, separators, checkmarks,
 * and OverlayRoot light-dismiss lifecycle.
 *
 * --CONSTANTS----------------------------
 * public   MENU_MAX_ITEMS         maximum items per menu (64)
 * private  MENU_DEFAULT_WIDTH     default menu width (220.0f)
 *
 * --FIELDS-------------------------------
 * private  Panel base             embedded host Panel (offset 0)
 * private  MenuItemSlot items[]   registered item and separator slots
 * private  u32 itemCount          active item count
 * private  f32 menuWidth          configured width
 * private  Frame hostFrame       borrowed Frame while open
 * private  bool open              true while mounted in OverlayRoot * --CONSTRUCTORS-------------------------
 * public   Menu_0()               default-width Menu public   Menu_1(width)          explicit-width Menu * --FUNCTIONS----------------------------
 * public   Menu_destroy           closes and frees Menu public   Menu_addItem           appends actionable item row
 * public   Menu_addSeparator      appends separator divider
 * public   Menu_openAt            mounts onto Frame_overlay at (x, y)
 * public   Menu_close             unmounts from Frame_overlay
 * public   Menu_onResolveLayout   positions child rows inside Menu bounds
 * public   Menu_onCleanup         closes open overlay state
 * private  copyBoundedText        copies string into fixed utf8 buffer
 * private  formatItemLabel        formats checkmark + title + shortcut
 * private  computeMenuHeight      computes total vertical height
 * private  menuItemOnClick        ButtonClickFn trampoline for item rows
 * private  menuOverlayOnDismiss   OverlayDismissFn hook for light-dismiss
 * private  menuLayoutHook         PanelLayoutFn hook for layout resolution
 *
 * --GETTERS------------------------------
 * public   Menu_panel             returns base Panel pointer
 * public   Menu_isOpen            returns open flag
 * public   Menu_itemCount         returns item count
 *
 * --SETTERS------------------------------
 * public   Menu_setItemChecked    updates item checkmark and label
 * public   Menu_setItemEnabled    updates item enabled state and colors
 * ============================================================================
 */

;;GETTER
Panel Menu_panel(Menu m)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = m.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
bool Menu_isOpen(Menu m)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).open;
}

;;SETTER
static fn Menu_setOpenField(Menu m, bool open)
{
    MenuData *d = m.pointer;
    if (d && d != FREED)
        (*d).open = open;
}

;;GETTER
u32 Menu_itemCount(Menu m)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).itemCount;
}

;;SETTER
static fn Menu_setItemCountField(Menu m, u32 count)
{
    MenuData *d = m.pointer;
    if (d && d != FREED)
        (*d).itemCount = count;
}

;;GETTER
static f32 Menu_widthField(Menu m)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return MENU_DEFAULT_WIDTH;

    return (*d).menuWidth;
}

;;SETTER
static fn Menu_setWidthField(Menu m, f32 width)
{
    MenuData *d = m.pointer;
    if (d && d != FREED)
        (*d).menuWidth = width;
}

;;GETTER
static Frame Menu_hostFrameField(Menu m)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn Menu_setHostFrameField(Menu m, Frame frame)
{
    MenuData *d = m.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static MenuItemSlot Menu_itemAt(Menu m, u32 index)
{
    MenuData *d = m.pointer;
    MenuItemSlot empty;
    memset(&empty, 0, sizeof(MenuItemSlot));
    if (!d || d == FREED || index >= MENU_MAX_ITEMS)
        return empty;

    return (*d).items[index];
}

;;GETTER
MenuItemSlot *Menu_itemPtrMut(Menu m, u32 index)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED || index >= MENU_MAX_ITEMS)
        return nullptr;

    return &(*d).items[index];
}

;;SETTER
static fn Menu_setItemAt(Menu m, u32 index, MenuItemSlot slot)
{
    MenuData *d = m.pointer;
    if (m.pointer && index < MENU_MAX_ITEMS)
        (*d).items[index] = slot;
}

/**
 * Copies a NUL-terminated string into a bounded utf8 buffer.
 * @param dst destination buffer
 * @param cap destination capacity in bytes
 * @param src source string (may be nullptr)
 */
static fn copyBoundedText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0;
}

/**
 * Formats display label text with optional checkmark prefix and shortcut suffix.
 * @param slot   item slot to format
 * @param outBuf destination utf8 buffer
 * @param cap    destination capacity in bytes
 */
static fn formatItemLabel(const MenuItemSlot *slot, utf8 *outBuf, bytes cap)
{
    if (!slot || !outBuf || cap == 0u)
        return;

    MenuItemSlot copy = *slot;
    memset(outBuf, 0, cap);
    bytes pos = 0u;
    string prefix = copy.checked ? "* " : "  ";
    bytes pLen = strlen(prefix);
    if (pos + pLen < cap) {
        memcpy(outBuf + pos, prefix, pLen);
        pos += pLen;
    }

    bytes tLen = strlen(copy.title);
    if (pos + tLen >= cap)
        tLen = cap - 1u - pos;

    if (tLen > 0u) {
        memcpy(outBuf + pos, copy.title, tLen);
        pos += tLen;
    }

    bytes sLen = strlen(copy.shortcut);
    if (sLen > 0u && pos + 3u + sLen < cap) {
        memcpy(outBuf + pos, "  [", 3u);
        pos += 3u;
        memcpy(outBuf + pos, copy.shortcut, sLen);
        pos += sLen;
        if (pos + 1u < cap) {
            outBuf[pos] = ']';
            pos += 1u;
        }
    }

    outBuf[pos] = 0;
}

/**
 * Computes total vertical height for all registered menu rows.
 * @param m menu instance
 * @return total height in Frame units
 */
static f32 computeMenuHeight(Menu m)
{
    if (!m.pointer)
        return MENU_PAD_Y * 2.0f;

    f32 h = MENU_PAD_Y * 2.0f;
    u32 count = Menu_itemCount(m);
    for (u32 i = 0u; i < count; i++) {
        MenuItemSlot slot = Menu_itemAt(m, i);
        h += slot.isSeparator ? MENU_SEPARATOR_HEIGHT : MENU_ITEM_HEIGHT;
    }

    return h;
}

/**
 * Button click trampoline dispatching to the item callback and closing menu.
 * @param button   clicked row Button @param userdata borrowed MenuItemSlot pointer
 */
static fn menuItemOnClick(Button button, any userdata)
{
    (discard) button;
    if (!userdata)
        return;

    MenuItemSlot copy = *(MenuItemSlot*) userdata;
    if (!copy.enabled)
        return;

    Menu_close(copy.owner);
    if (copy.cb)
        copy.cb(copy.owner, copy.itemId, copy.userdata);
}

/**
 * OverlayRoot light-dismiss hook syncing Menu open state when dismissed.
 * @param root     owning OverlayRoot @param content  dismissed Panel @param userdata borrowed Menu pointer
 */
static fn menuOverlayOnDismiss(OverlayRoot root, Panel content, any userdata)
{
    (discard) root;
    (discard) content;
    Menu m = Menu_zero();
    m.id = TYPE_BYTE_ARRAY;
    m.pointer = (MenuData*) userdata;
    if (!m.pointer)
        return;

    Menu_setOpenField(m, false);
    Menu_setHostFrameField(m, Frame_zero());
    (Panel_setVisible)(Menu_panel(m), false);
}

/**
 * Panel layout hook forwarding layout resolution to Menu_onResolveLayout.
 * @param panel        Menu base Panel @param resolvedRect resolved rectangle in Frame space
 * @param userdata     borrowed Menu pointer
 */
static fn menuLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    Menu m = Menu_zero();
    m.id = TYPE_BYTE_ARRAY;
    m.pointer = (MenuData*) userdata;
    if (m.pointer)
        Menu_onResolveLayout(m, resolvedRect);
}

;;CONSTRUCTOR
Menu Menu_1(f32 width)
{
    if (width <= 0.0f)
        width = MENU_DEFAULT_WIDTH;

    MenuData *d = (MenuData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(MenuData));
    if (!d)
        return Menu_zero();

    memset(d, 0, sizeof(MenuData));
    Menu m = Menu_zero();
    m.id = TYPE_BYTE_ARRAY;
    m.pointer = d;
    Menu_setWidthField(m, width);

    Panel base = Menu_panel(m);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = m.pointer;
    handler.kind = PANEL_KIND_MENU;

    f32 initH = MENU_PAD_Y * 2.0f;
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, initH, handler)) {
        MemoryArena_free(Darling_arena(), m.pointer);
        return Menu_zero();
    }

    (Panel_setBackground)(base, MENU_BG_RGBA);
    (Panel_setBorder)(base, MENU_BORDER_RGBA, 1.0f);
    (Panel_setRadius)(base, 6.0f);
    (Panel_setShadow)(base, 0.0f, 6.0f, 16.0f, 0x00000066u);
    (Panel_setVisible)(base, false);
    Panel_setOnLayout(base, menuLayoutHook, m.pointer);
    return m;
}

;;CONSTRUCTOR
Menu Menu_0()
{
    return Menu_1(MENU_DEFAULT_WIDTH);
}

;;DECONSTRUCT
fn Menu_destroy(Menu *m)
{
    if (!m)
        return;

    Menu_onCleanup(*m);
    Panel _dp = Menu_panel(*m);
    Panel_destroy(&_dp);
}

bool Menu_addItem(Menu m, u32 itemId, string title, string shortcut,
                  MenuActionFn cb, any userdata)
{
    if (!m.pointer || !title)
        return false;

    u32 count = Menu_itemCount(m);
    if (count >= MENU_MAX_ITEMS)
        return false;

    MenuItemSlot slot;
    memset(&slot, 0, sizeof(MenuItemSlot));
    slot.owner = m;
    slot.itemId = itemId;
    copyBoundedText(slot.title, MENU_TITLE_CAP, title);
    copyBoundedText(slot.shortcut, MENU_SHORTCUT_CAP, shortcut);
    slot.cb = cb;
    slot.userdata = userdata;
    slot.isSeparator = false;
    slot.checked = false;
    slot.enabled = true;

    utf8 labelBuf[MENU_TITLE_CAP + MENU_SHORTCUT_CAP + 8u];
    formatItemLabel(&slot, labelBuf, sizeof(labelBuf));

    f32 rowW = Menu_widthField(m) - MENU_PAD_X * 2.0f;
    Button btn = Button_3(labelBuf, rowW, MENU_ITEM_HEIGHT);
    if (!btn.pointer)
        return false;

    Button_setFontSize(btn, 13.0f);
    Button_setColors(btn, MENU_ROW_NORMAL_RGBA, MENU_ROW_HOVER_RGBA, MENU_ROW_PRESS_RGBA);
    Button_setTextColor(btn, MENU_TEXT_RGBA);
    (Panel_setRadius)(Button_panel(btn), 4.0f);

    slot.rowButton = btn;
    Menu_setItemAt(m, count, slot);
    Menu_setItemCountField(m, count + 1u);

    MenuItemSlot *liveSlot = Menu_itemPtrMut(m, count);
    Button_onClick(btn, menuItemOnClick, liveSlot);

    Panel base = Menu_panel(m);
    (Panel_add)(base, Button_panel(btn));
    (Panel_setSize)(base, Menu_widthField(m), computeMenuHeight(m));
    return true;
}

bool Menu_addSeparator(Menu m)
{
    if (!m.pointer)
        return false;

    u32 count = Menu_itemCount(m);
    if (count >= MENU_MAX_ITEMS)
        return false;

    f32 sepW = Menu_widthField(m) - MENU_PAD_X * 2.0f;
    Panel sep = Panel_2(sepW, 1.0f);
    if (!sep.pointer)
        return false;

    (Panel_setBackground)(sep, MENU_SEP_RGBA);
    (Panel_setPointerEvents)(sep, PANEL_POINTER_NONE);

    MenuItemSlot slot;
    memset(&slot, 0, sizeof(MenuItemSlot));
    slot.owner = m;
    slot.isSeparator = true;
    slot.enabled = true;
    slot.separatorPanel = sep;

    Menu_setItemAt(m, count, slot);
    Menu_setItemCountField(m, count + 1u);

    Panel base = Menu_panel(m);
    (Panel_add)(base, sep);
    (Panel_setSize)(base, Menu_widthField(m), computeMenuHeight(m));
    return true;
}

;;SETTER
fn Menu_setItemChecked(Menu m, u32 itemId, bool checked)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return;

    u32 count = Menu_itemCount(m);
    for (u32 i = 0u; i < count; i++) {
        MenuItemSlot slot = Menu_itemAt(m, i);
        if (!slot.isSeparator && slot.itemId == itemId) {
            slot.checked = checked;
            if (slot.rowButton.pointer) {
                utf8 labelBuf[MENU_TITLE_CAP + MENU_SHORTCUT_CAP + 8u];
                formatItemLabel(&slot, labelBuf, sizeof(labelBuf));
                Button_setText(slot.rowButton, labelBuf);
                Button_setActive(slot.rowButton, checked);
            }
            Menu_setItemAt(m, i, slot);
        }
    }
}

;;SETTER
fn Menu_setItemEnabled(Menu m, u32 itemId, bool enabled)
{
    MenuData *d = m.pointer;
    if (!d || d == FREED)
        return;

    u32 count = Menu_itemCount(m);
    for (u32 i = 0u; i < count; i++) {
        MenuItemSlot slot = Menu_itemAt(m, i);
        if (!slot.isSeparator && slot.itemId == itemId) {
            slot.enabled = enabled;
            if (slot.rowButton.pointer) {
                Button_setTextColor(slot.rowButton, enabled ? MENU_TEXT_RGBA : MENU_DISABLED_RGBA);
                (Panel_setPointerEvents)(Button_panel(slot.rowButton),
                                         enabled ? PANEL_POINTER_AUTO : PANEL_POINTER_NONE);
            }
            Menu_setItemAt(m, i, slot);
        }
    }
}

fn Menu_openAt(Menu m, Frame frame, f32 x, f32 y)
{
    if (!m.pointer || !frame.pointer)
        return;

    OverlayRoot ov = Frame_overlay(frame);
    if (!ov.pointer)
        return;

    Panel base = Menu_panel(m);
    (Panel_setLocation)(base, x, y);
    (Panel_setSize)(base, Menu_widthField(m), computeMenuHeight(m));
    (Panel_setVisible)(base, true);

    Menu_setHostFrameField(m, frame);
    Menu_setOpenField(m, true);

    OverlayRoot_pushRaw(ov, base, false, true, 0u, menuOverlayOnDismiss, m.pointer);
    Menu_onResolveLayout(m, (Panel_resolvedRect)(base));
}

fn Menu_close(Menu m)
{
    if (!m.pointer)
        return;

    Frame frame = Menu_hostFrameField(m);
    if (Menu_isOpen(m) && frame.pointer) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            OverlayRoot_removeRaw(ov, Menu_panel(m));
    }

    Menu_setOpenField(m, false);
    Menu_setHostFrameField(m, Frame_zero());
    (Panel_setVisible)(Menu_panel(m), false);
}

fn Menu_onResolveLayout(Menu m, Rect resolvedRect)
{
    if (!m.pointer)
        return;

    f32 w = resolvedRect.width > 0.0f ? resolvedRect.width : Menu_widthField(m);
    f32 innerW = w - MENU_PAD_X * 2.0f;
    if (innerW < 1.0f)
        innerW = 1.0f;

    f32 curY = MENU_PAD_Y;
    u32 count = Menu_itemCount(m);
    for (u32 i = 0u; i < count; i++) {
        MenuItemSlot slot = Menu_itemAt(m, i);
        if (slot.isSeparator) {
            if (slot.separatorPanel.pointer) {
                (Panel_setLocation)(slot.separatorPanel, MENU_PAD_X, curY + 4.0f);
                (Panel_setSize)(slot.separatorPanel, innerW, 1.0f);
            }
            curY += MENU_SEPARATOR_HEIGHT;
        } else {
            if (slot.rowButton.pointer) {
                Panel bp = Button_panel(slot.rowButton);
                (Panel_setLocation)(bp, MENU_PAD_X, curY);
                (Panel_setSize)(bp, innerW, MENU_ITEM_HEIGHT);
            }
            curY += MENU_ITEM_HEIGHT;
        }
    }
}

fn Menu_onCleanup(Menu m)
{
    if (!m.pointer)
        return;

    Menu_close(m);
}
