/** darling/canvas/canvas.c -- retained 2D vector Canvas inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "canvas/canvas_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CANVAS_DEFAULT_WIDTH  400.0f
#define CANVAS_DEFAULT_HEIGHT 300.0f

_Static_assert(offsetof(CanvasData, base) == 0, "Canvas must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Canvas (graphvex/darling/canvas/canvas.c)
 * ============================================================================
 * Retained 2D vector drawing surface inheriting Panel at offset 0. Owns a
 * child SvgPanel pinned with an explicit viewBox so Shape primitives (rects,
 * rounded rects, circles, lines, polylines, polygons) map 1:1 in Canvas logical coordinates and rasterize into cached ImageArena GraphicsImages.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Canvas (canvas/canvas.c)
 * ============================================================================
 * 2D vector drawing Canvas composing SvgPanel and Shape primitives.
 *
 * --CONSTANTS----------------------------
 * private  CANVAS_DEFAULT_WIDTH  default canvas width (400.0)
 * private  CANVAS_DEFAULT_HEIGHT default canvas height (300.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base            embedded Panel at offset 0
 * private  SvgPanel svg         owned child SvgPanel for rasterization
 * private  f32 viewW             viewBox coordinate width
 * private  f32 viewH             viewBox coordinate height
 *
 * --CONSTRUCTORS-------------------------
 * public   Canvas(...)           0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Canvas_destroy        destroys detached Canvas public   Canvas_bindGraphics   binds Graphics and ImageArena to child SvgPanel public   Canvas_clear          clears all drawn Shapes and preserves viewBox
 * public   Canvas_drawRect       adds filled/stroked rectangle or rounded rect
 * public   Canvas_drawCircle     adds filled/stroked circle
 * public   Canvas_drawLine       adds stroked line segment
 * public   Canvas_drawPolyline   adds stroked open polyline
 * public   Canvas_drawPolygon    adds filled/stroked closed polygon
 * private  canvasSyncViewBox     updates SvgPanel empty SVG viewBox document
 * private  canvasVerifyPoints    validates finite 2D point array
 * private  canvasStyleAndSubmit  applies fill/stroke styling and pushes Shape private  canvasLayoutHook      Panel_setOnLayout resizes child SvgPanel * --GETTERS------------------------------
 * public   Canvas_panel          returns base Panel pointer
 * public   Canvas_svgPanel       returns owned child SvgPanel pointer
 * public   Canvas_shapeCount     returns retained shape count
 * ============================================================================
 */

;;GETTER
static Panel Canvas_baseMut(Canvas c)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Canvas_baseConst(Canvas c)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static SvgPanel Canvas_svgField(Canvas c)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return SvgPanel_zero();

    return (*d).svg;
}

;;SETTER
static fn Canvas_setSvgField(Canvas c, SvgPanel svg)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).svg = svg;
}

;;GETTER
static f32 Canvas_viewWField(Canvas c)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return CANVAS_DEFAULT_WIDTH;

    return (*d).viewW;
}

;;GETTER
static f32 Canvas_viewHField(Canvas c)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return CANVAS_DEFAULT_HEIGHT;

    return (*d).viewH;
}

;;SETTER
static fn Canvas_setViewFields(Canvas c, f32 w, f32 h)
{
    CanvasData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).viewW = w;
    (*d).viewH = h;
}

static fn canvasSyncViewBox(Canvas c, f32 w, f32 h)
{
    SvgPanel svg = Canvas_svgField(c);
    if (!svg.pointer || w < 1.0f || h < 1.0f)
        return;

    utf8 xml[128];
    snprintf(xml, sizeof(xml),
             "<svg viewBox='0 0 %.2f %.2f'></svg>",
             (d64) w, (d64) h);
    (discard) SvgPanel_setSvg(svg, xml);
    Canvas_setViewFields(c, w, h);
}

static bool canvasVerifyPoints(const f32 *xy, u32 ptCount)
{
    if (!xy || ptCount == 0u)
        return false;

    for (u32 i = 0u; i < ptCount * 2u; i++) {
        if (!isfinite(xy[i]))
            return false;
    }
    return true;
}

