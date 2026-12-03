/**
 * frame/frame.c -- darling Frame: owns Window, Panel tree, Hit_resolve input,
 * panel dragging, Frame scaling system, and drives collage for GPU rendering.
 */

#define DARLING_FRAME_IMPL
#include "vex.h"
#include "frame/frame_internal.h"
#include "overlay/overlay_root.h"
#include "bridge/clipboard.h"
#include "event/focus.h"
#include "event/hit.h"
#include "feedback/focus_ring.h"
#include "nio/darling_memory.h"
#include "input/key.h"
#include "vexspoke/time/nanotime.h"

#include <math.h>
#include <string.h>

#define FRAME_DEFAULT_POOL_BYTES (8u * 1024u * 1024u)
#define FRAME_MAX_HIT_NODES      2048
#define FRAME_HOT_POLL_INTERVAL_US 250000ULL
#define FRAME_MAX_SELECT_LABELS    128u

_Static_assert(offsetof(Frame, base) == 0, "Frame must inherit CompositeSurface at offset 0");

;;INHERITS(CompositeSurface)
;;DEFINITION
/**
 * Top-level darling window frame: Frame = CompositeSurface + platform window.
 * Inherits CompositeSurface at offset 0 for GPU rendering/compositing and owns
 * the active OS window selected via #if defined(VEX_PLATFORM_*) (MacOSWindow,
 * Win32Window, or WaylandWindow) for Thread-0 on-demand presentation,
 * lock-step resize, chrome/backdrop, and input dispatch.
 */

;;OVERVIEW
/**
 * CLASS: Frame (frame/frame.c)
 * Constructors: Frame_0/1/3 + Frame(...) dispatch.
 * Manages root layout resolution, pointer hover/press/drag routing, physical
 * vs logical scaling delegation, CompositeSurface painting, and Frame_run.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static u32 Frame_bgField(const Frame *f)
{
    return f ? (*f).backgroundRGBA : 0x0B0F18FFu;
}
;;SETTER
static fn Frame_setBgField(Frame *f, u32 rgba)
{
    if (f)
        (*f).backgroundRGBA = rgba;
}
;;GETTER
static FramePasteFn Frame_onPasteCbField(const Frame *f)
{
    return f ? (*f).onPasteCb : nullptr;
}
;;GETTER
static any Frame_onPasteUdField(const Frame *f)
{
    return f ? (*f).onPasteUd : nullptr;
}
;;SETTER
static fn Frame_setPasteFields(Frame *f, FramePasteFn cb, any ud) {
    if (!f)
        return;
    (*f).onPasteCb = cb;
    (*f).onPasteUd = ud;
}
;;GETTER
static any Frame_hotField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).hot;
}
;;SETTER
static fn Frame_setHotField(Frame *f, any hot)
{
    if (!f)
        return;

    (*f).hot = hot;
}
;;GETTER
static FrameHotPollFn Frame_hotPollField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).hotPoll;
}
;;SETTER
static fn Frame_setHotPollField(Frame *f, FrameHotPollFn poll)
{
    if (!f)
        return;

    (*f).hotPoll = poll;
}
;;GETTER
static FrameHotReloadFn Frame_onHotReloadCbField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).onHotReloadCb;
}
;;GETTER
static any Frame_onHotReloadUdField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).onHotReloadUd;
}
;;SETTER
static fn Frame_setHotReloadFields(Frame *f, FrameHotReloadFn cb, any ud)
{
    if (!f)
        return;

    (*f).onHotReloadCb = cb;
    (*f).onHotReloadUd = ud;
}
;;GETTER
static u64 Frame_lastHotPollUsField(const Frame *f)
{
    if (!f)
        return 0u;

    return (*f).lastHotPollUs;
}
;;SETTER
static fn Frame_setLastHotPollUsField(Frame *f, u64 us)
{
    if (!f)
        return;

    (*f).lastHotPollUs = us;
}
;;GETTER
static u64 Frame_lastReactiveEpochField(const Frame *f)
{
    if (!f)
        return 0u;

    return (*f).lastReactiveEpoch;
}
;;SETTER
static fn Frame_setLastReactiveEpochField(Frame *f, u64 epoch)
{
    if (!f)
        return;

    (*f).lastReactiveEpoch = epoch;
}
;;GETTER
static f32 Frame_lastStepDtField(const Frame *f)
{
    if (!f)
        return 0.0f;

    return (*f).lastStepDt;
}
;;SETTER
static fn Frame_setLastStepDtField(Frame *f, f32 dt)
{
    if (!f)
        return;

    (*f).lastStepDt = dt;
}
;;GETTER
static u64 Frame_lastStepNsField(const Frame *f)
{
    if (!f)
        return 0ULL;

    return (*f).lastStepNs;
}
;;SETTER
static fn Frame_setLastStepNsField(Frame *f, u64 ns)
{
    if (!f)
        return;

    (*f).lastStepNs = ns;
}
;;GETTER
static FrameImmediateFn Frame_immediateCbField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).immediateCb;
}
;;GETTER
static any Frame_immediateUdField(const Frame *f)
{
    if (!f)
        return nullptr;

    return (*f).immediateUd;
}
;;GETTER
static bool Frame_immediateContinuousField(const Frame *f)
{
    if (!f)
        return false;

    return (*f).immediateContinuous;
}
;;SETTER
static fn Frame_setImmediateFields(Frame *f, FrameImmediateFn cb, bool continuous, any ud)
{
    if (!f)
        return;

    (*f).immediateCb = cb;
    (*f).immediateContinuous = continuous;
    (*f).immediateUd = ud;
}
;;GETTER
static bool Frame_wireframeField(const Frame *f)
{
    if (!f)
        return false;

    return (*f).wireframe;
}
;;SETTER
static fn Frame_setWireframeField(Frame *f, bool enabled)
{
    if (!f)
        return;

    (*f).wireframe = enabled;
}
;;GETTER
static bool Frame_resizableExplicitField(const Frame *f)
{
    if (!f)
        return false;

    return (*f).resizableExplicit;
}
;;SETTER
static fn Frame_setResizableExplicitField(Frame *f, bool explicitFlag)
{
    if (!f)
        return;

    (*f).resizableExplicit = explicitFlag;
}
;;GETTER
static ImagePool *Frame_poolField(const Frame *f)
{
    return f ? (*f).pool : nullptr;
}
;;SETTER
static fn Frame_setPoolField(Frame *f, ImagePool *v)
{
    if (f)
        (*f).pool = v;
}
;;GETTER
static ImageArena *Frame_assetArenaField(const Frame *f)
{
    return f ? (*f).assetArena : nullptr;
}
;;SETTER
static fn Frame_setAssetArenaField(Frame *f, ImageArena *v)
{
    if (f)
        (*f).assetArena = v;
}
;;GETTER
static ImageArena *Frame_frameArenaAt(const Frame *f, u32 idx)
{
    return (f && idx < FRAME_BUFFER_COUNT) ? (*f).frameArenas[idx] : nullptr;
}
;;SETTER
static fn Frame_setFrameArenaAt(Frame *f, u32 idx, ImageArena *v)
{
    if (f && idx < FRAME_BUFFER_COUNT)
        (*f).frameArenas[idx] = v;
}
;;GETTER
static u32 Frame_frameArenaIndex(const Frame *f)
{
    return f ? (*f).frameArenaIndex : 0u;
}
;;GETTER
static ImageArena *Frame_frameArenaField(const Frame *f)
{
    return f ? (*f).frameArenas[Frame_frameArenaIndex(f) % FRAME_BUFFER_COUNT] : nullptr;
}
;;SETTER
static fn Frame_rotateFrameArena(Frame *f)
{
    if (f)
        (*f).frameArenaIndex = (Frame_frameArenaIndex(f) + 1u) % FRAME_BUFFER_COUNT;
}
;;GETTER
static Graphics *Frame_graphicsField(const Frame *f)
{
    return f ? (*f).graphics : nullptr;
}
;;SETTER
static fn Frame_setGraphicsField(Frame *f, Graphics *v)
{
    if (f)
        (*f).graphics = v;
}
#if defined(VEX_PLATFORM_APPLE)
;;GETTER
static MacOSWindow *Frame_platformWindowField(const Frame *f)
{
    if(!f)
        return nullptr;

    return (*f).platformWindow;
}
;;SETTER
static fn Frame_setPlatformWindowField(Frame *f, MacOSWindow *win)
{
    if(!f)
        return;

    (*f).platformWindow = win;
}
#elif defined(VEX_PLATFORM_WINDOWS)
;;GETTER
static Win32Window *Frame_platformWindowField(const Frame *f)
{
    if(!f)
        return nullptr;

    return (*f).platformWindow;
}
;;SETTER
static fn Frame_setPlatformWindowField(Frame *f, Win32Window *win)
{
    if(!f)
        return;

    (*f).platformWindow = win;
}
#elif defined(VEX_PLATFORM_LINUX)
;;GETTER
static WaylandWindow *Frame_platformWindowField(const Frame *f)
{
    if(!f)
        return nullptr;

    return (*f).platformWindow;
}
;;SETTER
static fn Frame_setPlatformWindowField(Frame *f, WaylandWindow *win)
{
    if(!f)
        return;

    (*f).platformWindow = win;
}
#else
;;GETTER
static any Frame_platformWindowField(const Frame *f)
{
    if(!f)
        return nullptr;

    return (*f).platformWindow;
}
;;SETTER
static fn Frame_setPlatformWindowField(Frame *f, any win)
{
    if(!f)
        return;

    (*f).platformWindow = win;
}
#endif

;;GETTER
static f32 Frame_customScaleField(const Frame *f)
{
    if(!f)
        return 0.0f;

    return (*f).customScale;
}

;;SETTER
static fn Frame_setCustomScaleField(Frame *f, f32 scale)
{
    if(!f)
        return;

    (*f).customScale = scale;
}

;;GETTER
static bool Frame_scaleAgnosticField(const Frame *f)
{
    if(!f)
        return true;

    return (*f).scaleAgnostic;
}

;;SETTER
static fn Frame_setScaleAgnosticField(Frame *f, bool agnostic)
{
    if(!f)
        return;

    (*f).scaleAgnostic = agnostic;
}

;;GETTER
static FrameHDRMode Frame_hdrModeField(const Frame *f)
{
    if(!f)
        return FRAME_HDR_OFF;

    return (*f).hdrMode;
}

;;SETTER
static fn Frame_setHdrModeField(Frame *f, FrameHDRMode mode)
{
    if(!f)
        return;

    (*f).hdrMode = mode;
}

;;GETTER
static f32 Frame_backdropBlurField(const Frame *f)
{
    if(!f)
        return 0.0f;

    return (*f).backdropBlur;
}

;;SETTER
static fn Frame_setBackdropBlurField(Frame *f, f32 blur)
{
    if(!f)
        return;

    (*f).backdropBlur = blur;
}

;;GETTER
static i32 Frame_pollIntervalMsField(const Frame *f)
{
    if(!f)
        return -1;

    return (*f).pollIntervalMs;
}

;;SETTER
static fn Frame_setPollIntervalMsField(Frame *f, i32 ms)
{
    if(!f)
        return;

    (*f).pollIntervalMs = ms;
}

;;GETTER
static bool Frame_dirtyField(const Frame *f)
{
    if(!f)
        return false;

    return (*f).dirty;
}

;;SETTER
static fn Frame_setDirtyField(Frame *f, bool dirty)
{
    if(!f)
        return;

    (*f).dirty = dirty;
}

;;GETTER
static bool Frame_pointerLeftDownField(const Frame *f)
{
    if(!f)
        return false;

    return (*f).pointerLeftDown;
}

;;SETTER
static fn Frame_setPointerLeftDownField(Frame *f, bool down)
{
    if(!f)
        return;

    (*f).pointerLeftDown = down;
}

;;GETTER
static bool Frame_pointerRightDownField(const Frame *f)
{
    if(!f)
        return false;

    return (*f).pointerRightDown;
}

;;SETTER
static fn Frame_setPointerRightDownField(Frame *f, bool down)
{
    if(!f)
        return;

    (*f).pointerRightDown = down;
}

;;GETTER
static bool Frame_occludedField(const Frame *f)
{
    if(!f)
        return false;

    return (*f).occluded;
}

;;SETTER
static fn Frame_setOccludedField(Frame *f, bool occluded)
{
    if(!f)
        return;

    (*f).occluded = occluded;
}

;;GETTER
static bool Frame_minimizedField(const Frame *f)
{
    if(!f)
        return false;

    return (*f).minimized;
}

;;SETTER
static fn Frame_setMinimizedField(Frame *f, bool minimized)
{
    if(!f)
        return;

    (*f).minimized = minimized;
}
;;GETTER
static Frame *Frame_parentFrameField(const Frame *f)
{
    return f ? (*f).parentFrame : nullptr;
}
;;SETTER
static fn Frame_setParentFrameField(Frame *f, Frame *parent)
{
    if (f)
        (*f).parentFrame = parent;
}
;;GETTER
CompositeSurface *Frame_compositeSurface(Frame *f)
{
    if (!f)
        return nullptr;

    return &(*f).base;
}
;;GETTER
Surface *Frame_surface(Frame *f)
{
    return CompositeSurface_surface(Frame_compositeSurface(f));
}
;;GETTER
GraphicsBackingImage *Frame_backing(Frame *f)
{
    return CompositeSurface_backing(Frame_compositeSurface(f));
}

Image *Frame_image(Frame *f)
{
    return CompositeSurface_image(Frame_compositeSurface(f));
}
;;GETTER
static RectBatch *Frame_batchField(const Frame *f)
{
    return CompositeSurface_rectBatch(Frame_compositeSurface((Frame*) f));
}
;;GETTER
static TextBatch *Frame_textBatchField(const Frame *f)
{
    return CompositeSurface_textBatch(Frame_compositeSurface((Frame*) f));
}
;;GETTER
static Panel **Frame_panelsField(const Frame *f)
{
    return f ? (*f).panels : nullptr;
}
;;SETTER
static fn Frame_setPanelsField(Frame *f, Panel **v)
{
    if (f)
        (*f).panels = v;
}
;;GETTER
static i32 Frame_panelCountField(const Frame *f)
{
    return f ? (*f).panelCount : 0;
}
;;SETTER
static fn Frame_setPanelCountField(Frame *f, i32 v)
{
    if (f)
        (*f).panelCount = v;
}
;;GETTER
static i32 Frame_panelCapField(const Frame *f)
{
    return f ? (*f).panelCap : 0;
}
;;SETTER
static fn Frame_setPanelCapField(Frame *f, i32 v)
{
    if (f)
        (*f).panelCap = v;
}
;;GETTER
static Panel *Frame_hoveredField(const Frame *f)
{
    return f ? (*f).hoveredPanel : nullptr;
}
;;SETTER
static fn Frame_setHoveredField(Frame *f, Panel *p)
{
    if (f)
        (*f).hoveredPanel = p;
}
;;GETTER
static Panel *Frame_pressedField(const Frame *f)
{
    return f ? (*f).pressedPanel : nullptr;
}
;;SETTER
static fn Frame_setPressedField(Frame *f, Panel *p)
{
    if (f)
        (*f).pressedPanel = p;
}
;;GETTER
static Panel *Frame_focusedField(const Frame *f)
{
    return f ? (*f).focusedPanel : nullptr;
}
;;SETTER
static fn Frame_setFocusedField(Frame *f, Panel *p)
{
    if (f)
        (*f).focusedPanel = p;
}
;;GETTER
static Panel *Frame_resizingField(const Frame *f)
{
    return f ? (*f).resizingPanel : nullptr;
}
;;GETTER
static u32 Frame_resizeEdgesField(const Frame *f)
{
    return f ? (*f).resizeEdges : 0u;
}
;;SETTER
static fn Frame_setResizingState(Frame *f, Panel *p, u32 edges)
{
    if (!f)
        return;
    (*f).resizingPanel = p;
    (*f).resizeEdges = edges;
}
;;GETTER
static Panel *Frame_lastScrollField(const Frame *f)
{
    return f ? (*f).lastScrollPanel : nullptr;
}
;;SETTER
static fn Frame_setLastScrollField(Frame *f, Panel *p)
{
    if (f)
        (*f).lastScrollPanel = p;
}
;;GETTER
static Panel *Frame_selectScopeField(const Frame *f)
{
    return f ? (*f).selectScope : nullptr;
}
;;GETTER
static f32 Frame_selectStartXField(const Frame *f)
{
    return f ? (*f).selectStartX : 0.0f;
}
;;GETTER
static f32 Frame_selectStartYField(const Frame *f)
{
    return f ? (*f).selectStartY : 0.0f;
}
;;GETTER
static bool Frame_selectDraggingField(const Frame *f)
{
    return f ? (*f).selectDragging : false;
}
;;SETTER
static fn Frame_setSelectScope(Frame *f, Panel *scope, f32 sx, f32 sy, bool dragging) {
    if (!f)
        return;
    (*f).selectScope = scope;
    (*f).selectStartX = sx;
    (*f).selectStartY = sy;
    (*f).selectDragging = dragging;
}
;;GETTER
static u64 Frame_lastClickMs(const Frame *f)
{
    return f ? (*f).lastClickMs : 0u;
}
;;GETTER
static f32 Frame_lastClickX(const Frame *f)
{
    return f ? (*f).lastClickX : 0.0f;
}
;;GETTER
static f32 Frame_lastClickY(const Frame *f)
{
    return f ? (*f).lastClickY : 0.0f;
}
;;GETTER
static u32 Frame_clickStreak(const Frame *f)
{
    return f ? (*f).clickStreak : 0u;
}
;;SETTER
static fn Frame_setClickState(Frame *f, u64 ms, f32 x, f32 y, u32 streak) {
    if (!f)
        return;
    (*f).lastClickMs = ms;
    (*f).lastClickX = x;
    (*f).lastClickY = y;
    (*f).clickStreak = streak;
}
;;GETTER
static f32 Frame_lastMouseX(const Frame *f)
{
    return f ? (*f).lastMouseX : 0.0f;
}
;;GETTER
static f32 Frame_lastMouseY(const Frame *f)
{
    return f ? (*f).lastMouseY : 0.0f;
}
;;GETTER
static bool Frame_lastMouseDown(const Frame *f)
{
    return f ? (*f).lastMouseDown : false;
}
;;GETTER
static bool Frame_hasPointer(const Frame *f)
{
    return f ? (*f).hasPointer : false;
}
;;SETTER
static fn Frame_setPointerState(Frame *f, f32 x, f32 y, bool down, bool has) {
    if (!f)
        return;
    (*f).lastMouseX = x;
    (*f).lastMouseY = y;
    (*f).lastMouseDown = down;
    (*f).hasPointer = has;
}
;;GETTER
static Clock *Frame_clockPtr(Frame *f)
{
    if(!f)
        return nullptr;

    return &(*f).clock;
}

;;SETTER
static fn Frame_initClockField(Frame *f)
{
    if(!f)
        return;

    (*f).clock = Clock();
}
;;SETTER
static fn Frame_setLastTickMs(Frame *f, u64 ms)
{
    if (f)
        (*f).lastTickMs = ms;
}
;;SETTER
static fn Frame_setLastPresentMs(Frame *f, u64 ms)
{
    if (f)
        (*f).lastPresentMs = ms;
}

/** ---------------------------------------------------------------- Lifecycle */

