#ifndef DARLING_PROPERTIES_SET_SIZE_H
#define DARLING_PROPERTIES_SET_SIZE_H

#include "vex.h"
#include "c23/overload.h"

/**
 * darling R4, properties/set_size.h
 *
 * The SIZE property: the bound's width/height. Grouped here rather than per
 * widget, so every class that can be sized answers to one name and any extra
 * arity (e.g. a size plus a fit rule) is one more _N function, not a new name.
 *
 * Panel_setSize(panel, width, height);
 * Frame_setSize(frame, widthPx, heightPx); // resize targets, then revalidate
 * Changed positive Frame extents publish immediately, bypassing ordinary/focus
 * FPS pacing for this geometry update only. The prior cap is restored afterward.
 * Unchanged or invalid extents do not render or publish. Owner-thread operation;
 * no promise that a GPU failure or CA submission is already visible on-screen.
 */

typedef struct Panel Panel;
typedef struct Frame Frame;

Panel *Panel_setSize_3(Panel *panel, f32 width, f32 height);
fn Frame_setSize_3(Frame *frame, i32 widthPx, i32 heightPx);

#define Panel_setSize(...) OVERLOAD_DISPATCH(Panel_setSize, __VA_ARGS__)
#define Frame_setSize(...) OVERLOAD_DISPATCH(Frame_setSize, __VA_ARGS__)

#endif /** DARLING_PROPERTIES_SET_SIZE_H */
