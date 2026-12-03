#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/menu_bar_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(MenuBarData, base) == 0, "MenuBar must embed Panel at offset 0");

#define MENU_BAR_DEFAULT_WIDTH  800.0f
#define MENU_BAR_DEFAULT_HEIGHT 32.0f
#define MENU_BAR_PAD_X          8.0f
#define MENU_BAR_PAD_Y          3.0f
#define MENU_BAR_GAP            4.0f
#define MENU_BAR_BTN_MIN_W      64.0f
#define MENU_BAR_BTN_CHAR_W     8.5f
#define MENU_BAR_BG_RGBA        0x1C1F26FFu
#define MENU_BAR_BORDER_RGBA    0x2E3440FFu
#define MENU_BAR_BTN_NORMAL     0x1C1F26FFu
#define MENU_BAR_BTN_HOVER      0x2E3440FFu
#define MENU_BAR_BTN_PRESS      0x3B4252FFu
#define MENU_BAR_TEXT_RGBA      0xECEFF4FFu

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MenuBar ============================================================================
 * Cross-platform in-window horizontal menu bar inheriting Panel at offset 0
 * (PANEL_KIND_MENU_BAR). Hosts top-level trigger Buttons that open anchored
 * Menu overlays in Frame_overlay, and optionally synchronizes its menu
 * hierarchy to lifetime's native OsMenuBar.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MenuBar (overlay/menu_bar.c)
 * ============================================================================
 * Horizontal top-level menu bar with dropdown Menus and native OS sync.
 *
 * --CONSTANTS----------------------------
 * public   MENU_BAR_MAX_MENUS      maximum top-level menus (16)
 * private  MENU_BAR_DEFAULT_WIDTH  default width (800.0f)
 * private  MENU_BAR_DEFAULT_HEIGHT default height (32.0f)
 *
 * --FIELDS-------------------------------
 * private  Panel base              embedded host Panel (offset 0)
 * private  MenuBarSlot menus[]     top-level menu slots
 * private  u32 menuCount           active menu count
 * private  Frame hostFrame        borrowed Frame for dropdown overlays
 * private  OsMenuBar nativeBar    owned native OsMenuBar handle
 *
 * --CONSTRUCTORS-------------------------
 * public   MenuBar_0()             default-sized MenuBar public   MenuBar_2(w, h)         explicit-sized MenuBar * --FUNCTIONS----------------------------
 * public   MenuBar_destroy         cleans up and frees MenuBar public   MenuBar_bindFrame       binds host Frame for dropdowns
 * public   MenuBar_addMenu         appends top-level menu and dropdown
 * public   MenuBar_addItem         appends item to menu dropdown
 * public   MenuBar_addSeparator    appends separator to menu dropdown
 * public   MenuBar_syncNative      builds and installs native OsMenuBar public   MenuBar_onResolveLayout positions trigger buttons horizontally
 * public   MenuBar_onCleanup       destroys dropdowns and native OsMenuBar private  copyBoundedText         copies string into fixed utf8 buffer
 * private  measureTriggerWidth     computes trigger button width from title
 * private  menuBarTriggerOnClick   ButtonClickFn opening anchored dropdown
 * private  menuBarNativeTrampoline OsMenuActionFn forwarding to MenuActionFn
 * private  menuBarLayoutHook       PanelLayoutFn forwarding layout resolution
 *
 * --GETTERS------------------------------
 * public   MenuBar_panel           returns base Panel pointer
 * public   MenuBar_menuCount       returns top-level menu count
 * ============================================================================
 */

;;GETTER
Panel MenuBar_panel(MenuBar bar)
{
    MenuBarData *d = bar.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = bar.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
u32 MenuBar_menuCount(MenuBar bar)
{
    MenuBarData *d = bar.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).menuCount;
}

;;SETTER
static fn MenuBar_setMenuCountField(MenuBar bar, u32 count)
{
    MenuBarData *d = bar.pointer;
    if (d && d != FREED)
        (*d).menuCount = count;
}

