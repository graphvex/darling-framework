/** darling/combo/combo_box.c -- dropdown ComboBox inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "combo/combo_box_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <string.h>

#define COMBO_DEFAULT_WIDTH   200.0f
#define COMBO_DEFAULT_HEIGHT  36.0f
#define COMBO_ROW_HEIGHT      32.0f
#define COMBO_POPUP_PAD_Y     4.0f
#define COMBO_POPUP_GAP       4.0f
#define COMBO_INITIAL_CAP     8u
#define COMBO_TEXT_PAD_X      12.0f
#define COMBO_CHEVRON_PAD_R   12.0f

_Static_assert(offsetof(ComboBoxData, base) == 0, "ComboBox must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Dropdown ComboBox widget inheriting Panel at offset 0. Renders a trigger
 * box with selected text or placeholder plus a chevron indicator, and mounts
 * an interactive item popup list into the bound Frame's OverlayRoot on open.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ComboBox (combo/combo_box.c)
 * ============================================================================
 * Trigger Panel with item list storage, selection state, and OverlayRoot popup.
 *
 * --CONSTANTS----------------------------
 * private  COMBO_DEFAULT_WIDTH    default trigger width (200.0)
 * private  COMBO_DEFAULT_HEIGHT   default trigger height (36.0)
 * private  COMBO_ROW_HEIGHT       popup item row height (32.0)
 * private  COMBO_POPUP_PAD_Y      popup vertical padding (4.0)
 * private  COMBO_POPUP_GAP        gap between trigger and popup (4.0)
 * private  COMBO_INITIAL_CAP      initial item array capacity (8)
 * private  COMBO_TEXT_PAD_X       left text inset inside trigger (12.0)
 * private  COMBO_CHEVRON_PAD_R    right chevron inset inside trigger (12.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded trigger Panel at offset 0
 * private  Frame frame           borrows Frame, 1:1, for OverlayRoot private  Label displayLabel    owns display Label, 1:1
 * private  Label chevronLabel    owns chevron Label, 1:1
 * private  Panel popup           owns popup container Panel, 1:1
 * private  utf8 **items           owns item string array, 1:N
 * private  ComboBoxRowContext *rowCtxs  owns row context array, 1:N
 * private  u32 itemCount          number of items
 * private  u32 itemCap            allocated capacity of items array
 * private  i32 selectedIndex      selected item index (-1 = none)
 * private  utf8 *placeholder      owns placeholder string, 1:1
 * private  bool open              true while popup is open in OverlayRoot private  ComboBoxSelectFn onSelectCb  selection callback
 * private  any onSelectUd         selection callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ComboBox(...)          0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ComboBox_destroy       cleans up and destroys detached ComboBox public   ComboBox_bindFrame     binds Frame for OverlayRoot popup mounting
 * public   ComboBox_addItem       appends an item label and returns its index
 * public   ComboBox_clearItems    frees all items and resets selection
 * public   ComboBox_open          mounts popup into bound Frame OverlayRoot public   ComboBox_close         removes popup from bound Frame OverlayRoot public   ComboBox_onResolveLayout  aligns trigger labels
 * public   ComboBox_onCleanup     closes popup and frees owned heap buffers
 *
 * --GETTERS------------------------------
 * public   ComboBox_panel         returns base Panel pointer
 * public   ComboBox_itemCount     returns number of items
 * public   ComboBox_itemAt        returns item label at index or nullptr
 * public   ComboBox_selectedIndex returns active selected index (-1 if none)
 * public   ComboBox_selectedText  returns selected label or empty string
 * public   ComboBox_isOpen        returns popup open state
 *
 * --SETTERS------------------------------
 * public   ComboBox_setSelectedIndex  selects index and updates display
 * public   ComboBox_setPlaceholder    updates placeholder text
 * public   ComboBox_onSelect      binds selection callback
 * ============================================================================
 */

;;GETTER
static Panel ComboBox_baseMut(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = box.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Frame ComboBox_frameField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).frame;
}

;;SETTER
static fn ComboBox_setFrameField(ComboBox box, Frame frame)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).frame = frame;
}

;;GETTER
static Label ComboBox_displayField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).displayLabel;
}

