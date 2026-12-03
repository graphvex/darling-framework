/** darling/feedback/focus_ring.c -- focus-visible outline renderer. */

#include "vex.h"
#include "re/type/re_type.h"
#include "feedback/focus_ring.h"
#include "theme/theme.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: FocusRing
 * ============================================================================
 * Draws an accessible outer focus ring around the currently focused Panel inside
 * a Frame render pass, respecting panel transforms, corner radii, and Theme focus accent tokens without allocating per-frame heap memory.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: FocusRing (feedback/focus_ring.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   FocusRing_draw(...)   pushes focus outline rect into RectBatch ============================================================================
 */

bool FocusRing_draw(Panel panel, RectBatch batch, f32 scale, u32 colorRGBA)
{
    if (!panel.pointer || !batch.pointer || !Panel_isVisible(panel) || !Panel_isFocused(panel) ||
        !Panel_focusRingVisible(panel)) {
        return true;
    }

    Rect r = Panel_resolvedRect(panel);
    if (r.width <= 0.0f || r.height <= 0.0f)
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 uiS = Panel_inheritedUiScale(panel);
    if (uiS <= 0.0f)
        uiS = 1.0f;

    f32 strokePx = 2.5f * s;
    f32 outset = 2.0f;
    Rect sr = Rect_4((r.x - outset) * s, (r.y - outset) * s,
                     (r.width + outset * 2.0f) * s, (r.height + outset * 2.0f) * s);
    CornerRadius baseCr = Panel_cornerRadius(panel);
    f32 radAdd = outset;
    CornerRadius cr = CornerRadius_4(
        (baseCr.topLeft * uiS + radAdd) * s,
        (baseCr.topRight * uiS + radAdd) * s,
        (baseCr.bottomRight * uiS + radAdd) * s,
        (baseCr.bottomLeft * uiS + radAdd) * s
    );

    u32 stroke = colorRGBA != 0u ? colorRGBA : Theme_color(THEME_COLOR_FOCUS_RING);
    return RectBatch_pushRect(batch, sr, cr, 0u, stroke, strokePx, Rect_0());
}