;;GETTER
static Frame MenuBar_hostFrameField(MenuBar bar)
{
    MenuBarData *d = bar.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn MenuBar_setHostFrameField(MenuBar bar, Frame frame)
{
    MenuBarData *d = bar.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static OsMenuBar MenuBar_nativeBarField(MenuBar bar)
{
    MenuBarData *d = bar.pointer;
    if (!d || d == FREED)
    {
        OsMenuBar emptyM;
        emptyM.id = 0;
        emptyM.pointer = nullptr;
        return emptyM;
    }

    return (*d).nativeBar;
}

;;SETTER
static fn MenuBar_setNativeBarField(MenuBar bar, OsMenuBar nativeBar)
{
    MenuBarData *d = bar.pointer;
    if (d && d != FREED)
        (*d).nativeBar = nativeBar;
}

;;GETTER
static MenuBarSlot MenuBar_slotAt(MenuBar bar, u32 index)
{
    MenuBarData *d = bar.pointer;
    MenuBarSlot empty;
    memset(&empty, 0, sizeof(MenuBarSlot));
    if (!d || d == FREED || index >= MENU_BAR_MAX_MENUS)
        return empty;

    return (*d).menus[index];
}

;;GETTER
static MenuBarSlot *MenuBar_slotPtrMut(MenuBar bar, u32 index)
{
    MenuBarData *d = bar.pointer;
    if (!d || d == FREED || index >= MENU_BAR_MAX_MENUS)
        return nullptr;

    return &(*d).menus[index];
}

;;SETTER
static fn MenuBar_setSlotAt(MenuBar bar, u32 index, MenuBarSlot slot)
{
    MenuBarData *d = bar.pointer;
    if (bar.pointer && index < MENU_BAR_MAX_MENUS)
        (*d).menus[index] = slot;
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
 * Estimates trigger button width from title length.
 * @param title menu title string
 * @return width in Frame units
 */
static f32 measureTriggerWidth(string title)
{
    if (!title)
        return MENU_BAR_BTN_MIN_W;

    f32 w = (f32) strlen(title) * MENU_BAR_BTN_CHAR_W + 22.0f;
    if (w < MENU_BAR_BTN_MIN_W)
        w = MENU_BAR_BTN_MIN_W;

    return w;
}

/**
 * Button click callback opening the associated dropdown Menu below trigger.
 * @param button   clicked trigger Button @param userdata borrowed MenuBarSlot pointer
 */
static fn menuBarTriggerOnClick(Button button, any userdata)
{
    if (!userdata)
        return;

    MenuBarSlot copy = *(MenuBarSlot*) userdata;
    MenuBar bar = copy.owner;
    if (!bar.pointer || !copy.dropdown.pointer)
        return;

    Frame frame = MenuBar_hostFrameField(bar);
    if (!frame.pointer)
        return;

    bool wasOpen = Menu_isOpen(copy.dropdown);
    u32 count = MenuBar_menuCount(bar);
    for (u32 i = 0u; i < count; i++) {
        MenuBarSlot other = MenuBar_slotAt(bar, i);
        if (other.dropdown.pointer && Menu_isOpen(other.dropdown))
            Menu_close(other.dropdown);
    }

    if (wasOpen)
        return;

    Rect r = (Panel_resolvedRect)(Button_panel(button));
    Menu_openAt(copy.dropdown, frame, r.x, r.y + r.height + 2.0f);
}

/**
 * Native OsMenuActionFn trampoline forwarding native clicks to darling MenuActionFn.
 * @param itemId   triggered item identifier
 * @param userdata borrowed MenuItemSlot pointer
 */
static fn menuBarNativeTrampoline(u32 itemId, any userdata)
{
    if (!userdata)
        return;

    MenuItemSlot copy = *(MenuItemSlot*) userdata;
    if (copy.enabled && copy.cb)
        copy.cb(copy.owner, itemId, copy.userdata);
}

/**
 * Panel layout hook forwarding layout resolution to MenuBar_onResolveLayout.
 * @param panel        MenuBar base Panel @param resolvedRect resolved rectangle in Frame space
 * @param userdata     borrowed MenuBar pointer
 */
static fn menuBarLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    MenuBar bar = MenuBar_zero();
    bar.id = TYPE_BYTE_ARRAY;
    bar.pointer = (MenuBarData*) userdata;
    if (bar.pointer)
        MenuBar_onResolveLayout(bar, resolvedRect);
}

;;CONSTRUCTOR
MenuBar MenuBar_2(f32 width, f32 height)
{
    if (width <= 0.0f)
        width = MENU_BAR_DEFAULT_WIDTH;

    if (height <= 0.0f)
        height = MENU_BAR_DEFAULT_HEIGHT;

    MenuBarData *d = (MenuBarData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(MenuBarData));
    if (!d)
        return MenuBar_zero();

    memset(d, 0, sizeof(MenuBarData));
    MenuBar bar = MenuBar_zero();
    bar.id = TYPE_BYTE_ARRAY;
    bar.pointer = d;

    Panel base = MenuBar_panel(bar);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = bar.pointer;
    handler.kind = PANEL_KIND_MENU_BAR;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, handler)) {
        MemoryArena_free(Darling_arena(), bar.pointer);
        return MenuBar_zero();
    }

    (Panel_setBackground)(base, MENU_BAR_BG_RGBA);
    (Panel_setBorderWidths)(base, 0.0f, 0.0f, 1.0f, 0.0f);
    (Panel_setBorderColor)(base, 0x2Eu, 0x34u, 0x40u, 0xFFu);
    Panel_setOnLayout(base, menuBarLayoutHook, bar.pointer);
    return bar;
}