;;SETTER
static fn ComboBox_setDisplayField(ComboBox box, Label label)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).displayLabel = label;
}

;;GETTER
static Label ComboBox_chevronField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).chevronLabel;
}

;;SETTER
static fn ComboBox_setChevronField(ComboBox box, Label label)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).chevronLabel = label;
}

;;GETTER
static Panel ComboBox_popupField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).popup;
}

;;SETTER
static fn ComboBox_setPopupField(ComboBox box, Panel popup)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).popup = popup;
}

;;GETTER
static utf8 **ComboBox_itemsField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).items;
}

;;GETTER
static ComboBoxRowContext *ComboBox_rowCtxsField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).rowCtxs;
}

;;GETTER
static u32 ComboBox_itemCountField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).itemCount;
}

;;GETTER
static u32 ComboBox_itemCapField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).itemCap;
}

;;SETTER
static fn ComboBox_setItemStorage(ComboBox box, utf8 **items, ComboBoxRowContext *ctxs, u32 count, u32 cap)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).items = items;
    (*d).rowCtxs = ctxs;
    (*d).itemCount = count;
    (*d).itemCap = cap;
}

;;SETTER
static fn ComboBox_setItemCountField(ComboBox box, u32 count)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).itemCount = count;
}

;;GETTER
static i32 ComboBox_selectedField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return -1;

    return (*d).selectedIndex;
}

;;SETTER
static fn ComboBox_setSelectedField(ComboBox box, i32 index)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).selectedIndex = index;
}

;;GETTER
static utf8 *ComboBox_placeholderField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).placeholder;
}

;;SETTER
static fn ComboBox_setPlaceholderField(ComboBox box, utf8 *ph)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).placeholder = ph;
}

;;GETTER
static bool ComboBox_openField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).open;
}

;;SETTER
static fn ComboBox_setOpenField(ComboBox box, bool open)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).open = open;
}

;;GETTER
static ComboBoxSelectFn ComboBox_onSelectFnField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectCb;
}

;;GETTER
static any ComboBox_onSelectUdField(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectUd;
}

;;SETTER
static fn ComboBox_setOnSelectFields(ComboBox box, ComboBoxSelectFn cb, any ud)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSelectCb = cb;
    (*d).onSelectUd = ud;
}

/**
 * Duplicates a NUL-terminated string into Darling_arena().
 * @param src source string
 * @return newly allocated utf8 buffer or nullptr
 */
static utf8 *comboDupString(string src)
{
    if (!src)
        return nullptr;

    bytes len = strlen(src);
    utf8 *copy = (utf8*) MemoryArena_alloc(Darling_arena(), 0, len + 1u);
    if (!copy)
        return nullptr;

    memcpy(copy, src, len + 1u);
    return copy;
}

/**
 * Synchronizes trigger display label text and color with selection/placeholder.
 * @param box target ComboBox
 */
static fn comboSyncDisplay(ComboBox box)
{
    if (!box.pointer)
        return;

    Label disp = ComboBox_displayField(box);
    Label chev = ComboBox_chevronField(box);
    i32 sel = ComboBox_selectedField(box);
    u32 count = ComboBox_itemCountField(box);
    utf8 **items = ComboBox_itemsField(box);

    if (disp.pointer) {
        if (sel >= 0 && (u32) sel < count && items && items[sel]) {
            Label_setText(disp, items[sel]);
            Label_setColor(disp, ColorRGBA_pack(226u, 236u, 255u, 255u));
        } else {
            utf8 *ph = ComboBox_placeholderField(box);
            Label_setText(disp, ph ? ph : "Select...");
            Label_setColor(disp, ColorRGBA_pack(140u, 156u, 186u, 255u));
        }
    }

    if (chev.pointer)
        Label_setText(chev, ComboBox_openField(box) ? "^" : "v");
}

/**
 * Aligns trigger display and chevron labels inside the resolved trigger box.
 * @param box    target ComboBox @param width  trigger width in Frame units
 * @param height trigger height in Frame units
 */
