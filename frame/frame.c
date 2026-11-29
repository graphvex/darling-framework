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
#include "input/mouse.h"
#include "vexspoke/time/nanotime.h"

#include <math.h>
#include <string.h>

#define FRAME_DEFAULT_POOL_BYTES (1024u * 1024u)
#define FRAME_MAX_HIT_NODES      2048
#define FRAME_MAX_PRESENT_MISSES 60u
#define FRAME_DEMAND_INTERVAL_US   8333ULL
#define FRAME_HOT_POLL_INTERVAL_US 250000ULL
#define FRAME_MAX_SELECT_LABELS    128u

_Static_assert(offsetof(Frame, base) == 0, "Frame must inherit CompositeSurface at offset 0");

;;INHERITS(CompositeSurface)
;;DEFINITION
/**
 * Top-level darling window frame inheriting CompositeSurface at offset 0.
 * Owns the native Window, GPU ImagePool and arenas, Graphics context, Panel
 * tree, Hit_resolve pointer dispatch, and screen presentation via Surface_present.
 */

;;OVERVIEW
/**
 * CLASS: Frame (frame/frame.c)
 * Constructors: Frame_0/1/3 + Frame(...) dispatch.
 * Manages root layout resolution, pointer hover/press/drag routing, physical
 * vs logical scaling, CompositeSurface painting, and Frame_present / Frame_run.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static string Frame_titleField(const Frame *f)
{
    return f ? (*f).title : "darling";
}
;;SETTER
static fn Frame_setTitleField(Frame *f, string v)
{
    if (f)
        (*f).title = v;
}
;;GETTER
static i32 Frame_initW(const Frame *f)
{
    return f ? (*f).initWidth : 800;
}
;;GETTER
static i32 Frame_initH(const Frame *f)
{
    return f ? (*f).initHeight : 600;
}
;;SETTER
static fn Frame_setInitSize(Frame *f, i32 w, i32 h) {
    if (f) {
        (*f).initWidth = w;
        (*f).initHeight = h;
    }
}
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
;;GETTER
static Window *Frame_windowField(const Frame *f)
{
    return f ? (*f).window : nullptr;
}
;;SETTER
static fn Frame_setWindowField(Frame *f, Window *v)
{
    if (f)
        (*f).window = v;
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
static bool Frame_lastRightMouseDown(const Frame *f)
{
    return f ? (*f).lastRightMouseDown : false;
}
;;SETTER
static fn Frame_setLastRightMouseDown(Frame *f, bool down)
{
    if (f)
        (*f).lastRightMouseDown = down;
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
static u32 Frame_lastW(const Frame *f)
{
    return f ? (*f).lastW : 0u;
}
;;GETTER
static u32 Frame_lastH(const Frame *f)
{
    return f ? (*f).lastH : 0u;
}
;;GETTER
static u32 Frame_surfaceW(const Frame *f)
{
    return f ? (*f).surfaceW : 0u;
}
;;GETTER
static u32 Frame_surfaceH(const Frame *f)
{
    return f ? (*f).surfaceH : 0u;
}
;;SETTER
static fn Frame_setSurfaceSize(Frame *f, u32 w, u32 h) {
    if (!f)
        return;
    (*f).surfaceW = w;
    (*f).surfaceH = h;
}
;;SETTER
static fn Frame_setLastSizeState(Frame *f, u32 w, u32 h, bool live) {
    if (!f)
        return;

    (*f).lastW = w;
    (*f).lastH = h;
    (*f).wasLiveResizing = live;
}
;;GETTER
static bool Frame_wasLiveResizing(const Frame *f)
{
    if (!f)
        return false;

    return (*f).wasLiveResizing;
}

;;GETTER
static bool Frame_scalingAgnosticField(const Frame *f)
{
    return f ? (*f).scalingAgnostic : true;
}
;;SETTER
static fn Frame_setScalingAgnosticField(Frame *f, bool v)
{
    if (f)
        (*f).scalingAgnostic = v;
}
;;GETTER
static f32 Frame_customScaleField(const Frame *f)
{
    return f ? (*f).customScale : 0.0f;
}
;;SETTER
static fn Frame_setCustomScaleField(Frame *f, f32 v)
{
    if (f)
        (*f).customScale = v;
}
;;GETTER
static Clock *Frame_clockPtr(Frame *f)
{
    return f ? &(*f).clock : nullptr;
}
;;SETTER
static fn Frame_setClockField(Frame *f, Clock c)
{
    if (f)
        (*f).clock = c;
}
;;GETTER
static u64 Frame_lastTickMs(const Frame *f)
{
    return f ? (*f).lastTickMs : 0u;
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
;;GETTER
static MouseHandler *Frame_childScrollHandlerPtr(Frame *f)
{
    return f ? &(*f).childScrollHandler : nullptr;
}
;;GETTER
static KeyHandler *Frame_childKeyHandlerPtr(Frame *f)
{
    return f ? &(*f).childKeyHandler : nullptr;
}
;;SETTER
static fn Frame_initChildHandlers(Frame *f, MouseHandler sh, KeyHandler kh)
{
    if (!f)
        return;
    (*f).childScrollHandler = sh;
    (*f).childKeyHandler = kh;
}

bool Frame_initInPlace(Frame *f, string title, i32 widthPx, i32 heightPx)
{
    if (!f)
        return false;

    memset(f, 0, sizeof(Frame));
    i32 w = widthPx > 0 ? widthPx : 800;
    i32 h = heightPx > 0 ? heightPx : 600;
    ImagePool *pool = ImagePool(FRAME_DEFAULT_POOL_BYTES);
    ImageArena *assetArena = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    ImageArena *frameArena0 = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    ImageArena *frameArena1 = pool ? ImageArena(pool, IMAGE_MEMORY_SHARED, 0u) : nullptr;
    Graphics *g = pool ? Graphics(pool) : nullptr;
    if (!pool || !assetArena || !frameArena0 || !frameArena1 || !g) {
        Graphics_destroy(g);
        ImageArena_destroy(frameArena1);
        ImageArena_destroy(frameArena0);
        ImageArena_destroy(assetArena);
        ImagePool_destroy(pool);
        return false;
    }

    if (!CompositeSurface_initInPlace(Frame_compositeSurface(f), g, assetArena, nullptr,
                                      (u32) w, (u32) h, PIXEL_FORMAT_RGBA8_UNORM, 1.0f)) {
        Graphics_destroy(g);
        ImageArena_destroy(frameArena1);
        ImageArena_destroy(frameArena0);
        ImageArena_destroy(assetArena);
        ImagePool_destroy(pool);
        return false;
    }

    Frame_setTitleField(f, title ? title : "darling");
    Frame_setInitSize(f, w, h);
    Frame_setBgField(f, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Frame_setPoolField(f, pool);
    Frame_setAssetArenaField(f, assetArena);
    Frame_setFrameArenaAt(f, 0u, frameArena0);
    Frame_setFrameArenaAt(f, 1u, frameArena1);
    Frame_setGraphicsField(f, g);
    Frame_setScalingAgnosticField(f, true);
    Frame_setCustomScaleField(f, 0.0f);
    Clock clk = Clock();
    Frame_setClockField(f, clk);
    Frame_setLastTickMs(f, Clock_virtualTimeMillis(Frame_clockPtr(f)));
    Frame_setLastReactiveEpochField(f, RCell_epoch());
    Label_bindFontContext(g, assetArena);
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
    if (!frame)
        return;

    Window *win = Frame_windowField(frame);
    if (win) {
        Window_setResizeRenderHook(win, nullptr, nullptr);
        Surface_detach(Frame_surface(frame));
        Window_destroy(win);
        Frame_setWindowField(frame, nullptr);
    }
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
    return Frame_windowField(frame);
}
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

fn Frame_setTitle(Frame *frame, string title) {
    if (!frame || !title)
        return;
    Frame_setTitleField(frame, title);
    if (Frame_windowField(frame))
        Window_setTitle(Frame_windowField(frame), title);
}

fn Frame_setBackground(Frame *frame, u32 rgba) {
    if (!frame)
        return;
    Frame_setBgField(frame, rgba);
    Frame_invalidate(frame);
}

u32 Frame_background(const Frame *frame)
{
    return Frame_bgField(frame);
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
f32 Frame_scale(const Frame *frame) {
    if (!frame)
        return 1.0f;
    f32 custom = Frame_customScaleField(frame);
    if (custom > 0.0f)
        return custom;
    Window *win = Frame_windowField(frame);
    if (!win)
        return 1.0f;
    f32 s = Frame_scalingAgnosticField(frame)
        ? Window_getPhysicalScale(win)
        : Window_getScale(win);
    return s > 0.0f ? s : 1.0f;
}

/**
 * Applies the frame's requested size to its native Window using Frame_scale so
 * that in scale-agnostic mode the window occupies exact physical monitor pixels.
 * @param frame target frame
 */
