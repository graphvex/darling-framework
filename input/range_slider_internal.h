#ifndef DARLING_INPUT_RANGE_SLIDER_INTERNAL_H
#define DARLING_INPUT_RANGE_SLIDER_INTERNAL_H

/**
 * darling/input/range_slider_internal.h -- internal storage layout for
 * RangeSlider inheriting ProgressBar at offset 0.
 */

#include "vex.h"
#include "input/range_slider.h"
#include "feedback/progress_bar_internal.h"

/**
 * RangeSlider storage inheriting ProgressBar at offset 0.
 *
 * ProgressBar base               - embedded ProgressBar track and range fill
 * Panel *lowHandle               - owned lower-bound thumb Panel
 * Panel *highHandle              - owned upper-bound thumb Panel
 * f32 minVal                     - minimum range bound
 * f32 maxVal                     - maximum range bound
 * f32 lowVal                     - clamped lower selected value
 * f32 highVal                    - clamped upper selected value
 * u32 activeThumb                - 0 = none, 1 = lowHandle, 2 = highHandle
 * bool dragging                  - true while pointer drag is active
 * f32 dragScreenX                - last pointer screen X during drag
 * f32 dragScreenY                - last pointer screen Y during drag
 * RangeSliderChangeFn onChangeCb - optional interval change callback
 * any onChangeUd                 - caller context forwarded to onChangeCb
 */
struct RangeSlider {
    ProgressBar base;
    Panel *lowHandle;
    Panel *highHandle;
    f32 minVal;
    f32 maxVal;
    f32 lowVal;
    f32 highVal;
    u32 activeThumb;
    bool dragging;
    f32 dragScreenX;
    f32 dragScreenY;
    RangeSliderChangeFn onChangeCb;
    any onChangeUd;
};

#endif