;;CONSTRUCTOR
MenuBar MenuBar_0()
{
    return MenuBar_2(MENU_BAR_DEFAULT_WIDTH, MENU_BAR_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn MenuBar_destroy(MenuBar *bar)
{
    if (!bar)
        return;

    MenuBar_onCleanup(*bar);
    Panel _dp = MenuBar_panel(*bar);
    Panel_destroy(&_dp);
}

fn MenuBar_bindFrame(MenuBar bar, Frame frame)
{
    if (!bar.pointer)
        return;

    MenuBar_setHostFrameField(bar, frame);
}

i32 MenuBar_addMenu(MenuBar bar, string title)
{
    if (!bar.pointer || !title)
        return -1;

    u32 count = MenuBar_menuCount(bar);
    if (count >= MENU_BAR_MAX_MENUS)
        return -1;

    f32 btnW = measureTriggerWidth(title);
    f32 barH = (Panel_resolvedRect)(MenuBar_panel(bar)).height;
    if (barH <= 0.0f)
        barH = MENU_BAR_DEFAULT_HEIGHT;

    f32 btnH = barH - MENU_BAR_PAD_Y * 2.0f;
    if (btnH < 18.0f)
        btnH = 18.0f;

    Button btn = Button_3(title, btnW, btnH);
    if (!btn.pointer)
        return -1;

    Button_setFontSize(btn, 13.0f);
    Button_setColors(btn, MENU_BAR_BTN_NORMAL, MENU_BAR_BTN_HOVER, MENU_BAR_BTN_PRESS);
    Button_setTextColor(btn, MENU_BAR_TEXT_RGBA);
    (Panel_setRadius)(Button_panel(btn), 4.0f);

    Menu dropdown = Menu_0();
    if (!dropdown.pointer) {
        Button_destroy(&btn);
        return -1;
    }

    MenuBarSlot slot;
    memset(&slot, 0, sizeof(MenuBarSlot));
    slot.owner = bar;
    slot.index = count;
    copyBoundedText(slot.title, MENU_TITLE_CAP, title);
    slot.triggerButton = btn;
    slot.dropdown = dropdown;

    MenuBar_setSlotAt(bar, count, slot);
    MenuBar_setMenuCountField(bar, count + 1u);

    MenuBarSlot *liveSlot = MenuBar_slotPtrMut(bar, count);
    Button_onClick(btn, menuBarTriggerOnClick, liveSlot);

    (Panel_add)(MenuBar_panel(bar), Button_panel(btn));
    MenuBar_onResolveLayout(bar, (Panel_resolvedRect)(MenuBar_panel(bar)));
    return (i32) count;
}

bool MenuBar_addItem(MenuBar bar, i32 menuIndex, u32 itemId, string title,
                     string shortcut, MenuActionFn cb, any userdata)
{
    if (!bar.pointer || menuIndex < 0 || (u32) menuIndex >= MenuBar_menuCount(bar))
        return false;

    MenuBarSlot slot = MenuBar_slotAt(bar, (u32) menuIndex);
    if (!slot.dropdown.pointer)
        return false;

    return Menu_addItem(slot.dropdown, itemId, title, shortcut, cb, userdata);
}

bool MenuBar_addSeparator(MenuBar bar, i32 menuIndex)
{
    if (!bar.pointer || menuIndex < 0 || (u32) menuIndex >= MenuBar_menuCount(bar))
        return false;

    MenuBarSlot slot = MenuBar_slotAt(bar, (u32) menuIndex);
    if (!slot.dropdown.pointer)
        return false;

    return Menu_addSeparator(slot.dropdown);
}

bool MenuBar_syncNative(MenuBar bar)
{
    if (!bar.pointer)
        return false;

    OsMenuBar prev = MenuBar_nativeBarField(bar);
    if (prev.pointer) {
        OsMenuBar_destroy(&prev);
        OsMenuBar emptyBar;
        emptyBar.id = 0;
        emptyBar.pointer = nullptr;
        MenuBar_setNativeBarField(bar, emptyBar);
    }

    OsMenuBar osBar = OsMenuBar_0();
    if (!osBar.pointer)
        return false;

    u32 mCount = MenuBar_menuCount(bar);
    for (u32 i = 0u; i < mCount; i++) {
        MenuBarSlot mSlot = MenuBar_slotAt(bar, i);
        i32 osMenuId = OsMenuBar_addMenu(osBar, mSlot.title);
        if (osMenuId < 0 || !mSlot.dropdown.pointer)
            continue;

        u32 iCount = Menu_itemCount(mSlot.dropdown);
        for (u32 j = 0u; j < iCount; j++) {
            MenuItemSlot *itemPtr = Menu_itemPtrMut(mSlot.dropdown, j);
            if (!itemPtr)
                continue;

            MenuItemSlot itemCopy = *itemPtr;
            if (itemCopy.isSeparator) {
                OsMenuBar_addSeparator(osBar, osMenuId);
            } else {
                OsMenuBar_addItem(osBar, osMenuId, itemCopy.itemId,
                                  itemCopy.title, itemCopy.shortcut,
                                  OS_MENU_MOD_CMD, menuBarNativeTrampoline, itemPtr);
                OsMenuBar_setItemChecked(osBar, itemCopy.itemId, itemCopy.checked);
                OsMenuBar_setItemEnabled(osBar, itemCopy.itemId, itemCopy.enabled);
            }
        }
    }

    MenuBar_setNativeBarField(bar, osBar);
    return OsMenuBar_install(osBar);
}

fn MenuBar_onResolveLayout(MenuBar bar, Rect resolvedRect)
{
    if (!bar.pointer)
        return;

    f32 barH = resolvedRect.height > 0.0f ? resolvedRect.height : MENU_BAR_DEFAULT_HEIGHT;
    f32 btnH = barH - MENU_BAR_PAD_Y * 2.0f;
    if (btnH < 18.0f)
        btnH = 18.0f;

    f32 curX = MENU_BAR_PAD_X;
    u32 count = MenuBar_menuCount(bar);
    for (u32 i = 0u; i < count; i++) {
        MenuBarSlot slot = MenuBar_slotAt(bar, i);
        if (slot.triggerButton.pointer) {
            f32 btnW = measureTriggerWidth(slot.title);
            Panel bp = Button_panel(slot.triggerButton);
            (Panel_setLocation)(bp, curX, MENU_BAR_PAD_Y);
            (Panel_setSize)(bp, btnW, btnH);
            curX += btnW + MENU_BAR_GAP;
        }
    }
}

fn MenuBar_onCleanup(MenuBar bar)
{
    if (!bar.pointer)
        return;

    OsMenuBar nativeBar = MenuBar_nativeBarField(bar);
    if (nativeBar.pointer) {
        OsMenuBar_destroy(&nativeBar);
        OsMenuBar emptyBar;
        emptyBar.id = 0;
        emptyBar.pointer = nullptr;
        MenuBar_setNativeBarField(bar, emptyBar);
    }

    u32 count = MenuBar_menuCount(bar);
    for (u32 i = 0u; i < count; i++) {
        MenuBarSlot slot = MenuBar_slotAt(bar, i);
        if (slot.dropdown.pointer) {
            Menu_destroy(&slot.dropdown);
            slot.dropdown = Menu_zero();
            MenuBar_setSlotAt(bar, i, slot);
        }
    }
}
