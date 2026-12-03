/** darling/panel/svg_panel.c -- retained SvgPanel inheriting Panel at offset 0. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/svg_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

_Static_assert(offsetof(SvgPanelData, base) == 0, "SvgPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SvgPanel (graphvex/darling/panel/svg_panel.c)
 * ============================================================================
 * Retained SVG display Panel inheriting Panel at offset 0. Holds an owned
 * SvgDocument and/or custom Shape list, rasterizing them into a cached
 * GraphicsImage inside the bound ImageArena when layout resolves or size
 * changes, and attaching the image via Panel_addImageFitted.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SvgPanel (panel/svg_panel.c)
 * ============================================================================
 * Retained SVG vector display Panel with cached ImageArena rasterization.
 *
 * --FIELDS-------------------------------
 * private  Panel base              embedded base Panel at offset 0
 * private  SvgDocument doc        owned parsed SVG document
 * private  Shape *extraShapes     owned custom Shape pointer array
 * private  u32 extraCount          active custom Shape count
 * private  u32 extraCap            allocated custom Shape capacity
 * private  Graphics graphics      borrowed Graphics device
 * private  ImageArena videoArena  borrowed ImageArena for image cache
 * private  GraphicsImage cachedImg cached rasterized GraphicsImage
 * private  u32 cachedW             cached raster width in pixels
 * private  u32 cachedH             cached raster height in pixels
 * private  ImageFitMode fitMode    image fit mode (default IMAGE_FIT_CONTAIN)
 * private  bool dirty              rasterization dirty flag
 *
 * --CONSTRUCTORS-------------------------
 * public   SvgPanel_0              default-sized SvgPanel  public   SvgPanel_2              sized SvgPanel(width, height)
 * public   SvgPanel_destroy        destroys detached SvgPanel 
 * --FUNCTIONS----------------------------
 * public   SvgPanel_bindGraphics   binds Graphics and ImageArena for caching
 * public   SvgPanel_setSvg         parses XML string into retained SvgDocument  public   SvgPanel_loadFile       loads SVG file into retained SvgDocument  public   SvgPanel_addShape       appends custom retained Shape  public   SvgPanel_clear          clears document, shapes, and cached image
 * public   SvgPanel_onResolveLayout re-rasterizes cache on size change/dirty
 * public   SvgPanel_onCleanup      releases owned SvgDocument and Shapes
 *
 * --GETTERS------------------------------
 * public   SvgPanel_panel          returns base Panel pointer
 * public   SvgPanel_shapeCount     returns total SvgDocument + extra Shape count
 *
 * --SETTERS------------------------------
 * public   SvgPanel_setFitMode     sets IMAGE_FIT_CONTAIN / IMAGE_FIT_STRETCH
 * ============================================================================
 */

;;GETTER
static Panel SvgPanel_baseMut(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    LeafPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Panel SvgPanel_baseConst(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    LeafPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static SvgDocument SvgPanel_docField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return SvgDocument_zero();

    return (*_d).doc;
}

;;SETTER
static fn SvgPanel_setDocField(SvgPanel p, SvgDocument v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).doc = v;
}

;;GETTER
static Shape *SvgPanel_extraShapesField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).extraShapes;
}

;;SETTER
static fn SvgPanel_setExtraShapesField(SvgPanel p, Shape *v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).extraShapes = v;
}

;;GETTER
static u32 SvgPanel_extraCountField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).extraCount;
}

;;SETTER
static fn SvgPanel_setExtraCountField(SvgPanel p, u32 v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).extraCount = v;
}

;;GETTER
static u32 SvgPanel_extraCapField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).extraCap;
}

;;SETTER
static fn SvgPanel_setExtraCapField(SvgPanel p, u32 v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).extraCap = v;
}

;;GETTER
static Graphics SvgPanel_graphicsField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED) {
        Graphics z;
        memset(&z, 0, sizeof(z));
        return z;
    }

    return (*_d).graphics;
}

;;SETTER
static fn SvgPanel_setGraphicsField(SvgPanel p, Graphics v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).graphics = v;
}

;;GETTER
static ImageArena SvgPanel_arenaField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED) {
        ImageArena z;
        memset(&z, 0, sizeof(z));
        return z;
    }

    return (*_d).videoArena;
}