;;GETTER
static bool Frame_childModalField(const Frame *f)
{
    return f ? (*f).childModal : false;
}
;;SETTER
static fn Frame_setChildModalField(Frame *f, bool modal)
{
    if (f)
        (*f).childModal = modal;
}
;;GETTER
static FrameChildClosedFn Frame_onChildClosedField(const Frame *f)
{
    return f ? (*f).onChildClosed : nullptr;
}
;;GETTER
static any Frame_onChildClosedUdField(const Frame *f)
{
    return f ? (*f).onChildClosedUd : nullptr;
}
;;SETTER
static fn Frame_setOnChildClosedFields(Frame *f, FrameChildClosedFn cb, any ud)
{
    if (!f)
        return;
    (*f).onChildClosed = cb;
    (*f).onChildClosedUd = ud;
}

static WindowDecoration frameDecToWin(FrameDecoration mode)
{
    if(mode == FRAME_DECORATED_BORDERLESS)
        return WINDOW_DECORATION_BORDERLESS;

    if(mode == FRAME_DECORATED_NAKED)
        return WINDOW_DECORATION_NAKED;

    return WINDOW_DECORATION_STANDARD;
}

static FrameDecoration winDecToFrame(WindowDecoration mode)
{
    if(mode == WINDOW_DECORATION_BORDERLESS)
        return FRAME_DECORATED_BORDERLESS;

    if(mode == WINDOW_DECORATION_NAKED)
        return FRAME_DECORATED_NAKED;

    return FRAME_DECORATED;
}

#if defined(VEX_PLATFORM_APPLE)

static MacOSBackdropMode frameBackdropToMacOS(FrameBackdrop mode)
{
    if(mode == FRAME_BACKDROP_TRANSPARENT)
        return MACOS_BACKDROP_TRANSPARENT;

    if(mode == FRAME_BACKDROP_BLUR)
        return MACOS_BACKDROP_BLUR;

    if(mode == FRAME_BACKDROP_LIQUID_GLASS)
        return MACOS_BACKDROP_LIQUID_GLASS;

    return MACOS_BACKDROP_OPAQUE;
}

static FrameBackdrop macOSBackdropToFrame(MacOSBackdropMode mode)
{
    if(mode == MACOS_BACKDROP_TRANSPARENT)
        return FRAME_BACKDROP_TRANSPARENT;

    if(mode == MACOS_BACKDROP_BLUR)
        return FRAME_BACKDROP_BLUR;

    if(mode == MACOS_BACKDROP_LIQUID_GLASS)
        return FRAME_BACKDROP_LIQUID_GLASS;

    return FRAME_BACKDROP_OPAQUE;
}

#elif defined(VEX_PLATFORM_WINDOWS)

static Win32BackdropMode frameBackdropToWin32(FrameBackdrop mode)
{
    if(mode == FRAME_BACKDROP_TRANSPARENT)
        return WIN32_BACKDROP_TRANSPARENT;

    if(mode == FRAME_BACKDROP_BLUR)
        return WIN32_BACKDROP_ACRYLIC;

    if(mode == FRAME_BACKDROP_LIQUID_GLASS)
        return WIN32_BACKDROP_MICA;

    return WIN32_BACKDROP_NONE;
}

static FrameBackdrop win32BackdropToFrame(Win32BackdropMode mode)
{
    if(mode == WIN32_BACKDROP_TRANSPARENT)
        return FRAME_BACKDROP_TRANSPARENT;

    if(mode == WIN32_BACKDROP_ACRYLIC)
        return FRAME_BACKDROP_BLUR;

    if(mode == WIN32_BACKDROP_MICA || mode == WIN32_BACKDROP_TABBED)
        return FRAME_BACKDROP_LIQUID_GLASS;

    return FRAME_BACKDROP_OPAQUE;
}

#elif defined(VEX_PLATFORM_LINUX)

static WaylandBackdropMode frameBackdropToWayland(FrameBackdrop mode)
{
    if(mode == FRAME_BACKDROP_TRANSPARENT)
        return WAYLAND_BACKDROP_TRANSPARENT;

    if(mode == FRAME_BACKDROP_BLUR || mode == FRAME_BACKDROP_LIQUID_GLASS)
        return WAYLAND_BACKDROP_BLUR;

    return WAYLAND_BACKDROP_OPAQUE;
}

static FrameBackdrop waylandBackdropToFrame(WaylandBackdropMode mode)
{
    if(mode == WAYLAND_BACKDROP_TRANSPARENT)
        return FRAME_BACKDROP_TRANSPARENT;

    if(mode == WAYLAND_BACKDROP_BLUR)
        return FRAME_BACKDROP_BLUR;

    return FRAME_BACKDROP_OPAQUE;
}

#endif

static bool frameWinCreate(Frame *f, string title, i32 w, i32 h)
{
#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = macOSWindow(title ? title : "darling", w, h);
    if(!win)
        return false;

    Frame_setPlatformWindowField(f, win);
    return true;
#elif defined(VEX_PLATFORM_WINDOWS)
    Win32Window *win = win32Window(title ? title : "darling", w, h);
    if(!win)
        return false;

    Frame_setPlatformWindowField(f, win);
    return true;
#elif defined(VEX_PLATFORM_LINUX)
    WaylandWindow *win = waylandWindow(title ? title : "darling", w, h);
    if(!win)
        return false;

    Frame_setPlatformWindowField(f, win);
    return true;
#else
    (discard) f;
    (discard) title;
    (discard) w;
    (discard) h;
    return false;
#endif
}

static fn frameWinDestroy(Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = Frame_platformWindowField(f);
    if(win)
    {
        macOSWindow_destroy(win);
        Frame_setPlatformWindowField(f, nullptr);
    }
#elif defined(VEX_PLATFORM_WINDOWS)
    Win32Window *win = Frame_platformWindowField(f);
    if(win)
    {
        win32Window_destroy(win);
        Frame_setPlatformWindowField(f, nullptr);
    }
#elif defined(VEX_PLATFORM_LINUX)
    WaylandWindow *win = Frame_platformWindowField(f);
    if(win)
    {
        waylandWindow_destroy(win);
        Frame_setPlatformWindowField(f, nullptr);
    }
#else
    (discard) f;
#endif
}

static any frameWinSurfaceTarget(const Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_surfaceLayer(Frame_platformWindowField(f));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_nativeHandle(Frame_platformWindowField(f));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_nativeHandle(Frame_platformWindowField(f));
#else
    (discard) f;
    return nullptr;
#endif
}

static fn frameWinSetCallbacks(Frame *f, const WindowEventCallbacks *cb)
{
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setCallbacks(Frame_platformWindowField(f), cb);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setCallbacks(Frame_platformWindowField(f), cb);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setCallbacks(Frame_platformWindowField(f), cb);
#else
    (discard) f;
    (discard) cb;
#endif
}

static u32 frameWinWidthPx(const Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    i32 w = macOSWindow_widthPx(Frame_platformWindowField(f));
    return w > 0 ? (u32) w : 800u;
#elif defined(VEX_PLATFORM_WINDOWS)
    i32 w = win32Window_widthPx(Frame_platformWindowField(f));
    return w > 0 ? (u32) w : 800u;
#elif defined(VEX_PLATFORM_LINUX)
    i32 w = waylandWindow_widthPx(Frame_platformWindowField(f));
    return w > 0 ? (u32) w : 800u;
#else
    (discard) f;
    return 800u;
#endif
}

static u32 frameWinHeightPx(const Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    i32 h = macOSWindow_heightPx(Frame_platformWindowField(f));
    return h > 0 ? (u32) h : 600u;
#elif defined(VEX_PLATFORM_WINDOWS)
    i32 h = win32Window_heightPx(Frame_platformWindowField(f));
    return h > 0 ? (u32) h : 600u;
#elif defined(VEX_PLATFORM_LINUX)
    i32 h = waylandWindow_heightPx(Frame_platformWindowField(f));
    return h > 0 ? (u32) h : 600u;
#else
    (discard) f;
    return 600u;
#endif
}

static u32 frameWinBackingWidthPx(const Frame *f, u32 widthPx)
{
#if defined(VEX_PLATFORM_APPLE)
    u32 maxW = macOSWindow_screenMaxWidthPx(Frame_platformWindowField(f));
    return maxW >= widthPx ? maxW : widthPx;
#else
    (discard) f;
    return widthPx;
#endif
}

static u32 frameWinBackingHeightPx(const Frame *f, u32 heightPx)
{
#if defined(VEX_PLATFORM_APPLE)
    u32 maxH = macOSWindow_screenMaxHeightPx(Frame_platformWindowField(f));
    return maxH >= heightPx ? maxH : heightPx;
#else
    (discard) f;
    return heightPx;
#endif
}

static bool frameWinIsInDragResize(const Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = Frame_platformWindowField(f);
    return win
        && macOSWindow_isInLiveResize(win)
        && !macOSWindow_isInFullscreenTransition(win);
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_isInLiveResize(Frame_platformWindowField(f));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_isInLiveResize(Frame_platformWindowField(f));
#else
    (discard) f;
    return false;
#endif
}

static bool frameWinShouldClose(const Frame *f)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_shouldClose(Frame_platformWindowField(f));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_shouldClose(Frame_platformWindowField(f));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_shouldClose(Frame_platformWindowField(f));
#else
    (discard) f;
    return true;
#endif
}

static fn frameWinWaitEvents()
{
#if defined(VEX_PLATFORM_APPLE)
    (discard) macOSWindow_waitEvents();
#elif defined(VEX_PLATFORM_WINDOWS)
    (discard) win32Window_pump(16000000ULL);
#elif defined(VEX_PLATFORM_LINUX)
    (discard) waylandWindow_pump(16000000ULL);
#endif
}

static fn frameWinPump(u64 timeoutNs)
{
#if defined(VEX_PLATFORM_APPLE)
    (discard) macOSWindow_pump(timeoutNs);
#elif defined(VEX_PLATFORM_WINDOWS)
    (discard) win32Window_pump(timeoutNs);
#elif defined(VEX_PLATFORM_LINUX)
    (discard) waylandWindow_pump(timeoutNs);
#else
    (discard) timeoutNs;
#endif
}

static fn frameWinWake()
{
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_wake();
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_wake();
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_wake();
#endif
}

static fn frameOnWinResizePaint(any userdata, u32 widthPx, u32 heightPx, f32 displayScale);
static fn frameOnWinLiveResizeTick(any userdata);
static fn frameOnWinScaleChanged(any userdata, const WindowDisplayMetrics *metrics);
static fn frameOnWinOcclusion(any userdata, bool visible);
static fn frameOnWinMinimized(any userdata, bool minimized);
static fn frameOnWinClosed(any userdata);
static fn frameOnWinPointer(any userdata, f32 xPx, f32 yPx, u32 buttonMask);
static fn frameOnWinMouseButton(any userdata, i32 button, bool down,
                                f32 xPx, f32 yPx, u32 modifiers);
static fn frameOnWinScroll(any userdata, f32 xPx, f32 yPx,
                           f32 dxPx, f32 dyPx, u32 modifiers);
static fn frameOnWinKey(any userdata, i32 keyCode, u32 modifiers, bool down, bool isRepeat);
static fn frameOnWinText(any userdata, string utf8Text);

bool Frame_initInPlace(Frame *f, string title, i32 widthPx, i32 heightPx)
{
    if(!f)
        return false;

    memset(f, 0, sizeof(Frame));
    i32 w = widthPx > 0 ? widthPx : 800;
    i32 h = heightPx > 0 ? heightPx : 600;
    ImagePool *pool = ImagePool(FRAME_DEFAULT_POOL_BYTES);
    ImageArena *assetArena = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    ImageArena *frameArena0 = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    ImageArena *frameArena1 = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    Graphics *g = pool ? Graphics(pool) : nullptr;
    if(!pool || !assetArena || !frameArena0 || !frameArena1 || !g)
    {
        Graphics_destroy(g);
        ImageArena_destroy(frameArena1);
        ImageArena_destroy(frameArena0);
        ImageArena_destroy(assetArena);
        ImagePool_destroy(pool);
        return false;
    }

    if(!frameWinCreate(f, title, w, h))
    {
        Graphics_destroy(g);
        ImageArena_destroy(frameArena1);
        ImageArena_destroy(frameArena0);
        ImageArena_destroy(assetArena);
        ImagePool_destroy(pool);
        return false;
    }

    f32 dispScale = Frame_displayScale(f);
    if(!CompositeSurface_initInPlace(Frame_compositeSurface(f), g, assetArena,
                                     frameWinSurfaceTarget(f),
                                     (u32) w, (u32) h, PIXEL_FORMAT_RGBA8_UNORM, dispScale))
    {
        frameWinDestroy(f);
        Graphics_destroy(g);
        ImageArena_destroy(frameArena1);
        ImageArena_destroy(frameArena0);
        ImageArena_destroy(assetArena);
        ImagePool_destroy(pool);
        return false;
    }

    Frame_initClockField(f);
    Frame_setParentFrameField(f, nullptr);
    Frame_setBgField(f, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Frame_setPoolField(f, pool);
    Frame_setAssetArenaField(f, assetArena);
    Frame_setFrameArenaAt(f, 0u, frameArena0);
    Frame_setFrameArenaAt(f, 1u, frameArena1);
    Frame_setGraphicsField(f, g);
    Frame_setResizableExplicitField(f, false);
    Frame_setCustomScaleField(f, 0.0f);
    Frame_setScaleAgnosticField(f, true);
    Frame_setHdrModeField(f, FRAME_HDR_OFF);
    Frame_setBackdropBlurField(f, 0.0f);
    Frame_setPollIntervalMsField(f, -1);
    Frame_setDirtyField(f, true);
    Frame_setPointerLeftDownField(f, false);
    Frame_setPointerRightDownField(f, false);
    Frame_setOccludedField(f, false);
    Frame_setMinimizedField(f, false);
    Frame_setLastTickMs(f, Clock_virtualTimeMillis(Frame_clockPtr(f)));
    Frame_setLastReactiveEpochField(f, RCell_epoch());
    Label_bindFontContext(g, assetArena);

    Frame_setSize(f, w, h);

    WindowEventCallbacks cb;
    memset(&cb, 0, sizeof(WindowEventCallbacks));
    cb.userdata = f;
    cb.onResizePaint = frameOnWinResizePaint;
    cb.onLiveResizeTick = frameOnWinLiveResizeTick;
    cb.onScaleChanged = frameOnWinScaleChanged;
    cb.onOcclusionChanged = frameOnWinOcclusion;
    cb.onMinimizedChanged = frameOnWinMinimized;
    cb.onClosed = frameOnWinClosed;
    cb.onPointer = frameOnWinPointer;
    cb.onMouseButton = frameOnWinMouseButton;
    cb.onScroll = frameOnWinScroll;
    cb.onKey = frameOnWinKey;
    cb.onText = frameOnWinText;
    frameWinSetCallbacks(f, &cb);

    return true;
}

static Frame *frameAlloc(string title, i32 widthPx, i32 heightPx)
{
    Frame *f = (Frame*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Frame));
    if (!f)
        return nullptr;

    if (!Frame_initInPlace(f, title, widthPx, heightPx)) {
        MemoryArena_free(Darling_arena(), f);
        return nullptr;
    }
    return f;
}

