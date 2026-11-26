#ifndef DARLING_OVERLAY_MENU_BAR_H
#define DARLING_OVERLAY_MENU_BAR_H

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"
#include "overlay/menu.h"

/**
 * darling/overlay/menu_bar.h -- cross-platform in-window MenuBar widget
 * with optional native OS menu bar synchronization.
 *
 * Embeds Panel at offset 0 (PANEL_KIND_MENU_BAR). Renders a horizontal strip
 * of top-level menu trigger buttons that open anchored Menu overlays on
 * Frame_overlay, and can mirror its menu hierarchy into lifetime's OsMenuBar.
 */

#define MENU_BAR_MAX_MENUS 16u

;;CLASSNAME("MenuBar")

typedef struct MenuBar MenuBar;

/**
 * Allocates a MenuBar with default dimensions (800.0f x 32.0f).
 * @return new MenuBar instance, or nullptr on allocation failure
 */
MenuBar *MenuBar_0();

/**
 * Allocates a MenuBar with explicit width and height.
 * @param width  bar width in Frame units
 * @param height bar height in Frame units
 * @return new MenuBar instance, or nullptr on allocation failure
 */
MenuBar *MenuBar_2(f32 width, f32 height);

#define MenuBar(...) CONSTRUCTOR_DISPATCH(MenuBar, __VA_ARGS__)

/**
 * Releases owned dropdown Menus, native OsMenuBar, and frees the MenuBar.
 * @param bar menu bar instance to destroy
 */
fn MenuBar_destroy(MenuBar *bar);

/**
 * Returns the embedded base Panel pointer for this MenuBar.
 * @param bar menu bar instance
 * @return base Panel pointer, or nullptr if bar is nullptr
 */
;;GETTER
Panel *MenuBar_panel(const MenuBar *bar);

/**
 * Binds the host Frame used to open dropdown Menu overlays.
 * @param bar   menu bar instance
 * @param frame borrowed host Frame
 */
fn MenuBar_bindFrame(MenuBar *bar, Frame *frame);

/**
 * Appends a top-level menu trigger and backing dropdown Menu.
 * @param bar   menu bar instance
 * @param title top-level menu title
 * @return non-negative menu index on success, or -1 on failure
 */
i32 MenuBar_addMenu(MenuBar *bar, string title);

/**
 * Appends an actionable item to the dropdown Menu at menuIndex.
 * @param bar       menu bar instance
 * @param menuIndex target top-level menu index
 * @param itemId    caller-assigned item identifier
 * @param title     display title text
 * @param shortcut  optional shortcut hint (may be nullptr or empty)
 * @param cb        action callback invoked when clicked
 * @param userdata  caller context passed to cb
 * @return true on success, false on invalid arguments or full capacity
 */
bool MenuBar_addItem(MenuBar *bar, i32 menuIndex, u32 itemId, string title,
                     string shortcut, MenuActionFn cb, any userdata);

/**
 * Appends a separator divider to the dropdown Menu at menuIndex.
 * @param bar       menu bar instance
 * @param menuIndex target top-level menu index
 * @return true on success, false on invalid index or full capacity
 */
bool MenuBar_addSeparator(MenuBar *bar, i32 menuIndex);

/**
 * Mirrors the current MenuBar hierarchy into a native OsMenuBar and installs it.
 * @param bar menu bar instance
 * @return true on success, false on invalid handle or install failure
 */
bool MenuBar_syncNative(MenuBar *bar);

/**
 * Returns the number of top-level menus in the bar.
 * @param bar menu bar instance
 * @return menu count, or 0 if bar is nullptr
 */
u32 MenuBar_menuCount(const MenuBar *bar);

/**
 * Lays out top-level menu trigger buttons horizontally across resolvedRect.
 * @param bar          menu bar instance
 * @param resolvedRect resolved rectangle in Frame space
 */
fn MenuBar_onResolveLayout(MenuBar *bar, Rect resolvedRect);

/**
 * Cleans up dropdown Menus and native OsMenuBar prior to destruction.
 * @param bar menu bar instance
 */
fn MenuBar_onCleanup(MenuBar *bar);

#endif