;;SETTER
static fn SvgPanel_setArenaField(SvgPanel p, ImageArena v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).videoArena = v;
}

;;GETTER
static GraphicsImage SvgPanel_cachedImgField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return GraphicsImage();

    return (*_d).cachedImg;
}

;;SETTER
static fn SvgPanel_setCachedImgField(SvgPanel p, GraphicsImage v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).cachedImg = v;
}

;;GETTER
static u32 SvgPanel_cachedWField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).cachedW;
}

;;SETTER
static fn SvgPanel_setCachedWField(SvgPanel p, u32 v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).cachedW = v;
}

;;GETTER
static u32 SvgPanel_cachedHField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).cachedH;
}

;;SETTER
static fn SvgPanel_setCachedHField(SvgPanel p, u32 v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).cachedH = v;
}

;;GETTER
static ImageFitMode SvgPanel_fitModeField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return IMAGE_FIT_CONTAIN;

    return (*_d).fitMode;
}

;;SETTER
static fn SvgPanel_setFitModeField(SvgPanel p, ImageFitMode v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).fitMode = v;
}

;;GETTER
static bool SvgPanel_dirtyField(SvgPanel p)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).dirty;
}

;;SETTER
static fn SvgPanel_setDirtyField(SvgPanel p, bool v)
{
    SvgPanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).dirty = v;
}

static fn svgPanelLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    (discard) ud;
    if (!panel.pointer || Panel_kind(panel) != PANEL_KIND_SVG)
        return;

    SvgPanel sp = SvgPanel_zero();
    sp.id = panel.id;
    sp.pointer = (SvgPanelData*) panel.pointer;
    SvgPanel_onResolveLayout(sp, resolvedRect);
}

;;CONSTRUCTOR
SvgPanel SvgPanel_2(f32 width, f32 height)
{
    SvgPanelData *d = (SvgPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SvgPanelData));
    if (!d)
        return SvgPanel_zero();

    memset(d, 0, sizeof(SvgPanelData));
    SvgPanel p = SvgPanel_zero();
    p.id = TYPE_BYTE_ARRAY;
    p.pointer = d;
    Panel base = SvgPanel_baseMut(p);
    PanelHandler h;
    h.panel = base;
    h.instance = p.pointer;
    h.kind = PANEL_KIND_SVG;
    if (!LeafPanel_initBase(LeafPanel_fromPanel(Panel_as(base)), width, height, h)) {
        MemoryArena_free(Darling_arena(), p.pointer);
        return SvgPanel_zero();
    }

    SvgPanel_setFitModeField(p, IMAGE_FIT_CONTAIN);
    SvgPanel_setDirtyField(p, true);
    Panel_setOnLayout(base, svgPanelLayoutHook, nullptr);
    return p;
}

;;CONSTRUCTOR
SvgPanel SvgPanel_0()
{
    return SvgPanel_2(256.0f, 256.0f);
}

fn SvgPanel_onCleanup(SvgPanel p)
{
    if (!p.pointer)
        return;

    SvgDocument doc = SvgPanel_docField(p);
    if (doc.pointer) {
        Svg_destroy(doc);
        SvgPanel_setDocField(p, SvgDocument_zero());
    }

    Shape *extra = SvgPanel_extraShapesField(p);
    u32 count = SvgPanel_extraCountField(p);
    for (u32 i = 0u; i < count; i++) {
        if (extra[i].pointer)
            Shape_destroy(&extra[i]);
    }
    if (extra) {
        MemoryArena_free(Darling_arena(), extra);
        SvgPanel_setExtraShapesField(p, nullptr);
    }
    SvgPanel_setExtraCountField(p, 0u);
    SvgPanel_setExtraCapField(p, 0u);
}

