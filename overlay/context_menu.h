#ifndef DARLING_OVERLAY_CONTEXT_MENU_H
#define DARLING_OVERLAY_CONTEXT_MENU_H

/**
 * darling/overlay/context_menu.h -- right-click ContextMenu overlay wrapper.
 *
 * Wraps Menu (Menu_openAt) and attaches a right-click handler onto any
 * target Panel via Panel_setOnContextMenu. Clamps menu coordinates inside
 * Frame_root(frame) when opened.
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"
#include "overlay/menu.h"

;;CLASSNAME("ContextMenu")

CLASS(ContextMenu);
static inline ContextMenu ContextMenu_zero()
{
    ContextMenu out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


/**
 * Allocates a ContextMenu backed by a default-width Menu.
 * @return newly allocated ContextMenu, or nullptr on allocation failure
 */
ContextMenu ContextMenu_0();

/**
 * Allocates a ContextMenu backed by a Menu with the specified width.
 * @param width menu width in Frame units
 * @return newly allocated ContextMenu, or nullptr on allocation failure
 */
ContextMenu ContextMenu_1(f32 width);

#define ContextMenu(...) CONSTRUCTOR_DISPATCH(ContextMenu, __VA_ARGS__)

/**
 * Detaches from any target Panel, closes if open, and frees the ContextMenu.
 * @param cm context menu instance to destroy
 */
fn ContextMenu_destroy(ContextMenu *cm);

/**
 * Returns the wrapped Menu instance.
 * @param cm context menu instance
 * @return underlying Menu pointer, or nullptr if cm is nullptr
 */
Menu ContextMenu_menu(ContextMenu cm);

/**
 * Returns the wrapped Menu's base Panel pointer.
 * @param cm context menu instance
 * @return underlying Menu Panel pointer, or nullptr if cm is nullptr
 */
;;GETTER
Panel ContextMenu_panel(ContextMenu cm);

/**
 * Appends an actionable item to the underlying Menu.
 * @param cm       context menu instance
 * @param itemId   caller-assigned item identifier
 * @param title    display label text
 * @param shortcut optional shortcut hint (may be nullptr)
 * @param cb       action callback invoked on click
 * @param userdata caller context passed to cb
 * @return true on success, false on invalid arguments or full capacity
 */
bool ContextMenu_addItem(ContextMenu cm, u32 itemId, string title,
                         string shortcut, MenuActionFn cb, any userdata);

/**
 * Appends a horizontal separator divider to the underlying Menu.
 * @param cm context menu instance
 * @return true on success, false on invalid handle or full capacity
 */
bool ContextMenu_addSeparator(ContextMenu cm);

/**
 * Updates the checkmark state of the item matching itemId.
 * @param cm      context menu instance
 * @param itemId  target item identifier
 * @param checked true to mark checked, false to clear
 */
fn ContextMenu_setItemChecked(ContextMenu cm, u32 itemId, bool checked);

/**
 * Updates the enabled state of the item matching itemId.
 * @param cm      context menu instance
 * @param itemId  target item identifier
 * @param enabled true to enable, false to disable
 */
fn ContextMenu_setItemEnabled(ContextMenu cm, u32 itemId, bool enabled);

/**
 * Attaches a right-click context menu listener onto target Panel.
 * @param cm     context menu instance
 * @param frame  host Frame owning OverlayRoot @param target target Panel receiving right-click events
 */
fn ContextMenu_attach(ContextMenu cm, Frame frame, Panel target);

/**
 * Detaches the right-click listener from the current target Panel.
 * @param cm context menu instance
 */
fn ContextMenu_detach(ContextMenu cm);

/**
 * Opens the ContextMenu at (x, y) clamped inside Frame_root(frame).
 * @param cm    context menu instance
 * @param frame host Frame owning OverlayRoot @param x     horizontal anchor coordinate in Frame units
 * @param y     vertical anchor coordinate in Frame units
 */
fn ContextMenu_openAt(ContextMenu cm, Frame frame, f32 x, f32 y);

/**
 * Closes the ContextMenu if currently open.
 * @param cm context menu instance
 */
fn ContextMenu_close(ContextMenu cm);

/**
 * Queries whether the wrapped Menu is currently open.
 * @param cm context menu instance
 * @return true if open, false otherwise
 */
bool ContextMenu_isOpen(ContextMenu cm);

#endif
