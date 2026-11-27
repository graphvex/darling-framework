#include "vex.h"
#include "overlay/context_menu_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define CONTEXT_MENU_VIEW_MARGIN 4.0f

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ContextMenu
 * ============================================================================
 * Right-click popup menu controller owned by darling/overlay. Wraps an owned
 * Menu instance, clamps popup coordinates inside Frame_root(frame), and binds
 * to any target Panel via Panel_setOnContextMenu.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ContextMenu (overlay/context_menu.c)
 * ============================================================================
 * Right-click ContextMenu composition over Menu with Panel_setOnContextMenu
 * target attachment and viewport clamping.
 *
 * --CONSTANTS----------------------------
 * private  CONTEXT_MENU_VIEW_MARGIN viewport clamping margin (4.0f)
 *
 * --FIELDS-------------------------------
 * private  Menu *menu               owns Menu overlay, 1:1
 * private  Frame *hostFrame         borrows Frame, 1:1 while attached/open
 * private  Panel *target            borrows target Panel, 1:1 while attached
 *
 * --CONSTRUCTORS-------------------------
 * public   ContextMenu_0()          default-width ContextMenu
 * public   ContextMenu_1(width)     explicit-width ContextMenu
 *
 * --FUNCTIONS----------------------------
 * public   ContextMenu_destroy      detaches, closes, and frees ContextMenu
 * public   ContextMenu_addItem      forwards item addition to Menu
 * public   ContextMenu_addSeparator forwards separator addition to Menu
 * public   ContextMenu_attach       binds Panel_setOnContextMenu on target
 * public   ContextMenu_detach       clears Panel_setOnContextMenu on target
 * public   ContextMenu_openAt       clamps coordinates and opens Menu
 * public   ContextMenu_close        closes Menu if open
 * private  contextMenuClampCoord    clamps coordinate inside viewport axis
 * private  contextMenuOnRightClick  PanelContextMenuFn opening ContextMenu
 *
 * --GETTERS------------------------------
 * public   ContextMenu_menu         returns owned Menu pointer
 * public   ContextMenu_panel        returns wrapped Menu base Panel
 * public   ContextMenu_isOpen       returns true while Menu is open
 *
 * --SETTERS------------------------------
 * public   ContextMenu_setItemChecked forwards checkmark toggle to Menu
 * public   ContextMenu_setItemEnabled forwards enabled toggle to Menu
 * ============================================================================
 */

;;GETTER
Menu *ContextMenu_menu(const ContextMenu *cm)
{
    if (!cm)
        return nullptr;

    return (*cm).menu;
}

;;SETTER
static fn ContextMenu_setMenuField(ContextMenu *cm, Menu *menu)
{
    if (cm)
        (*cm).menu = menu;
}

;;GETTER
static Frame *ContextMenu_hostFrameField(const ContextMenu *cm)
{
    if (!cm)
        return nullptr;

    return (*cm).hostFrame;
}

;;SETTER
static fn ContextMenu_setHostFrameField(ContextMenu *cm, Frame *frame)
{
    if (cm)
        (*cm).hostFrame = frame;
}

;;GETTER
static Panel *ContextMenu_targetField(const ContextMenu *cm)
{
    if (!cm)
        return nullptr;

    return (*cm).target;
}

;;SETTER
static fn ContextMenu_setTargetField(ContextMenu *cm, Panel *target)
{
    if (cm)
        (*cm).target = target;
}

;;GETTER
Panel *ContextMenu_panel(const ContextMenu *cm)
{
    return Menu_panel(ContextMenu_menu(cm));
}

/**
 * Clamps a popup coordinate along one axis inside the Frame viewport.
 * @param pos      requested coordinate
 * @param extent   menu extent along the axis
 * @param viewSize viewport extent along the axis
 * @return clamped coordinate
 */
static f32 contextMenuClampCoord(f32 pos, f32 extent, f32 viewSize)
{
    f32 p = isfinite(pos) ? pos : CONTEXT_MENU_VIEW_MARGIN;
    if (viewSize <= 0.0f)
        return p;

    if (viewSize <= extent + CONTEXT_MENU_VIEW_MARGIN * 2.0f)
        return 0.0f;

    if (p < CONTEXT_MENU_VIEW_MARGIN)
        p = CONTEXT_MENU_VIEW_MARGIN;

    f32 maxPos = viewSize - extent - CONTEXT_MENU_VIEW_MARGIN;
    if (p > maxPos)
        p = maxPos;

    return p;
}