static fn comboSyncLabelsLayout(ComboBox box, f32 width, f32 height)
{
    Label disp = ComboBox_displayField(box);
    Label chev = ComboBox_chevronField(box);

    if (disp.pointer) {
        f32 dh = Label_height(disp);
        Label_setOffset(disp, COMBO_TEXT_PAD_X, (height - dh) * 0.5f);
    }

    if (chev.pointer) {
        f32 cw = Label_width(chev);
        f32 ch = Label_height(chev);
        f32 x = width - cw - COMBO_CHEVRON_PAD_R;
        if (x < COMBO_TEXT_PAD_X)
            x = COMBO_TEXT_PAD_X;

        Label_setOffset(chev, x, (height - ch) * 0.5f);
    }
}

;;GETTER
static ComboBox ComboBoxRowContext_box(const ComboBoxRowContext *ctx)
{
    if (!ctx)
        return ComboBox_zero();

    return (*ctx).box;
}

;;GETTER
static u32 ComboBoxRowContext_index(const ComboBoxRowContext *ctx)
{
    if (!ctx)
        return 0u;

    return (*ctx).index;
}

static fn comboRowOnHover(Panel row, bool hovered, any userdata)
{
    ComboBoxRowContext *ctx = (ComboBoxRowContext*) userdata;
    ComboBox box = ComboBoxRowContext_box(ctx);
    if (!row.pointer || !box.pointer)
        return;

    bool selected = ComboBox_selectedField(box) == (i32) ComboBoxRowContext_index(ctx);
    if (hovered) {
        (Panel_setBackground)(row, ColorRGBA_pack(56u, 86u, 138u, 255u));
        return;
    }

    if (selected) {
        (Panel_setBackground)(row, ColorRGBA_pack(44u, 68u, 108u, 255u));
        return;
    }

    (Panel_setBackground)(row, ColorRGBA_pack(28u, 36u, 52u, 0u));
}

static fn comboRowOnRelease([[maybe_unused]] Panel row,
                            [[maybe_unused]] f32 lx,
                            [[maybe_unused]] f32 ly,
                            any userdata)
{
    ComboBoxRowContext *ctx = (ComboBoxRowContext*) userdata;
    ComboBox box = ComboBoxRowContext_box(ctx);
    if (!box.pointer)
        return;

    i32 idx = (i32) ComboBoxRowContext_index(ctx);
    ComboBox_setSelectedIndex(box, idx);
    ComboBox_close(box);

    ComboBoxSelectFn cb = ComboBox_onSelectFnField(box);
    if (cb)
        cb(box, idx, ComboBox_selectedText(box), ComboBox_onSelectUdField(box));
}

static fn comboBoxOnOverlayDismiss([[maybe_unused]] OverlayRoot root,
                                   [[maybe_unused]] Panel content,
                                   any userdata)
{
    ComboBox box = ComboBox_zero();
    box.id = TYPE_BYTE_ARRAY;
    box.pointer = (ComboBoxData*) userdata;
    if (!box.pointer)
        return;

    ComboBox_setOpenField(box, false);
    comboSyncDisplay(box);
}

static fn comboTriggerOnRelease(Panel panel, f32 lx, f32 ly, any userdata)
{
    ComboBox box = ComboBox_zero();
    box.id = TYPE_BYTE_ARRAY;
    box.pointer = (ComboBoxData*) userdata;
    if (!box.pointer || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    if (ComboBox_openField(box)) {
        ComboBox_close(box);
        return;
    }

    ComboBox_open(box);
}

static fn comboLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any userdata)
{
    ComboBox _h = ComboBox_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (ComboBoxData*) userdata;
    ComboBox_onResolveLayout(_h, resolvedRect);
}

/**
 * Rebuilds popup row Panels for all items and computes popup dimensions.
 * @param box    target ComboBox @param popupW popup width in Frame units
 */
