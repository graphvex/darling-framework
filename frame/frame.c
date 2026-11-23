/**
 * frame/frame.c -- darling Frame: owns Window, Panel tree, Hit_resolve input,
 * panel dragging, Frame scaling system, and drives collage for GPU rendering.
 */

#include "vex.h"
#include "frame/frame.h"
#include "event/hit.h"
#include "nio/darling_memory.h"
#include "input/mouse.h"

#include <string.h>

#define FRAME_DEFAULT_POOL_BYTES (128u * 1024u * 1024u)
#define FRAME_MAX_HIT_NODES      512
#define FRAME_MAX_PRESENT_MISSES 60u

struct Frame {
    const utf8 *title;
    i32 initWidth;
    i32 initHeight;
    u32 backgroundRGBA;

    VideoPool *pool;
    VideoArena *assetArena;
    VideoArena *frameArena;
    Graphics *graphics;
    Window *window;
    Presenter presenter;
    CompositeScheduler scheduler;
    RectBatch *batch;
    TextBatch *textBatch;

    Panel **panels;
    i32 panelCount;
    i32 panelCap;

    Panel *hoveredPanel;
    Panel *pressedPanel;
    f32 lastMouseX;
    f32 lastMouseY;
    bool lastMouseDown;
    bool hasPointer;

    u32 lastW;
    u32 lastH;
    bool wasLiveResizing;
    bool headless;
    bool scalingAgnostic;
    f32 customScale;
};

;;DEFINITION
/**
 * Top-level darling window frame owning the native Window, GPU VideoPool and
 * arenas, Graphics context, Panel tree, Hit_resolve pointer dispatch, and
 * collage presentation loop.
 */

;;OVERVIEW
/**
 * CLASS: Frame (frame/frame.c)
 * Constructors: Frame_0/1/3 + Frame(...) chooser, Frame_createHeadless.
 * Manages root layout resolution, pointer hover/press/drag routing, physical
 * vs logical scaling, headless Frame_renderInto, and interactive Frame_run.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static const utf8 *Frame_titleField(const Frame *f)
{
    return f ? (*f).title : "darling";
}
;;SETTER
static fn Frame_setTitleField(Frame *f, const utf8 *v)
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
static VideoPool *Frame_poolField(const Frame *f)
{
    return f ? (*f).pool : nullptr;
}
;;SETTER
static fn Frame_setPoolField(Frame *f, VideoPool *v)
{
    if (f)
        (*f).pool = v;
}
;;GETTER
static VideoArena *Frame_assetArenaField(const Frame *f)
{
    return f ? (*f).assetArena : nullptr;
}
;;SETTER
static fn Frame_setAssetArenaField(Frame *f, VideoArena *v)
{
    if (f)
        (*f).assetArena = v;
}
;;GETTER
static VideoArena *Frame_frameArenaField(const Frame *f)
{
    return f ? (*f).frameArena : nullptr;
}
;;SETTER
static fn Frame_setFrameArenaField(Frame *f, VideoArena *v)
{
    if (f)
        (*f).frameArena = v;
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
static Presenter *Frame_presenterPtr(Frame *f)
{
    return f ? &(*f).presenter : nullptr;
}
;;SETTER
static fn Frame_setPresenterField(Frame *f, Presenter p)
{
    if (f)
        (*f).presenter = p;
}
;;GETTER
static CompositeScheduler *Frame_schedulerPtr(Frame *f)
{
    return f ? &(*f).scheduler : nullptr;
}
;;SETTER
static fn Frame_setSchedulerField(Frame *f, CompositeScheduler s)
{
    if (f)
        (*f).scheduler = s;
}
;;GETTER
static RectBatch *Frame_batchField(const Frame *f)
{
    return f ? (*f).batch : nullptr;
}
;;SETTER
static fn Frame_setBatchField(Frame *f, RectBatch *b)
{
    if (f)
        (*f).batch = b;
}
;;GETTER
static TextBatch *Frame_textBatchField(const Frame *f)
{
    return f ? (*f).textBatch : nullptr;
}
;;SETTER
static fn Frame_setTextBatchField(Frame *f, TextBatch *b)
{
    if (f)
        (*f).textBatch = b;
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
static bool Frame_wasLiveResizing(const Frame *f)
{
    return f ? (*f).wasLiveResizing : false;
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
static bool Frame_isHeadless(const Frame *f)
{
    return f ? (*f).headless : false;
}
;;SETTER
static fn Frame_setHeadless(Frame *f, bool v)
{
    if (f)
        (*f).headless = v;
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

/** ---------------------------------------------------------------- Lifecycle */