;;CONSTRUCTOR
Frame *Frame_0()
{
    return frameAlloc("darling", 800, 600);
}

;;CONSTRUCTOR
Frame *Frame_1(string title)
{
    return frameAlloc(title, 800, 600);
}

;;CONSTRUCTOR
Frame *Frame_3(string title, i32 widthPx, i32 heightPx)
{
    return frameAlloc(title, widthPx, heightPx);
}

;;GETTER
static OverlayRoot *Frame_overlayField(const Frame *frame)
{
    return frame ? (*frame).overlayRoot : nullptr;
}

;;SETTER
static fn Frame_setOverlayField(Frame *frame, OverlayRoot *ov)
{
    if (frame)
        (*frame).overlayRoot = ov;
}

fn Frame_deinitInPlace(Frame *frame)
{
    if(!frame)
        return;

    frameWinDestroy(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        Panel_destroy(panels[i]);
    if (panels) {
        MemoryArena_free(Darling_arena(), panels);
        Frame_setPanelsField(frame, nullptr);
    }
    Frame_setPanelCountField(frame, 0);
    Frame_setPanelCapField(frame, 0);
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov) {
        OverlayRoot_destroy(ov);
        Frame_setOverlayField(frame, nullptr);
    }
    Label_unbindFontContext(Frame_graphicsField(frame), Frame_assetArenaField(frame));
    CompositeSurface_deinit(Frame_compositeSurface(frame));
    Graphics_destroy(Frame_graphicsField(frame));
    for (u32 i = 0u; i < FRAME_BUFFER_COUNT; i++) {
        ImageArena_destroy(Frame_frameArenaAt(frame, i));
        Frame_setFrameArenaAt(frame, i, nullptr);
    }
    ImageArena_destroy(Frame_assetArenaField(frame));
    ImagePool_destroy(Frame_poolField(frame));
    Frame_setGraphicsField(frame, nullptr);
    Frame_setAssetArenaField(frame, nullptr);
    Frame_setPoolField(frame, nullptr);
}

;;DECONSTRUCT
fn Frame_destroy(Frame *frame)
{
    if (!frame)
        return;

    Frame_deinitInPlace(frame);
    MemoryArena_free(Darling_arena(), frame);
}

/** ---------------------------------------------------------------- Accessors & Panel Tree */