static fn frameApplyWindowScaleSize(Frame *frame) {
    if (!frame)
        return;
    Window *win = Frame_windowField(frame);
    if (!win)
        return;
    f32 s = Frame_scale(frame);
    i32 pxW = (i32) ((f32) Frame_initW(frame) * s + 0.5f);
    i32 pxH = (i32) ((f32) Frame_initH(frame) * s + 0.5f);
    Window_setSize(win, pxW > 1 ? pxW : 1, pxH > 1 ? pxH : 1);
}

/**
 * Sets the frame size in physical monitor pixels (when scale-agnostic) or
 * OS-scaled logical units (when OS scaling is active) and resizes the live
 * window if already open.
 * @param frame    target frame
 * @param widthPx  desired width in Frame units (physical pixels when scale-agnostic)
 * @param heightPx desired height in Frame units (physical pixels when scale-agnostic)
 */
static bool frameRenderWindowIfNeeded(Frame *frame, bool force, bool syncPresent);

fn Frame_setSize(Frame *frame, i32 widthPx, i32 heightPx) {
    if (!frame || widthPx <= 0 || heightPx <= 0)
        return;
    Frame_setInitSize(frame, widthPx, heightPx);
    frameApplyWindowScaleSize(frame);
    Frame_setLastSizeState(frame, 0u, 0u, false);
    Frame_invalidate(frame);
    if (Frame_windowField(frame))
        (discard) frameRenderWindowIfNeeded(frame, true, true);
}

