#ifndef DARLING_FRAME_INTERNAL_H
#define DARLING_FRAME_INTERNAL_H

#include "vex.h"
#include "frame/frame.h"
#include "window/window.h"

#define FRAME_BUFFER_COUNT     2u
#define FRAME_MAX_CHILD_FRAMES 16u

typedef fn (*FrameChildClosedFn)(Frame child, any userdata);

/**
 * darling/frame/frame_internal.h -- private Frame struct definition and
 * internal seams. Never included by external callers.
 *
 * CompositeSurface base         - inherited CompositeSurface at offset 0
 * u32 backgroundRGBA            - packed RGBA8 frame clear color
 * CompositorPool pool          - owned GPU CompositorPool CompositorArena assetArena   - owned persistent GPU asset arena
 * CompositorArena frameArenas[] - rotating per-frame GPU arenas
 * u32 frameArenaIndex           - active per-frame arena index
 * Graphics graphics            - owned Graphics context
 * platformWindow                - owned OS window (MacOSWindow / Win32Window / WaylandWindow)
 * Clock clock                   - owned frame simulation clock
 * f32 customScale               - explicit scale override (<= 0 means automatic)
 * bool scaleAgnostic            - true for 1:1 physical pixels, false for OS backingScale
 * FrameHDRMode hdrMode          - HDR/EDR presentation mode (OFF / AUTO / EDR)
 * f32 backdropBlur              - configured backdrop blur radius hint
 * i32 pollIntervalMs            - hot-reload poll interval in ms (-1 disables)
 * bool dirty                    - true when Thread 0 needs an on-demand repaint
 * bool pointerLeftDown          - cached left mouse button state
 * bool pointerRightDown         - cached right mouse button state
 * bool occluded                 - true when OS window is occluded
 * bool minimized                - true when OS window is minimized
 * Panel *panels                - owned root panel list
 * i32 panelCount / panelCap     - root panel count and capacity
 * OverlayRoot overlayRoot      - owned floating/modal overlay host
 * Frame childFrames[]          - borrowed child dialog Frames
 * u32 childFrameCount           - active child Frame count
 * Frame parentFrame            - borrowed parent Frame when attached as child
 * Panel hoveredPanel           - current hovered Panel (borrowed)
 * Panel pressedPanel           - current pressed Panel (borrowed)
 * Panel focusedPanel           - current keyboard-focused Panel (borrowed)
 * Panel resizingPanel          - active edge-resize Panel (borrowed)
 * u32 resizeEdges               - active resize edge bitmask
 * Panel lastScrollPanel        - last scroll target Panel (borrowed)
 * Panel selectScope            - active text-drag selection scope (borrowed)
 * f32 selectStartX/Y            - text-drag anchor position
 * bool selectDragging           - true while dragging text selection
 * u64 lastClickMs               - timestamp of last click for multi-click
 * f32 lastClickX / lastClickY   - position of last click
 * u32 clickStreak               - multi-click streak count
 * f32 lastMouseX / lastMouseY   - previous pointer coordinates
 * bool lastMouseDown            - previous left-button state
 * bool lastRightMouseDown       - previous right-button state
 * bool hasPointer               - true once pointer state is seeded
 * u64 lastTickMs                - timestamp of last Frame_step tick
 * u64 lastPresentMs             - timestamp of last Frame present
 * FramePasteFn onPasteCb        - optional clipboard paste callback
 * any onPasteUd                 - clipboard paste callback userdata
 * any hot                       - borrowed opaque hot-reload watcher (hotcwap)
 * FrameHotPollFn hotPoll        - hot-reload poll seam (e.g. Hot_poll)
 * FrameHotReloadFn onHotReloadCb - callback fired after a hot swap lands
 * any onHotReloadUd             - hot-reload callback userdata
 * u64 lastHotPollUs             - monotonic microsecond timestamp of last hot poll
 * u64 lastReactiveEpoch         - last observed global Reactive_epoch() value
 * f32 lastStepDt                - last Frame_step dtSeconds forwarded to immediate pass
 * u64 lastStepNs                - monotonic nanosecond timestamp of last simulation step
 * FrameImmediateFn immediateCb  - optional immediate-mode draw pass after retained tree
 * any immediateUd               - immediate-mode callback userdata
 * bool immediateContinuous      - true when immediate pass demands continuous redraw
 * bool wireframe                - wireframe debug overlay flag
 * bool resizableExplicit        - true if caller explicitly set resizable
 * bool childModal               - true when attached as modal child dialog
 * FrameChildClosedFn onChildClosed - child close notification hook
 * any onChildClosedUd           - child close hook userdata
 * FrameScaleChangedFn onScaleChangedCb - scaling update notification hook
 * any onScaleChangedUd          - scaling update hook userdata
 * PresentDemand requestedDemand - caller-requested minimum PresentDemand floor
 * PresentDemand activeDemand    - last resolved hierarchical PresentDemand level
 * u64 immediateUntilNs          - monotonic ns deadline for DEMAND_IMMEDIATE decay
 */
