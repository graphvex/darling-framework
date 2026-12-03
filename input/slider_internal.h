#ifndef DARLING_INPUT_SLIDER_INTERNAL_H
#define DARLING_INPUT_SLIDER_INTERNAL_H

/**
 * darling/input/slider_internal.h -- internal storage layout for Slider inheriting ProgressBar at offset 0.
 */

#include "vex.h"
#include "input/slider.h"
#include "feedback/progress_bar_internal.h"

/**
 * Slider storage inheriting ProgressBar at offset 0.
 *
 * ProgressBar base         - embedded ProgressBar track and fill
 * Panel handle            - owned child Panel acting as thumb/lever
 * f32 minVal               - minimum range value (default 0.0)
 * f32 maxVal               - maximum range value (default 1.0)
 * f32 step                 - snap step increment (0.0 = continuous)
 * f32 currentVal           - current clamped and snapped value
 * bool showHandle          - true when handle is visible (false by default)
 * bool dragging            - true while pointer drag is active
 * f32 dragScreenX          - last pointer screen X during active drag
 * f32 dragScreenY          - last pointer screen Y during active drag
 * SliderChangeFn onChangeCb - optional value change callback
 * any onChangeUd           - caller context forwarded to onChangeCb
 * rf32 *boundValue         - optional owned or external reactive f32 binding
 * u64 boundVersion         - last observed version of boundValue
 * bool ownsBound           - true when Slider allocated boundValue
 */
struct SliderData {
    ProgressBarData base;
    Panel handle;
    f32 minVal;
    f32 maxVal;
    f32 step;
    f32 currentVal;
    bool showHandle;
    bool dragging;
    f32 dragScreenX;
    f32 dragScreenY;
    SliderChangeFn onChangeCb;
    any onChangeUd;
    rf32 *boundValue;
    u64 boundVersion;
    bool ownsBound;
};

#endif
