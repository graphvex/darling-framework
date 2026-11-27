#ifndef DARLING_EVENT_FOCUS_H
#define DARLING_EVENT_FOCUS_H

/**
 * darling/event/focus.h -- keyboard focus traversal helpers over Panel trees.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("FocusTraversal")

/**
 * Collects focusable, visible, enabled panels in depth-first pre-order across
 * roots and resolves either the next or previous panel relative to current.
 * @param roots     array of root Panel pointers
 * @param rootCount number of root panels
 * @param current   currently focused panel (or nullptr for first/last)
 * @param reverse   true for Shift+Tab backward traversal, false for forward
 * @return next Panel to focus, or nullptr if no focusable panel exists
 */
Panel *Focus_findNext(Panel *const *roots, i32 rootCount, const Panel *current, bool reverse);

/**
 * Verifies whether target currently belongs to one of the mounted trees under
 * roots and remains visible, enabled, and focusable.
 * @param roots     array of root Panel pointers
 * @param rootCount number of root panels
 * @param target    candidate panel pointer
 * @return true when target is mounted, visible, and enabled
 */
bool Focus_isLiveTarget(Panel *const *roots, i32 rootCount, const Panel *target);

#endif