/**
 * Enables or disables monitor-physical scale-agnostic sizing.
 * When true, Frame_setSize(frame, 1280, 720) maps directly to 1280x720 true
 * physical pixels on the display regardless of macOS More Space / Larger Text.
 * @param frame    target frame
 * @param agnostic true for physical monitor pixels, false for OS display scaling
 */
fn Frame_setScaleAgnostic(Frame *frame, bool agnostic) {
    if (!frame)
        return;
    bool prev = Frame_scalingAgnosticField(frame);
    Frame_setScalingAgnosticField(frame, agnostic);
    if (prev != agnostic) {
        frameApplyWindowScaleSize(frame);
        Frame_setLastSizeState(frame, 0u, 0u, false);
        Frame_invalidate(frame);
    }
}

/**
 * Returns whether the frame is currently in physical-pixel scale-agnostic mode.
 * @param frame target frame
 * @return true if scale-agnostic, false if following OS scaling
 */
bool Frame_isScaleAgnostic(const Frame *frame) {
    return Frame_scalingAgnosticField(frame);
}

/**
 * Alias for Frame_setScaleAgnostic retained for existing callers.
 * @param frame    target frame
 * @param agnostic true for physical monitor pixels, false for OS display scaling
 */
fn Frame_setScalingAgnostic(Frame *frame, bool agnostic) {
    Frame_setScaleAgnostic(frame, agnostic);
}

/**
 * Alias for Frame_isScaleAgnostic retained for existing callers.
 * @param frame target frame
 * @return true if scale-agnostic, false if following OS scaling
 */
bool Frame_isScalingAgnostic(const Frame *frame) {
    return Frame_isScaleAgnostic(frame);
}

fn Frame_setScale(Frame *frame, f32 scale) {
    if (!frame)
        return;
    f32 next = scale > 0.0f ? scale : 0.0f;
    if (Frame_customScaleField(frame) != next) {
        Frame_setCustomScaleField(frame, next);
        frameApplyWindowScaleSize(frame);
        Frame_setLastSizeState(frame, 0u, 0u, false);
        Frame_invalidate(frame);
    }
}

static fn frameActiveSurfaceSize(const Frame *frame, u32 *outW, u32 *outH) {
    *outW = 0u;
    *outH = 0u;
    Window *win = Frame_windowField(frame);
    if (!win)
        return;
    i32 rw = Window_width(win);
    i32 rh = Window_height(win);
    if (rw > 0 && rh > 0) {
        *outW = (u32) rw;
        *outH = (u32) rh;
    }
}

