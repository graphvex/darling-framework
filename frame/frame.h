#ifndef DARLING_FRAME_H
#define DARLING_FRAME_H

/**
 * darling/frame/frame.h -- OS window + Panel tree + event/hit-test/drag loop.
 *
 * Boundary:
 * darling Frame owns the Window, Panel tree, layout resolution, pointer
 * hit-testing (Hit_resolve), dragging/moving objects, and the run loop.
 * collage owns pure GPU rendering (RectBatch, Presenter, CompositeScheduler).
 */

#include "vex.h"
#include "collage.h"
#include "panel/panel.h"
#include "window/window.h"

;;CLASSNAME("Frame")

typedef struct Frame Frame;

Frame *Frame_0();
Frame *Frame_1(const utf8 *title);
Frame *Frame_3(const utf8 *title, i32 widthPx, i32 heightPx);
#define FRAME_CHOOSER(_0, _1, _2, _3, NAME, ...) NAME
#define Frame(...) FRAME_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, Frame_3, Frame_3, Frame_1, Frame_0)(__VA_ARGS__)

/** Headless frame (no OS Window) for non-interactive verification and dumps. */
Frame *Frame_createHeadless(i32 widthPx, i32 heightPx);
fn Frame_destroy(Frame *frame);

/** Subsystem handles (borrowed) */
Window *Frame_window(const Frame *frame);
Graphics *Frame_graphics(const Frame *frame);
VideoPool *Frame_pool(const Frame *frame);
VideoArena *Frame_assetArena(const Frame *frame);
VideoArena *Frame_frameArena(const Frame *frame);

/** Styling & Panel tree */
fn Frame_setTitle(Frame *frame, const utf8 *title);
fn Frame_setBackground(Frame *frame, u32 rgba);
u32 Frame_background(const Frame *frame);
bool Frame_add(Frame *frame, Panel *panel);
fn Frame_removePanels(Frame *frame);
i32 Frame_count(const Frame *frame);
Panel *Frame_panel(const Frame *frame, i32 index);
Rect Frame_root(const Frame *frame);

/** Input & hit-testing (native physical pixels, top-left origin) */
bool Frame_handlePointer(Frame *frame, f32 x, f32 y, bool down);

/**
 * Scaling policy
 * true  (default): scale-agnostic, anchored to the true physical screen (ignores macOS More Space / Larger Text)
 * false          : follows OS display scaling (backingScaleFactor)
 * Frame_setScale : explicit custom scale override (> 0.0f); <= 0.0f returns to automatic mode
 */
fn Frame_setScalingAgnostic(Frame *frame, bool agnostic);
bool Frame_isScalingAgnostic(const Frame *frame);
fn Frame_setScale(Frame *frame, f32 scale);
f32 Frame_scale(const Frame *frame);

/** Rendering & run loop (runs until the window closes) */
fn Frame_invalidate(Frame *frame);
bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage);
bool Frame_render(Frame *frame);
bool Frame_run(Frame *frame);

#endif
