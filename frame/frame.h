#ifndef DARLING_FRAME_H
#define DARLING_FRAME_H

/**
 * darling/frame/frame.h -- OS window + Panel tree + event/hit-test/drag loop.
 *
 * Boundary:
 * darling Frame extends collage CompositeSurface (which extends graphvex
 * Surface, which extends GraphicsBackingImage, which extends Image). Frame owns the Window, CompositorPool/CompositorArena, Panel tree, layout
 * resolution, pointer hit-testing (Hit_resolve), dragging, the run loop, and
 * calling Surface_present to present frames to the screen.
 */

#include "vex.h"
#include "collage.h"
#include "dumb_window.h"
#include "panel/panel.h"
#include "time/clock.h"
#include "vexspoke/input/key.h"

;;CLASSNAME("FrameDecoration")

/**
 * Window chrome decoration mode for Frame_setDecorated.
 *
 * FRAME_DECORATED            - standard opaque title bar and traffic lights
 * FRAME_DECORATED_BORDERLESS - borderless window with no title bar or traffic lights
 * FRAME_DECORATED_NAKED      - transparent full-size content title bar keeping traffic lights
 */
typedef enum FrameDecoration {
    FRAME_DECORATED            = 0,
    FRAME_DECORATED_BORDERLESS = 1,
    FRAME_DECORATED_NAKED      = 2
} FrameDecoration;

;;CLASSNAME("FrameBackdrop")

/**
 * Frame backdrop composition mode, orthogonal to FrameDecoration.
 *
 * FRAME_BACKDROP_OPAQUE       - solid opaque window surface
 * FRAME_BACKDROP_TRANSPARENT  - clear compositor-transparent window without blur
 * FRAME_BACKDROP_BLUR         - behind-window frosted blur (NSVisualEffectView)
 * FRAME_BACKDROP_LIQUID_GLASS - macOS 26+ Liquid Glass (falls back to blur)
 */
typedef enum FrameBackdrop {
    FRAME_BACKDROP_OPAQUE       = 0,
    FRAME_BACKDROP_TRANSPARENT  = 1,
    FRAME_BACKDROP_BLUR         = 2,
    FRAME_BACKDROP_LIQUID_GLASS = 3
} FrameBackdrop;

;;CLASSNAME("FrameHDRMode")

/**
 * High dynamic range presentation policy for Frame_setHDR.
 *
 * FRAME_HDR_OFF  - 8-bit BGRA8 sRGB backing (lowest VRAM, default)
 * FRAME_HDR_AUTO - 16-bit half-float Extended Linear Display P3 when display reports EDR > 1.0
 * FRAME_HDR_EDR  - force 16-bit half-float Extended Linear Display P3 regardless of display probe
 */
typedef enum FrameHDRMode {
    FRAME_HDR_OFF  = 0,
    FRAME_HDR_AUTO = 1,
    FRAME_HDR_EDR  = 2
} FrameHDRMode;

;;CLASSNAME("PresentDemand")

/**
 * Four-level hierarchical presentation demand basis for Frame.
 * Effective demand is always max(active demands):
 *
 * DEMAND_NONE      - idle retained UI (0 Hz, 0% CPU/GPU; sleeps in waitEvents)
 * DEMAND_DIRTY     - single-frame state/click/input refresh; paints and returns to 0
 * DEMAND_MEDIA     - mailboxed media (VideoStream / off-thread meld; wakes on frame ready)
 * DEMAND_IMMEDIATE - full-looped uncapped immediate pass (drag, scroll, live hover, immediate UI)
 */
typedef enum PresentDemand {
    DEMAND_NONE      = 0,
    DEMAND_DIRTY     = 1,
    DEMAND_MEDIA     = 2,
    DEMAND_IMMEDIATE = 3
} PresentDemand;

;;CLASSNAME("Frame")
;;INHERITS(CompositeSurface)

