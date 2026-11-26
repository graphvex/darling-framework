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
#include "time/clock.h"

;;CLASSNAME("Frame")

typedef struct Frame Frame;
typedef struct OverlayRoot OverlayRoot;

Frame *Frame_0();
Frame *Frame_1(string title);
Frame *Frame_3(string title, i32 widthPx, i32 heightPx);
#define Frame(...) CONSTRUCTOR_DISPATCH(Frame, __VA_ARGS__)

/** Headless frame (no OS Window) for non-interactive verification and dumps. */
Frame *Frame_headless(i32 widthPx, i32 heightPx);
fn Frame_destroy(Frame *frame);

/** Subsystem handles (borrowed) */
Window *Frame_window(const Frame *frame);
Graphics *Frame_graphics(const Frame *frame);
VideoPool *Frame_pool(const Frame *frame);
VideoArena *Frame_assetArena(const Frame *frame);
VideoArena *Frame_frameArena(const Frame *frame);
Clock *Frame_clock(Frame *frame);

/** Styling & Panel tree */
fn Frame_setTitle(Frame *frame, string title);
fn Frame_setSize(Frame *frame, i32 widthPx, i32 heightPx);
fn Frame_setBackground(Frame *frame, u32 rgba);
u32 Frame_background(const Frame *frame);
bool Frame_add(Frame *frame, Panel *panel);
bool Frame_setContentPanelRaw(Frame *frame, Panel *panel);
#define Frame_setContentPanel(frame, panelLike) \
    Frame_setContentPanelRaw((frame), Panel_as(panelLike))
fn Frame_removePanels(Frame *frame);
i32 Frame_count(const Frame *frame);
Panel *Frame_panel(const Frame *frame, i32 index);
Rect Frame_root(const Frame *frame);
OverlayRoot *Frame_overlay(Frame *frame);
bool Frame_registerChildFrame(Frame *parent, Frame *child);
fn Frame_unregisterChildFrame(Frame *parent, Frame *child);

/** Input & hit-testing (native physical pixels, top-left origin) */
typedef fn (*FramePasteFn)(Frame *frame, string text, any userdata);

bool Frame_handlePointer(Frame *frame, f32 x, f32 y, bool down);
bool Frame_handleScroll(Frame *frame, f32 x, f32 y, f32 dx, f32 dy);
bool Frame_handleScrollAt(Frame *frame, f32 x, f32 y, f32 dx, f32 dy, u64 nowMs);
fn Frame_setPasteHandler(Frame *frame, FramePasteFn cb, any userdata);
bool Frame_copySelection(Frame *frame);
bool Frame_selectAllInScope(Frame *frame);

/**
 * Scaling policy
 * true  (default): scale-agnostic, anchored to true physical monitor pixels
 *                  (ignores macOS More Space / Larger Text scaling)
 * false          : follows OS display scaling (backingScaleFactor)
 * Frame_setScale : explicit custom scale override (> 0.0f); <= 0.0f returns to automatic mode
 */
fn Frame_setScaleAgnostic(Frame *frame, bool agnostic);
bool Frame_isScaleAgnostic(const Frame *frame);
fn Frame_setScalingAgnostic(Frame *frame, bool agnostic);
bool Frame_isScalingAgnostic(const Frame *frame);
fn Frame_setScale(Frame *frame, f32 scale);
f32 Frame_scale(const Frame *frame);

/** Rendering & run loop (runs until the window closes) */
fn Frame_invalidate(Frame *frame);
bool Frame_step(Frame *frame, f32 dtSeconds);
bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage);
bool Frame_render(Frame *frame);
bool Frame_run(Frame *frame);

#endif