Rect Frame_root(const Frame *frame) {
    if (!frame)
        return Rect_0();
    f32 s = Frame_scale(frame);
    u32 sw = 0u;
    u32 sh = 0u;
    frameActiveSurfaceSize(frame, &sw, &sh);
    if (sw > 0u && sh > 0u)
        return Rect_4(0.0f, 0.0f, (f32) sw / s, (f32) sh / s);
    u32 lw = Frame_lastW(frame);
    u32 lh = Frame_lastH(frame);
    if (lw > 0u && lh > 0u)
        return Rect_4(0.0f, 0.0f, (f32) lw / s, (f32) lh / s);
    return Rect_4(0.0f, 0.0f, (f32) Frame_initW(frame), (f32) Frame_initH(frame));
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

fn Frame_invalidate(Frame *frame) {
    if (frame)
        CompositeSurface_markDirty(Frame_compositeSurface(frame));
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

/**
 * Synchronizes all reactive-bound Labels across the Frame's panel tree and
 * overlay whenever the global atomic RCell_epoch() has advanced.
 * @param frame target Frame
 * @return true if any reactive Label updated and invalidated the Frame
 */
bool Frame_syncReactives(Frame *frame)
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

    if (changed)
        Frame_invalidate(frame);

    return changed;
}

/**
 * Advances all Panel_onTick callbacks (such as ScrollPanel inertia and stretch
 * spring-back) and reactive label sync across the frame's panel tree by dtSeconds.
 * @param frame     target Frame
 * @param dtSeconds elapsed clock seconds (> 0)
 * @return true if any panel animated or immediate continuous pass demanded redraw
 */
bool Frame_step(Frame *frame, f32 dtSeconds) {
    if (!frame || !isfinite(dtSeconds) || dtSeconds <= 0.0f)
        return false;

    Frame_setLastStepDtField(frame, dtSeconds);
    bool active = Frame_syncReactives(frame);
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
    if (active)
        Frame_invalidate(frame);
    return active;
}

bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage) {
    if (!frame || !outImage || width == 0u || height == 0u)
        return false;

    (discard) Frame_syncReactives(frame);
    f32 s = Frame_scale(frame);
    frameResolveAllLayouts(frame, (f32) width / s, (f32) height / s);

    CompositeSurface *cs = Frame_compositeSurface(frame);
    Graphics *g = Frame_graphicsField(frame);
    ImageArena *assetArena = Frame_assetArenaField(frame);
    Frame_rotateFrameArena(frame);
    ImageArena *arena = Frame_frameArenaField(frame);
    ImageArena_reset(arena);

    GraphicsImage board = GraphicsImage();
    if (!CompositeSurface_beginOffscreen(cs, arena, width, height, Frame_bgField(frame), &board))
        return false;

    Image *boardImg = GraphicsImage_image(&board);
    Rect noClip = Rect_0();
    RectBatch *batch = Frame_batchField(frame);
    TextBatch *textBatch = Frame_textBatchField(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(panels[i], batch, textBatch, g, assetArena, arena, boardImg, noClip, s))
            return false;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u) {
        if (!Panel_renderScaled(OverlayRoot_panel(ov), batch, textBatch, g, assetArena, arena, boardImg, noClip, s))
            return false;
    }

    Panel *focused = Frame_focused(frame);
    if (focused && Panel_isFocused(focused)) {
        RectBatch_reset(batch);
        if (FocusRing_draw(focused, batch, s, 0u) && RectBatch_count(batch) > 0u) {
            if (!RectBatch_render(batch, g, arena, boardImg))
                return false;
        }
    }

    if (Frame_wireframeField(frame)) {
        for (i32 i = 0; i < n; i++) {
            if (!Panel_renderWireframeScaled(panels[i], batch, g, assetArena, arena, boardImg, noClip, s))
                return false;
        }
        if (ov && OverlayRoot_count(ov) > 0u) {
            if (!Panel_renderWireframeScaled(OverlayRoot_panel(ov), batch, g, assetArena, arena, boardImg, noClip, s))
                return false;
        }
    }

    FrameImmediateFn immCb = Frame_immediateCbField(frame);
    if (immCb) {
        immCb(frame, batch, textBatch, boardImg, s, Frame_lastStepDtField(frame), Frame_immediateUdField(frame));
    }

    if (!Graphics_submit(g))
        return false;
    *outImage = board;
    return true;
}

bool Frame_present(Frame *frame, bool sync)
{
    if (!frame)
        return false;

    return Surface_present(Frame_surface(frame), sync);
}

static fn frameEnsureSurfaceBounds(Frame *frame, Window *win, u32 w, u32 h,
                                   u32 *outSurfW, u32 *outSurfH) {
    u32 sw = Frame_surfaceW(frame);
    u32 sh = Frame_surfaceH(frame);
    if (sw == 0u || sh == 0u) {
        i32 nw = 0;
        i32 nh = 0;
        Window_getNativePixels(win, &nw, &nh);
        f32 ps = Window_getPhysicalScale(win);
        f32 mult = ps > 1.0f ? ps : 1.0f;
        if (nw > 0 && nh > 0) {
            sw = (u32) ((f32) nw * mult + 0.5f);
            sh = (u32) ((f32) nh * mult + 0.5f);
        }
    }
    if (w > sw)
        sw = w;

    if (h > sh)
        sh = h;

    Frame_setSurfaceSize(frame, sw, sh);
    *outSurfW = sw;
    *outSurfH = sh;
}