Window *Frame_window(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_window(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_window(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_window(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return nullptr;
#endif
}

#if defined(VEX_PLATFORM_APPLE)

fn Frame_setTrafficLightEnabled(Frame *frame, MacOSTrafficLight light, bool enabled)
{
    if(!frame)
        return;

    macOSWindow_setTrafficLightEnabled(Frame_platformWindowField(frame), light, enabled);
}

bool Frame_isTrafficLightEnabled(const Frame *frame, MacOSTrafficLight light)
{
    return macOSWindow_isTrafficLightEnabled(Frame_platformWindowField(frame), light);
}

fn Frame_setTrafficLightVisible(Frame *frame, MacOSTrafficLight light, bool visible)
{
    if(!frame)
        return;

    macOSWindow_setTrafficLightVisible(Frame_platformWindowField(frame), light, visible);
}

bool Frame_isTrafficLightVisible(const Frame *frame, MacOSTrafficLight light)
{
    return macOSWindow_isTrafficLightVisible(Frame_platformWindowField(frame), light);
}

fn Frame_setTrafficLightOrder(Frame *frame, MacOSTrafficLight first,
                              MacOSTrafficLight second, MacOSTrafficLight third)
{
    if(!frame)
        return;

    macOSWindow_setTrafficLightOrder(Frame_platformWindowField(frame), first, second, third);
}

fn Frame_setTrafficLightPosition(Frame *frame, f32 x, f32 y)
{
    if(!frame)
        return;

    macOSWindow_setTrafficLightPosition(Frame_platformWindowField(frame), x, y);
}

fn Frame_resetTrafficLights(Frame *frame)
{
    if(!frame)
        return;

    macOSWindow_resetTrafficLights(Frame_platformWindowField(frame));
}

#elif defined(VEX_PLATFORM_WINDOWS)

fn Frame_setDarkTitleBar(Frame *frame, bool dark)
{
    if(!frame)
        return;

    win32Window_setDarkTitleBar(Frame_platformWindowField(frame), dark);
}

fn Frame_setCornerPreference(Frame *frame, Win32CornerPreference pref)
{
    if(!frame)
        return;

    win32Window_setCornerPreference(Frame_platformWindowField(frame), pref);
}

fn Frame_setCaptionButtons(Frame *frame, bool minimize, bool maximize, bool closeBtn)
{
    if(!frame)
        return;

    win32Window_setCaptionButtons(Frame_platformWindowField(frame), minimize, maximize, closeBtn);
}

#elif defined(VEX_PLATFORM_LINUX)

fn Frame_setAppId(Frame *frame, string appId)
{
    if(!frame)
        return;

    waylandWindow_setAppId(Frame_platformWindowField(frame), appId);
}

fn Frame_setWaylandDecorationMode(Frame *frame, WaylandDecorationMode mode)
{
    if(!frame)
        return;

    waylandWindow_setDecorationMode(Frame_platformWindowField(frame), mode);
}

#endif

Graphics *Frame_graphics(const Frame *frame)
{
    return Frame_graphicsField(frame);
}
ImagePool *Frame_pool(const Frame *frame)
{
    return Frame_poolField(frame);
}
ImageArena *Frame_assetArena(const Frame *frame)
{
    return Frame_assetArenaField(frame);
}
ImageArena *Frame_frameArena(const Frame *frame)
{
    return Frame_frameArenaField(frame);
}
Clock *Frame_clock(Frame *frame)
{
    return Frame_clockPtr(frame);
}

fn Frame_setTitle(Frame *frame, string title)
{
    if(!frame || !title)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setTitle(Frame_platformWindowField(frame), title);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setTitle(Frame_platformWindowField(frame), title);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setTitle(Frame_platformWindowField(frame), title);
#endif
}

static fn frameSyncSurfaceOpaque(Frame *frame)
{
    if(!frame)
        return;

    bool bgOpaque = ColorRGBA_alpha(Frame_bgField(frame)) == 255u;
    bool backdropOpaque = Frame_backdrop(frame) == FRAME_BACKDROP_OPAQUE;
    Surface_setOpaque(Frame_surface(frame), bgOpaque && backdropOpaque);
}

fn Frame_setChrome(Frame *frame, FrameDecoration decoration, FrameBackdrop backdrop,
                   f32 blurRadius, u32 backgroundRGBA)
{
    if(!frame)
        return;

    f32 clamped = blurRadius > 0.0f ? blurRadius : 0.0f;
    Frame_setBgField(frame, backgroundRGBA);
    Frame_setBackdropBlurField(frame, clamped);

    bool allowResize = decoration != FRAME_DECORATED_BORDERLESS;
    bool bgOpaque = ColorRGBA_alpha(backgroundRGBA) == 255u;

#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        macOSWindow_setResizable(win, allowResize);

    macOSWindow_setDecoration(win, frameDecToWin(decoration));
    macOSWindow_setOpaque(win, bgOpaque);
    macOSWindow_setBlurRadius(win, clamped);
    macOSWindow_setBackdrop(win, frameBackdropToMacOS(backdrop));
#elif defined(VEX_PLATFORM_WINDOWS)
    Win32Window *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        win32Window_setResizable(win, allowResize);

    win32Window_setDecoration(win, frameDecToWin(decoration));
    win32Window_setBackdrop(win, frameBackdropToWin32(backdrop));
    (discard) bgOpaque;
#elif defined(VEX_PLATFORM_LINUX)
    WaylandWindow *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        waylandWindow_setResizable(win, allowResize);

    waylandWindow_setDecoration(win, frameDecToWin(decoration));
    waylandWindow_setBackdrop(win, frameBackdropToWayland(backdrop));
    (discard) bgOpaque;
#endif

    frameSyncSurfaceOpaque(frame);
    Frame_invalidate(frame);
}

fn Frame_setBackground(Frame *frame, u32 rgba)
{
    if(!frame)
        return;

    Frame_setBgField(frame, rgba);
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setOpaque(Frame_platformWindowField(frame), ColorRGBA_alpha(rgba) == 255u);
#endif
    frameSyncSurfaceOpaque(frame);
    Frame_invalidate(frame);
}

u32 Frame_background(const Frame *frame)
{
    return Frame_bgField(frame);
}

fn Frame_setDecorated(Frame *frame, FrameDecoration mode)
{
    if(!frame)
        return;

    bool allowResize = mode != FRAME_DECORATED_BORDERLESS;
#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        macOSWindow_setResizable(win, allowResize);

    macOSWindow_setDecoration(win, frameDecToWin(mode));
#elif defined(VEX_PLATFORM_WINDOWS)
    Win32Window *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        win32Window_setResizable(win, allowResize);

    win32Window_setDecoration(win, frameDecToWin(mode));
#elif defined(VEX_PLATFORM_LINUX)
    WaylandWindow *win = Frame_platformWindowField(frame);
    if(!Frame_resizableExplicitField(frame))
        waylandWindow_setResizable(win, allowResize);

    waylandWindow_setDecoration(win, frameDecToWin(mode));
#endif
    Frame_invalidate(frame);
}

FrameDecoration Frame_decorated(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return winDecToFrame(macOSWindow_decoration(Frame_platformWindowField(frame)));
#elif defined(VEX_PLATFORM_WINDOWS)
    return winDecToFrame(win32Window_decoration(Frame_platformWindowField(frame)));
#elif defined(VEX_PLATFORM_LINUX)
    return winDecToFrame(waylandWindow_decoration(Frame_platformWindowField(frame)));
#else
    (discard) frame;
    return FRAME_DECORATED;
#endif
}

fn Frame_setBackdrop(Frame *frame, FrameBackdrop mode)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setBackdrop(Frame_platformWindowField(frame), frameBackdropToMacOS(mode));
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setBackdrop(Frame_platformWindowField(frame), frameBackdropToWin32(mode));
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setBackdrop(Frame_platformWindowField(frame), frameBackdropToWayland(mode));
#endif
    frameSyncSurfaceOpaque(frame);
    Frame_invalidate(frame);
}

FrameBackdrop Frame_backdrop(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSBackdropToFrame(macOSWindow_backdrop(Frame_platformWindowField(frame)));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32BackdropToFrame(win32Window_backdrop(Frame_platformWindowField(frame)));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandBackdropToFrame(waylandWindow_backdrop(Frame_platformWindowField(frame)));
#else
    (discard) frame;
    return FRAME_BACKDROP_OPAQUE;
#endif
}

fn Frame_setBackdropBlur(Frame *frame, f32 radiusPx)
{
    if(!frame)
        return;

    f32 clamped = radiusPx > 0.0f ? radiusPx : 0.0f;
    Frame_setBackdropBlurField(frame, clamped);
    FrameBackdrop bd = Frame_backdrop(frame);
    if(clamped > 0.0f && bd == FRAME_BACKDROP_OPAQUE)
        bd = FRAME_BACKDROP_BLUR;
    else if(clamped <= 0.0f && bd == FRAME_BACKDROP_BLUR)
        bd = FRAME_BACKDROP_OPAQUE;

#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *win = Frame_platformWindowField(frame);
    macOSWindow_setBlurRadius(win, clamped);
    macOSWindow_setBackdrop(win, frameBackdropToMacOS(bd));
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setBackdrop(Frame_platformWindowField(frame), frameBackdropToWin32(bd));
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setBackdrop(Frame_platformWindowField(frame), frameBackdropToWayland(bd));
#endif
    frameSyncSurfaceOpaque(frame);
    Frame_invalidate(frame);
}

f32 Frame_backdropBlur(const Frame *frame)
{
    return Frame_backdropBlurField(frame);
}

fn Frame_setVisible(Frame *frame, bool visible)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setVisible(Frame_platformWindowField(frame), visible);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setVisible(Frame_platformWindowField(frame), visible);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setVisible(Frame_platformWindowField(frame), visible);
#endif
    if(visible)
        Frame_invalidate(frame);
}

bool Frame_isVisible(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_isVisible(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_isVisible(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_isVisible(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

fn Frame_setResizable(Frame *frame, bool resizable)
{
    if(!frame)
        return;

    Frame_setResizableExplicitField(frame, true);
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setResizable(Frame_platformWindowField(frame), resizable);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setResizable(Frame_platformWindowField(frame), resizable);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setResizable(Frame_platformWindowField(frame), resizable);
#endif
}

bool Frame_isResizable(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_isResizable(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_isResizable(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_isResizable(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

fn Frame_setOpacity(Frame *frame, f32 opacity)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setOpacity(Frame_platformWindowField(frame), opacity);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setOpacity(Frame_platformWindowField(frame), opacity);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setOpacity(Frame_platformWindowField(frame), opacity);
#endif
}

f32 Frame_opacity(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_opacity(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_opacity(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_opacity(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return 1.0f;
#endif
}

fn Frame_setShadow(Frame *frame, bool shadow)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setShadow(Frame_platformWindowField(frame), shadow);
#else
    (discard) shadow;
#endif
}

bool Frame_hasShadow(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_hasShadow(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

fn Frame_setAlwaysOnTop(Frame *frame, bool onTop)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setAlwaysOnTop(Frame_platformWindowField(frame), onTop);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setAlwaysOnTop(Frame_platformWindowField(frame), onTop);
#else
    (discard) onTop;
#endif
}

bool Frame_isAlwaysOnTop(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_isAlwaysOnTop(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_isAlwaysOnTop(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

fn Frame_setMovableByBackground(Frame *frame, bool movable)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setMovableByBackground(Frame_platformWindowField(frame), movable);
#else
    (discard) movable;
#endif
}

bool Frame_isMovableByBackground(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_isMovableByBackground(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

fn Frame_setMinSize(Frame *frame, i32 widthPx, i32 heightPx)
{
    if(!frame || widthPx <= 0 || heightPx <= 0)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setMinSizePx(Frame_platformWindowField(frame), widthPx, heightPx);
#endif
}

fn Frame_setMaxSize(Frame *frame, i32 widthPx, i32 heightPx)
{
    if(!frame || widthPx <= 0 || heightPx <= 0)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setMaxSizePx(Frame_platformWindowField(frame), widthPx, heightPx);
#endif
}

fn Frame_setFullscreen(Frame *frame, bool fullscreen)
{
    if(!frame)
        return;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setFullscreen(Frame_platformWindowField(frame), fullscreen);
#else
    (discard) fullscreen;
#endif
}

bool Frame_isFullscreen(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_isFullscreen(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return false;
#endif
}

f32 Frame_displayScale(const Frame *frame)
{
#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_displayScale(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_displayScale(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_displayScale(Frame_platformWindowField(frame));
#else
    (discard) frame;
    return 1.0f;
#endif
}

bool Frame_add(Frame *frame, Panel *panel) {
    if (!frame || !panel)
        return false;
    i32 n = Frame_panelCountField(frame);
    i32 cap = Frame_panelCapField(frame);
    if (n == cap) {
        i32 nextCap = cap > 0 ? cap * 2 : 8;
        Panel **grown = (Panel**) MemoryArena_realloc(
            Darling_arena(), Frame_panelsField(frame), (bytes) nextCap * sizeof(Panel*));
        if (!grown)
            return false;
        Frame_setPanelsField(frame, grown);
        Frame_setPanelCapField(frame, nextCap);
    }
    Frame_panelsField(frame)[n] = panel;
    Frame_setPanelCountField(frame, n + 1);
    Panel_setOwnedByFrame(panel, true);
    Frame_invalidate(frame);
    return true;
}

/**
 * Detaches a root panel from the frame without destroying it.
 * @param frame target Frame
 * @param panel root Panel to detach
 * @return true when found and detached
 */
bool Frame_remove(Frame *frame, Panel *panel)
{
    if (!frame || !panel)
        return false;

    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (panels[i] == panel) {
            for (i32 j = i; j < n - 1; j++)
                panels[j] = panels[j + 1];

            Frame_setPanelCountField(frame, n - 1);
            Panel_setOwnedByFrame(panel, false);
            if (Frame_hoveredField(frame) == panel)
                Frame_setHoveredField(frame, nullptr);
            if (Frame_pressedField(frame) == panel)
                Frame_setPressedField(frame, nullptr);
            if (Frame_focusedField(frame) == panel)
                Frame_setFocusedField(frame, nullptr);
            if (Frame_resizingField(frame) == panel)
                Frame_setResizingState(frame, nullptr, 0u);
            if (Frame_lastScrollField(frame) == panel)
                Frame_setLastScrollField(frame, nullptr);
            if (Frame_selectScopeField(frame) == panel)
                Frame_setSelectScope(frame, nullptr, 0.0f, 0.0f, false);
            Frame_invalidate(frame);
            return true;
        }
    }
    return false;
}

/**
 * Replaces the Frame's root panel tree with a single content Panel configured
 * to fill the entire Frame viewport (stack overlays via LayeredPanel).
 * @param frame target Frame
 * @param panel root content Panel (accepts any extends-Panel via Frame_setContentPanel)
 * @return true on success, false on null arguments or Frame_add failure
 */
bool Frame_setContentPanelRaw(Frame *frame, Panel *panel) {
    if (!frame || !panel)
        return false;
    Frame_removePanels(frame);
    Panel_setFillParent(panel, true);
    return Frame_add(frame, panel);
}

/**
 * Destroys all panels currently owned by the frame and resets the panel count.
 * @param frame target frame
 */
fn Frame_removePanels(Frame *frame)
{
    if (!frame)
        return;

    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        Panel_destroy(panels[i]);

    Frame_setPanelCountField(frame, 0);
    Frame_setHoveredField(frame, nullptr);
    Frame_setPressedField(frame, nullptr);
    Frame_setFocusedField(frame, nullptr);
    Frame_setResizingState(frame, nullptr, 0u);
    Frame_setLastScrollField(frame, nullptr);
    Frame_setSelectScope(frame, nullptr, 0.0f, 0.0f, false);
    Frame_invalidate(frame);
}

i32 Frame_count(const Frame *frame)
{
    return Frame_panelCountField(frame);
}

Panel *Frame_panel(const Frame *frame, i32 index) {
    if (!frame || index < 0 || index >= Frame_panelCountField(frame))
        return nullptr;
    return Frame_panelsField(frame)[index];
}

/** ---------------------------------------------------------------- Frame Scaling System */

/**
 * Computes the backing-pixel scale factor for the frame.
 * When scale-agnostic is enabled (default), returns Window_getPhysicalScale
 * (currentBackingWidth / nativePanelPixelWidth) so Frame coordinates map 1:1
 * to true physical monitor pixels regardless of macOS display scaling presets.
 * @param frame target frame
 * @return positive scale multiplier (defaults to 1.0 in headless mode)
 */
;;GETTER
static FrameScaleChangedFn Frame_onScaleChangedCbField(const Frame *frame)
{
    if(!frame)
        return nullptr;

    return (*frame).onScaleChangedCb;
}

;;SETTER
static fn Frame_setOnScaleChangedCbField(Frame *frame, FrameScaleChangedFn cb)
{
    if(!frame)
        return;

    (*frame).onScaleChangedCb = cb;
}

;;GETTER
static any Frame_onScaleChangedUdField(const Frame *frame)
{
    if(!frame)
        return nullptr;

    return (*frame).onScaleChangedUd;
}

;;SETTER
static fn Frame_setOnScaleChangedUdField(Frame *frame, any ud)
{
    if(!frame)
        return;

    (*frame).onScaleChangedUd = ud;
}

WindowDisplayMetrics Frame_displayMetrics(const Frame *frame)
{
    if(!frame)
        return WindowDisplayMetrics();

#if defined(VEX_PLATFORM_APPLE)
    return macOSWindow_displayMetrics(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_WINDOWS)
    return win32Window_displayMetrics(Frame_platformWindowField(frame));
#elif defined(VEX_PLATFORM_LINUX)
    return waylandWindow_displayMetrics(Frame_platformWindowField(frame));
#else
    return WindowDisplayMetrics();
#endif
}

static fn frameNotifyScaleChanged(Frame *frame, const WindowDisplayMetrics *metrics)
{
    if(!frame)
        return;

    FrameScaleChangedFn cb = Frame_onScaleChangedCbField(frame);
    if(!cb)
        return;

    WindowDisplayMetrics snap = metrics ? *metrics : Frame_displayMetrics(frame);
    cb(frame, &snap, Frame_scale(frame), Frame_onScaleChangedUdField(frame));
}

fn Frame_onScaleChanged(Frame *frame, FrameScaleChangedFn cb, any userdata)
{
    if(!frame)
        return;

    Frame_setOnScaleChangedCbField(frame, cb);
    Frame_setOnScaleChangedUdField(frame, userdata);
}

f32 Frame_scale(const Frame *frame)
{
    if(!frame)
        return 1.0f;

    f32 custom = Frame_customScaleField(frame);
    if(custom > 0.0f)
        return custom;

    WindowDisplayMetrics metrics = Frame_displayMetrics(frame);
    if(WindowDisplayMetrics_validate(&metrics))
        return WindowDisplayMetrics_effectiveScale(&metrics, Frame_scaleAgnosticField(frame));

    if(Frame_scaleAgnosticField(frame))
        return 1.0f;

    f32 disp = Frame_displayScale(frame);
    return disp > 0.0f ? disp : 1.0f;
}

fn Frame_setSize(Frame *frame, i32 widthPx, i32 heightPx)
{
    if(!frame || widthPx <= 0 || heightPx <= 0)
        return;

    f32 s = Frame_scale(frame);
    if(s <= 0.0f)
        s = 1.0f;

    i32 backingW = (i32) lround((d64) widthPx * (d64) s);
    i32 backingH = (i32) lround((d64) heightPx * (d64) s);
    if(backingW <= 0)
        backingW = 1;

    if(backingH <= 0)
        backingH = 1;

#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_setSizePx(Frame_platformWindowField(frame), backingW, backingH);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setSizePx(Frame_platformWindowField(frame), backingW, backingH);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setSizePx(Frame_platformWindowField(frame), backingW, backingH);
#endif
    Frame_invalidate(frame);
}

fn Frame_setScaleAgnostic(Frame *frame, bool agnostic)
{
    if(!frame)
        return;

    f32 before = Frame_scale(frame);
    Frame_setScaleAgnosticField(frame, agnostic);
    Frame_invalidate(frame);

    f32 after = Frame_scale(frame);
    if(fabsf(after - before) > 0.0005f)
        frameNotifyScaleChanged(frame, nullptr);
}

bool Frame_isScaleAgnostic(const Frame *frame)
{
    return Frame_scaleAgnosticField(frame);
}

fn Frame_setScalingAgnostic(Frame *frame, bool agnostic)
{
    Frame_setScaleAgnostic(frame, agnostic);
}

bool Frame_isScalingAgnostic(const Frame *frame)
{
    return Frame_isScaleAgnostic(frame);
}

fn Frame_setScale(Frame *frame, f32 scale)
{
    if(!frame)
        return;

    f32 before = Frame_scale(frame);
    Frame_setCustomScaleField(frame, scale > 0.0f ? scale : 0.0f);
    Frame_invalidate(frame);

    f32 after = Frame_scale(frame);
    if(fabsf(after - before) > 0.0005f)
        frameNotifyScaleChanged(frame, nullptr);
}

static bool frameResolveHDR(const Frame *frame, f32 *outHeadroom)
{
    if(outHeadroom)
        *outHeadroom = 1.0f;

    if(!frame)
        return false;

    FrameHDRMode mode = Frame_hdrModeField(frame);
    if(mode == FRAME_HDR_OFF)
        return false;

    WindowDisplayMetrics metrics = Frame_displayMetrics(frame);
    f32 headroom = WindowDisplayMetrics_edrHeadroom(&metrics);
    if(mode == FRAME_HDR_AUTO)
    {
        bool supported = WindowDisplayMetrics_supportsHDR(&metrics);
        if(outHeadroom)
            *outHeadroom = supported ? headroom : 1.0f;

        return supported;
    }

    if(outHeadroom)
        *outHeadroom = headroom > 1.0f ? headroom : 2.0f;

    return true;
}

static fn frameSyncSurfaceHDR(Frame *frame)
{
    if(!frame)
        return;

    f32 headroom = 1.0f;
    bool active = frameResolveHDR(frame, &headroom);
    Surface_setHDR(Frame_surface(frame), active, headroom);
}

fn Frame_setHDR(Frame *frame, FrameHDRMode mode)
{
    if(!frame)
        return;

    Frame_setHdrModeField(frame, mode);
    frameSyncSurfaceHDR(frame);
    Frame_invalidate(frame);
}

FrameHDRMode Frame_hdr(const Frame *frame)
{
    return Frame_hdrModeField(frame);
}

bool Frame_isHDRActive(const Frame *frame)
{
    return frameResolveHDR(frame, nullptr);
}

f32 Frame_hdrHeadroom(const Frame *frame)
{
    f32 headroom = 1.0f;
    (discard) frameResolveHDR(frame, &headroom);
    return headroom;
}

Rect Frame_root(const Frame *frame)
{
    if(!frame)
        return Rect_0();

    u32 w = frameWinWidthPx(frame);
    u32 h = frameWinHeightPx(frame);
    f32 s = Frame_scale(frame);
    if(s <= 0.0f)
        s = 1.0f;

    return Rect_4(0.0f, 0.0f, (f32) w / s, (f32) h / s);
}

;;GETTER
static u32 Frame_childFrameCountField(const Frame *frame)
{
    return frame ? (*frame).childFrameCount : 0u;
}

;;SETTER
static fn Frame_setChildFrameCountField(Frame *frame, u32 count)
{
    if (frame)
        (*frame).childFrameCount = count;
}

;;GETTER
static Frame *Frame_childFrameAt(const Frame *frame, u32 idx)
{
    if (!frame || idx >= FRAME_MAX_CHILD_FRAMES)
        return nullptr;

    return (*frame).childFrames[idx];
}

;;SETTER
static fn Frame_setChildFrameAt(Frame *frame, u32 idx, Frame *child)
{
    if (frame && idx < FRAME_MAX_CHILD_FRAMES)
        (*frame).childFrames[idx] = child;
}

OverlayRoot *Frame_overlay(Frame *frame)
{
    if (!frame)
        return nullptr;

    OverlayRoot *ov = Frame_overlayField(frame);
    if (!ov) {
        Rect root = Frame_root(frame);
        ov = OverlayRoot(root.width, root.height);
        Frame_setOverlayField(frame, ov);
    }
    return ov;
}

bool Frame_registerChildFrame(Frame *parent, Frame *child)
{
    if (!parent || !child || parent == child)
        return false;

    u32 count = Frame_childFrameCountField(parent);
    for (u32 i = 0u; i < count; i++) {
        if (Frame_childFrameAt(parent, i) == child)
            return true;
    }
    if (count >= FRAME_MAX_CHILD_FRAMES)
        return false;

    Frame_setChildFrameAt(parent, count, child);
    Frame_setChildFrameCountField(parent, count + 1u);
    return true;
}

fn Frame_unregisterChildFrame(Frame *parent, Frame *child)
{
    if (!parent || !child)
        return;

    u32 count = Frame_childFrameCountField(parent);
    for (u32 i = 0u; i < count; i++) {
        if (Frame_childFrameAt(parent, i) == child) {
            for (u32 j = i; j + 1u < count; j++)
                Frame_setChildFrameAt(parent, j, Frame_childFrameAt(parent, j + 1u));
            Frame_setChildFrameAt(parent, count - 1u, nullptr);
            Frame_setChildFrameCountField(parent, count - 1u);
            return;
        }
    }
}

fn Frame_setChildModal(Frame *child, bool modal)
{
    Frame_setChildModalField(child, modal);
}

bool Frame_isChildModal(const Frame *child)
{
    return Frame_childModalField(child);
}

fn Frame_setChildClosedHook(Frame *child, FrameChildClosedFn cb, any userdata)
{
    Frame_setOnChildClosedFields(child, cb, userdata);
}

bool Frame_hasModalDialog(const Frame *frame)
{
    if (!frame)
        return false;

    u32 count = Frame_childFrameCountField(frame);
    for (u32 i = 0u; i < count; i++) {
        Frame *cf = Frame_childFrameAt(frame, i);
        if (cf && Frame_childModalField(cf))
            return true;
    }
    return false;
}

fn Frame_invalidate(Frame *frame)
{
    if(!frame)
        return;

    CompositeSurface_markDirty(Frame_compositeSurface(frame));
    Frame_setDirtyField(frame, true);
    frameWinWake();
}

/** ---------------------------------------------------------------- Layout & Hit-Testing (darling) */

static fn frameResolveAllLayouts(Frame *frame, f32 width, f32 height) {
    Rect root = Rect_4(0.0f, 0.0f, width, height);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        Panel_resolveLayout(panels[i], root);
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov) {
        if (OverlayRoot_count(ov) > 0u && OverlayRoot_pruneHiddenOwners(ov, panels, n))
            Frame_invalidate(frame);
        Panel *ovPanel = OverlayRoot_panel(ov);
        (Panel_setSize)(ovPanel, width, height);
        (Panel_setLocation)(ovPanel, 0.0f, 0.0f);
        Panel_resolveLayout(ovPanel, root);
    }
}

static fn frameCollectHitNodes(Panel *panel, i32 parentIdx, i32 z,
                               HitNode *nodes, Panel **panelMap, i32 *count) {
    if (!panel || !Panel_isVisible(panel) || *count >= FRAME_MAX_HIT_NODES)
        return;
    i32 idx = *count;
    Rect r = Panel_resolvedRect(panel);
    Rect local = r;
    if (parentIdx >= 0) {
        Rect pr = Panel_resolvedRect(panelMap[parentIdx]);
        local = Rect_4(r.x - pr.x, r.y - pr.y, r.width, r.height);
    }
    i32 effectiveZ = Panel_zIndex(panel) != 0 ? Panel_zIndex(panel) : z;
    bool hitVisible = Panel_isVisible(panel) && Panel_homographyInvertible(panel);
    bool pointerNone = Panel_pointerEvents(panel) == PANEL_POINTER_NONE;
    HitNode node = HitNode(idx, parentIdx, local);
    HitNode_setClip(&node, Panel_clipsChildren(panel));
    HitNode_setClipEdges(&node, Panel_isClipLeft(panel), Panel_isClipRight(panel),
                         Panel_isClipUp(panel), Panel_isClipDown(panel));
    HitNode_setVisible(&node, hitVisible);
    HitNode_setPointerNone(&node, pointerNone);
    HitNode_setLayer(&node, (i32) Panel_layer(panel));
    HitNode_setZ(&node, effectiveZ);
    HitNode_setClipRadius(&node, Panel_cornerRadius(panel));
    PanelInsets hs = Panel_hitSlop(panel);
    HitNode_setHitSlop(&node, hs.left, hs.top, hs.right, hs.bottom);
    if (Panel_hasTransform(panel)) {
        f32 invH[9];
        if (Panel_copyInvHomography(panel, invH))
            HitNode_setInvHomography(&node, invH);
    }
    nodes[idx] = node;
    panelMap[idx] = panel;
    *count = idx + 1;

    i32 kids = Panel_childCount(panel);
    for (i32 i = 0; i < kids; i++)
        frameCollectHitNodes(Panel_child(panel, i), idx, i, nodes, panelMap, count);
}

/**
 * Computes balanced, sub-linear hitbox padding for a highlightable label.
 * Small and single-digit pixel text receives a minimum 24 px vertical grab
 * band, while larger text grows gently via square root and caps tightly
 * instead of scaling linearly with text height.
 * @param textHeight label height in frame pixels
 * @param outPadX    receives clamped horizontal padding [6, 12]
 * @param outPadY    receives clamped vertical padding [4, 10]
 */
static fn frameTextHitPad(f32 textHeight, f32 *outPadX, f32 *outPadY) {
    f32 h = textHeight > 1.0f ? textHeight : 1.0f;
    f32 root = sqrtf(h);
    f32 padX = 6.0f + 0.6f * root;
    if (padX < 6.0f)
        padX = 6.0f;
    if (padX > 12.0f)
        padX = 12.0f;
    f32 baseY = 4.0f + 0.4f * root;
    f32 floorY = (24.0f - h) * 0.5f;
    f32 padY = floorY > baseY ? floorY : baseY;
    if (padY < 4.0f)
        padY = 4.0f;
    if (padY > 10.0f)
        padY = 10.0f;
    *outPadX = padX;
    *outPadY = padY;
}

/**
 * Recursively collects all visible highlightable Labels inside a scope Panel
 * subtree along with their owning Panels.
 * @param panel  subtree root to traverse
 * @param owners output array of owning Panel pointers
 * @param labels output array of highlightable Label pointers
 * @param count  in-out count of collected entries
 * @param cap    maximum entries in owners/labels
 */
static fn frameCollectHighlightLabels(Panel *panel, Panel **owners, Label **labels,
                                      u32 *count, u32 cap) {
    if (!panel || !Panel_isVisible(panel) || *count >= cap)
        return;
    u32 lc = Panel_labelCount(panel);
    for (u32 i = 0u; i < lc && *count < cap; i++) {
        Label *lbl = Panel_label(panel, i);
        if (lbl && Label_isVisible(lbl) && Label_isHighlightable(lbl)) {
            owners[*count] = panel;
            labels[*count] = lbl;
            *count = *count + 1u;
        }
    }
    i32 kids = Panel_childCount(panel);
    for (i32 i = 0; i < kids && *count < cap; i++)
        frameCollectHighlightLabels(Panel_child(panel, i), owners, labels, count, cap);
}

/**
 * Returns true when panel or any visible descendant owns a highlightable Label.
 * @param panel candidate scope Panel
 * @return true if at least one highlightable Label exists in the subtree
 */
static bool frameSubtreeHasHighlightable(Panel *panel) {
    if (!panel || !Panel_isVisible(panel))
        return false;
    u32 lc = Panel_labelCount(panel);
    for (u32 i = 0u; i < lc; i++) {
        Label *lbl = Panel_label(panel, i);
        if (lbl && Label_isVisible(lbl) && Label_isHighlightable(lbl))
            return true;
    }
    i32 kids = Panel_childCount(panel);
    for (i32 i = 0; i < kids; i++) {
        if (frameSubtreeHasHighlightable(Panel_child(panel, i)))
            return true;
    }
    return false;
}

/**
 * Finds the nearest selectable text-drag scope Panel for a pointer press.
 * Draggable panels always take priority over text selection.
 * @param hitPanel topmost hit Panel
 * @return scope Panel hosting highlightable Labels, or nullptr
 */
static Panel *frameFindTextScope(Panel *hitPanel) {
    if (!hitPanel || Panel_isDraggable(hitPanel))
        return nullptr;
    if (frameSubtreeHasHighlightable(hitPanel))
        return hitPanel;
    Panel *cur = Panel_parent(hitPanel);
    while (cur) {
        if (Panel_isDraggable(cur))
            return nullptr;
        if (frameSubtreeHasHighlightable(cur))
            return cur;
        cur = Panel_parent(cur);
    }
    return nullptr;
}

/**
 * Clears active selections on all highlightable Labels inside scope.
 * @param scope owning scope Panel
 * @return true if any Label selection changed
 */
static bool frameClearScopeSelections(Panel *scope) {
    if (!scope)
        return false;
    Panel *owners[FRAME_MAX_SELECT_LABELS];
    Label *labels[FRAME_MAX_SELECT_LABELS];
    u32 count = 0u;
    frameCollectHighlightLabels(scope, owners, labels, &count, FRAME_MAX_SELECT_LABELS);
    bool changed = false;
    for (u32 i = 0u; i < count; i++) {
        if (Label_selectionStart(labels[i]) != 0 || Label_selectionEnd(labels[i]) != 0) {
            Label_setSelection(labels[i], 0, 0);
            changed = true;
        }
    }
    return changed;
}

/**
 * Updates multi-label scope text selections between (startX, startY) and
 * (curX, curY) in document order, respecting balanced non-scalar hitbox
 * padding on each Label, and populates outEv for TextDragEvent dispatch.
 * @param scope    owning scope Panel
 * @param startX   drag start X in Frame units
 * @param startY   drag start Y in Frame units
 * @param curX     current pointer X in Frame units
 * @param curY     current pointer Y in Frame units
 * @param dragging true while drag is active, false on release
 * @param outEv    receives populated TextDragEvent snapshot
 * @return true if any Label selection changed
 */
;;SETTER
static fn TextDragEvent_setBegin(TextDragEvent *ev, Panel *scope, f32 startX, f32 startY,
                                 f32 curX, f32 curY, bool dragging) {
    if (!ev)
        return;
    memset(ev, 0, sizeof(TextDragEvent));
    (*ev).scope = scope;
    (*ev).startX = startX;
    (*ev).startY = startY;
    (*ev).currentX = curX;
    (*ev).currentY = curY;
    (*ev).dragging = dragging;
}

;;SETTER
static fn TextDragEvent_setSpan(TextDragEvent *ev, Label *firstLbl, Label *lastLbl,
                                i32 firstIdx, i32 lastIdx, u32 selCount) {
    if (!ev)
        return;
    (*ev).anchorLabel = firstLbl;
    (*ev).focusLabel = lastLbl;
    (*ev).anchorIndex = firstIdx;
    (*ev).focusIndex = lastIdx;
    (*ev).selectedLabels = selCount;
}

static bool frameUpdateScopeSelection(Panel *scope, f32 startX, f32 startY,
                                      f32 curX, f32 curY, bool dragging,
                                      TextDragEvent *outEv) {
    TextDragEvent_setBegin(outEv, scope, startX, startY, curX, curY, dragging);
    if (!scope)
        return false;

    Panel *owners[FRAME_MAX_SELECT_LABELS];
    Label *labels[FRAME_MAX_SELECT_LABELS];
    u32 count = 0u;
    frameCollectHighlightLabels(scope, owners, labels, &count, FRAME_MAX_SELECT_LABELS);
    if (count == 0u)
        return false;

    for (u32 i = 1u; i < count; i++) {
        Panel *keyOwner = owners[i];
        Label *keyLbl = labels[i];
        Rect kr = Panel_resolvedRect(keyOwner);
        f32 ky = kr.y + Label_offsetY(keyLbl);
        f32 kx = kr.x + Label_offsetX(keyLbl);
        u32 j = i;
        while (j > 0u) {
            Rect pr = Panel_resolvedRect(owners[j - 1u]);
            f32 py = pr.y + Label_offsetY(labels[j - 1u]);
            f32 px = pr.x + Label_offsetX(labels[j - 1u]);
            if (py < ky - 2.0f || (fabsf(py - ky) <= 2.0f && px <= kx))
                break;
            owners[j] = owners[j - 1u];
            labels[j] = labels[j - 1u];
            j = j - 1u;
        }
        owners[j] = keyOwner;
        labels[j] = keyLbl;
    }

    bool swapPts = false;
    if (fabsf(curY - startY) < 6.0f)
        swapPts = curX < startX;
    else
        swapPts = curY < startY;
    f32 topX = swapPts ? curX : startX;
    f32 topY = swapPts ? curY : startY;
    f32 botX = swapPts ? startX : curX;
    f32 botY = swapPts ? startY : curY;

    bool changed = false;
    u32 selCount = 0u;
    Label *firstLbl = nullptr;
    Label *lastLbl = nullptr;
    i32 firstIdx = 0;
    i32 lastIdx = 0;

    for (u32 i = 0u; i < count; i++) {
        Rect r = Panel_resolvedRect(owners[i]);
        Label *lbl = labels[i];
        f32 x0 = r.x + Label_offsetX(lbl);
        f32 y0 = r.y + Label_offsetY(lbl);
        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        f32 padX = 0.0f;
        f32 padY = 0.0f;
        frameTextHitPad(lh, &padX, &padY);
        f32 yMin = y0 - padY;
        f32 yMax = y0 + lh + padY;
        string txt = Label_text(lbl);
        i32 len = txt ? (i32) strlen(txt) : 0;

        bool startsBefore = topY < yMin;
        bool startsInside = topY >= yMin && topY <= yMax;
        bool endsAfter = botY > yMax;
        bool endsInside = botY >= yMin && botY <= yMax;

        i32 a = 0;
        i32 b = 0;
        if (startsInside && endsInside) {
            bool xHit = (botX >= x0 - padX && topX <= x0 + lw + padX) || fabsf(botY - topY) >= 6.0f;
            if (xHit) {
                a = Label_hitIndex(lbl, topX - x0, topY - y0);
                b = Label_hitIndex(lbl, botX - x0, botY - y0);
            }
        } else if (startsInside && endsAfter) {
            a = Label_hitIndex(lbl, topX - x0, topY - y0);
            b = len;
        } else if (startsBefore && endsInside) {
            a = 0;
            b = Label_hitIndex(lbl, botX - x0, botY - y0);
        } else if (startsBefore && endsAfter) {
            a = 0;
            b = len;
        }

        if (Label_selectionStart(lbl) != a || Label_selectionEnd(lbl) != b) {
            Label_setSelection(lbl, a, b);
            changed = true;
        }
        if (a != b) {
            if (!firstLbl) {
                firstLbl = lbl;
                firstIdx = a;
            }
            lastLbl = lbl;
            lastIdx = b;
            selCount = selCount + 1u;
        }
    }

    TextDragEvent_setSpan(outEv, firstLbl, lastLbl, firstIdx, lastIdx, selCount);
    return changed;
}

/**
 * Applies multi-click text selection inside scope: double-click selects the
 * enclosing word, triple-click selects the '\n'-delimited line, and
 * quadruple-click selects all highlightable text in the scope.
 * @param scope  owning scope Panel
 * @param x      click X in Frame units
 * @param y      click Y in Frame units
 * @param streak click count (2 = word, 3 = '\n'-line, >= 4 = whole text)
 * @param outEv  receives populated TextDragEvent snapshot
 * @return true if a multi-click selection was applied
 */
static bool frameApplyMultiClickSelection(Panel *scope, f32 x, f32 y, u32 streak,
                                          TextDragEvent *outEv) {
    TextDragEvent_setBegin(outEv, scope, x, y, x, y, false);
    if (!scope || streak < 2u)
        return false;
    Panel *owners[FRAME_MAX_SELECT_LABELS];
    Label *labels[FRAME_MAX_SELECT_LABELS];
    u32 count = 0u;
    frameCollectHighlightLabels(scope, owners, labels, &count, FRAME_MAX_SELECT_LABELS);
    if (count == 0u)
        return false;

    if (streak >= 4u) {
        Label *firstLbl = nullptr;
        Label *lastLbl = nullptr;
        i32 lastLen = 0;
        u32 selCount = 0u;
        for (u32 i = 0u; i < count; i++) {
            string txt = Label_text(labels[i]);
            i32 len = txt ? (i32) strlen(txt) : 0;
            Label_setSelection(labels[i], 0, len);
            if (len > 0) {
                if (!firstLbl)
                    firstLbl = labels[i];
                lastLbl = labels[i];
                lastLen = len;
                selCount = selCount + 1u;
            }
        }
        TextDragEvent_setSpan(outEv, firstLbl, lastLbl, 0, lastLen, selCount);
        return selCount > 0u;
    }

    for (u32 i = 0u; i < count; i++) {
        Rect r = Panel_resolvedRect(owners[i]);
        Label *lbl = labels[i];
        f32 lx = x - r.x - Label_offsetX(lbl);
        f32 ly = y - r.y - Label_offsetY(lbl);
        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        f32 padX = 0.0f;
        f32 padY = 0.0f;
        frameTextHitPad(lh, &padX, &padY);
        if (lx >= -padX && ly >= -padY && lx <= lw + padX && ly <= lh + padY) {
            i32 idx = Label_hitIndex(lbl, lx, ly);
            i32 a = 0;
            i32 b = 0;
            if (streak == 2u)
                Label_wordBounds(lbl, idx, &a, &b);
            else
                Label_lineBounds(lbl, idx, &a, &b);
            Label_setSelection(lbl, a, b);
            TextDragEvent_setSpan(outEv, lbl, lbl, a, b, a != b ? 1u : 0u);
            return a != b;
        }
    }
    return false;
}

static PanelAnchor frameFlipPivotForResizeEdges(PanelAnchor piv, u32 edges)
{
    if (piv == PART_CENTER)
        return PART_CENTER;

    i32 col = (i32) piv % 3;
    i32 row = (i32) piv / 3;
    if ((edges & 1u) != 0u && col == 2)
        col = 0;

    if ((edges & 2u) != 0u && row == 2)
        row = 0;

    return (PanelAnchor) (row * 3 + col);
}

static u32 frameHitResizeEdges(const Panel *panel, f32 x, f32 y)
{
    if (!panel || !Panel_isResizable(panel))
        return 0u;

    ElementResizeMode mode = Panel_resizeAs(panel);
    if (mode == ELEMENT_RESIZE_SCALE && Panel_isScaleLocked(panel))
        return 0u;

    if (mode == ELEMENT_RESIZE_SIZE && Panel_isSizeLocked(panel))
        return 0u;

    Rect r = Panel_hasTransform(panel) ? Panel_screenBounds(panel) : Panel_resolvedRect(panel);
    bool inX = x >= r.x && x <= r.x + r.width + 4.0f;
    bool inY = y >= r.y && y <= r.y + r.height + 4.0f;
    if (!inX || !inY)
        return 0u;

    bool cornerX = x >= r.x + r.width - 20.0f;
    bool cornerY = y >= r.y + r.height - 20.0f;
    if (cornerX && cornerY)
        return 3u;

    if (x >= r.x + r.width - 10.0f)
        return 1u;

    if (y >= r.y + r.height - 10.0f)
        return 2u;

    return 0u;
}

static bool framePanelIsDescendantOf(const Panel *node, const Panel *ancestor)
{
    const Panel *cur = node;
    while (cur) {
        if (cur == ancestor)
            return true;
        cur = Panel_parent(cur);
    }
    return false;
}

static fn frameResetAllScrollLatches(Frame *frame)
{
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        Panel_resetScrollLatches(panels[i]);
}

bool Frame_handlePointer(Frame *frame, f32 x, f32 y, bool down) {
    if (!frame || Frame_hasModalDialog(frame))
        return false;
    bool hadPtr = Frame_hasPointer(frame);
    f32 prevX = Frame_lastMouseX(frame);
    f32 prevY = Frame_lastMouseY(frame);
    bool prevDown = Frame_lastMouseDown(frame);
    if (hadPtr && x == prevX && y == prevY && down == prevDown)
        return false;

    Rect root = Frame_root(frame);
    frameResolveAllLayouts(frame, root.width, root.height);

    bool changed = false;
    bool inside = (x >= 0.0f && y >= 0.0f && x < root.width && y < root.height);
    Panel *pressed = Frame_pressedField(frame);
    Panel *resizing = Frame_resizingField(frame);

    if (resizing && down && hadPtr) {
        f32 dx = x - prevX;
        f32 dy = y - prevY;
        if (dx != 0.0f || dy != 0.0f) {
            u32 edges = Frame_resizeEdgesField(frame);
            if (Panel_resizeAs(resizing) == ELEMENT_RESIZE_SCALE) {
                PanelAnchor piv = Panel_pivot(resizing);
                f32 multX = 1.0f;
                f32 multY = 1.0f;
                if (piv == PART_CENTER) {
                    multX = 2.0f;
                    multY = 2.0f;
                } else {
                    PanelAnchor nextPiv = frameFlipPivotForResizeEdges(piv, edges);
                    if (nextPiv != piv)
                        Panel_setPivot(resizing, nextPiv);
                }
                f32 baseW = Panel_width(resizing);
                f32 baseH = Panel_height(resizing);
                f32 sx = Panel_scaleX(resizing);
                f32 sy = Panel_scaleY(resizing);
                if ((edges & 1u) != 0u && baseW > 1e-3f)
                    sx += (dx * multX) / baseW;
                if ((edges & 2u) != 0u && baseH > 1e-3f)
                    sy += (dy * multY) / baseH;
                if (sx < 0.1f)
                    sx = 0.1f;
                if (sy < 0.1f)
                    sy = 0.1f;
                if (Panel_isAspectRatioLocked(resizing)) {
                    f32 u = ((edges & 1u) != 0u && (edges & 2u) != 0u)
                        ? (fabsf(dx) >= fabsf(dy) ? sx : sy)
                        : ((edges & 1u) != 0u ? sx : sy);
                    sx = u;
                    sy = u;
                }
                Panel_setScale(resizing, sx, sy);
            } else {
                f32 ownUis = Panel_inheritedUiScale(resizing);
                if (ownUis <= 0.0f)
                    ownUis = 1.0f;
                f32 nw = Panel_initialWidth(resizing);
                f32 nh = Panel_initialHeight(resizing);
                if ((edges & 1u) != 0u)
                    nw += dx / ownUis;
                if ((edges & 2u) != 0u)
                    nh += dy / ownUis;
                if (nw < 40.0f)
                    nw = 40.0f;
                if (nh < 40.0f)
                    nh = 40.0f;
                Panel_setSize(resizing, nw, nh);
            }
            frameResolveAllLayouts(frame, root.width, root.height);
            changed = true;
        }
    }

    Panel *selScope = Frame_selectScopeField(frame);
    if (!resizing && selScope && Frame_selectDraggingField(frame) && down && hadPtr) {
        TextDragEvent ev;
        if (frameUpdateScopeSelection(selScope, Frame_selectStartXField(frame),
                                      Frame_selectStartYField(frame), x, y, true, &ev)) {
            changed = true;
        }
        Panel_fireTextDrag(selScope, &ev);
    }

    if (!resizing && pressed && down && hadPtr && Panel_isDraggable(pressed)) {
        f32 dx = x - prevX;
        f32 dy = y - prevY;
        if (dx != 0.0f || dy != 0.0f) {
            f32 ownUis = Panel_inheritedUiScale(pressed);
            if (ownUis <= 0.0f)
                ownUis = 1.0f;
            Panel_moveBy(pressed, dx / ownUis, dy / ownUis);
            Panel_fireDrag(pressed, dx, dy);
            frameResolveAllLayouts(frame, root.width, root.height);
            changed = true;
        }
    }

    Hit hit;
    memset(&hit, 0, sizeof(Hit));
    Panel *hitPanel = nullptr;
    OverlayRoot *ov = Frame_overlayField(frame);
    bool overlayActive = ov && OverlayRoot_count(ov) > 0u;
    bool overlayConsumed = false;
    if (inside && overlayActive) {
        HitNode ovNodes[FRAME_MAX_HIT_NODES];
        Panel *ovMap[FRAME_MAX_HIT_NODES];
        i32 ovCount = 0;
        frameCollectHitNodes(OverlayRoot_panel(ov), -1, 0, ovNodes, ovMap, &ovCount);
        if (Hit_resolve(ovNodes, ovCount, x, y, &hit) && hit.index >= 0 && hit.index < ovCount) {
            Panel *cand = ovMap[hit.index];
            if (cand != OverlayRoot_panel(ov) && !OverlayRoot_isScrimPanel(ov, cand)) {
                hitPanel = cand;
                overlayConsumed = true;
            }
        }
        if (!overlayConsumed) {
            if (down && !prevDown && OverlayRoot_topDismissOnOutside(ov)) {
                OverlayRoot_dismissTop(ov);
                changed = true;
            }
            if (OverlayRoot_hasModal(ov))
                overlayConsumed = true;
        }
    }
    if (inside && !overlayConsumed) {
        HitNode nodes[FRAME_MAX_HIT_NODES];
        Panel *panelMap[FRAME_MAX_HIT_NODES];
        i32 nodeCount = 0;
        i32 n = Frame_panelCountField(frame);
        Panel **panels = Frame_panelsField(frame);
        for (i32 i = 0; i < n; i++)
            frameCollectHitNodes(panels[i], -1, i, nodes, panelMap, &nodeCount);
        if (Hit_resolve(nodes, nodeCount, x, y, &hit) && hit.index >= 0 && hit.index < nodeCount)
            hitPanel = panelMap[hit.index];
    }

    Panel *nextHover = (resizing && down) ? resizing : ((pressed && down) ? pressed : hitPanel);
    Panel *prevHover = Frame_hoveredField(frame);
    if (nextHover != prevHover) {
        if (prevHover) {
            Panel_setHovered(prevHover, false);
            Panel_fireHover(prevHover, false);
        }
        if (nextHover) {
            Panel_setHovered(nextHover, true);
            Panel_fireHover(nextHover, true);
        }
        Frame_setHoveredField(frame, nextHover);
        Panel *lastScroll = Frame_lastScrollField(frame);
        if (lastScroll && !framePanelIsDescendantOf(nextHover, lastScroll)) {
            frameResetAllScrollLatches(frame);
            Frame_setLastScrollField(frame, nullptr);
        }
        changed = true;
    }

    if (down && !prevDown && inside && hitPanel) {
        Panel *resizeTarget = nullptr;
        u32 resizeMask = frameHitResizeEdges(hitPanel, x, y);
        if (resizeMask != 0u) {
            resizeTarget = hitPanel;
        } else if (!Panel_isDraggable(hitPanel) && Panel_kind(hitPanel) != PANEL_KIND_BUTTON) {
            Panel *anc = Panel_parent(hitPanel);
            while (anc) {
                u32 am = frameHitResizeEdges(anc, x, y);
                if (am != 0u) {
                    resizeTarget = anc;
                    resizeMask = am;
                    break;
                }
                anc = Panel_parent(anc);
            }
        }

        if (resizeTarget) {
            Frame_setResizingState(frame, resizeTarget, resizeMask);
            Frame_setSelectScope(frame, nullptr, 0.0f, 0.0f, false);
            Panel_setPressed(resizeTarget, true);
            Frame_setPressedField(frame, resizeTarget);
            changed = true;
        } else {
            Panel *focCand = hitPanel;
            Panel *focTarget = nullptr;
            while (focCand) {
                if (Panel_isFocusable(focCand) && Panel_isEnabled(focCand)) {
                    focTarget = focCand;
                    break;
                }
                focCand = Panel_parent(focCand);
            }
            if (focTarget != Frame_focused(frame))
                Frame_setFocus(frame, focTarget);

            Panel_setPressed(hitPanel, true);
            Frame_setPressedField(frame, hitPanel);
            u64 nowMs = Clock_virtualTimeMillis(Frame_clockPtr(frame));
            u64 dtClick = nowMs >= Frame_lastClickMs(frame) ? (nowMs - Frame_lastClickMs(frame)) : 1000u;
            bool nearPrev = fabsf(x - Frame_lastClickX(frame)) <= 6.0f &&
                            fabsf(y - Frame_lastClickY(frame)) <= 6.0f;
            u32 streak = (dtClick <= 400u && nearPrev) ? (Frame_clickStreak(frame) + 1u) : 1u;
            if (streak > 4u)
                streak = 1u;
            Frame_setClickState(frame, nowMs, x, y, streak);

            if (selScope && frameClearScopeSelections(selScope))
                changed = true;
            Panel *nextScope = frameFindTextScope(hitPanel);
            if (nextScope) {
                if (frameClearScopeSelections(nextScope))
                    changed = true;
                if (streak >= 2u) {
                    TextDragEvent ev;
                    if (frameApplyMultiClickSelection(nextScope, x, y, streak, &ev)) {
                        Panel_fireTextDrag(nextScope, &ev);
                        Frame_setSelectScope(frame, nextScope, x, y, false);
                    } else {
                        Frame_setSelectScope(frame, nextScope, x, y, true);
                    }
                } else {
                    Frame_setSelectScope(frame, nextScope, x, y, true);
                }
            } else {
                Frame_setSelectScope(frame, nullptr, 0.0f, 0.0f, false);
            }
            Panel_firePress(hitPanel, hit.localX, hit.localY);
            changed = true;
        }
    } else if (!down && prevDown) {
        if (resizing) {
            Frame_setResizingState(frame, nullptr, 0u);
            changed = true;
        }
        if (selScope && Frame_selectDraggingField(frame)) {
            TextDragEvent ev;
            if (frameUpdateScopeSelection(selScope, Frame_selectStartXField(frame),
                                          Frame_selectStartYField(frame), x, y, false, &ev)) {
                changed = true;
            }
            Panel_fireTextDrag(selScope, &ev);
            Frame_setSelectScope(frame, selScope, Frame_selectStartXField(frame),
                                 Frame_selectStartYField(frame), false);
        }
        if (pressed) {
            Rect pr = Panel_resolvedRect(pressed);
            Panel_setPressed(pressed, false);
            Frame_setPressedField(frame, nullptr);
            Panel_fireRelease(pressed, x - pr.x, y - pr.y);
            changed = true;
        }
    }

    Frame_setPointerState(frame, x, y, down, true);
    if (changed)
        Frame_invalidate(frame);
    return changed;
}

bool Frame_handleScrollAt(Frame *frame, f32 x, f32 y, f32 dx, f32 dy, u64 nowMs)
{
    if (!frame || Frame_hasModalDialog(frame) || (dx == 0.0f && dy == 0.0f))
        return false;

    Rect root = Frame_root(frame);
    frameResolveAllLayouts(frame, root.width, root.height);
    if (x < 0.0f || y < 0.0f || x >= root.width || y >= root.height)
        return false;

    OverlayRoot *ov = Frame_overlayField(frame);
    u64 ts = nowMs > 0u ? nowMs : 1u;
    if (ov && OverlayRoot_count(ov) > 0u) {
        HitNode ovNodes[FRAME_MAX_HIT_NODES];
        Panel *ovMap[FRAME_MAX_HIT_NODES];
        i32 ovCount = 0;
        frameCollectHitNodes(OverlayRoot_panel(ov), -1, 0, ovNodes, ovMap, &ovCount);
        Hit ovHit;
        memset(&ovHit, 0, sizeof(Hit));
        if (Hit_resolve(ovNodes, ovCount, x, y, &ovHit) && ovHit.index >= 0 && ovHit.index < ovCount) {
            Panel *cur = ovMap[ovHit.index];
            while (cur) {
                if (Panel_fireScrollAt(cur, dx, dy, ts)) {
                    Frame_setLastScrollField(frame, cur);
                    Frame_invalidate(frame);
                    return true;
                }
                cur = Panel_parent(cur);
            }
        }
        if (OverlayRoot_hasModal(ov))
            return false;
    }

    HitNode nodes[FRAME_MAX_HIT_NODES];
    Panel *panelMap[FRAME_MAX_HIT_NODES];
    i32 nodeCount = 0;
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        frameCollectHitNodes(panels[i], -1, i, nodes, panelMap, &nodeCount);

    Hit hit;
    memset(&hit, 0, sizeof(Hit));
    if (!Hit_resolve(nodes, nodeCount, x, y, &hit) || hit.index < 0 || hit.index >= nodeCount)
        return false;

    Panel *hitPanel = panelMap[hit.index];
    Panel *lastScroll = Frame_lastScrollField(frame);
    if (lastScroll && !framePanelIsDescendantOf(hitPanel, lastScroll))
        frameResetAllScrollLatches(frame);

    Panel *cur = hitPanel;
    while (cur) {
        if (Panel_fireScrollAt(cur, dx, dy, ts)) {
            Frame_setLastScrollField(frame, cur);
            Frame_invalidate(frame);
            return true;
        }
        cur = Panel_parent(cur);
    }
    return false;
}

bool Frame_handleScroll(Frame *frame, f32 x, f32 y, f32 dx, f32 dy)
{
    if (!frame)
        return false;

    u64 nowMs = Clock_virtualTimeMillis(Frame_clockPtr(frame));
    if (nowMs == 0u)
        nowMs = NanoTime_now() / 1000000ull;

    return Frame_handleScrollAt(frame, x, y, dx, dy, nowMs > 0u ? nowMs : 1u);
}

/** ---------------------------------------------------------------- Rendering & Run Loop */

/**
 * Registers an immediate-mode forward draw callback invoked on the Frame's
 * target Image right after the retained/reactive panel tree and focus ring.
 * @param frame      target Frame
 * @param cb         immediate-mode callback (nullptr disables)
 * @param continuous true to drive continuous redraws (e.g. HUD / 3D / telemetry)
 * @param userdata   caller context forwarded to cb
 */
fn Frame_setImmediatePass(Frame *frame, FrameImmediateFn cb, bool continuous, any userdata)
{
    if (!frame)
        return;

    Frame_setImmediateFields(frame, cb, continuous, userdata);
    Frame_invalidate(frame);
}

/**
 * Enables or disables the wireframe debug overlay (Panel bounds, hitRects,
 * Label bounding boxes, and per-character glyph stamp boxes).
 * @param frame   target Frame
 * @param enabled true to render wireframe debug outlines on top of the scene
 */
fn Frame_setWireframe(Frame *frame, bool enabled)
{
    if (!frame)
        return;

    Frame_setWireframeField(frame, enabled);
    Frame_invalidate(frame);
}

bool Frame_isWireframe(const Frame *frame)
{
    return Frame_wireframeField(frame);
}

static bool frameSyncReactives(Frame *frame, bool wakeOnChange)
{
    if (!frame)
        return false;

    u64 ep = RCell_epoch();
    if (ep == Frame_lastReactiveEpochField(frame))
        return false;

    Frame_setLastReactiveEpochField(frame, ep);
    bool changed = false;
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (Panel_syncReactiveTree(panels[i]))
            changed = true;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && Panel_syncReactiveTree(OverlayRoot_panel(ov)))
        changed = true;

    if (changed && wakeOnChange)
        Frame_invalidate(frame);

    return changed;
}

/**
 * Synchronizes all reactive-bound Labels across the Frame's panel tree and
 * overlay whenever the global atomic RCell_epoch() has advanced.
 * @param frame target Frame
 * @return true if any reactive Label updated and invalidated the Frame
 */
bool Frame_syncReactives(Frame *frame)
{
    return frameSyncReactives(frame, true);
}

static bool frameStepTree(Frame *frame, f32 dtSeconds, bool wakeOnActive)
{
    if (!frame || !isfinite(dtSeconds) || dtSeconds <= 0.0f)
        return false;

    Frame_setLastStepDtField(frame, dtSeconds);
    if (Key_eventHeldCount() > 0u)
        Key_pollEventHolds(NanoTime_now());

    bool active = frameSyncReactives(frame, wakeOnActive);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (Panel_tickTree(panels[i], dtSeconds))
            active = true;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u && OverlayRoot_pruneHiddenOwners(ov, panels, n))
        active = true;

    if (ov && Panel_tickTree(OverlayRoot_panel(ov), dtSeconds))
        active = true;

    if (Frame_immediateCbField(frame) != nullptr && Frame_immediateContinuousField(frame))
        active = true;

    if (active && wakeOnActive)
        Frame_invalidate(frame);

    return active;
}

/**
 * Advances all Panel_onTick callbacks (such as ScrollPanel inertia and stretch
 * spring-back) and reactive label sync across the frame's panel tree by dtSeconds.
 * @param frame     target Frame
 * @param dtSeconds elapsed clock seconds (> 0)
 * @return true if any panel animated or immediate continuous pass demanded redraw
 */
bool Frame_step(Frame *frame, f32 dtSeconds)
{
    return frameStepTree(frame, dtSeconds, true);
}

bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage) {
    if (!frame || !outImage || width == 0u || height == 0u)
        return false;

    (discard) frameSyncReactives(frame, false);
    f32 s = Frame_scale(frame);
    frameResolveAllLayouts(frame, (f32) width / s, (f32) height / s);

    CompositeSurface *cs = Frame_compositeSurface(frame);
    Graphics *g = Frame_graphicsField(frame);
    Graphics_discard(g);
    ImageArena *assetArena = Frame_assetArenaField(frame);
    Frame_rotateFrameArena(frame);
    ImageArena *arena = Frame_frameArenaField(frame);
    ImageArena_reset(arena);

    GraphicsImage board = GraphicsImage();
    if (!CompositeSurface_beginOffscreen(cs, arena, width, height, Frame_bgField(frame), &board)) {
        Graphics_discard(g);
        return false;
    }

    Image *boardImg = GraphicsImage_image(&board);
    Rect noClip = Rect_0();
    RectBatch *batch = Frame_batchField(frame);
    TextBatch *textBatch = Frame_textBatchField(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(panels[i], batch, textBatch, g, assetArena, arena, boardImg, noClip, s)) {
            Graphics_discard(g);
            return false;
        }
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u) {
        if (!Panel_renderScaled(OverlayRoot_panel(ov), batch, textBatch, g, assetArena, arena, boardImg, noClip, s)) {
            Graphics_discard(g);
            return false;
        }
    }

    Panel *focused = Frame_focused(frame);
    if (focused && Panel_isFocused(focused)) {
        RectBatch_reset(batch);
        if (FocusRing_draw(focused, batch, s, 0u) && RectBatch_count(batch) > 0u) {
            if (!RectBatch_render(batch, g, arena, boardImg)) {
                Graphics_discard(g);
                return false;
            }
        }
    }

    if (Frame_wireframeField(frame)) {
        for (i32 i = 0; i < n; i++) {
            if (!Panel_renderWireframeScaled(panels[i], batch, g, assetArena, arena, boardImg, noClip, s)) {
                Graphics_discard(g);
                return false;
            }
        }
        if (ov && OverlayRoot_count(ov) > 0u) {
            if (!Panel_renderWireframeScaled(OverlayRoot_panel(ov), batch, g, assetArena, arena, boardImg, noClip, s)) {
                Graphics_discard(g);
                return false;
            }
        }
    }

    FrameImmediateFn immCb = Frame_immediateCbField(frame);
    if (immCb) {
        immCb(frame, batch, textBatch, boardImg, s, Frame_lastStepDtField(frame), Frame_immediateUdField(frame));
    }

    if (!Graphics_submit(g)) {
        Graphics_discard(g);
        return false;
    }
    *outImage = board;
    return true;
}

bool Frame_present(Frame *frame, bool sync)
{
    if (!frame)
        return false;

    return Surface_present(Frame_surface(frame), sync);
}

static bool frameRenderDirect(Frame *frame, u32 w, u32 h,
                              u32 backingW, u32 backingH, f32 s, bool sync)
{
    (discard) frameSyncReactives(frame, false);
    frameResolveAllLayouts(frame, (f32) w / s, (f32) h / s);

    CompositeSurface *cs = Frame_compositeSurface(frame);
    Graphics *g = Frame_graphicsField(frame);
    Graphics_discard(g);
    ImageArena *assetArena = Frame_assetArenaField(frame);
    Frame_rotateFrameArena(frame);
    ImageArena *arena = Frame_frameArenaField(frame);
    ImageArena_reset(arena);

    if (!CompositeSurface_beginFrame(cs, arena, w, h, backingW, backingH, Frame_bgField(frame))) {
        Graphics_discard(g);
        return false;
    }

    Image *board = Frame_image(frame);
    Rect noClip = Rect_0();
    RectBatch *batch = Frame_batchField(frame);
    TextBatch *textBatch = Frame_textBatchField(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(panels[i], batch, textBatch, g, assetArena, arena, board, noClip, s)) {
            Graphics_discard(g);
            return false;
        }
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u) {
        if (!Panel_renderScaled(OverlayRoot_panel(ov), batch, textBatch, g, assetArena, arena, board, noClip, s)) {
            Graphics_discard(g);
            return false;
        }
    }

    Panel *focused = Frame_focused(frame);
    if (focused && Panel_isFocused(focused)) {
        RectBatch_reset(batch);
        if (FocusRing_draw(focused, batch, s, 0u) && RectBatch_count(batch) > 0u) {
            if (!RectBatch_render(batch, g, arena, board)) {
                Graphics_discard(g);
                return false;
            }
        }
    }

    if (Frame_wireframeField(frame)) {
        for (i32 i = 0; i < n; i++) {
            if (!Panel_renderWireframeScaled(panels[i], batch, g, assetArena, arena, board, noClip, s)) {
                Graphics_discard(g);
                return false;
            }
        }
        if (ov && OverlayRoot_count(ov) > 0u) {
            if (!Panel_renderWireframeScaled(OverlayRoot_panel(ov), batch, g, assetArena, arena, board, noClip, s)) {
                Graphics_discard(g);
                return false;
            }
        }
    }

    FrameImmediateFn immCb = Frame_immediateCbField(frame);
    if (immCb)
        immCb(frame, batch, textBatch, board, s, Frame_lastStepDtField(frame), Frame_immediateUdField(frame));

    bool ok = Frame_present(frame, sync);
    if (!ok)
        Graphics_discard(g);

    return ok;
}

static bool frameNeedsOffscreen(const Frame *frame)
{
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (Panel_subtreeNeedsOffscreen(panels[i]))
            return true;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u && Panel_subtreeNeedsOffscreen(OverlayRoot_panel(ov)))
        return true;

    return false;
}

static u32 frameDecodeUtf8Codepoint(string s)
{
    if(!s || s[0] == 0)
        return 0u;

    u8 b0 = (u8) s[0];
    if(b0 < 0x80u)
        return (u32) b0;

    if((b0 & 0xE0u) == 0xC0u && s[1] != 0)
        return ((u32) (b0 & 0x1Fu) << 6) | (u32) ((u8) s[1] & 0x3Fu);

    if((b0 & 0xF0u) == 0xE0u && s[1] != 0 && s[2] != 0)
    {
        return ((u32) (b0 & 0x0Fu) << 12)
            | ((u32) ((u8) s[1] & 0x3Fu) << 6)
            | (u32) ((u8) s[2] & 0x3Fu);
    }

    if((b0 & 0xF8u) == 0xF0u && s[1] != 0 && s[2] != 0 && s[3] != 0)
    {
        return ((u32) (b0 & 0x07u) << 18)
            | ((u32) ((u8) s[1] & 0x3Fu) << 12)
            | ((u32) ((u8) s[2] & 0x3Fu) << 6)
            | (u32) ((u8) s[3] & 0x3Fu);
    }

    return 0u;
}

static bool framePaintAtSize(Frame *frame, u32 widthPx, u32 heightPx,
                             f32 displayScale, bool inDragResize)
{
    if(!frame || widthPx == 0u || heightPx == 0u)
        return false;

    Surface *surface = Frame_surface(frame);
    Graphics *g = Frame_graphicsField(frame);
    if(!surface || !g)
        return false;

    f32 disp = displayScale > 0.0f ? displayScale : Frame_displayScale(frame);
    if(disp <= 0.0f)
        disp = 1.0f;

    Surface_setScale(surface, disp);
    Surface_setLiveResize(surface, inDragResize);
    frameSyncSurfaceOpaque(frame);
    frameSyncSurfaceHDR(frame);

    u32 backingW = frameWinBackingWidthPx(frame, widthPx);
    u32 backingH = frameWinBackingHeightPx(frame, heightPx);
    f32 scale = Frame_scale(frame);
    if(scale <= 0.0f)
        scale = 1.0f;

    bool presented = false;
    if(Graphics_supportsDirectSurface(g) && !frameNeedsOffscreen(frame))
    {
        presented = frameRenderDirect(frame, widthPx, heightPx, backingW, backingH, scale, true);
    }
    else
    {
        GraphicsImage board = GraphicsImage();
        if(!Frame_renderInto(frame, widthPx, heightPx, &board))
            return false;

        (discard) Surface_resize(surface, widthPx, heightPx, backingW, backingH);
        presented = Surface_presentImage(surface, GraphicsImage_imageConst(&board), true);
    }

    if(!presented)
        return false;

    CompositeSurface_markComposed(Frame_compositeSurface(frame));
    Frame_setDirtyField(frame, false);
    Frame_setLastPresentMs(frame, Clock_virtualTimeMillis(Frame_clockPtr(frame)));

    return true;
}

;;INTENTION("Runs strictly on Thread 0 inside AppKit/OS resize transaction: steps animations and media without calling Frame_invalidate/wake (no synthetic NSEvent post inside setFrameSize:), then paints synchronously into the open resize transaction.")
static fn frameOnWinResizePaint(any userdata, u32 widthPx, u32 heightPx, f32 displayScale)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    u64 nowNs = NanoTime_now();
    u64 prevNs = Frame_lastStepNsField(frame);
    f32 dt = 0.0f;
    if(prevNs > 0ULL && nowNs > prevNs)
    {
        dt = (f32) (nowNs - prevNs) / 1e9f;
        if(dt > 0.05f)
            dt = 0.05f;
    }
    Frame_setLastStepNsField(frame, nowNs);

    if(dt > 0.0005f)
    {
        Clock *clk = Frame_clockPtr(frame);
        Clock_tick(clk);
        Frame_setLastTickMs(frame, Clock_virtualTimeMillis(clk));
        (discard) frameStepTree(frame, dt, false);
    }

    CompositeSurface_markDirty(Frame_compositeSurface(frame));
    bool inDrag = frameWinIsInDragResize(frame);
    (discard) framePaintAtSize(frame, widthPx, heightPx, displayScale, inDrag);
}

;;INTENTION("Runs on Thread 0 during live resize only on vsyncs where window size did not change. Steps animations/media without waking NSApp and skips GPU work completely when nothing moved; when active, swaps layer.contents at the committed size with no CATransaction flush so Core Animation commits cleanly on the vsync boundary.")
static fn frameOnWinLiveResizeTick(any userdata)
{
    Frame *frame = (Frame*) userdata;
    if(!frame || Frame_occludedField(frame) || Frame_minimizedField(frame) || frameWinShouldClose(frame))
        return;

    u64 nowNs = NanoTime_now();
    u64 prevNs = Frame_lastStepNsField(frame);
    f32 dt = 0.0f;
    if(prevNs > 0ULL && nowNs > prevNs)
    {
        dt = (f32) (nowNs - prevNs) / 1e9f;
        if(dt > 0.05f)
            dt = 0.05f;
    }
    Frame_setLastStepNsField(frame, nowNs);

    bool active = false;
    if(dt > 0.0005f)
    {
        Clock *clk = Frame_clockPtr(frame);
        Clock_tick(clk);
        Frame_setLastTickMs(frame, Clock_virtualTimeMillis(clk));
        active = frameStepTree(frame, dt, false);
    }

    if(RCell_epoch() != Frame_lastReactiveEpochField(frame))
    {
        if(frameSyncReactives(frame, false))
            active = true;
    }

    bool immCont = Frame_immediateCbField(frame) != nullptr && Frame_immediateContinuousField(frame);
    bool needsDraw = active || immCont || Frame_dirtyField(frame)
        || CompositeSurface_needsComposite(Frame_compositeSurface(frame));
    if(!needsDraw)
        return;

    u32 w = frameWinWidthPx(frame);
    u32 h = frameWinHeightPx(frame);
    if(w == 0u || h == 0u)
        return;

    (discard) framePaintAtSize(frame, w, h, Frame_displayScale(frame), true);
}

static fn frameOnWinScaleChanged(any userdata, const WindowDisplayMetrics *metrics)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    frameSyncSurfaceHDR(frame);
    Frame_invalidate(frame);
    frameNotifyScaleChanged(frame, metrics);
}

static fn frameOnWinOcclusion(any userdata, bool visible)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    Frame_setOccludedField(frame, !visible);
    Surface_setPurgeable(Frame_surface(frame), !visible);
    if(visible)
        Frame_invalidate(frame);
}

static fn frameOnWinMinimized(any userdata, bool minimized)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    Frame_setMinimizedField(frame, minimized);
    Surface_setPurgeable(Frame_surface(frame), minimized);
    if(!minimized)
        Frame_invalidate(frame);
}

static fn frameOnWinClosed(any userdata)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    FrameChildClosedFn closeCb = Frame_onChildClosedField(frame);
    any closeUd = Frame_onChildClosedUdField(frame);
    if(closeCb)
    {
        closeCb(frame, closeUd);
        return;
    }

    Frame *parent = Frame_parentFrameField(frame);
    if(parent)
    {
        Frame_unregisterChildFrame(parent, frame);
        Frame_setParentFrameField(frame, nullptr);
    }
}

static fn frameOnWinPointer(any userdata, f32 xPx, f32 yPx, u32 buttonMask)
{
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    f32 s = Frame_scale(frame);
    if(s <= 0.0f)
        s = 1.0f;

    bool leftDown = (buttonMask & 1u) != 0u || Frame_pointerLeftDownField(frame);
    (discard) Frame_handlePointer(frame, xPx / s, yPx / s, leftDown);
}

static fn frameOnWinMouseButton(any userdata, i32 button, bool down,
                                f32 xPx, f32 yPx, u32 modifiers)
{
    (discard) modifiers;
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    f32 s = Frame_scale(frame);
    if(s <= 0.0f)
        s = 1.0f;

    f32 lx = xPx / s;
    f32 ly = yPx / s;

    if(button == 0)
    {
        Frame_setPointerLeftDownField(frame, down);
        (discard) Frame_handlePointer(frame, lx, ly, down);
    }
    else if(button == 1)
    {
        bool prevRight = Frame_pointerRightDownField(frame);
        Frame_setPointerRightDownField(frame, down);
        if(down && !prevRight && lx >= 0.0f && ly >= 0.0f)
            (discard) Frame_handleRightClick(frame, lx, ly);
    }
}

static fn frameOnWinScroll(any userdata, f32 xPx, f32 yPx,
                           f32 dxPx, f32 dyPx, u32 modifiers)
{
    (discard) modifiers;
    Frame *frame = (Frame*) userdata;
    if(!frame)
        return;

    f32 s = Frame_scale(frame);
    if(s <= 0.0f)
        s = 1.0f;

    (discard) Frame_handleScroll(frame, xPx / s, yPx / s, dxPx / s, dyPx / s);
}

static fn frameOnWinKey(any userdata, i32 keyCode, u32 modifiers, bool down, bool isRepeat)
{
    Frame *frame = (Frame*) userdata;
    if(frame && down)
        (discard) Frame_handleKey(frame, keyCode, modifiers, isRepeat);
}

static fn frameOnWinText(any userdata, string utf8Text)
{
    Frame *frame = (Frame*) userdata;
    if(!frame || !utf8Text || utf8Text[0] == 0)
        return;

    u32 cp = frameDecodeUtf8Codepoint(utf8Text);
    if(cp >= 32u && cp != 127u)
        (discard) Frame_handleChar(frame, cp);
}

bool Frame_render(Frame *frame)
{
    if(!frame)
        return false;

    u32 w = frameWinWidthPx(frame);
    u32 h = frameWinHeightPx(frame);
    return framePaintAtSize(frame, w, h, Frame_displayScale(frame), false);
}

fn Frame_setPasteHandler(Frame *frame, FramePasteFn cb, any userdata)
{
    Frame_setPasteFields(frame, cb, userdata);
}

static fn frameSyncPollInterval(Frame *frame)
{
    if(!frame)
        return;

    bool hasHot = Frame_hotField(frame) != nullptr && Frame_hotPollField(frame) != nullptr;
    i32 ms = hasHot ? (i32) (FRAME_HOT_POLL_INTERVAL_US / 1000ULL) : -1;
    Frame_setPollIntervalMsField(frame, ms);
}

fn Frame_setHot(Frame *frame, any hot)
{
    Frame_setHotField(frame, hot);
    frameSyncPollInterval(frame);
}

/**
 * Returns the borrowed opaque hot-reload watcher attached to the Frame.
 * @param frame target Frame
 * @return attached opaque handle or nullptr
 */
any Frame_hot(const Frame *frame)
{
    return Frame_hotField(frame);
}

/**
 * Registers the hot-reload poll function (e.g. Hot_poll) invoked on the main
 * thread at a 250ms cadence inside Frame_run or explicitly via Frame_pollHot.
 * @param frame target Frame
 * @param poll  poll callback returning 0 on success with loaded module count
 */
fn Frame_setHotPoll(Frame *frame, FrameHotPollFn poll)
{
    Frame_setHotPollField(frame, poll);
    frameSyncPollInterval(frame);
}

/**
 * Returns the registered hot-reload poll function.
 * @param frame target Frame
 * @return registered poll callback or nullptr
 */
FrameHotPollFn Frame_hotPoll(const Frame *frame)
{
    return Frame_hotPollField(frame);
}

/**
 * Registers the callback notified when a hot-reload swap lands.
 * @param frame    target Frame
 * @param fn       reload notification callback
 * @param userdata caller context forwarded to fn
 */
fn Frame_onHotReload(Frame *frame, FrameHotReloadFn fn, any userdata)
{
    Frame_setHotReloadFields(frame, fn, userdata);
}

/**
 * Polls the attached hot-reload tool seam once on the calling thread.
 * When a swap lands (poll returns 0 and loaded > 0), invokes the reload
 * callback and invalidates the Frame so the updated UI repaints immediately.
 * @param frame target Frame
 * @return true when at least one reloaded module landed, false otherwise
 */
bool Frame_pollHot(Frame *frame)
{
    if (!frame)
        return false;

    any hot = Frame_hotField(frame);
    FrameHotPollFn poll = Frame_hotPollField(frame);
    if (!hot || !poll)
        return false;

    u32 loaded = 0u;
    i32 rc = poll(hot, &loaded);
    if (rc != 0 || loaded == 0u)
        return false;

    FrameHotReloadFn cb = Frame_onHotReloadCbField(frame);
    if (cb)
        cb(frame, loaded, Frame_onHotReloadUdField(frame));

    Frame_invalidate(frame);
    return true;
}

bool Frame_copySelection(Frame *frame) {
    if (!frame)
        return false;

    Panel *scope = Frame_selectScopeField(frame);
    if (scope && DarlingClipboard_copyPanelSelection(scope))
        return true;

    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = n - 1; i >= 0; i--) {
        if (DarlingClipboard_copyPanelSelection(panels[i]))
            return true;
    }
    return false;
}

bool Frame_selectAllInScope(Frame *frame) {
    if (!frame)
        return false;

    bool any = false;
    Panel *scope = Frame_selectScopeField(frame);
    if (scope) {
        any = DarlingClipboard_selectAllInPanel(scope);
    } else {
        i32 n = Frame_panelCountField(frame);
        Panel **panels = Frame_panelsField(frame);
        for (i32 i = 0; i < n; i++) {
            if (DarlingClipboard_selectAllInPanel(panels[i]))
                any = true;
        }
    }
    if (any)
        Frame_invalidate(frame);

    return any;
}

static Panel *frameValidatedFocus(Frame *frame)
{
    if (!frame)
        return nullptr;

    Panel *foc = Frame_focusedField(frame);
    if (!foc)
        return nullptr;

    Panel *roots[FRAME_MAX_HIT_NODES];
    i32 count = 0;
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n && count < FRAME_MAX_HIT_NODES - 1; i++) {
        roots[count] = panels[i];
        count = count + 1;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u && count < FRAME_MAX_HIT_NODES) {
        roots[count] = OverlayRoot_panel(ov);
        count = count + 1;
    }

    if (!Focus_isLiveTarget(roots, count, foc)) {
        Frame_setFocusedField(frame, nullptr);
        return nullptr;
    }
    return foc;
}

Panel *Frame_focused(const Frame *frame)
{
    return frameValidatedFocus((Frame*) frame);
}

fn Frame_setFocus(Frame *frame, Panel *panel)
{
    if (!frame)
        return;

    Panel *prev = frameValidatedFocus(frame);
    if (prev == panel)
        return;

    if (prev) {
        Panel_setFocused(prev, false);
        Panel_dispatchFocus(prev, false);
    }

    Frame_setFocusedField(frame, panel);
    if (panel) {
        Panel_setFocused(panel, true);
        Panel_dispatchFocus(panel, true);
    }
    Frame_invalidate(frame);
}

bool Frame_focusNext(Frame *frame, bool reverse)
{
    if (!frame)
        return false;

    OverlayRoot *ov = Frame_overlayField(frame);
    Panel *roots[FRAME_MAX_HIT_NODES];
    i32 count = 0;
    if (ov && OverlayRoot_count(ov) > 0u && OverlayRoot_hasModal(ov)) {
        roots[0] = OverlayRoot_panel(ov);
        count = 1;
    } else {
        i32 n = Frame_panelCountField(frame);
        Panel **panels = Frame_panelsField(frame);
        for (i32 i = 0; i < n && count < FRAME_MAX_HIT_NODES - 1; i++) {
            roots[count] = panels[i];
            count = count + 1;
        }
        if (ov && OverlayRoot_count(ov) > 0u && count < FRAME_MAX_HIT_NODES) {
            roots[count] = OverlayRoot_panel(ov);
            count = count + 1;
        }
    }

    Panel *next = Focus_findNext(roots, count, frameValidatedFocus(frame), reverse);
    if (!next)
        return false;

    Frame_setFocus(frame, next);
    return true;
}

bool Frame_handleRightClick(Frame *frame, f32 x, f32 y)
{
    if (!frame || Frame_hasModalDialog(frame))
        return false;

    Rect root = Frame_root(frame);
    frameResolveAllLayouts(frame, root.width, root.height);
    if (x < 0.0f || y < 0.0f || x >= root.width || y >= root.height)
        return false;

    HitNode nodes[FRAME_MAX_HIT_NODES];
    Panel *panelMap[FRAME_MAX_HIT_NODES];
    i32 nodeCount = 0;
    Hit hit;
    memset(&hit, 0, sizeof(Hit));

    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u) {
        frameCollectHitNodes(OverlayRoot_panel(ov), -1, 0, nodes, panelMap, &nodeCount);
        if (Hit_resolve(nodes, nodeCount, x, y, &hit) && hit.index >= 0 && hit.index < nodeCount) {
            Panel *cur = panelMap[hit.index];
            while (cur) {
                if (Panel_dispatchContextMenu(cur, x, y)) {
                    Frame_invalidate(frame);
                    return true;
                }
                cur = Panel_parent(cur);
            }
        }
        if (OverlayRoot_hasModal(ov))
            return false;
    }

    nodeCount = 0;
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++)
        frameCollectHitNodes(panels[i], -1, i, nodes, panelMap, &nodeCount);

    if (Hit_resolve(nodes, nodeCount, x, y, &hit) && hit.index >= 0 && hit.index < nodeCount) {
        Panel *cur = panelMap[hit.index];
        while (cur) {
            if (Panel_dispatchContextMenu(cur, x, y)) {
                Frame_invalidate(frame);
                return true;
            }
            cur = Panel_parent(cur);
        }
    }

    return false;
}

