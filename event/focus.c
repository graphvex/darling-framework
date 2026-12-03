/** darling/event/focus.c -- retained tree keyboard focus traversal. */

#include "vex.h"
#include "re/type/re_type.h"
#include "event/focus.h"

#define FOCUS_MAX_CANDIDATES 1024u

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: FocusTraversal
 * ============================================================================
 * Depth-first keyboard focus traversal and liveness validation across Darling
 * Panel trees so Tab / Shift+Tab navigation and stale-focus cleanup behave
 * deterministically without dynamic allocation on hot paths.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: Focus (event/focus.c)
 * ============================================================================
 * --CONSTANTS----------------------------
 * private  FOCUS_MAX_CANDIDATES        bounded stack buffer for DFS focus order
 *
 * --FUNCTIONS----------------------------
 * public   Focus_findNext(...)         returns next/previous focusable Panel public   Focus_isLiveTarget(...)     verifies target belongs to roots
 * private  focusCollect(...)           recursive DFS focusable collector
 * private  focusContains(...)          recursive DFS pointer membership check
 * ============================================================================
 */

static fn focusCollect(Panel node, Panel *out, u32 *count, u32 cap)
{
    if (!node.pointer || !Panel_isVisible(node) || !Panel_isEnabled(node) || *count >= cap)
        return;

    if (Panel_isFocusable(node)) {
        out[*count] = node;
        *count = *count + 1u;
    }

    i32 n = Panel_childCount(node);
    for (i32 i = 0; i < n; i++)
        focusCollect(Panel_child(node, i), out, count, cap);
}

static bool focusContains(Panel node, Panel target)
{
    if (!node.pointer || !target.pointer)
        return false;

    if (node.pointer == target.pointer)
        return Panel_isVisible(node) && Panel_isEnabled(node);

    i32 n = Panel_childCount(node);
    for (i32 i = 0; i < n; i++) {
        if (focusContains(Panel_child(node, i), target))
            return true;
    }

    return false;
}

Panel Focus_findNext(Panel const *roots, i32 rootCount, Panel current, bool reverse)
{
    if (!roots || rootCount <= 0)
        return Panel_zero();

    Panel list[FOCUS_MAX_CANDIDATES];
    u32 count = 0u;
    for (i32 i = 0; i < rootCount; i++)
        focusCollect(roots[i], list, &count, FOCUS_MAX_CANDIDATES);

    if (count == 0u)
        return Panel_zero();

    if (!current.pointer)
        return reverse ? list[count - 1u] : list[0u];

    u32 curIdx = count;
    for (u32 i = 0u; i < count; i++) {
        if (list[i].pointer == current.pointer) {
            curIdx = i;
            break;
        }
    }

    if (curIdx >= count)
        return reverse ? list[count - 1u] : list[0u];

    if (reverse)
        return list[(curIdx + count - 1u) % count];

    return list[(curIdx + 1u) % count];
}

bool Focus_isLiveTarget(Panel const *roots, i32 rootCount, Panel target)
{
    if (!roots || rootCount <= 0 || !target.pointer)
        return false;

    for (i32 i = 0; i < rootCount; i++) {
        if (focusContains(roots[i], target))
            return true;
    }

    return false;
}
