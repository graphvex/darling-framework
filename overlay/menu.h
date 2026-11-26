#ifndef DARLING_OVERLAY_MENU_H
#define DARLING_OVERLAY_MENU_H

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"

/**
 * darling/overlay/menu.h -- cross-platform in-window Menu overlay widget.
 *
 * Embeds Panel at offset 0 (PANEL_KIND_MENU) and mounts onto Frame_overlay
 * with outside-click dismissal. Supports actionable items with optional
 * shortcut labels, separators, checkmarks, and enabled states.
 */

#define MENU_MAX_ITEMS    64u
#define MENU_TITLE_CAP    128u
#define MENU_SHORTCUT_CAP 32u

;;CLASSNAME("Menu")

typedef struct Menu Menu;

typedef fn (*MenuActionFn)(Menu *menu, u32 itemId, any userdata);

/**
 * Allocates a Menu overlay with default width (220.0f).
 * @return new Menu instance, or nullptr on allocation failure
 */
Menu *Menu_0();

/**
 * Allocates a Menu overlay with the specified width.
 * @param width logical width in Frame units
 * @return new Menu instance, or nullptr on allocation failure
 */
Menu *Menu_1(f32 width);

#define Menu(...) CONSTRUCTOR_DISPATCH(Menu, __VA_ARGS__)

/**
 * Closes the menu if open and destroys the underlying Panel tree.
 * @param m menu instance to destroy
 */
fn Menu_destroy(Menu *m);

/**
 * Returns the embedded base Panel pointer for this Menu.
 * @param m menu instance
 * @return base Panel pointer, or nullptr if m is nullptr
 */
;;GETTER
Panel *Menu_panel(const Menu *m);

/**
 * Appends an actionable item row to the menu.
 * @param m        menu instance
 * @param itemId   caller-assigned item identifier
 * @param title    display label text
 * @param shortcut optional shortcut hint text (may be nullptr or empty)
 * @param cb       action callback invoked when clicked
 * @param userdata caller context passed to cb
 * @return true on success, false on invalid arguments or full capacity
 */
bool Menu_addItem(Menu *m, u32 itemId, string title, string shortcut,
                  MenuActionFn cb, any userdata);

/**
 * Appends a horizontal separator divider to the menu.
 * @param m menu instance
 * @return true on success, false on invalid handle or full capacity
 */
bool Menu_addSeparator(Menu *m);

/**
 * Sets the checkmark state of the item matching itemId.
 * @param m       menu instance
 * @param itemId  target item identifier
 * @param checked true to mark checked, false to clear
 */
fn Menu_setItemChecked(Menu *m, u32 itemId, bool checked);

/**
 * Sets the interactive enabled state of the item matching itemId.
 * @param m       menu instance
 * @param itemId  target item identifier
 * @param enabled true to enable, false to disable
 */
fn Menu_setItemEnabled(Menu *m, u32 itemId, bool enabled);

/**
 * Opens the menu at (x, y) by mounting it onto Frame_overlay with
 * outside-click dismissal.
 * @param m     menu instance
 * @param frame target Frame owning the OverlayRoot
 * @param x     horizontal anchor coordinate in Frame units
 * @param y     vertical anchor coordinate in Frame units
 */
fn Menu_openAt(Menu *m, Frame *frame, f32 x, f32 y);

/**
 * Closes the menu and unmounts it from Frame_overlay if open.
 * @param m menu instance
 */
fn Menu_close(Menu *m);

/**
 * Queries whether the menu is currently open in an OverlayRoot.
 * @param m menu instance
 * @return true if open, false otherwise
 */
bool Menu_isOpen(const Menu *m);

/**
 * Returns the number of registered items (including separators).
 * @param m menu instance
 * @return item count, or 0 if m is nullptr
 */
u32 Menu_itemCount(const Menu *m);

/**
 * Recomputes child item row geometry for the resolved menu rectangle.
 * @param m            menu instance
 * @param resolvedRect resolved bounds in Frame space
 */
fn Menu_onResolveLayout(Menu *m, Rect resolvedRect);

/**
 * Cleans up open overlay state prior to destruction.
 * @param m menu instance
 */
fn Menu_onCleanup(Menu *m);

#endif