bool Frame_handleKey(Frame *frame, i32 keyCode, u32 modifiers, bool isRepeat)
{
    if (!frame || Frame_hasModalDialog(frame))
        return false;

    if (!isRepeat && keyCode == KEY_W &&
        (modifiers & (PANEL_KEY_MOD_CMD | PANEL_KEY_MOD_CTRL)) != 0u &&
        (modifiers & PANEL_KEY_MOD_SHIFT) != 0u) {
        Frame_setWireframe(frame, !Frame_wireframeField(frame));
        return true;
    }

    OverlayRoot *ov = Frame_overlayField(frame);
    if (keyCode == KEY_ESCAPE && ov && OverlayRoot_count(ov) > 0u) {
        OverlayRoot_dismissTop(ov);
        Frame_invalidate(frame);
        return true;
    }

    Panel *foc = frameValidatedFocus(frame);
    if (foc && Panel_dispatchKey(foc, keyCode, modifiers, isRepeat)) {
        Frame_invalidate(frame);
        return true;
    }

    if (keyCode == KEY_TAB)
        return Frame_focusNext(frame, (modifiers & PANEL_KEY_MOD_SHIFT) != 0u);

    if ((modifiers & (PANEL_KEY_MOD_CMD | PANEL_KEY_MOD_CTRL)) != 0u) {
        if (keyCode == KEY_C)
            return Frame_copySelection(frame);
        if (keyCode == KEY_A)
            return Frame_selectAllInScope(frame);
        if (keyCode == KEY_V) {
            FramePasteFn cb = Frame_onPasteCbField(frame);
            if (cb) {
                utf8 buf[4096];
                bytes len = DarlingClipboard_getText(buf, sizeof(buf));
                if (len > 0u) {
                    cb(frame, (string) buf, Frame_onPasteUdField(frame));
                    Frame_invalidate(frame);
                    return true;
                }
            }
        }
    }

    return false;
}