;;DECONSTRUCT
fn SvgPanel_destroy(SvgPanel *p)
{
    if (!p)
        return;

    Panel base = SvgPanel_baseMut(*p);
    if (Panel_parent(base).pointer || Panel_isOwnedByFrame(base)) {
        THROW("SvgPanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    SvgPanel_onCleanup(*p);
    Panel_destroy(&base);
}

;;GETTER
Panel SvgPanel_panel(SvgPanel p)
{
    return SvgPanel_baseConst(p);
}

fn SvgPanel_bindGraphics(SvgPanel p, Graphics g, ImageArena arena)
{
    if (!p.pointer)
        return;

    SvgPanel_setGraphicsField(p, g);
    SvgPanel_setArenaField(p, arena);
    SvgPanel_setDirtyField(p, true);
}

bool SvgPanel_setSvg(SvgPanel p, string xml)
{
    if (!p.pointer || !xml)
        return false;

    SvgDocument next = Svg_parse(xml);
    if (!next.pointer)
        return false;

    SvgDocument prev = SvgPanel_docField(p);
    if (prev.pointer)
        Svg_destroy(prev);

    SvgPanel_setDocField(p, next);
    SvgPanel_setDirtyField(p, true);
    return true;
}

bool SvgPanel_loadFile(SvgPanel p, string path)
{
    if (!p.pointer || !path)
        return false;

    SvgDocument next = Svg_loadFile(path);
    if (!next.pointer)
        return false;

    SvgDocument prev = SvgPanel_docField(p);
    if (prev.pointer)
        Svg_destroy(prev);

    SvgPanel_setDocField(p, next);
    SvgPanel_setDirtyField(p, true);
    return true;
}

bool SvgPanel_addShape(SvgPanel p, Shape shape)
{
    if (!p.pointer || !shape.pointer)
        return false;

    u32 count = SvgPanel_extraCountField(p);
    u32 cap = SvgPanel_extraCapField(p);
    Shape *extra = SvgPanel_extraShapesField(p);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : 8u;
        Shape *next = (Shape*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(Shape));
        if (!next)
            return false;

        if (extra && count > 0u)
            memcpy(next, extra, (bytes) count * sizeof(Shape));

        if (extra)
            MemoryArena_free(Darling_arena(), extra);

        SvgPanel_setExtraShapesField(p, next);
        SvgPanel_setExtraCapField(p, nextCap);
        extra = next;
    }

    extra[count] = shape;
    SvgPanel_setExtraCountField(p, count + 1u);
    SvgPanel_setDirtyField(p, true);
    return true;
}

fn SvgPanel_clear(SvgPanel p)
{
    if (!p.pointer)
        return;

    SvgPanel_onCleanup(p);
    Panel_clearImages(SvgPanel_baseMut(p));
    SvgPanel_setCachedImgField(p, GraphicsImage());
    SvgPanel_setCachedWField(p, 0u);
    SvgPanel_setCachedHField(p, 0u);
    SvgPanel_setDirtyField(p, true);
}

u32 SvgPanel_shapeCount(SvgPanel p)
{
    if (!p.pointer)
        return 0u;

    u32 total = SvgPanel_extraCountField(p);
    SvgDocument doc = SvgPanel_docField(p);
    if (doc.pointer)
        total += Svg_shapeCount(doc);

    return total;
}

;;SETTER
fn SvgPanel_setFitMode(SvgPanel p, ImageFitMode fitMode)
{
    if (!p.pointer)
        return;

    SvgPanel_setFitModeField(p, fitMode);
    SvgPanel_setDirtyField(p, true);
}

fn SvgPanel_onResolveLayout(SvgPanel p, Rect resolvedRect)
{
    if (!p.pointer || !Panel_isVisible(SvgPanel_baseConst(p)))
        return;

    Graphics g = SvgPanel_graphicsField(p);
    ImageArena arena = SvgPanel_arenaField(p);
    if (!g.pointer || !arena.pointer)
        return;

    if (resolvedRect.width < 1.0f || resolvedRect.height < 1.0f)
        return;

    u32 targetW = (u32) ceilf(resolvedRect.width);
    u32 targetH = (u32) ceilf(resolvedRect.height);
    if (targetW == 0u || targetH == 0u)
        return;

    GraphicsImage cached = SvgPanel_cachedImgField(p);
    if (!SvgPanel_dirtyField(p) &&
        SvgPanel_cachedWField(p) == targetW &&
        SvgPanel_cachedHField(p) == targetH &&
        GraphicsImage_isValid(&cached)) {
        return;
    }

    u32 totalShapes = SvgPanel_shapeCount(p);
    Panel base = SvgPanel_baseMut(p);
    if (totalShapes == 0u) {
        Panel_clearImages(base);
        SvgPanel_setDirtyField(p, false);
        return;
    }

    GraphicsImage img = GraphicsImage(g, arena, targetW, targetH, PIXEL_FORMAT_RGBA8_UNORM);
    if (!GraphicsImage_isValid(&img))
        return;

    ImagePool pool = Graphics_pool(g);
    u8 *dst = (u8*) ImageMemory_map(pool, GraphicsImage_data(&img));
    if (!dst)
        return;

    bytes tightBytes = (bytes) targetW * (bytes) targetH * 4u;
    u8 *scratch = (u8*) MemoryArena_alloc(Darling_arena(), 0, tightBytes);
    if (!scratch)
        return;

    memset(scratch, 0, tightBytes);

    SvgDocument doc = SvgPanel_docField(p);
    Shape *extra = SvgPanel_extraShapesField(p);
    u32 extraCount = SvgPanel_extraCountField(p);

    Rect vb = doc.pointer ? Svg_viewBox(doc) : Rect(0.0f, 0.0f, 0.0f, 0.0f);
    if (vb.width <= 1e-4f || vb.height <= 1e-4f) {
        bool hasBox = false;
        if (doc.pointer && Svg_shapeCount(doc) > 0u) {
            vb = Shape_bounds(Svg_shapeAt(doc, 0u));
            hasBox = true;
            for (u32 i = 1u; i < Svg_shapeCount(doc); i++)
                vb = Rect_union(vb, Shape_bounds(Svg_shapeAt(doc, i)));
        }
        for (u32 i = 0u; i < extraCount; i++) {
            Rect eb = Shape_bounds(extra[i]);
            vb = hasBox ? Rect_union(vb, eb) : eb;
            hasBox = true;
        }
        if (!hasBox || vb.width <= 1e-4f || vb.height <= 1e-4f)
            vb = Rect(0.0f, 0.0f, (f32) targetW, (f32) targetH);
    }

    f32 sx = (f32) targetW / vb.width;
    f32 sy = (f32) targetH / vb.height;
    ImageFitMode fit = SvgPanel_fitModeField(p);
    f32 scaleX = sx;
    f32 scaleY = sy;
    f32 offX = -vb.x * scaleX;
    f32 offY = -vb.y * scaleY;
    if (fit != IMAGE_FIT_STRETCH) {
        f32 uni = sx < sy ? sx : sy;
        scaleX = uni;
        scaleY = uni;
        offX = ((f32) targetW - vb.width * uni) * 0.5f - vb.x * uni;
        offY = ((f32) targetH - vb.height * uni) * 0.5f - vb.y * uni;
    }

    if (doc.pointer) {
        u32 docCount = Svg_shapeCount(doc);
        for (u32 i = 0u; i < docCount; i++) {
            Shape sh = Svg_shapeAt(doc, i);
            if (sh.pointer)
                Shape_rasterize(sh, scratch, targetW, targetH, scaleX, scaleY, offX, offY);
        }
    }
    for (u32 i = 0u; i < extraCount; i++) {
        if (extra[i].pointer)
            Shape_rasterize(extra[i], scratch, targetW, targetH, scaleX, scaleY, offX, offY);
    }

    u32 stride = GraphicsImage_strideBytes(&img);
    bytes rowBytes = (bytes) targetW * 4u;
    for (u32 row = 0u; row < targetH; row++)
        memcpy(dst + (bytes) row * (bytes) stride, scratch + (bytes) row * rowBytes, rowBytes);

    MemoryArena_free(Darling_arena(), scratch);

    Panel_clearImages(base);
    Panel_addImageFitted(base, img, 0.0f, 0.0f,
                         resolvedRect.width, resolvedRect.height,
                         fit, 1.0f, false);
    SvgPanel_setCachedImgField(p, img);
    SvgPanel_setCachedWField(p, targetW);
    SvgPanel_setCachedHField(p, targetH);
    SvgPanel_setDirtyField(p, false);
}
