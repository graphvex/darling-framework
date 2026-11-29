#ifndef DARLING_FRAME_H
#define DARLING_FRAME_H

/**
 * darling/frame/frame.h -- OS window + Panel tree + event/hit-test/drag loop.
 *
 * Boundary:
 * darling Frame extends collage CompositeSurface (which extends graphvex
 * Surface, which extends GraphicsBackingImage, which extends Image). Frame
 * owns the Window, CompositorPool/CompositorArena, Panel tree, layout
 * resolution, pointer hit-testing (Hit_resolve), dragging, the run loop, and
 * calling Surface_present to present frames to the screen.
 */

#include "vex.h"
#include "collage.h"
#include "panel/panel.h"
#include "window/window.h"
#include "time/clock.h"

;;CLASSNAME("Frame")
;;INHERITS(CompositeSurface)

typedef struct Frame Frame;
typedef struct OverlayRoot OverlayRoot;
typedef struct Dialog Dialog;

Frame *Frame_0();
Frame *Frame_1(string title);
Frame *Frame_3(string title, i32 widthPx, i32 heightPx);
#define Frame(...) CONSTRUCTOR_DISPATCH(Frame, __VA_ARGS__)

fn Frame_destroy(Frame *frame);

/** Inherited surface chain and subsystem handles (borrowed) */
CompositeSurface *Frame_compositeSurface(Frame *frame);
Surface *Frame_surface(Frame *frame);
GraphicsBackingImage *Frame_backing(Frame *frame);
Image *Frame_image(Frame *frame);
Window *Frame_window(const Frame *frame);
Graphics *Frame_graphics(const Frame *frame);
CompositorPool *Frame_pool(const Frame *frame);
CompositorArena *Frame_assetArena(const Frame *frame);
CompositorArena *Frame_frameArena(const Frame *frame);
Clock *Frame_clock(Frame *frame);

/** Styling & Panel tree */
fn Frame_setTitle(Frame *frame, string title);
fn Frame_setSize(Frame *frame, i32 widthPx, i32 heightPx);
fn Frame_setBackground(Frame *frame, u32 rgba);
u32 Frame_background(const Frame *frame);
bool Frame_add(Frame *frame, Panel *panel);
bool Frame_remove(Frame *frame, Panel *panel);
bool Frame_addDialog(Frame *frame, Dialog *dialog);
bool Frame_removeDialog(Frame *frame, Dialog *dialog);
bool Frame_hasModalDialog(const Frame *frame);
bool Frame_setContentPanelRaw(Frame *frame, Panel *panel);
static inline bool Frame_addPanelFromHandler(Frame *frame, PanelHandler h)
{
    return (Frame_add)(frame, h.panel);
}
static inline bool Frame_addPanelFromPtr(Frame *frame, any p)
{
    return (Frame_add)(frame, (Panel*) p);
}
static inline bool Frame_removePanelFromHandler(Frame *frame, PanelHandler h)
{
    return (Frame_remove)(frame, h.panel);
}
static inline bool Frame_removePanelFromPtr(Frame *frame, any p)
{
    return (Frame_remove)(frame, (Panel*) p);
}
#ifndef DARLING_FRAME_IMPL
#define Frame_add(frame, target) _Generic((target), \
    Dialog *: Frame_addDialog, \
    PanelHandler: Frame_addPanelFromHandler, \
    default: Frame_addPanelFromPtr \
)((frame), (target))
#define Frame_remove(frame, target) _Generic((target), \
    Dialog *: Frame_removeDialog, \
    PanelHandler: Frame_removePanelFromHandler, \
    default: Frame_removePanelFromPtr \
)((frame), (target))
#endif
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
bool Frame_handleRightClick(Frame *frame, f32 x, f32 y);
bool Frame_handleKey(Frame *frame, i32 keyCode, u32 modifiers, bool isRepeat);
bool Frame_handleChar(Frame *frame, u32 codepoint);
fn Frame_setFocus(Frame *frame, Panel *panel);
Panel *Frame_focused(const Frame *frame);
bool Frame_focusNext(Frame *frame, bool reverse);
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

/** Hot-reload tool hookup (opaque seam for hotcwap; darling never links tools) */
typedef i32 (*FrameHotPollFn)(any hot, u32 *loaded);
typedef fn (*FrameHotReloadFn)(Frame *frame, u32 loaded, any userdata);

fn Frame_setHot(Frame *frame, any hot);
any Frame_hot(const Frame *frame);
fn Frame_setHotPoll(Frame *frame, FrameHotPollFn poll);
FrameHotPollFn Frame_hotPoll(const Frame *frame);
fn Frame_onHotReload(Frame *frame, FrameHotReloadFn fn, any userdata);
bool Frame_pollHot(Frame *frame);

/** Unified Reactive + Retained + Immediate-mode draw pass callback */
typedef fn (*FrameImmediateFn)(Frame *frame, RectBatch *rectBatch, TextBatch *textBatch,
                               Image *target, f32 scale, f32 dtSeconds, any userdata);

fn Frame_setImmediatePass(Frame *frame, FrameImmediateFn cb, bool continuous, any userdata);
bool Frame_syncReactives(Frame *frame);
fn Frame_setWireframe(Frame *frame, bool enabled);
bool Frame_isWireframe(const Frame *frame);

/** Rendering, presentation, and run loop (runs until the window closes) */
fn Frame_invalidate(Frame *frame);
bool Frame_step(Frame *frame, f32 dtSeconds);
bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage);
bool Frame_present(Frame *frame, bool sync);
bool Frame_render(Frame *frame);
bool Frame_run(Frame *frame);

#endif