static bool frameRenderDirect(Frame *frame, Window *win, u32 w, u32 h, bool sync) {
    (discard) Frame_syncReactives(frame);
    f32 s = Frame_scale(frame);
    frameResolveAllLayouts(frame, (f32) w / s, (f32) h / s);

    CompositeSurface *cs = Frame_compositeSurface(frame);
    Graphics *g = Frame_graphicsField(frame);
    ImageArena *assetArena = Frame_assetArenaField(frame);
    Frame_rotateFrameArena(frame);
    ImageArena *arena = Frame_frameArenaField(frame);
    ImageArena_reset(arena);

    u32 surfW = w;
    u32 surfH = h;
    frameEnsureSurfaceBounds(frame, win, w, h, &surfW, &surfH);
    if (!CompositeSurface_beginFrame(cs, arena, w, h, surfW, surfH, Frame_bgField(frame)))
        return false;

    Image *board = Frame_image(frame);
    Rect noClip = Rect_0();
    RectBatch *batch = Frame_batchField(frame);
    TextBatch *textBatch = Frame_textBatchField(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(panels[i], batch, textBatch, g, assetArena, arena, board, noClip, s))
            return false;
    }
    OverlayRoot *ov = Frame_overlayField(frame);
    if (ov && OverlayRoot_count(ov) > 0u) {
        if (!Panel_renderScaled(OverlayRoot_panel(ov), batch, textBatch, g, assetArena, arena, board, noClip, s))
            return false;
    }

    Panel *focused = Frame_focused(frame);
    if (focused && Panel_isFocused(focused)) {
        RectBatch_reset(batch);
        if (FocusRing_draw(focused, batch, s, 0u) && RectBatch_count(batch) > 0u) {
            if (!RectBatch_render(batch, g, arena, board))
                return false;
        }
    }

    if (Frame_wireframeField(frame)) {
        for (i32 i = 0; i < n; i++) {
            if (!Panel_renderWireframeScaled(panels[i], batch, g, assetArena, arena, board, noClip, s))
                return false;
        }
        if (ov && OverlayRoot_count(ov) > 0u) {
            if (!Panel_renderWireframeScaled(OverlayRoot_panel(ov), batch, g, assetArena, arena, board, noClip, s))
                return false;
        }
    }

    FrameImmediateFn immCb = Frame_immediateCbField(frame);
    if (immCb) {
        immCb(frame, batch, textBatch, board, s, Frame_lastStepDtField(frame), Frame_immediateUdField(frame));
    }

    return Frame_present(frame, sync);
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

static bool frameRenderWindowIfNeeded(Frame *frame, bool force, bool syncPresent) {
    Window *win = Frame_windowField(frame);
    if (!win)
        return false;

    u32 w = 0u;
    u32 h = 0u;
    frameActiveSurfaceSize(frame, &w, &h);
    if (w == 0u || h == 0u)
        return true;

    bool live = Window_isLiveResizing(win);
    bool resized = (w != Frame_lastW(frame)) || (h != Frame_lastH(frame));
    bool resizeEnded = !live && Frame_wasLiveResizing(frame);
    bool dirty = CompositeSurface_needsComposite(Frame_compositeSurface(frame));
    if (!force && !resized && !resizeEnded && !dirty) {
        Frame_setLastSizeState(frame, w, h, live);
        return true;
    }

    bool useSync = syncPresent || live || resized;
    Graphics *g = Frame_graphicsField(frame);
    bool presented = false;
    if (Graphics_supportsDirectSurface(g) && !frameNeedsOffscreen(frame)) {
        presented = frameRenderDirect(frame, win, w, h, useSync);
    } else {
        GraphicsImage board = GraphicsImage();
        if (!Frame_renderInto(frame, w, h, &board))
            return false;

        presented = Surface_presentImage(Frame_surface(frame), GraphicsImage_imageConst(&board), useSync);
    }
    if (!presented)
        return false;

    CompositeSurface_markComposed(Frame_compositeSurface(frame));
    Frame_setLastSizeState(frame, w, h, live);
    return true;
}

bool Frame_render(Frame *frame) {
    return frameRenderWindowIfNeeded(frame, true, false);
}

static fn frameOnWindowResize(any userdata) {
    Frame *frame = (Frame*) userdata;
    if (!frame)
        return;

    Window *win = Frame_windowField(frame);
    if (!win || Window_shouldClose(win))
        return;

    bool live = Window_isLiveResizing(win);

    Clock *clk = Frame_clockPtr(frame);
    Clock_tick(clk);
    u64 nowMs = Clock_virtualTimeMillis(clk);
    u64 prevMs = Frame_lastTickMs(frame);
    Frame_setLastTickMs(frame, nowMs);
    f32 dt = nowMs > prevMs ? (f32) (nowMs - prevMs) * 0.001f : 0.0f;
    if (dt > 0.1f)
        dt = 0.1f;

    (discard) Frame_step(frame, dt > 0.0f ? dt : 0.0001f);

    bool forceFinal = !live && Frame_wasLiveResizing(frame);
    if (frameRenderWindowIfNeeded(frame, forceFinal, live || forceFinal))
        Frame_setLastPresentMs(frame, nowMs);
}

static fn frameOnOcclusionChanged(any self, [[maybe_unused]] Window *win, bool visible)
{
    Frame *frame = (Frame*) self;
    if (!frame)
        return;

    if (visible)
        Frame_invalidate(frame);
}

/**
 * MouseHandler scroll callback forwarding OS wheel/trackpad deltas into
 * Frame_handleScroll at the current pointer position.
 * @param self owning Frame pointer
 * @param dx   horizontal scroll delta
 * @param dy   vertical scroll delta
 */
