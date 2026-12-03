#ifndef DARLING_INPUT_RANGE_SLIDER_H
#define DARLING_INPUT_RANGE_SLIDER_H

/**
 * darling/input/range_slider.h -- dual-thumb RangeSlider widget inheriting
 * ProgressBar at offset 0 for selecting a bounded [low, high] interval.
 */

#include "vex.h"
#include "feedback/progress_bar.h"

;;CLASSNAME("RangeSlider")


typedef fn (*RangeSliderChangeFn)(RangeSlider slider, f32 lowVal, f32 highVal, any userdata);

RangeSlider RangeSlider_0();
RangeSlider RangeSlider_2(f32 width, f32 height);
#define RangeSlider(...) CONSTRUCTOR_DISPATCH(RangeSlider, __VA_ARGS__)

fn RangeSlider_destroy(RangeSlider *rs);

ProgressBar RangeSlider_progressBar(RangeSlider rs);
Panel RangeSlider_panel(RangeSlider rs);
Panel RangeSlider_lowHandle(RangeSlider rs);
Panel RangeSlider_highHandle(RangeSlider rs);

fn RangeSlider_setRange(RangeSlider rs, f32 minVal, f32 maxVal);
fn RangeSlider_setValues(RangeSlider rs, f32 lowVal, f32 highVal);
f32 RangeSlider_lowValue(RangeSlider rs);
f32 RangeSlider_highValue(RangeSlider rs);
f32 RangeSlider_min(RangeSlider rs);
f32 RangeSlider_max(RangeSlider rs);

fn RangeSlider_onChange(RangeSlider rs, RangeSliderChangeFn callback, any userdata);
fn RangeSlider_onResolveLayout(RangeSlider rs, Rect resolvedRect);

#endif