static Frame *Frame_init(const utf8 *title, i32 widthPx, i32 heightPx, bool headless) {
    Frame *f = (Frame*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Frame));
    if (!f)
        return nullptr;
    memset(f, 0, sizeof(Frame));

    i32 w = widthPx > 0 ? widthPx : 800;
    i32 h = heightPx > 0 ? heightPx : 600;
    VideoPool *pool = VideoPool_createDefault(FRAME_DEFAULT_POOL_BYTES);
    VideoArena *assetArena = pool ? VideoArena(pool, VIDEO_MEMORY_SHARED, 0u) : nullptr;
    VideoArena *frameArena = pool ? VideoArena(pool, VIDEO_MEMORY_SHARED, 0u) : nullptr;
    Graphics *g = pool ? Graphics(pool) : nullptr;
    RectBatch *batch = RectBatch(32u);
    TextBatch *textBatch = TextBatch(128u);
    if (!pool || !assetArena || !frameArena || !g || !batch || !textBatch) {
        TextBatch_destroy(textBatch);
        RectBatch_destroy(batch);
        Graphics_destroy(g);
        VideoArena_destroy(frameArena);
        VideoArena_destroy(assetArena);
        VideoPool_destroy(pool);
        MemoryArena_free(Darling_arena(), f);
        return nullptr;
    }

    Frame_setTitleField(f, title ? title : "darling");
    Frame_setInitSize(f, w, h);
    Frame_setBgField(f, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Frame_setPoolField(f, pool);
    Frame_setAssetArenaField(f, assetArena);
    Frame_setFrameArenaField(f, frameArena);
    Frame_setGraphicsField(f, g);
    Frame_setBatchField(f, batch);
    Frame_setTextBatchField(f, textBatch);
    Frame_setSchedulerField(f, CompositeScheduler_0());
    Frame_setPresenterField(f, Presenter(g, nullptr));
    Frame_setHeadless(f, headless);
    Frame_setScalingAgnosticField(f, true);
    Frame_setCustomScaleField(f, 0.0f);
    Label_bindFontContext(g, assetArena);
    return f;
}

Frame *Frame_0()
{
    return Frame_init("darling", 800, 600, false);
}
Frame *Frame_1(const utf8 *title)
{
    return Frame_init(title, 800, 600, false);
}
Frame *Frame_3(const utf8 *title, i32 widthPx, i32 heightPx)
{
    return Frame_init(title, widthPx, heightPx, false);
}
Frame *Frame_createHeadless(i32 widthPx, i32 heightPx)
{
    return Frame_init("headless", widthPx, heightPx, true);
}

;;DECONSTRUCT
fn Frame_destroy(Frame *frame) {
    if (!frame)
        return;
    Window *win = Frame_windowField(frame);
    if (win) {
        Window_setResizeRenderHook(win, nullptr, nullptr);
        Window_destroy(win);
        Frame_setWindowField(frame, nullptr);
    }
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) Panel_destroy(panels[i]);
    if (panels)
        MemoryArena_free(Darling_arena(), panels);
    Label_unbindFontContext(Frame_graphicsField(frame), Frame_assetArenaField(frame));
    TextBatch_destroy(Frame_textBatchField(frame));
    RectBatch_destroy(Frame_batchField(frame));
    Graphics_destroy(Frame_graphicsField(frame));
    VideoArena_destroy(Frame_frameArenaField(frame));
    VideoArena_destroy(Frame_assetArenaField(frame));
    VideoPool_destroy(Frame_poolField(frame));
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
VideoPool *Frame_pool(const Frame *frame)
{
    return Frame_poolField(frame);
}
VideoArena *Frame_assetArena(const Frame *frame)
{
    return Frame_assetArenaField(frame);
}
VideoArena *Frame_frameArena(const Frame *frame)
{
    return Frame_frameArenaField(frame);
}