static fn frameOnMouseScroll(any self, d64 dx, d64 dy) {
    Frame *frame = (Frame*) self;
    if (!frame)
        return;
    f32 scale = Frame_scale(frame);
    f32 mx = (f32) Mouse_x() / scale;
    f32 my = (f32) Mouse_y() / scale;
    (discard) Frame_handleScroll(frame, mx, my, (f32) dx / scale, (f32) dy / scale);
}

fn Frame_setPasteHandler(Frame *frame, FramePasteFn cb, any userdata)
{
    Frame_setPasteFields(frame, cb, userdata);
}

/**
 * Attaches an opaque hot-reload watcher handle (e.g. hotcwap HotModule) to
 * the Frame without coupling darling to any tool repository.
 * @param frame target Frame
 * @param hot   borrowed opaque hot-reload handle (nullptr disables)
 */
fn Frame_setHot(Frame *frame, any hot)
{
    Frame_setHotField(frame, hot);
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

static u32 frameCurrentKeyModifiers()
{
    u32 mods = 0u;
    if (Key_isDown(KEY_LEFT_SHIFT) || Key_isDown(KEY_RIGHT_SHIFT))
        mods |= PANEL_KEY_MOD_SHIFT;
    if (Key_isDown(KEY_LEFT_CONTROL) || Key_isDown(KEY_RIGHT_CONTROL))
        mods |= PANEL_KEY_MOD_CTRL;
    if (Key_isDown(KEY_LEFT_ALT) || Key_isDown(KEY_RIGHT_ALT))
        mods |= PANEL_KEY_MOD_ALT;
    if (Key_isDown(KEY_LEFT_SUPER) || Key_isDown(KEY_RIGHT_SUPER))
        mods |= PANEL_KEY_MOD_CMD;
    return mods;
}

static fn frameOnKeyDown(any self, i32 keyEvent, u64 exactNanos) {
    (discard) exactNanos;
    Frame *frame = (Frame*) self;
    if (!frame)
        return;

    (discard) Frame_handleKey(frame, Key_code(keyEvent), frameCurrentKeyModifiers(), false);
}

static fn frameOnKeyRepeat(any self, i32 keyEvent, u64 exactNanos) {
    (discard) exactNanos;
    Frame *frame = (Frame*) self;
    if (!frame)
        return;

    (discard) Frame_handleKey(frame, Key_code(keyEvent), frameCurrentKeyModifiers(), true);
}

static fn frameOnCharTyped(any self, u32 codepoint) {
    Frame *frame = (Frame*) self;
    if (!frame)
        return;

    (discard) Frame_handleChar(frame, codepoint);
}

bool Frame_openChildWindow(Frame *child, Frame *parent, bool modal)
{
    if (!child || !parent || child == parent)
        return false;

    Frame_setChildModalField(child, modal);
    if (!Frame_registerChildFrame(parent, child))
        return false;

    Window *pWin = Frame_windowField(parent);
    if (!pWin)
        return true;

    Window *cWin = Frame_windowField(child);
    if (!cWin) {
        cWin = Window(Frame_titleField(child), Frame_initW(child), Frame_initH(child));
        if (!cWin) {
            Frame_unregisterChildFrame(parent, child);
            return false;
        }
        Frame_setWindowField(child, cWin);
        frameApplyWindowScaleSize(child);
        Window_center(cWin);
        Surface_attach(Frame_surface(child), Window_contentView(cWin));
        Frame_setLastSizeState(child, 0u, 0u, false);
        Window_setResizeRenderHook(cWin, frameOnWindowResize, child);
        WindowEvent *lc = Window_getLifecycle(cWin);
        if (lc) {
            WindowEvent_setSelf(lc, child);
            WindowEvent_setOnOcclusionChanged(lc, frameOnOcclusionChanged);
        }
        MouseHandler sh;
        memset(&sh, 0, sizeof(MouseHandler));
        sh.self = child;
        sh.onMouseScroll = frameOnMouseScroll;
        KeyHandler kh;
        memset(&kh, 0, sizeof(KeyHandler));
        kh.self = child;
        kh.onKeyDown = frameOnKeyDown;
        kh.onKeyRepeat = frameOnKeyRepeat;
        kh.onCharTyped = frameOnCharTyped;
        Frame_initChildHandlers(child, sh, kh);
        Window_addMouseAdapter(cWin, Frame_childScrollHandlerPtr(child));
        Window_addKeyAdapter(cWin, Frame_childKeyHandlerPtr(child));
    }

    Window_attachChild(pWin, cWin);
    if (modal)
        Window_setKeyEnabled(pWin, false);
    Window_show(cWin);
    (discard) frameRenderWindowIfNeeded(child, true, false);
    return true;
}

fn Frame_closeChildWindow(Frame *child, Frame *parent)
{
    if (!child)
        return;

    Window *cWin = Frame_windowField(child);
    Window *pWin = parent ? Frame_windowField(parent) : nullptr;
    if (parent)
        Frame_unregisterChildFrame(parent, child);

    if (cWin) {
        if (pWin)
            Window_detachChild(pWin, cWin);
        (discard) Window_removeKeyAdapter(cWin, Frame_childKeyHandlerPtr(child));
        (discard) Window_removeMouseAdapter(cWin, Frame_childScrollHandlerPtr(child));
        Window_setResizeRenderHook(cWin, nullptr, nullptr);
        Surface_detach(Frame_surface(child));
        Window_destroy(cWin);
        Frame_setWindowField(child, nullptr);
    }

    if (pWin && parent && !Frame_hasModalDialog(parent))
        Window_setKeyEnabled(pWin, true);
}

bool Frame_run(Frame *frame) {
    if (!frame)
        return false;

    Window *win = Window(Frame_titleField(frame), Frame_initW(frame), Frame_initH(frame));
    if (!win)
        return false;

    Frame_setWindowField(frame, win);
    frameApplyWindowScaleSize(frame);
    Window_center(win);
    Surface_attach(Frame_surface(frame), Window_contentView(win));
    Frame_setLastSizeState(frame, 0u, 0u, false);
    Window_setResizeRenderHook(win, frameOnWindowResize, frame);
    WindowEvent *lc = Window_getLifecycle(win);
    if (lc) {
        WindowEvent_setSelf(lc, frame);
        WindowEvent_setOnOcclusionChanged(lc, frameOnOcclusionChanged);
    }

    MouseHandler scrollHandler = { 0 };
    scrollHandler.self = frame;
    scrollHandler.onMouseScroll = frameOnMouseScroll;
    Window_addMouseAdapter(win, &scrollHandler);

    KeyHandler keyHandler;
    memset(&keyHandler, 0, sizeof(KeyHandler));
    keyHandler.self = frame;
    keyHandler.onKeyDown = frameOnKeyDown;
    keyHandler.onKeyRepeat = frameOnKeyRepeat;
    keyHandler.onCharTyped = frameOnCharTyped;
    Window_addKeyAdapter(win, &keyHandler);
    Window_show(win);

    Clock *clk = Frame_clockPtr(frame);
    Clock_reset(clk);
    u64 startMs = Clock_virtualTimeMillis(clk);
    u64 lastTickUs = NanoTime_now() / 1000ULL;
    u64 lastPresentUs = lastTickUs;
    Frame_setLastTickMs(frame, startMs);
    Frame_setLastPresentMs(frame, startMs);
    bool animating = false;
    bool ok = frameRenderWindowIfNeeded(frame, true, false);
    u32 consecutiveMisses = ok ? 0u : 1u;
    while (!Window_shouldClose(win)) {
        Clock_tick(clk);
        u64 loopUs = NanoTime_now() / 1000ULL;
        bool reactiveDirty = RCell_epoch() != Frame_lastReactiveEpochField(frame);
        bool immContinuous = Frame_immediateCbField(frame) != nullptr && Frame_immediateContinuousField(frame);
        bool hasDemand = animating || consecutiveMisses > 0u || reactiveDirty || immContinuous ||
                         CompositeSurface_needsComposite(Frame_compositeSurface(frame));
        bool hasHot = Frame_hotField(frame) != nullptr && Frame_hotPollField(frame) != nullptr;
        i32 waitMs = 0;
        if (hasDemand) {
            u64 sincePresentUs = loopUs >= lastPresentUs
                ? (loopUs - lastPresentUs)
                : FRAME_DEMAND_INTERVAL_US;
            u64 remUs = sincePresentUs < FRAME_DEMAND_INTERVAL_US
                ? (FRAME_DEMAND_INTERVAL_US - sincePresentUs)
                : 1000ULL;
            u64 remMs = (remUs + 999ULL) / 1000ULL;
            waitMs = (i32) (remMs > 0u ? remMs : 1u);
        } else if (hasHot) {
            waitMs = (i32) (FRAME_HOT_POLL_INTERVAL_US / 1000ULL);
        }
        Window_waitEvents(win, waitMs);
        if (Window_shouldClose(win))
            break;
        Window_pollEvents();
        if (Window_shouldClose(win))
            break;
        Window_dispatchEvents(win);
        if (Window_shouldClose(win))
            break;

        if (Window_isFocused(win)) {
            f32 scale = Frame_scale(frame);
            f32 mx = (f32) Mouse_x() / scale;
            f32 my = (f32) Mouse_y() / scale;
            (discard) Frame_handlePointer(frame, mx, my, Mouse_isDown(MOUSE_LEFT));
            bool rDown = Mouse_isDown(MOUSE_RIGHT);
            if (rDown && !Frame_lastRightMouseDown(frame))
                (discard) Frame_handleRightClick(frame, mx, my);
            Frame_setLastRightMouseDown(frame, rDown);
        } else {
            (discard) Frame_handlePointer(frame, -1.0f, -1.0f, false);
            Frame_setLastRightMouseDown(frame, false);
        }
        Clock_tick(clk);
        u64 nowMs = Clock_virtualTimeMillis(clk);
        u64 nowUs = NanoTime_now() / 1000ULL;
        u64 dtUs = nowUs > lastTickUs ? (nowUs - lastTickUs) : 0u;
        lastTickUs = nowUs;
        Frame_setLastTickMs(frame, nowMs);
        f32 dt = (f32) dtUs * 0.000001f;
        if (dt > 0.1f)
            dt = 0.1f;

        if (hasHot) {
            u64 lastHotUs = Frame_lastHotPollUsField(frame);
            if (lastHotUs == 0u || (nowUs >= lastHotUs && (nowUs - lastHotUs) >= FRAME_HOT_POLL_INTERVAL_US)) {
                Frame_setLastHotPollUsField(frame, nowUs);
                (discard) Frame_pollHot(frame);
            }
        }

        bool wasContinuous = animating;
        bool reactiveStep = RCell_epoch() != Frame_lastReactiveEpochField(frame);
        bool immStep = Frame_immediateCbField(frame) != nullptr && Frame_immediateContinuousField(frame);
        bool shouldStep = dtUs > 0u || animating || reactiveStep || immStep ||
                          CompositeSurface_needsComposite(Frame_compositeSurface(frame));
        animating = shouldStep ? Frame_step(frame, dt > 0.0f ? dt : 0.0001f) : false;

        u32 curW = 0u;
        u32 curH = 0u;
        frameActiveSurfaceSize(frame, &curW, &curH);
        bool sizeChanged = (curW != Frame_lastW(frame)) || (curH != Frame_lastH(frame));
        bool dirty = CompositeSurface_needsComposite(Frame_compositeSurface(frame));
        u64 elapsedUs = nowUs >= lastPresentUs
            ? (nowUs - lastPresentUs)
            : FRAME_DEMAND_INTERVAL_US;
        bool discreteWake = !wasContinuous && dirty;
        bool dueForPresent = sizeChanged || discreteWake || (elapsedUs + 500ULL) >= FRAME_DEMAND_INTERVAL_US;
        if (dueForPresent && (sizeChanged || animating || consecutiveMisses > 0u || dirty)) {
            if (frameRenderWindowIfNeeded(frame, false, false)) {
                ok = true;
                consecutiveMisses = 0u;
                lastPresentUs = nowUs;
                Frame_setLastPresentMs(frame, nowMs);
            } else {
                Frame_invalidate(frame);
                consecutiveMisses = consecutiveMisses + 1u;
                if (consecutiveMisses >= FRAME_MAX_PRESENT_MISSES) {
                    ok = false;
                    break;
                }
            }
        }

        for (u32 ci = 0u; ci < Frame_childFrameCountField(frame); ci++) {
            Frame *cf = Frame_childFrameAt(frame, ci);
            if (!cf)
                continue;
            Window *cwin = Frame_windowField(cf);
            if (!cwin || Window_shouldClose(cwin)) {
                FrameChildClosedFn closeCb = Frame_onChildClosedField(cf);
                any closeUd = Frame_onChildClosedUdField(cf);
                if (closeCb)
                    closeCb(cf, closeUd);
                else
                    Frame_closeChildWindow(cf, frame);
                if (ci > 0u)
                    ci = ci - 1u;
                continue;
            }
            Window_dispatchEvents(cwin);
            if (Window_isFocused(cwin)) {
                f32 cs = Frame_scale(cf);
                f32 cmx = (f32) Mouse_x() / cs;
                f32 cmy = (f32) Mouse_y() / cs;
                (discard) Frame_handlePointer(cf, cmx, cmy, Mouse_isDown(MOUSE_LEFT));
                bool crDown = Mouse_isDown(MOUSE_RIGHT);
                if (crDown && !Frame_lastRightMouseDown(cf))
                    (discard) Frame_handleRightClick(cf, cmx, cmy);
                Frame_setLastRightMouseDown(cf, crDown);
            } else {
                (discard) Frame_handlePointer(cf, -1.0f, -1.0f, false);
                Frame_setLastRightMouseDown(cf, false);
            }
            if (dt > 0.0f)
                (discard) Frame_step(cf, dt);
            (discard) frameRenderWindowIfNeeded(cf, false, false);
        }
    }

    (discard) Window_removeKeyAdapter(win, &keyHandler);
    (discard) Window_removeMouseAdapter(win, &scrollHandler);
    Window_setResizeRenderHook(win, nullptr, nullptr);
    Surface_detach(Frame_surface(frame));
    Window_destroy(win);
    Frame_setWindowField(frame, nullptr);
    return ok;
}