CLASS(Frame);
static inline Frame Frame_zero()
{
    Frame out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


CLASS(Dialog);
static inline Dialog Dialog_zero()
{
    Dialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


Frame Frame_0();
Frame Frame_1(string title);
Frame Frame_3(string title, i32 widthPx, i32 heightPx);
#define Frame(...) CONSTRUCTOR_DISPATCH(Frame, __VA_ARGS__)

fn Frame_destroy(Frame *frame);

/** Inherited surface chain and subsystem handles (borrowed) */
CompositeSurface *Frame_compositeSurface(Frame frame);
Surface *Frame_surface(Frame frame);
GraphicsBackingImage *Frame_backing(Frame frame);
Image *Frame_image(Frame frame);
Graphics Frame_graphics(Frame frame);
CompositorPool Frame_pool(Frame frame);
CompositorArena Frame_assetArena(Frame frame);
CompositorArena Frame_frameArena(Frame frame);
Clock *Frame_clock(Frame frame);

#if defined(VEX_PLATFORM_APPLE)
fn Frame_setTrafficLightEnabled(Frame frame, MacOSTrafficLight light, bool enabled);
bool Frame_isTrafficLightEnabled(Frame frame, MacOSTrafficLight light);
fn Frame_setTrafficLightVisible(Frame frame, MacOSTrafficLight light, bool visible);
bool Frame_isTrafficLightVisible(Frame frame, MacOSTrafficLight light);
fn Frame_setTrafficLightOrder(Frame frame, MacOSTrafficLight first,
                              MacOSTrafficLight second, MacOSTrafficLight third);
fn Frame_setTrafficLightPosition(Frame frame, f32 x, f32 y);
fn Frame_resetTrafficLights(Frame frame);
#elif defined(VEX_PLATFORM_WINDOWS)
fn Frame_setDarkTitleBar(Frame frame, bool dark);
fn Frame_setCornerPreference(Frame frame, Win32CornerPreference pref);
fn Frame_setCaptionButtons(Frame frame, bool minimize, bool maximize, bool closeBtn);
#elif defined(VEX_PLATFORM_LINUX)
fn Frame_setAppId(Frame frame, string appId);
fn Frame_setWaylandDecorationMode(Frame frame, WaylandDecorationMode mode);
#endif

/** Styling, chrome, backdrop, and window state */
fn Frame_setTitle(Frame frame, string title);
fn Frame_setSize(Frame frame, i32 widthPx, i32 heightPx);
fn Frame_setBackground(Frame frame, u32 rgba);
u32 Frame_background(Frame frame);
fn Frame_setDecorated(Frame frame, FrameDecoration mode);
FrameDecoration Frame_decorated(Frame frame);
fn Frame_setBackdrop(Frame frame, FrameBackdrop mode);
FrameBackdrop Frame_backdrop(Frame frame);
fn Frame_setBackdropBlur(Frame frame, f32 radius);
f32 Frame_backdropBlur(Frame frame);
fn Frame_setChrome(Frame frame, FrameDecoration decoration, FrameBackdrop backdrop,
                   f32 blurRadius, u32 backgroundRGBA);
fn Frame_setVisible(Frame frame, bool visible);
bool Frame_isVisible(Frame frame);
fn Frame_setResizable(Frame frame, bool resizable);
bool Frame_isResizable(Frame frame);
fn Frame_setOpacity(Frame frame, f32 opacity);
f32 Frame_opacity(Frame frame);
fn Frame_setShadow(Frame frame, bool shadow);
bool Frame_hasShadow(Frame frame);
fn Frame_setAlwaysOnTop(Frame frame, bool onTop);
bool Frame_isAlwaysOnTop(Frame frame);
fn Frame_setMovableByBackground(Frame frame, bool movable);
bool Frame_isMovableByBackground(Frame frame);
fn Frame_setMinSize(Frame frame, i32 widthPx, i32 heightPx);
fn Frame_setMaxSize(Frame frame, i32 widthPx, i32 heightPx);
fn Frame_setFullscreen(Frame frame, bool fullscreen);
bool Frame_isFullscreen(Frame frame);
f32 Frame_displayScale(Frame frame);
bool Frame_add(Frame frame, Panel panel);
bool Frame_remove(Frame frame, Panel panel);
bool Frame_addDialog(Frame frame, Dialog dialog);
bool Frame_removeDialog(Frame frame, Dialog dialog);
bool Frame_hasModalDialog(Frame frame);
bool Frame_setContentPanelRaw(Frame frame, Panel panel);
static inline bool Frame_addPanelFromHandler(Frame frame, PanelHandler h)
{
    return (Frame_add)(frame, h.panel);
}
static inline bool Frame_addPanelFromPanel(Frame frame, Panel p)
{
    return (Frame_add)(frame, p);
}
static inline bool Frame_removePanelFromHandler(Frame frame, PanelHandler h)
{
    return (Frame_remove)(frame, h.panel);
}
static inline bool Frame_removePanelFromPanel(Frame frame, Panel p)
{
    return (Frame_remove)(frame, p);
}
#ifndef DARLING_FRAME_IMPL
#define Frame_add(frame, target) _Generic((target), \
    Dialog: Frame_addDialog((frame), _Generic((target), Dialog: (target), default: Dialog_zero())), \
    PanelHandler: Frame_addPanelFromHandler((frame), _Generic((target), PanelHandler: (target), default: PanelHandler_fromPanel(Panel_zero()))), \
    default: Frame_addPanelFromPanel((frame), Panel_as(_Generic((target), Dialog: Panel_zero(), PanelHandler: Panel_zero(), default: (target)))) \
)
#define Frame_remove(frame, target) _Generic((target), \
    Dialog: Frame_removeDialog((frame), _Generic((target), Dialog: (target), default: Dialog_zero())), \
    PanelHandler: Frame_removePanelFromHandler((frame), _Generic((target), PanelHandler: (target), default: PanelHandler_fromPanel(Panel_zero()))), \
    default: Frame_removePanelFromPanel((frame), Panel_as(_Generic((target), Dialog: Panel_zero(), PanelHandler: Panel_zero(), default: (target)))) \
)
#endif
#define Frame_setContentPanel(frame, panelLike) \
    Frame_setContentPanelRaw((frame), Panel_as(panelLike))