fn Frame_setTitle(Frame *frame, const utf8 *title) {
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

fn Frame_setScalingAgnostic(Frame *frame, bool agnostic) {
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

bool Frame_isScalingAgnostic(const Frame *frame) {
    return Frame_scalingAgnosticField(frame);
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

fn Frame_invalidate(Frame *frame) {
    if (frame)
        CompositeScheduler_markWidgetDirty(Frame_schedulerPtr(frame));
}

/** ---------------------------------------------------------------- Layout & Hit-Testing (darling) */

static fn frameResolveAllLayouts(Frame *frame, f32 width, f32 height) {
    Rect root = Rect_4(0.0f, 0.0f, width, height);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        Panel_resolveLayout(panels[i], root);
    }
}

static fn frameCollectHitNodes(Panel *panel, i32 parentIdx, i32 z,
                               HitNode *nodes, Panel **panelMap, i32 *count) {
    if (!panel || *count >= FRAME_MAX_HIT_NODES)
        return;
    i32 idx = *count;
    Rect r = Panel_resolvedRect(panel);
    Rect local = r;
    if (parentIdx >= 0) {
        Rect pr = Panel_resolvedRect(panelMap[parentIdx]);
        local = Rect_4(r.x - pr.x, r.y - pr.y, r.width, r.height);
    }
    nodes[idx] = (HitNode){
        .id = idx,
        .parent = parentIdx,
        .rect = local,
        .clip = Panel_clipsChildren(panel),
        .visible = Panel_isVisible(panel),
        .z = z,
    };
    panelMap[idx] = panel;
    *count = idx + 1;

    i32 kids = Panel_childCount(panel);
    for (i32 i = 0; i < kids; i++) {
        frameCollectHitNodes(Panel_child(panel, i), idx, i, nodes, panelMap, count);
    }
}

bool Frame_handlePointer(Frame *frame, f32 x, f32 y, bool down) {
    if (!frame)
        return false;
    bool hadPtr = Frame_hasPointer(frame);
    f32 prevX = Frame_lastMouseX(frame);
    f32 prevY = Frame_lastMouseY(frame);
    bool prevDown = Frame_lastMouseDown(frame);
    if (hadPtr && x == prevX && y == prevY && down == prevDown) {
        return false;
    }

    Rect root = Frame_root(frame);
    frameResolveAllLayouts(frame, root.width, root.height);

    bool changed = false;
    bool inside = (x >= 0.0f && y >= 0.0f && x < root.width && y < root.height);
    Panel *pressed = Frame_pressedField(frame);

    if (pressed && down && hadPtr && Panel_isDraggable(pressed)) {
        f32 dx = x - prevX;
        f32 dy = y - prevY;
        if (dx != 0.0f || dy != 0.0f) {
            Panel_moveBy(pressed, dx, dy);
            Panel_fireDrag(pressed, dx, dy);
            frameResolveAllLayouts(frame, root.width, root.height);
            changed = true;
        }
    }

    Hit hit = { 0 };
    Panel *hitPanel = nullptr;
    if (inside) {
        HitNode nodes[FRAME_MAX_HIT_NODES];
        Panel *panelMap[FRAME_MAX_HIT_NODES];
        i32 nodeCount = 0;
        i32 n = Frame_panelCountField(frame);
        Panel **panels = Frame_panelsField(frame);
        for (i32 i = 0; i < n; i++) {
            frameCollectHitNodes(panels[i], -1, i, nodes, panelMap, &nodeCount);
        }
        if (Hit_resolve(nodes, nodeCount, x, y, &hit) && hit.index >= 0 && hit.index < nodeCount) {
            hitPanel = panelMap[hit.index];
        }
    }

    Panel *nextHover = (pressed && down) ? pressed : hitPanel;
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
        changed = true;
    }

    if (down && !prevDown && inside && hitPanel) {
        Panel_setPressed(hitPanel, true);
        Frame_setPressedField(frame, hitPanel);
        Panel_firePress(hitPanel, hit.localX, hit.localY);
        changed = true;
    } else if (!down && prevDown && pressed) {
        Rect pr = Panel_resolvedRect(pressed);
        Panel_setPressed(pressed, false);
        Frame_setPressedField(frame, nullptr);
        Panel_fireRelease(pressed, x - pr.x, y - pr.y);
        changed = true;
    }

    Frame_setPointerState(frame, x, y, down, true);
    if (changed)
        Frame_invalidate(frame);
    return changed;
}

/** ---------------------------------------------------------------- Rendering & Run Loop */

bool Frame_renderInto(Frame *frame, u32 width, u32 height, GraphicsImage *outImage) {
    if (!frame || !outImage || width == 0u || height == 0u)
        return false;

    f32 s = Frame_scale(frame);
    frameResolveAllLayouts(frame, (f32) width / s, (f32) height / s);

    Graphics *g = Frame_graphicsField(frame);
    VideoArena *assetArena = Frame_assetArenaField(frame);
    VideoArena *arena = Frame_frameArenaField(frame);
    VideoArena_reset(arena);

    GraphicsImage board = Graphics_createImage(g, arena, width, height, PIXEL_FORMAT_RGBA8_UNORM);
    if (!GraphicsImage_isValid(&board))
        return false;
    Graphics_setTarget(g, &board);
    if (!Graphics_clear(g, Frame_bgField(frame)))
        return false;

    Rect noClip = Rect_0();
    RectBatch *batch = Frame_batchField(frame);
    TextBatch *textBatch = Frame_textBatchField(frame);
    i32 n = Frame_panelCountField(frame);
    Panel **panels = Frame_panelsField(frame);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(panels[i], batch, textBatch, g, assetArena, arena, &board, noClip, s))
            return false;
    }

    if (!Graphics_submit(g))
        return false;
    *outImage = board;
    return true;
}

