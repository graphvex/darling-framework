#ifndef DARLING_FEEDBACK_PROGRESS_BAR_INTERNAL_H
#define DARLING_FEEDBACK_PROGRESS_BAR_INTERNAL_H

/**
 * darling/feedback/progress_bar_internal.h -- internal storage layout for
 * ProgressBar inheriting Panel at offset 0.
 */

#include "vex.h"
#include "feedback/progress_bar.h"
#include "panel/panel_element.h"

/**
 * ProgressBar storage inheriting Panel at offset 0.
 *
 * Panel base                      - embedded track Panel
 * Panel *trackClip                - owned clipped host Panel mirroring base radius
 * Panel *fill                     - owned child Panel representing the fill bar
 * f32 value                       - normalized determinate progress in [0.0, 1.0]
 * ProgressOrientation orientation - horizontal or vertical fill axis
 * bool indeterminate              - true for animated indeterminate sweep mode
 * f32 indetPhase                  - normalized animation phase in [0.0, 1.0)
 * rf32 *boundValue                - optional owned or external reactive f32 binding
 * u64 boundVersion                - last observed version of boundValue
 * bool ownsBound                  - true when ProgressBar allocated boundValue
 */
struct ProgressBar {
    ContentPanel base;
    Panel *trackClip;
    Panel *fill;
    f32 value;
    ProgressOrientation orientation;
    bool indeterminate;
    f32 indetPhase;
    rf32 *boundValue;
    u64 boundVersion;
    bool ownsBound;
};

bool ProgressBar_initInPlace(ProgressBar *bar, f32 width, f32 height, PanelHandler handler);

#endif