fn Frame_removePanels(Frame frame);
i32 Frame_count(Frame frame);
Panel Frame_panel(Frame frame, i32 index);
Rect Frame_root(Frame frame);
OverlayRoot Frame_overlay(Frame frame);
bool Frame_registerChildFrame(Frame parent, Frame child);
fn Frame_unregisterChildFrame(Frame parent, Frame child);

/** Input & hit-testing (native physical pixels, top-left origin) */
typedef fn (*FramePasteFn)(Frame frame, string text, any userdata);

bool Frame_handlePointer(Frame frame, f32 x, f32 y, bool down);
bool Frame_handleRightClick(Frame frame, f32 x, f32 y);
bool Frame_handleKey(Frame frame, i32 keyCode, u32 modifiers, bool isRepeat);
bool Frame_handleChar(Frame frame, u32 codepoint);
fn Frame_setFocus(Frame frame, Panel panel);
Panel Frame_focused(Frame frame);
bool Frame_focusNext(Frame frame, bool reverse);
bool Frame_handleScroll(Frame frame, f32 x, f32 y, f32 dx, f32 dy);
bool Frame_handleScrollAt(Frame frame, f32 x, f32 y, f32 dx, f32 dy, u64 nowMs);
fn Frame_setPasteHandler(Frame frame, FramePasteFn cb, any userdata);
bool Frame_copySelection(Frame frame);
bool Frame_selectAllInScope(Frame frame);

/** Discrete event-driven key gestures (press, double-click, triple-click, hold, release; zero polling) */
bool Frame_addKeyEvent(Frame frame, i32 keyCode, KeyEventFn cb, any userdata);
bool Frame_removeKeyEvent(Frame frame, i32 keyCode, KeyEventFn cb, any userdata);