static bool frameRenderWindowIfNeeded(Frame *frame, bool force) {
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
    bool dirty = CompositeScheduler_needsComposite(Frame_schedulerPtr(frame));
    if (!force && !resized && !resizeEnded && !dirty)
        return true;

    GraphicsImage board = { 0 };
    if (!Frame_renderInto(frame, w, h, &board))
        return false;
    if (!Presenter_present(Frame_presenterPtr(frame), &board))
        return false;

    CompositeScheduler_markComposed(Frame_schedulerPtr(frame));
    Frame_setLastSizeState(frame, w, h, live);
    return true;
}

bool Frame_render(Frame *frame) {
    return frameRenderWindowIfNeeded(frame, true);
}

static fn frameOnWindowResize(any userdata) {
    Frame *frame = (Frame*) userdata;
    if (frame) {
        (discard) frameRenderWindowIfNeeded(frame, false);
    }
}

bool Frame_run(Frame *frame) {
    if (!frame || Frame_isHeadless(frame))
        return false;

    Window *win = Window(Frame_titleField(frame), Frame_initW(frame), Frame_initH(frame));
    if (!win)
        return false;

    Frame_setWindowField(frame, win);
    frameApplyWindowScaleSize(frame);
    Window_center(win);
    Frame_setPresenterField(frame, Presenter(Frame_graphicsField(frame), Window_contentView(win)));
    Frame_setLastSizeState(frame, 0u, 0u, false);
    Window_setResizeRenderHook(win, frameOnWindowResize, frame);
    Window_show(win);

    bool ok = frameRenderWindowIfNeeded(frame, true);
    u32 consecutiveMisses = ok ? 0u : 1u;
    while (!Window_shouldClose(win)) {
        i32 waitMs = (consecutiveMisses > 0u || CompositeScheduler_needsComposite(Frame_schedulerPtr(frame)))
            ? 16
            : 0;
        Window_waitEvents(win, waitMs);
        Window_pollEvents();
        Window_dispatchEvents(win);
        if (Window_isFocused(win)) {
            f32 scale = Frame_scale(frame);
            f32 mx = (f32) Mouse_x() / scale;
            f32 my = (f32) Mouse_y() / scale;
            (discard) Frame_handlePointer(frame, mx, my, Mouse_isDown(MOUSE_LEFT));
        } else {
            (discard) Frame_handlePointer(frame, -1.0f, -1.0f, false);
        }
        if (frameRenderWindowIfNeeded(frame, false)) {
            ok = true;
            consecutiveMisses = 0u;
        } else {
            Frame_invalidate(frame);
            consecutiveMisses = consecutiveMisses + 1u;
            if (consecutiveMisses >= FRAME_MAX_PRESENT_MISSES) {
                ok = false;
                break;
            }
        }
    }

    Window_setResizeRenderHook(win, nullptr, nullptr);
    Window_destroy(win);
    Frame_setWindowField(frame, nullptr);
    return ok;
}