static fn comboRebuildPopup(ComboBox box, f32 popupW)
{
    Panel popup = ComboBox_popupField(box);
    if (!popup.pointer)
        return;

    (Panel_clearChildren)(popup);
    u32 count = ComboBox_itemCountField(box);
    utf8 **items = ComboBox_itemsField(box);
    ComboBoxRowContext *ctxs = ComboBox_rowCtxsField(box);
    i32 sel = ComboBox_selectedField(box);

    f32 rowW = popupW - 8.0f;
    if (rowW < 40.0f)
        rowW = 40.0f;

    for (u32 i = 0u; i < count; i++) {
        Panel row = Panel(rowW, COMBO_ROW_HEIGHT);
        if (!row.pointer)
            continue;

        (Panel_setLocation)(row, 4.0f, COMBO_POPUP_PAD_Y + (f32) i * COMBO_ROW_HEIGHT);
        (Panel_setRadius)(row, 4.0f);
        if ((i32) i == sel)
            (Panel_setBackground)(row, ColorRGBA_pack(44u, 68u, 108u, 255u));
        else
            (Panel_setBackground)(row, ColorRGBA_pack(28u, 36u, 52u, 0u));

        Label lbl = Label(items[i], ColorRGBA_pack(226u, 236u, 255u, 255u));
        if (lbl.pointer) {
            f32 lh = Label_height(lbl);
            Label_setOffset(lbl, 10.0f, (COMBO_ROW_HEIGHT - lh) * 0.5f);
            if (!(Panel_addLabel)(row, lbl))
                Label_destroy(&lbl);
        }

        ctxs[i].box = box;
        ctxs[i].index = i;
        (Panel_onHover)(row, comboRowOnHover, &ctxs[i]);
        (Panel_onRelease)(row, comboRowOnRelease, &ctxs[i]);
        if (!(Panel_add)(popup, row))
            Panel_destroy(&row);
    }

    f32 popupH = (f32) count * COMBO_ROW_HEIGHT + COMBO_POPUP_PAD_Y * 2.0f;
    (Panel_setSize)(popup, popupW, popupH);
}

static ComboBox ComboBox_init(f32 width, f32 height)
{
    ComboBoxData *d = (ComboBoxData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ComboBoxData));
    if (!d)
        return ComboBox_zero();

    memset(d, 0, sizeof(ComboBoxData));
    ComboBox box = ComboBox_zero();
    box.id = TYPE_BYTE_ARRAY;
    box.pointer = d;
    Panel p = ComboBox_baseMut(box);

    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = box.pointer;
    handler.kind = PANEL_KIND_COMBO_BOX;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), width, height, handler)) {
        MemoryArena_free(Darling_arena(), box.pointer);
        return ComboBox_zero();
    }

    Label disp = Label("Select...", ColorRGBA_pack(140u, 156u, 186u, 255u));
    Label chev = Label("v", ColorRGBA_pack(170u, 188u, 220u, 255u));
    Panel popup = Panel(width, COMBO_POPUP_PAD_Y * 2.0f);
    utf8 *ph = comboDupString("Select...");

    if (!disp.pointer || !chev.pointer || !popup.pointer || !ph) {
        if (ph)
            MemoryArena_free(Darling_arena(), ph);

        Panel_destroy(&popup);
        Label_destroy(&chev);
        Label_destroy(&disp);
        Panel_destroy(&p);
        return ComboBox_zero();
    }

    if (!(Panel_addLabel)(p, disp) || !(Panel_addLabel)(p, chev)) {
        MemoryArena_free(Darling_arena(), ph);
        Panel_destroy(&popup);
        Label_destroy(&chev);
        Label_destroy(&disp);
        Panel_destroy(&p);
        return ComboBox_zero();
    }

    (Panel_setBackground)(p, ColorRGBA_pack(28u, 36u, 54u, 255u));
    (Panel_setBorder)(p, ColorRGBA_pack(72u, 92u, 130u, 255u), 1.5f);
    (Panel_setRadius)(p, 5.0f);
    (Panel_setHoverStyle)(p, ColorRGBA_pack(120u, 178u, 255u, 255u), 1.5f, 0.0f);

    (Panel_setBackground)(popup, ColorRGBA_pack(22u, 29u, 44u, 255u));
    (Panel_setBorder)(popup, ColorRGBA_pack(72u, 92u, 130u, 255u), 1.5f);
    (Panel_setRadius)(popup, 5.0f);
    (Panel_setShadow)(popup, 0.0f, 6.0f, 16.0f, ColorRGBA_pack(0u, 0u, 0u, 130u));
    (Panel_setClipsChildren)(popup, true);

    ComboBox_setDisplayField(box, disp);
    ComboBox_setChevronField(box, chev);
    ComboBox_setPopupField(box, popup);
    ComboBox_setSelectedField(box, -1);
    ComboBox_setPlaceholderField(box, ph);
    ComboBox_setOpenField(box, false);

    (Panel_onRelease)(p, comboTriggerOnRelease, box.pointer);
    (Panel_setOnLayout)(p, comboLayoutHook, box.pointer);

    comboSyncDisplay(box);
    comboSyncLabelsLayout(box, width, height);
    return box;
}