bool Frame_handleChar(Frame *frame, u32 codepoint)
{
    if (!frame || Frame_hasModalDialog(frame))
        return false;

    Panel *foc = frameValidatedFocus(frame);
    if (!foc)
        return false;

    if (Panel_dispatchChar(foc, codepoint)) {
        Frame_invalidate(frame);
        return true;
    }
    return false;
}

bool Frame_addKeyEvent(Frame *frame, i32 keyCode, KeyEventFn cb, any userdata)
{
    if (!frame || !cb)
        return false;

    return Key_addEvent(keyCode, cb, userdata);
}

bool Frame_removeKeyEvent(Frame *frame, i32 keyCode, KeyEventFn cb, any userdata)
{
    if (!frame || !cb)
        return false;

    return Key_removeEvent(keyCode, cb, userdata);
}

bool Frame_addKeyLiveEvent(Frame *frame, i32 keyCode, KeyLiveEventFn cb, any userdata)
{
    if (!frame || !cb)
        return false;

    bool ok = Key_addLiveEvent(keyCode, cb, userdata);
#if defined(VEX_PLATFORM_APPLE)
    if (ok)
        macOSWindow_syncLiveKeyHid();
#endif
    return ok;
}

bool Frame_removeKeyLiveEvent(Frame *frame, i32 keyCode, KeyLiveEventFn cb, any userdata)
{
    if (!frame || !cb)
        return false;

    bool ok = Key_removeLiveEvent(keyCode, cb, userdata);
#if defined(VEX_PLATFORM_APPLE)
    if (ok)
        macOSWindow_syncLiveKeyHid();
#endif
    return ok;
}