static fn contextMenuOnRightClick(Panel *panel, f32 x, f32 y, any userdata)
{
    (discard) panel;
    ContextMenu *cm = (ContextMenu*) userdata;
    if (!cm)
        return;

    Frame *frame = ContextMenu_hostFrameField(cm);
    if (!frame || Memory_isFreed(frame) || !Memory_arenaFor(frame))
        return;

    ContextMenu_openAt(cm, frame, x, y);
}

;;CONSTRUCTOR
ContextMenu *ContextMenu_1(f32 width)
{
    ContextMenu *cm = (ContextMenu*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ContextMenu));
    if (!cm)
        return nullptr;

    memset(cm, 0, sizeof(ContextMenu));
    Menu *m = (width > 0.0f && isfinite(width)) ? Menu_1(width) : Menu_0();
    if (!m) {
        MemoryArena_free(Darling_arena(), cm);
        return nullptr;
    }

    ContextMenu_setMenuField(cm, m);
    return cm;
}

;;CONSTRUCTOR
ContextMenu *ContextMenu_0()
{
    return ContextMenu_1(0.0f);
}

;;DECONSTRUCT
fn ContextMenu_destroy(ContextMenu *cm)
{
    if (!cm)
        return;

    ContextMenu_detach(cm);
    Menu *m = ContextMenu_menu(cm);
    if (m) {
        Frame *frame = ContextMenu_hostFrameField(cm);
        if (!Menu_isOpen(m) || (frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr))
            Menu_destroy(m);
        ContextMenu_setMenuField(cm, nullptr);
    }

    ContextMenu_setHostFrameField(cm, nullptr);
    MemoryArena_free(Darling_arena(), cm);
}

bool ContextMenu_addItem(ContextMenu *cm, u32 itemId, string title,
                         string shortcut, MenuActionFn cb, any userdata)
{
    Menu *m = ContextMenu_menu(cm);
    if (!m)
        return false;

    return Menu_addItem(m, itemId, title, shortcut, cb, userdata);
}

bool ContextMenu_addSeparator(ContextMenu *cm)
{
    Menu *m = ContextMenu_menu(cm);
    if (!m)
        return false;

    return Menu_addSeparator(m);
}

;;SETTER
fn ContextMenu_setItemChecked(ContextMenu *cm, u32 itemId, bool checked)
{
    Menu *m = ContextMenu_menu(cm);
    if (m)
        Menu_setItemChecked(m, itemId, checked);
}

;;SETTER
fn ContextMenu_setItemEnabled(ContextMenu *cm, u32 itemId, bool enabled)
{
    Menu *m = ContextMenu_menu(cm);
    if (m)
        Menu_setItemEnabled(m, itemId, enabled);
}

fn ContextMenu_attach(ContextMenu *cm, Frame *frame, Panel *target)
{
    if (!cm)
        return;

    ContextMenu_detach(cm);
    if (!frame || !target)
        return;

    ContextMenu_setHostFrameField(cm, frame);
    ContextMenu_setTargetField(cm, target);
    Panel_setOnContextMenu(target, contextMenuOnRightClick, cm);
}

fn ContextMenu_detach(ContextMenu *cm)
{
    if (!cm)
        return;

    ContextMenu_close(cm);
    Panel *target = ContextMenu_targetField(cm);
    if (target && !Memory_isFreed(target) && Memory_arenaFor(target) != nullptr)
        Panel_setOnContextMenu(target, nullptr, nullptr);

    ContextMenu_setTargetField(cm, nullptr);
}

fn ContextMenu_openAt(ContextMenu *cm, Frame *frame, f32 x, f32 y)
{
    if (!cm || !frame)
        return;

    Menu *m = ContextMenu_menu(cm);
    if (!m)
        return;

    Panel *mp = Menu_panel(m);
    f32 mw = Panel_width(mp);
    f32 mh = Panel_height(mp);
    Rect root = Frame_root(frame);
    f32 cx = contextMenuClampCoord(x, mw, root.width);
    f32 cy = contextMenuClampCoord(y, mh, root.height);

    ContextMenu_setHostFrameField(cm, frame);
    Menu_openAt(m, frame, cx, cy);
    Frame_invalidate(frame);
}

fn ContextMenu_close(ContextMenu *cm)
{
    if (!cm)
        return;

    Menu *m = ContextMenu_menu(cm);
    Frame *frame = ContextMenu_hostFrameField(cm);
    if (m && Menu_isOpen(m) && frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
        Menu_close(m);
}

bool ContextMenu_isOpen(const ContextMenu *cm)
{
    return Menu_isOpen(ContextMenu_menu(cm));
}