static bool canvasStyleAndSubmit(Canvas c, Shape sh,
                                 u32 fillRGBA, u32 strokeRGBA, f32 strokeW)
{
    SvgPanel svg = Canvas_svgField(c);
    if (!svg.pointer || !sh.pointer) {
        Shape_destroy(&sh);
        return false;
    }

    if (fillRGBA != 0u)
        Shape_setFillColor(sh, fillRGBA);

    if (strokeRGBA != 0u && isfinite(strokeW) && strokeW > 0.0f) {
        Shape_setStrokeColor(sh, strokeRGBA);
        Shape_setStrokeWidth(sh, strokeW);
    }

    if (!SvgPanel_addShape(svg, sh)) {
        Shape_destroy(&sh);
        return false;
    }

    return true;
}

static fn canvasLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Canvas c = Canvas_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = (CanvasData*) ud;
    if (!c.pointer || resolvedRect.width < 1.0f || resolvedRect.height < 1.0f)
        return;

    SvgPanel svg = Canvas_svgField(c);
    if (!svg.pointer)
        return;

    Panel sp = SvgPanel_panel(svg);
    (Panel_setLocation)(sp, 0.0f, 0.0f);
    (Panel_setSize)(sp, resolvedRect.width, resolvedRect.height);

    if (fabsf(resolvedRect.width - Canvas_viewWField(c)) > 0.5f ||
        fabsf(resolvedRect.height - Canvas_viewHField(c)) > 0.5f) {
        canvasSyncViewBox(c, resolvedRect.width, resolvedRect.height);
    }
}

;;CONSTRUCTOR
Canvas Canvas_2(f32 width, f32 height)
{
    CanvasData *d = (CanvasData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CanvasData));
    if (!d)
        return Canvas_zero();

    memset(d, 0, sizeof(CanvasData));
    Canvas c = Canvas_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = d;
    f32 w = (isfinite(width) && width > 0.0f) ? width : CANVAS_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : CANVAS_DEFAULT_HEIGHT;
    Panel base = Canvas_baseMut(c);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), c.pointer);
        return Canvas_zero();
    }

    SvgPanel svg = SvgPanel(w, h);
    if (!svg.pointer) {
        Panel_destroy(&base);
        return Canvas_zero();
    }

    Panel sp = SvgPanel_panel(svg);
    (Panel_setBackground)(base, 0u);
    (Panel_setClipsChildren)(base, true);
    (Panel_setBackground)(sp, 0u);
    (Panel_setPointerEvents)(sp, PANEL_POINTER_NONE);
    SvgPanel_setFitMode(svg, IMAGE_FIT_STRETCH);

    if (!(Panel_add)(base, sp)) {
        SvgPanel_destroy(&svg);
        Panel_destroy(&base);
        return Canvas_zero();
    }

    Canvas_setSvgField(c, svg);
    canvasSyncViewBox(c, w, h);
    (Panel_setOnLayout)(base, canvasLayoutHook, c.pointer);
    return c;
}

