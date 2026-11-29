#ifndef DARLING_FEEDBACK_PROGRESS_BAR_H
#define DARLING_FEEDBACK_PROGRESS_BAR_H

/**
 * darling/feedback/progress_bar.h -- modular determinate/indeterminate
 * ProgressBar widget inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("ProgressOrientation")

/**
 * Axis orientation for ProgressBar and Slider track layout.
 *
 * PROGRESS_HORIZONTAL - fills left-to-right
 * PROGRESS_VERTICAL   - fills bottom-to-top
 */
typedef enum ProgressOrientation {
    PROGRESS_HORIZONTAL = 0,
    PROGRESS_VERTICAL   = 1
} ProgressOrientation;

;;CLASSNAME("ProgressBar")

typedef struct ProgressBar ProgressBar;

ProgressBar *ProgressBar_0();
ProgressBar *ProgressBar_2(f32 width, f32 height);
#define ProgressBar(...) CONSTRUCTOR_DISPATCH(ProgressBar, __VA_ARGS__)

fn ProgressBar_destroy(ProgressBar *bar);

Panel *ProgressBar_panel(const ProgressBar *bar);
Panel *ProgressBar_fill(const ProgressBar *bar);

fn ProgressBar_setValue(ProgressBar *bar, f32 value);
f32 ProgressBar_value(const ProgressBar *bar);
rf32 *ProgressBar_reactive(ProgressBar *bar);
fn ProgressBar_bind(ProgressBar *bar, rf32 *target);
bool ProgressBar_syncReactive(ProgressBar *bar);

fn ProgressBar_setOrientation(ProgressBar *bar, ProgressOrientation orient);
ProgressOrientation ProgressBar_orientation(const ProgressBar *bar);

fn ProgressBar_setIndeterminate(ProgressBar *bar, bool indet);
bool ProgressBar_isIndeterminate(const ProgressBar *bar);

fn ProgressBar_setFillColor(ProgressBar *bar, u32 rgba);
fn ProgressBar_setFillGradient(ProgressBar *bar, Gradient grad);
fn ProgressBar_setFillImage(ProgressBar *bar, GraphicsImage img, ImageFitMode fit);

fn ProgressBar_onResolveLayout(ProgressBar *bar, Rect resolvedRect);
bool ProgressBar_onTickStep(ProgressBar *bar, f32 dtSeconds);

#endif