KeyLiveState Frame_keyLiveState(const Frame *frame, i32 keyCode)
{
    KeyLiveState empty;
    memset(&empty, 0, sizeof(KeyLiveState));
    if (!frame)
        return empty;

    return Key_liveState(keyCode);
}

bool Frame_openChildWindow(Frame *child, Frame *parent, bool modal)
{
    if(!child || !parent || child == parent)
        return false;

    Frame_setChildModalField(child, modal);
    Frame_setParentFrameField(child, parent);
    if(!Frame_registerChildFrame(parent, child))
    {
        Frame_setParentFrameField(child, nullptr);
        return false;
    }

#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *pWin = Frame_platformWindowField(parent);
    MacOSWindow *cWin = Frame_platformWindowField(child);
    if(pWin && cWin)
    {
        macOSWindow_attachChild(pWin, cWin);
        macOSWindow_setVisible(cWin, true);
        macOSWindow_focus(cWin);
    }
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setVisible(Frame_platformWindowField(child), true);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setVisible(Frame_platformWindowField(child), true);
#endif

    (discard) Frame_render(child);

    return true;
}

fn Frame_closeChildWindow(Frame *child, Frame *parent)
{
    if(!child)
        return;

    if(parent)
        Frame_unregisterChildFrame(parent, child);

    Frame_setParentFrameField(child, nullptr);

#if defined(VEX_PLATFORM_APPLE)
    MacOSWindow *pWin = parent ? Frame_platformWindowField(parent) : nullptr;
    MacOSWindow *cWin = Frame_platformWindowField(child);
    if(pWin && cWin)
        macOSWindow_detachChild(pWin, cWin);

    if(cWin)
        macOSWindow_setVisible(cWin, false);
#elif defined(VEX_PLATFORM_WINDOWS)
    win32Window_setVisible(Frame_platformWindowField(child), false);
#elif defined(VEX_PLATFORM_LINUX)
    waylandWindow_setVisible(Frame_platformWindowField(child), false);
#endif
}