;;CONSTRUCTOR
Canvas Canvas_0()
{
    return Canvas_2(CANVAS_DEFAULT_WIDTH, CANVAS_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Canvas_destroy(Canvas *canvas)
{
    if (!canvas)
        return;

    Panel p = Canvas_panel(*canvas);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Canvas_panel(Canvas canvas)
{
    return (Panel ) Canvas_baseConst(canvas);
}

;;GETTER
SvgPanel Canvas_svgPanel(Canvas canvas)
{
    return Canvas_svgField(canvas);
}

fn Canvas_bindGraphics(Canvas canvas, Graphics g, ImageArena arena)
{
    SvgPanel svg = Canvas_svgField(canvas);
    if (!svg.pointer)
        return;

    SvgPanel_bindGraphics(svg, g, arena);
}

fn Canvas_clear(Canvas canvas)
{
    SvgPanel svg = Canvas_svgField(canvas);
    if (!svg.pointer)
        return;

    SvgPanel_clear(svg);
    canvasSyncViewBox(canvas, Canvas_viewWField(canvas), Canvas_viewHField(canvas));
}

u32 Canvas_shapeCount(Canvas canvas)
{
    SvgPanel svg = Canvas_svgField(canvas);
    return svg.pointer ? SvgPanel_shapeCount(svg) : 0u;
}

bool Canvas_drawRect(Canvas canvas, f32 x, f32 y, f32 w, f32 h, f32 rx,
                     u32 fillRGBA, u32 strokeRGBA, f32 strokeW)
{
    if (!canvas.pointer || !isfinite(x) || !isfinite(y) ||
        !isfinite(w) || !isfinite(h) || !isfinite(rx) ||
        w <= 0.0f || h <= 0.0f) {
        return false;
    }

    Shape sh = Shape();
    if (!sh.pointer)
        return false;

    f32 rad = rx > 0.0f ? rx : 0.0f;
    if (!Shape_addRect(sh, x, y, w, h, rad, rad)) {
        Shape_destroy(&sh);
        return false;
    }

    return canvasStyleAndSubmit(canvas, sh, fillRGBA, strokeRGBA, strokeW);
}

bool Canvas_drawCircle(Canvas canvas, f32 cx, f32 cy, f32 r,
                       u32 fillRGBA, u32 strokeRGBA, f32 strokeW)
{
    if (!canvas.pointer || !isfinite(cx) || !isfinite(cy) || !isfinite(r) || r <= 0.0f)
        return false;

    Shape sh = Shape();
    if (!sh.pointer)
        return false;

    if (!Shape_addCircle(sh, cx, cy, r)) {
        Shape_destroy(&sh);
        return false;
    }

    return canvasStyleAndSubmit(canvas, sh, fillRGBA, strokeRGBA, strokeW);
}

bool Canvas_drawLine(Canvas canvas, f32 x0, f32 y0, f32 x1, f32 y1,
                     u32 colorRGBA, f32 strokeW)
{
    if (!canvas.pointer || !isfinite(x0) || !isfinite(y0) ||
        !isfinite(x1) || !isfinite(y1) || !isfinite(strokeW)) {
        return false;
    }

    Shape sh = Shape();
    if (!sh.pointer)
        return false;

    if (!Shape_moveTo(sh, x0, y0) || !Shape_lineTo(sh, x1, y1)) {
        Shape_destroy(&sh);
        return false;
    }

    f32 w = strokeW > 0.0f ? strokeW : 1.0f;
    return canvasStyleAndSubmit(canvas, sh, 0u, colorRGBA, w);
}

bool Canvas_drawPolyline(Canvas canvas, const f32 *xy, u32 ptCount,
                         u32 colorRGBA, f32 strokeW)
{
    if (!canvas.pointer || ptCount < 2u || !canvasVerifyPoints(xy, ptCount) || !isfinite(strokeW))
        return false;

    Shape sh = Shape();
    if (!sh.pointer)
        return false;

    if (!Shape_addPolygon(sh, xy, ptCount, false)) {
        Shape_destroy(&sh);
        return false;
    }

    f32 w = strokeW > 0.0f ? strokeW : 1.0f;
    return canvasStyleAndSubmit(canvas, sh, 0u, colorRGBA, w);
}

bool Canvas_drawPolygon(Canvas canvas, const f32 *xy, u32 ptCount,
                        u32 fillRGBA, u32 strokeRGBA, f32 strokeW)
{
    if (!canvas.pointer || ptCount < 3u || !canvasVerifyPoints(xy, ptCount))
        return false;

    Shape sh = Shape();
    if (!sh.pointer)
        return false;

    if (!Shape_addPolygon(sh, xy, ptCount, true)) {
        Shape_destroy(&sh);
        return false;
    }

    return canvasStyleAndSubmit(canvas, sh, fillRGBA, strokeRGBA, strokeW);
}