struct FrameData {
    CompositeSurface base;
    u32 backgroundRGBA;

    CompositorPool pool;
    CompositorArena assetArena;
    CompositorArena frameArenas[FRAME_BUFFER_COUNT];
    u32 frameArenaIndex;
    Graphics graphics;
#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow platformWindow;
#elif defined(VEX_PLATFORM_WINDOWS)
    Win32Window platformWindow;
#elif defined(VEX_PLATFORM_LINUX)
    WaylandWindow platformWindow;
#else
    any platformWindow;
#endif
    Clock clock;
    f32 customScale;
    bool scaleAgnostic;
    FrameHDRMode hdrMode;
    f32 backdropBlur;
    i32 pollIntervalMs;
    bool dirty;
    bool pointerLeftDown;
    bool pointerRightDown;
    bool occluded;
    bool minimized;

    Panel *panels;
    i32 panelCount;
    i32 panelCap;
    OverlayRoot overlayRoot;
    Frame childFrames[FRAME_MAX_CHILD_FRAMES];
    u32 childFrameCount;
    Frame parentFrame;

    Panel hoveredPanel;
    Panel pressedPanel;
    Panel focusedPanel;
    Panel resizingPanel;
    u32 resizeEdges;
    Panel lastScrollPanel;
    Panel selectScope;
    f32 selectStartX;
    f32 selectStartY;
    bool selectDragging;
    u64 lastClickMs;
    f32 lastClickX;
    f32 lastClickY;
    u32 clickStreak;
    f32 lastMouseX;
    f32 lastMouseY;
    bool lastMouseDown;
    bool lastRightMouseDown;
    bool hasPointer;

    u64 lastTickMs;
    u64 lastPresentMs;
    FramePasteFn onPasteCb;
    any onPasteUd;
    any hot;
    FrameHotPollFn hotPoll;
    FrameHotReloadFn onHotReloadCb;
    any onHotReloadUd;
    u64 lastHotPollUs;
    u64 lastReactiveEpoch;
    f32 lastStepDt;
    u64 lastStepNs;
    FrameImmediateFn immediateCb;
    any immediateUd;
    bool immediateContinuous;
    bool wireframe;
    bool resizableExplicit;
    bool childModal;
    FrameChildClosedFn onChildClosed;
    any onChildClosedUd;
    FrameScaleChangedFn onScaleChangedCb;
    any onScaleChangedUd;
    PresentDemand requestedDemand;
    PresentDemand activeDemand;
    u64 immediateUntilNs;
};

_Static_assert(offsetof(FrameData, base) == 0, "Frame must inherit CompositeSurface at offset 0");

Window Frame_window(Frame frame);
bool Frame_initInPlace(Frame frame, string title, i32 widthPx, i32 heightPx);
fn Frame_deinitInPlace(Frame frame);
bool Frame_openChildWindow(Frame child, Frame parent, bool modal);
fn Frame_closeChildWindow(Frame child, Frame parent);
fn Frame_setChildModal(Frame child, bool modal);
bool Frame_isChildModal(Frame child);
fn Frame_setChildClosedHook(Frame child, FrameChildClosedFn cb, any userdata);

#endif