static bool frameTickAndPaint(Frame *frame, f32 dtSeconds)
{
    if(!frame)
        return false;

    if(Frame_hotField(frame) != nullptr && Frame_hotPollField(frame) != nullptr)
    {
        u64 nowUs = NanoTime_now() / 1000ULL;
        u64 lastHotUs = Frame_lastHotPollUsField(frame);
        if(lastHotUs == 0u || (nowUs >= lastHotUs && (nowUs - lastHotUs) >= FRAME_HOT_POLL_INTERVAL_US))
        {
            Frame_setLastHotPollUsField(frame, nowUs);
            (discard) Frame_pollHot(frame);
        }
    }

    bool anim = Frame_step(frame, dtSeconds);
    if(RCell_epoch() != Frame_lastReactiveEpochField(frame))
        Frame_invalidate(frame);

    bool immCont = Frame_immediateCbField(frame) != nullptr && Frame_immediateContinuousField(frame);
    if(immCont)
        Frame_setDirtyField(frame, true);

    bool hidden = Frame_occludedField(frame) || Frame_minimizedField(frame);
    bool needsDraw = Frame_dirtyField(frame) || CompositeSurface_needsComposite(Frame_compositeSurface(frame));
    if(needsDraw && !hidden && !frameWinShouldClose(frame))
        (discard) Frame_render(frame);

    return anim || immCont;
}

bool Frame_run(Frame *frame)
{
    if(!frame || !Frame_platformWindowField(frame))
        return false;

    Clock *clk = Frame_clockPtr(frame);
    Clock_reset(clk);
    u64 startMs = Clock_virtualTimeMillis(clk);
    Frame_setLastTickMs(frame, startMs);
    Frame_setLastPresentMs(frame, startMs);
    frameSyncPollInterval(frame);

    Frame_setVisible(frame, true);
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_focus(Frame_platformWindowField(frame));
#endif
    (discard) Frame_render(frame);

    u64 prevNs = NanoTime_now();
    Frame_setLastStepNsField(frame, prevNs);
    bool continuous = frameTickAndPaint(frame, 0.0f);

    while(!frameWinShouldClose(frame))
    {
        i32 pollMs = Frame_pollIntervalMsField(frame);
        bool wokeFromIdle = false;
        if(continuous)
        {
            frameWinPump(8000000ULL);
        }
        else if(pollMs > 0)
        {
            frameWinPump((u64) pollMs * 1000000ULL);
            wokeFromIdle = true;
        }
        else
        {
            frameWinWaitEvents();
            wokeFromIdle = true;
        }

        if(frameWinShouldClose(frame))
            break;

        u64 nowNs = NanoTime_now();
        u64 lastNs = Frame_lastStepNsField(frame);
        if(lastNs > prevNs)
            prevNs = lastNs;

        f32 dt = nowNs > prevNs ? (f32) (nowNs - prevNs) / 1e9f : 0.0f;
        if(wokeFromIdle && dt > 0.008333f)
            dt = 0.008333f;
        else if(dt > 0.1f)
            dt = 0.1f;

        prevNs = nowNs;
        Frame_setLastStepNsField(frame, nowNs);
        Clock_tick(clk);
        Frame_setLastTickMs(frame, Clock_virtualTimeMillis(clk));

        continuous = frameTickAndPaint(frame, dt);

        u32 childCount = Frame_childFrameCountField(frame);
        for(u32 i = 0u; i < childCount; i++)
        {
            Frame *child = Frame_childFrameAt(frame, i);
            if(child && Frame_isVisible(child))
            {
                if(frameTickAndPaint(child, dt))
                    continuous = true;
            }
        }
    }

    return true;
}
