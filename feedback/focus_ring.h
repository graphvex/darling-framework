#ifndef DARLING_FEEDBACK_FOCUS_RING_H
#define DARLING_FEEDBACK_FOCUS_RING_H

/**
 * darling/feedback/focus_ring.h -- keyboard-focus highlight outline rendered
 * around the active focus-visible Panel in a Frame.
 */

#include "vex.h"
#include "collage.h"
#include "panel/panel.h"

;;CLASSNAME("FocusRing")

/**
 * Pushes a rounded focus outline rect around panel when it is visible and
 * focused, using scale-aware outset and stroke thickness.
 * @param panel  focused Panel instance (no-op when nullptr or hidden)
 * @param batch  target RectBatch for rendering
 * @param scale  frame backing pixel scale factor
 * @param colorRGBA ring stroke color (0 selects theme accent focus color)
 * @return true when outline geometry was pushed or skipped cleanly
 */
bool FocusRing_draw(const Panel *panel, RectBatch *batch, f32 scale, u32 colorRGBA);

#endif