/** High-precision live per-key watcher (rhythm games, GD CBF, KeyOverlay; shared interrupt source) */
bool Frame_addKeyLiveEvent(Frame frame, i32 keyCode, KeyLiveEventFn cb, any userdata);
bool Frame_removeKeyLiveEvent(Frame frame, i32 keyCode, KeyLiveEventFn cb, any userdata);
KeyLiveState Frame_keyLiveState(Frame frame, i32 keyCode);

/**
 * Scaling policy (3-layer pass: UI units to physical LCD glass to backing IOSurface)
 * true  (default): scale-agnostic, anchored to true physical LCD glass pixels
 *                  (ignores macOS More Space / Larger Text scaling)
 * false          : follows OS software display scaling (backingScaleFactor)
 * Frame_setScale : explicit custom scale override (> 0.0f); <= 0.0f returns to automatic mode
 * Frame_onScaleChanged : scaling update hook fired on OS Display preset changes,
 *                        monitor switches, scaleAgnostic toggles, or custom scale overrides
 */
typedef fn (*FrameScaleChangedFn)(Frame frame, const WindowDisplayMetrics *metrics,
                                  f32 effectiveScale, any userdata);

fn Frame_setScaleAgnostic(Frame frame, bool agnostic);
bool Frame_isScaleAgnostic(Frame frame);
fn Frame_setScalingAgnostic(Frame frame, bool agnostic);
bool Frame_isScalingAgnostic(Frame frame);
fn Frame_setScale(Frame frame, f32 scale);
f32 Frame_scale(Frame frame);
WindowDisplayMetrics Frame_displayMetrics(Frame frame);
fn Frame_onScaleChanged(Frame frame, FrameScaleChangedFn cb, any userdata);

/** HDR / Extended Dynamic Range (Extended Linear Display P3) */
fn Frame_setHDR(Frame frame, FrameHDRMode mode);
FrameHDRMode Frame_hdr(Frame frame);
bool Frame_isHDRActive(Frame frame);
f32 Frame_hdrHeadroom(Frame frame);

/** Hot-reload tool hookup (opaque seam for hotcwap; darling never links tools) */
typedef i32 (*FrameHotPollFn)(any hot, u32 *loaded);
typedef fn (*FrameHotReloadFn)(Frame frame, u32 loaded, any userdata);

fn Frame_setHot(Frame frame, any hot);
any Frame_hot(Frame frame);
fn Frame_setHotPoll(Frame frame, FrameHotPollFn poll);
FrameHotPollFn Frame_hotPoll(Frame frame);
fn Frame_onHotReload(Frame frame, FrameHotReloadFn fn, any userdata);
bool Frame_pollHot(Frame frame);

/** Unified Reactive + Retained + Immediate-mode draw pass callback */
typedef fn (*FrameImmediateFn)(Frame frame, RectBatch rectBatch, TextBatch textBatch,
                               Image *target, f32 scale, f32 dtSeconds, any userdata);

fn Frame_setImmediatePass(Frame frame, FrameImmediateFn cb, bool continuous, any userdata);
bool Frame_syncReactives(Frame frame);
fn Frame_setWireframe(Frame frame, bool enabled);
bool Frame_isWireframe(Frame frame);

/** Rendering, presentation demand, and run loop (runs until the window closes) */
fn Frame_wake();
PresentDemand Frame_demand(Frame frame);
fn Frame_requestDemand(Frame frame, PresentDemand level);
fn Frame_invalidate(Frame frame);
bool Frame_step(Frame frame, f32 dtSeconds);
bool Frame_renderInto(Frame frame, u32 width, u32 height, GraphicsImage *outImage);
bool Frame_present(Frame frame, bool sync);
bool Frame_render(Frame frame);
bool Frame_run(Frame frame);

#endif
