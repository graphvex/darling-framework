#ifndef DARLING_INPUT_SLIDER_H
#define DARLING_INPUT_SLIDER_H

/**
 * darling/input/slider.h -- interactive range-selection Slider widget
 * inheriting ProgressBar at offset 0.
 */

#include "vex.h"
#include "feedback/progress_bar.h"

;;CLASSNAME("Slider")



typedef fn (*SliderChangeFn)(Slider slider, f32 value, any userdata);

Slider Slider_0();
Slider Slider_2(f32 width, f32 height);
#define Slider(...) CONSTRUCTOR_DISPATCH(Slider, __VA_ARGS__)

fn Slider_destroy(Slider *s);

ProgressBar Slider_progressBar(Slider s);
Panel Slider_panel(Slider s);

fn Slider_setRange(Slider s, f32 minVal, f32 maxVal);
fn Slider_setStep(Slider s, f32 step);
fn Slider_setValue(Slider s, f32 val);
f32 Slider_value(Slider s);
rf32 *Slider_reactive(Slider s);
fn Slider_bind(Slider s, rf32 *target);
bool Slider_syncReactive(Slider s);
f32 Slider_min(Slider s);
f32 Slider_max(Slider s);
f32 Slider_step(Slider s);

fn Slider_setOrientation(Slider s, ProgressOrientation orient);
fn Slider_setShowHandle(Slider s, bool show);
bool Slider_showsHandle(Slider s);
Panel Slider_handle(Slider s);
fn Slider_setHandle(Slider s, Panel customHandle);

fn Slider_onChange(Slider s, SliderChangeFn cb, any userdata);
fn Slider_onResolveLayout(Slider s, Rect resolvedRect);

#endif
