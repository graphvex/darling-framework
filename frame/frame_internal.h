#ifndef DARLING_FRAME_INTERNAL_H
#define DARLING_FRAME_INTERNAL_H

#include "vex.h"
#include "frame/frame.h"
#include "input/mouse.h"
#include "input/key.h"

#define FRAME_BUFFER_COUNT     2u
#define FRAME_MAX_CHILD_FRAMES 16u

typedef fn (*FrameChildClosedFn)(Frame *child, any userdata);

/**
 * darling/frame/frame_internal.h -- private Frame struct definition and
 * internal seams. Never included by external callers.
 *
 * CompositeSurface base         - inherited CompositeSurface at offset 0
 * string title                  - window title text
 * i32 initWidth / initHeight    - requested logical dimensions
 * u32 backgroundRGBA            - packed RGBA8 frame clear color
 * CompositorPool *pool          - owned GPU CompositorPool
 * CompositorArena *assetArena   - owned persistent GPU asset arena
 * CompositorArena *frameArenas[] - rotating per-frame GPU arenas
 * u32 frameArenaIndex           - active per-frame arena index
 * Graphics *graphics            - owned Graphics context
 * Window *window                - owned OS Window while Frame_run is active
 * Panel **panels                - owned root panel list
 * i32 panelCount / panelCap     - root panel count and capacity
 * OverlayRoot *overlayRoot      - owned floating/modal overlay host
 * Frame *childFrames[]          - borrowed child dialog Frames
 * u32 childFrameCount           - active child Frame count
 * Panel *hoveredPanel           - current hovered Panel (borrowed)
 * Panel *pressedPanel           - current pressed Panel (borrowed)
 * Panel *focusedPanel           - current keyboard-focused Panel (borrowed)
 * Panel *resizingPanel          - active edge-resize Panel (borrowed)
 * u32 resizeEdges               - active resize edge bitmask
 * Panel *lastScrollPanel        - last scroll target Panel (borrowed)
 * Panel *selectScope            - active text-drag selection scope (borrowed)
 * f32 selectStartX/Y            - text-drag anchor position
 * bool selectDragging           - true while dragging text selection
 * u64 lastClickMs               - timestamp of last pointer click
 * f32 lastClickX/Y              - position of last pointer click
 * u32 clickStreak               - multi-click counter (1..4)
 * f32 lastMouseX/Y              - last pointer coordinates in Frame units
 * bool lastMouseDown            - previous left-button state
 * bool lastRightMouseDown       - previous right-button state
 * bool hasPointer               - true once pointer state is seeded
 * u32 lastW / lastH             - last presented viewport pixel size
 * u32 surfaceW / surfaceH       - monotonic backing surface pixel size
 * bool wasLiveResizing          - previous live-resize state
 * bool scalingAgnostic          - true for 1:1 physical monitor pixels
 * f32 customScale               - explicit scale override (<= 0 = auto)
 * Clock clock                   - monotonic virtual frame clock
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
 * FrameImmediateFn immediateCb  - optional immediate-mode draw pass after retained tree
 * any immediateUd               - immediate-mode callback userdata
 * bool immediateContinuous      - true when immediate pass demands continuous redraw
 */
struct Frame {
    CompositeSurface base;
    string title;
    i32 initWidth;
    i32 initHeight;
    u32 backgroundRGBA;

    CompositorPool *pool;
    CompositorArena *assetArena;
    CompositorArena *frameArenas[FRAME_BUFFER_COUNT];
    u32 frameArenaIndex;
    Graphics *graphics;
    Window *window;

    Panel **panels;
    i32 panelCount;
    i32 panelCap;
    OverlayRoot *overlayRoot;
    struct Frame *childFrames[FRAME_MAX_CHILD_FRAMES];
    u32 childFrameCount;

    Panel *hoveredPanel;
    Panel *pressedPanel;
    Panel *focusedPanel;
    Panel *resizingPanel;
    u32 resizeEdges;
    Panel *lastScrollPanel;
    Panel *selectScope;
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

    u32 lastW;
    u32 lastH;
    u32 surfaceW;
    u32 surfaceH;
    bool wasLiveResizing;
    bool scalingAgnostic;
    f32 customScale;
    Clock clock;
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
    FrameImmediateFn immediateCb;
    any immediateUd;
    bool immediateContinuous;
    bool wireframe;
    bool childModal;
    FrameChildClosedFn onChildClosed;
    any onChildClosedUd;
    MouseHandler childScrollHandler;
    KeyHandler childKeyHandler;
};

_Static_assert(offsetof(Frame, base) == 0, "Frame must inherit CompositeSurface at offset 0");

bool Frame_initInPlace(Frame *frame, string title, i32 widthPx, i32 heightPx);
fn Frame_deinitInPlace(Frame *frame);
bool Frame_openChildWindow(Frame *child, Frame *parent, bool modal);
fn Frame_closeChildWindow(Frame *child, Frame *parent);
fn Frame_setChildModal(Frame *child, bool modal);
bool Frame_isChildModal(const Frame *child);
fn Frame_setChildClosedHook(Frame *child, FrameChildClosedFn cb, any userdata);

#endif /** DARLING_FRAME_INTERNAL_H */