;;CONSTRUCTOR
ComboBox ComboBox_0()
{
    return ComboBox_init(COMBO_DEFAULT_WIDTH, COMBO_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
ComboBox ComboBox_2(f32 width, f32 height)
{
    return ComboBox_init(width, height);
}

;;DECONSTRUCT
fn ComboBox_destroy(ComboBox *box)
{
    if (!box)
        return;

    ComboBox_onCleanup(*box);
    Panel p = ComboBox_baseMut(*box);
    if (!(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel ComboBox_panel(ComboBox box)
{
    ComboBoxData *d = box.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = box.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

fn ComboBox_bindFrame(ComboBox box, Frame frame)
{
    ComboBox_setFrameField(box, frame);
}

i32 ComboBox_addItem(ComboBox box, string label)
{
    if (!box.pointer || !label || label[0] == '\0')
        return -1;

    u32 count = ComboBox_itemCountField(box);
    u32 cap = ComboBox_itemCapField(box);
    utf8 **items = ComboBox_itemsField(box);
    ComboBoxRowContext *ctxs = ComboBox_rowCtxsField(box);

    if (count >= cap) {
        u32 nextCap = cap == 0u ? COMBO_INITIAL_CAP : cap * 2u;
        utf8 **nextItems = (utf8**) MemoryArena_realloc(
            Darling_arena(), items, (bytes) nextCap * sizeof(utf8*));
        if (!nextItems)
            return -1;

        ComboBoxRowContext *nextCtxs = (ComboBoxRowContext*) MemoryArena_realloc(
            Darling_arena(), ctxs, (bytes) nextCap * sizeof(ComboBoxRowContext));
        if (!nextCtxs) {
            ComboBox_setItemStorage(box, nextItems, ctxs, count, cap);
            return -1;
        }

        items = nextItems;
        ctxs = nextCtxs;
        cap = nextCap;
        ComboBox_setItemStorage(box, items, ctxs, count, cap);
    }

    utf8 *copy = comboDupString(label);
    if (!copy)
        return -1;

    items[count] = copy;
    memset(&ctxs[count], 0, sizeof(ComboBoxRowContext));
    ComboBox_setItemCountField(box, count + 1u);
    return (i32) count;
}

fn ComboBox_clearItems(ComboBox box)
{
    if (!box.pointer)
        return;

    ComboBox_close(box);
    u32 count = ComboBox_itemCountField(box);
    utf8 **items = ComboBox_itemsField(box);
    for (u32 i = 0u; i < count; i++) {
        if (items && items[i]) {
            MemoryArena_free(Darling_arena(), items[i]);
            items[i] = nullptr;
        }
    }

    ComboBox_setItemCountField(box, 0u);
    ComboBox_setSelectedField(box, -1);
    comboSyncDisplay(box);
}

u32 ComboBox_itemCount(ComboBox box)
{
    return ComboBox_itemCountField(box);
}

string ComboBox_itemAt(ComboBox box, u32 index)
{
    if (!box.pointer)
        return nullptr;

    u32 count = ComboBox_itemCountField(box);
    if (index >= count)
        return nullptr;

    utf8 **items = ComboBox_itemsField(box);
    if (!items)
        return nullptr;

    return items[index];
}

fn ComboBox_setSelectedIndex(ComboBox box, i32 index)
{
    if (!box.pointer)
        return;

    u32 count = ComboBox_itemCountField(box);
    if (index < -1 || (index >= 0 && (u32) index >= count))
        return;

    ComboBox_setSelectedField(box, index);
    comboSyncDisplay(box);
}

i32 ComboBox_selectedIndex(ComboBox box)
{
    return ComboBox_selectedField(box);
}

string ComboBox_selectedText(ComboBox box)
{
    if (!box.pointer)
        return "";

    i32 sel = ComboBox_selectedField(box);
    if (sel < 0 || (u32) sel >= ComboBox_itemCountField(box))
        return "";

    utf8 **items = ComboBox_itemsField(box);
    if (!items || !items[sel])
        return "";

    return items[sel];
}

fn ComboBox_setPlaceholder(ComboBox box, string placeholder)
{
    if (!box.pointer)
        return;

    utf8 *next = comboDupString(placeholder ? placeholder : "Select...");
    if (!next)
        return;

    utf8 *prev = ComboBox_placeholderField(box);
    if (prev)
        MemoryArena_free(Darling_arena(), prev);

    ComboBox_setPlaceholderField(box, next);
    comboSyncDisplay(box);
}

fn ComboBox_open(ComboBox box)
{
    if (!box.pointer || ComboBox_openField(box))
        return;

    Frame frame = ComboBox_frameField(box);
    Panel popup = ComboBox_popupField(box);
    if (!frame.pointer || !popup.pointer || ComboBox_itemCountField(box) == 0u)
        return;

    OverlayRoot ov = Frame_overlay(frame);
    if (!ov.pointer)
        return;

    Panel p = ComboBox_panel(box);
    Rect bounds = (Panel_screenBounds)(p);
    f32 popupW = bounds.width > 120.0f ? bounds.width : 120.0f;
    comboRebuildPopup(box, popupW);

    f32 popupH = (Panel_height)(popup);
    Rect root = Frame_root(frame);
    f32 x = bounds.x;
    f32 y = bounds.y + bounds.height + COMBO_POPUP_GAP;
    if (y + popupH > root.height && bounds.y - popupH - COMBO_POPUP_GAP >= 0.0f)
        y = bounds.y - popupH - COMBO_POPUP_GAP;

    (Panel_setLocation)(popup, x, y);
    Panel_setTopMaximumLayer(popup);
    if (!OverlayRoot_pushRaw(ov, popup, true, true, 0u, comboBoxOnOverlayDismiss, box.pointer))
        return;

    OverlayRoot_setEntryOwner(ov, popup, p);
    ComboBox_setOpenField(box, true);
    comboSyncDisplay(box);
}

fn ComboBox_close(ComboBox box)
{
    if (!box.pointer || !ComboBox_openField(box))
        return;

    Frame frame = ComboBox_frameField(box);
    Panel popup = ComboBox_popupField(box);
    if (frame.pointer && popup.pointer) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            (discard) OverlayRoot_removeRaw(ov, popup);
    }

    ComboBox_setOpenField(box, false);
    comboSyncDisplay(box);
}

bool ComboBox_isOpen(ComboBox box)
{
    return ComboBox_openField(box);
}

fn ComboBox_onSelect(ComboBox box, ComboBoxSelectFn cb, any userdata)
{
    ComboBox_setOnSelectFields(box, cb, userdata);
}

fn ComboBox_onResolveLayout(ComboBox box, Rect resolvedRect)
{
    if (!box.pointer)
        return;

    comboSyncLabelsLayout(box, resolvedRect.width, resolvedRect.height);
}

fn ComboBox_onCleanup(ComboBox box)
{
    if (!box.pointer)
        return;

    ComboBox_close(box);

    Panel popup = ComboBox_popupField(box);
    if (popup.pointer) {
        Panel_destroy(&popup);
        ComboBox_setPopupField(box, Panel_zero());
    }

    u32 count = ComboBox_itemCountField(box);
    utf8 **items = ComboBox_itemsField(box);
    for (u32 i = 0u; i < count; i++) {
        if (items && items[i]) {
            MemoryArena_free(Darling_arena(), items[i]);
            items[i] = nullptr;
        }
    }

    if (items)
        MemoryArena_free(Darling_arena(), items);

    ComboBoxRowContext *ctxs = ComboBox_rowCtxsField(box);
    if (ctxs)
        MemoryArena_free(Darling_arena(), ctxs);

    ComboBox_setItemStorage(box, nullptr, nullptr, 0u, 0u);

    utf8 *ph = ComboBox_placeholderField(box);
    if (ph) {
        MemoryArena_free(Darling_arena(), ph);
        ComboBox_setPlaceholderField(box, nullptr);
    }
}
