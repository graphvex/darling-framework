/** darling/shape/shape.c -- retained 2D vector path Shape and 4x supersampled CPU rasterizer. */

#include "vex.h"
#include "re/type/re_type.h"
#include "shape/shape_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SHAPE_INITIAL_CMD_CAP   16u
#define SHAPE_FLAT_TOL          0.25f
#define SHAPE_MAX_CURVE_DEPTH   10u
#define SHAPE_PI                3.14159265358979323846f
#define SHAPE_KAPPA             0.5522847498307933984f

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Shape (graphvex/darling/shape/shape.c)
 * ============================================================================
 * Retained 2D vector path class owning a growable stream of path commands
 * (moveTo, lineTo, quadTo, cubicTo, arcTo, close), fill/stroke styling, and
 * a 4x supersampled scanline + distance-capsule CPU rasterizer. All storage
 * is allocated from Darling's MemoryArena with zero libc heap calls.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Shape (shape/shape.c)
 * ============================================================================
 * Retained 2D vector path with fill, stroke, gradient, and CPU rasterizer.
 *
 * --CONSTANTS----------------------------
 * private  SHAPE_INITIAL_CMD_CAP    initial command stream capacity
 * private  SHAPE_FLAT_TOL           curve flattening tolerance in pixels
 * private  SHAPE_MAX_CURVE_DEPTH    maximum recursive Bezier split depth
 *
 * --FIELDS-------------------------------
 * private  ShapeCmd *cmds           arena-owned path command stream
 * private  u32 cmdCount             active command count
 * private  u32 cmdCap               allocated command capacity
 * private  ShapeFillRule fillRule   NONZERO or EVENODD winding rule
 * private  u32 fillRGBA             solid fill color
 * private  Gradient fillGradient    fill gradient descriptor
 * private  bool hasFill             fill active flag
 * private  bool hasFillGradient     fill gradient active flag
 * private  u32 strokeRGBA           solid stroke color
 * private  Gradient strokeGradient  stroke gradient descriptor
 * private  f32 strokeWidth          stroke thickness in local units
 * private  bool hasStroke           stroke active flag
 * private  bool hasStrokeGradient   stroke gradient active flag
 * private  f32 opacity              overall opacity in [0, 1]
 *
 * --CONSTRUCTORS-------------------------
 * public   Shape_0                  constructs an empty Shape public   Shape_destroy            frees command stream and Shape * --FUNCTIONS----------------------------
 * public   Shape_clear              resets commands while preserving capacity
 * public   Shape_moveTo             starts a new subpath
 * public   Shape_lineTo             appends a line segment
 * public   Shape_quadTo             appends a quadratic Bezier curve
 * public   Shape_cubicTo            appends a cubic Bezier curve
 * public   Shape_arcTo              appends an SVG elliptical arc
 * public   Shape_close              closes the current subpath
 * public   Shape_addRect            appends a rectangle or rounded rectangle
 * public   Shape_addCircle          appends a circle via 4 cubic arcs
 * public   Shape_addEllipse         appends an ellipse via 4 cubic arcs
 * public   Shape_addPolygon         appends a polyline or closed polygon
 * public   Shape_bounds             computes local axis-aligned bounding box
 * public   Shape_commandCount       returns command count
 * public   Shape_rasterize          4x supersampled fill and stroke rasterizer
 *
 * --SETTERS------------------------------
 * public   Shape_setFillColor       sets solid fill color
 * public   Shape_setFillGradient    sets fill gradient
 * public   Shape_setFillRule        sets NONZERO or EVENODD rule
 * public   Shape_setStrokeColor     sets solid stroke color
 * public   Shape_setStrokeGradient  sets stroke gradient
 * public   Shape_setStrokeWidth     sets stroke width
 * public   Shape_setOpacity         sets overall opacity
 * ============================================================================
 */

;;GETTER
static ShapeCmd *Shape_cmdsField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).cmds;
}

;;SETTER
static fn Shape_setCmdsField(Shape s, ShapeCmd *v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).cmds = v;
}

;;GETTER
static u32 Shape_cmdCountField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).cmdCount;
}

;;SETTER
static fn Shape_setCmdCountField(Shape s, u32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).cmdCount = v;
}

;;GETTER
static u32 Shape_cmdCapField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).cmdCap;
}

;;SETTER
static fn Shape_setCmdCapField(Shape s, u32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).cmdCap = v;
}

;;GETTER
static ShapeFillRule Shape_fillRuleField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return SHAPE_FILL_NONZERO;

    return (*d).fillRule;
}

;;SETTER
static fn Shape_setFillRuleField(Shape s, ShapeFillRule v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).fillRule = v;
}

;;GETTER
static u32 Shape_fillRGBAField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).fillRGBA;
}

;;SETTER
static fn Shape_setFillRGBAField(Shape s, u32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).fillRGBA = v;
}

;;GETTER
static Gradient Shape_fillGradientField(Shape s)
{
    ShapeData *d = s.pointer;
    Gradient zero;
    memset(&zero, 0, sizeof(Gradient));
    if (!d || d == FREED)
        return zero;

    return (*d).fillGradient;
}

;;SETTER
static fn Shape_setFillGradientField(Shape s, Gradient v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).fillGradient = v;
}

;;GETTER
static bool Shape_hasFillField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasFill;
}

;;SETTER
static fn Shape_setHasFillField(Shape s, bool v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasFill = v;
}

;;GETTER
static bool Shape_hasFillGradField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasFillGradient;
}

;;SETTER
static fn Shape_setHasFillGradField(Shape s, bool v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasFillGradient = v;
}

;;GETTER
static u32 Shape_strokeRGBAField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).strokeRGBA;
}

;;SETTER
static fn Shape_setStrokeRGBAField(Shape s, u32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).strokeRGBA = v;
}

;;GETTER
static Gradient Shape_strokeGradientField(Shape s)
{
    ShapeData *d = s.pointer;
    Gradient zero;
    memset(&zero, 0, sizeof(Gradient));
    if (!d || d == FREED)
        return zero;

    return (*d).strokeGradient;
}

;;SETTER
static fn Shape_setStrokeGradientField(Shape s, Gradient v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).strokeGradient = v;
}

;;GETTER
static f32 Shape_strokeWidthField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).strokeWidth;
}

;;SETTER
static fn Shape_setStrokeWidthField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).strokeWidth = v;
}

;;GETTER
static bool Shape_hasStrokeField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasStroke;
}

;;SETTER
static fn Shape_setHasStrokeField(Shape s, bool v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasStroke = v;
}

;;GETTER
static bool Shape_hasStrokeGradField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasStrokeGradient;
}

;;SETTER
static fn Shape_setHasStrokeGradField(Shape s, bool v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasStrokeGradient = v;
}

;;GETTER
static f32 Shape_opacityField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 1.0f;

    return (*d).opacity;
}

;;SETTER
static fn Shape_setOpacityField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).opacity = v;
}

;;SETTER
static fn Shape_setCurXField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).curX = v;
}

;;SETTER
static fn Shape_setCurYField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).curY = v;
}

;;GETTER
static f32 Shape_startXField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).startX;
}

;;SETTER
static fn Shape_setStartXField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).startX = v;
}

;;GETTER
static f32 Shape_startYField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).startY;
}

;;SETTER
static fn Shape_setStartYField(Shape s, f32 v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).startY = v;
}

;;GETTER
static bool Shape_hasCurrentField(Shape s)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasCurrent;
}

;;SETTER
static fn Shape_setHasCurrentField(Shape s, bool v)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasCurrent = v;
}

static bool shapePushCmd(Shape s, ShapeCmd cmd)
{
    if (!s.pointer)
        return false;

    u32 count = Shape_cmdCountField(s);
    u32 cap = Shape_cmdCapField(s);
    ShapeCmd *cmds = Shape_cmdsField(s);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : SHAPE_INITIAL_CMD_CAP;
        ShapeCmd *nextCmds = (ShapeCmd*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(ShapeCmd));
        if (!nextCmds)
            return false;

        if (cmds && count > 0u)
            memcpy(nextCmds, cmds, (bytes) count * sizeof(ShapeCmd));

        if (cmds)
            MemoryArena_free(Darling_arena(), cmds);

        Shape_setCmdsField(s, nextCmds);
        Shape_setCmdCapField(s, nextCap);
        cmds = nextCmds;
    }

    cmds[count] = cmd;
    Shape_setCmdCountField(s, count + 1u);
    return true;
}

;;CONSTRUCTOR
Shape Shape_0()
{
    ShapeData *d = (ShapeData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ShapeData));
    if (!d)
        return Shape_zero();

    memset(d, 0, sizeof(ShapeData));
    Shape s = Shape_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = d;
    Shape_setFillRuleField(s, SHAPE_FILL_NONZERO);
    Shape_setStrokeWidthField(s, 1.0f);
    Shape_setOpacityField(s, 1.0f);
    return s;
}

;;DECONSTRUCT
fn Shape_destroy(Shape *s)
{
    if (!s)
        return;
    Shape _h = *s;
    if (!_h.pointer)
        return;

    ShapeCmd *cmds = Shape_cmdsField(*s);
    if (cmds)
        MemoryArena_free(Darling_arena(), cmds);

    (discard) Object_free(*s);
}

fn Shape_clear(Shape s)
{
    if (!s.pointer)
        return;

    Shape_setCmdCountField(s, 0u);
    Shape_setCurXField(s, 0.0f);
    Shape_setCurYField(s, 0.0f);
    Shape_setStartXField(s, 0.0f);
    Shape_setStartYField(s, 0.0f);
    Shape_setHasCurrentField(s, false);
}

bool Shape_moveTo(Shape s, f32 x, f32 y)
{
    if (!s.pointer || !isfinite(x) || !isfinite(y))
        return false;

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_MOVE;
    cmd.x0 = x;
    cmd.y0 = y;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, x);
    Shape_setCurYField(s, y);
    Shape_setStartXField(s, x);
    Shape_setStartYField(s, y);
    Shape_setHasCurrentField(s, true);
    return true;
}

bool Shape_lineTo(Shape s, f32 x, f32 y)
{
    if (!s.pointer || !isfinite(x) || !isfinite(y))
        return false;

    if (!Shape_hasCurrentField(s))
        return Shape_moveTo(s, x, y);

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_LINE;
    cmd.x0 = x;
    cmd.y0 = y;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, x);
    Shape_setCurYField(s, y);
    return true;
}

bool Shape_quadTo(Shape s, f32 cx, f32 cy, f32 x, f32 y)
{
    if (!s.pointer || !isfinite(cx) || !isfinite(cy) || !isfinite(x) || !isfinite(y))
        return false;

    if (!Shape_hasCurrentField(s)) {
        if (!Shape_moveTo(s, cx, cy))
            return false;
    }

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_QUAD;
    cmd.x0 = cx;
    cmd.y0 = cy;
    cmd.x1 = x;
    cmd.y1 = y;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, x);
    Shape_setCurYField(s, y);
    return true;
}

bool Shape_cubicTo(Shape s, f32 c1x, f32 c1y, f32 c2x, f32 c2y, f32 x, f32 y)
{
    if (!s.pointer || !isfinite(c1x) || !isfinite(c1y) ||
        !isfinite(c2x) || !isfinite(c2y) || !isfinite(x) || !isfinite(y)) {
        return false;
    }

    if (!Shape_hasCurrentField(s)) {
        if (!Shape_moveTo(s, c1x, c1y))
            return false;
    }

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_CUBIC;
    cmd.x0 = c1x;
    cmd.y0 = c1y;
    cmd.x1 = c2x;
    cmd.y1 = c2y;
    cmd.x2 = x;
    cmd.y2 = y;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, x);
    Shape_setCurYField(s, y);
    return true;
}

bool Shape_arcTo(Shape s, f32 rx, f32 ry, f32 xAxisRotDeg,
                 bool largeArc, bool sweep, f32 x, f32 y)
{
    if (!s.pointer || !isfinite(rx) || !isfinite(ry) ||
        !isfinite(xAxisRotDeg) || !isfinite(x) || !isfinite(y)) {
        return false;
    }

    if (!Shape_hasCurrentField(s))
        return Shape_moveTo(s, x, y);

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_ARC;
    cmd.x0 = fabsf(rx);
    cmd.y0 = fabsf(ry);
    cmd.x1 = xAxisRotDeg;
    cmd.y1 = (f32) ((largeArc ? 1u : 0u) | (sweep ? 2u : 0u));
    cmd.x2 = x;
    cmd.y2 = y;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, x);
    Shape_setCurYField(s, y);
    return true;
}

bool Shape_close(Shape s)
{
    if (!s.pointer || !Shape_hasCurrentField(s))
        return false;

    ShapeCmd cmd;
    memset(&cmd, 0, sizeof(ShapeCmd));
    cmd.kind = SHAPE_CMD_CLOSE;
    if (!shapePushCmd(s, cmd))
        return false;

    Shape_setCurXField(s, Shape_startXField(s));
    Shape_setCurYField(s, Shape_startYField(s));
    return true;
}

bool Shape_addRect(Shape s, f32 x, f32 y, f32 w, f32 h, f32 rx, f32 ry)
{
    if (!s.pointer || !isfinite(x) || !isfinite(y) || !isfinite(w) || !isfinite(h) ||
        !isfinite(rx) || !isfinite(ry) || w <= 0.0f || h <= 0.0f) {
        return false;
    }

    f32 crx = rx > 0.0f ? rx : 0.0f;
    f32 cry = ry > 0.0f ? ry : 0.0f;
    if (crx > w * 0.5f)
        crx = w * 0.5f;

    if (cry > h * 0.5f)
        cry = h * 0.5f;

    if (crx <= 1e-4f || cry <= 1e-4f) {
        if (!Shape_moveTo(s, x, y))
            return false;
        if (!Shape_lineTo(s, x + w, y))
            return false;
        if (!Shape_lineTo(s, x + w, y + h))
            return false;
        if (!Shape_lineTo(s, x, y + h))
            return false;
        return Shape_close(s);
    }

    f32 kx = crx * SHAPE_KAPPA;
    f32 ky = cry * SHAPE_KAPPA;
    if (!Shape_moveTo(s, x + crx, y))
        return false;
    if (!Shape_lineTo(s, x + w - crx, y))
        return false;
    if (!Shape_cubicTo(s, x + w - crx + kx, y, x + w, y + cry - ky, x + w, y + cry))
        return false;
    if (!Shape_lineTo(s, x + w, y + h - cry))
        return false;
    if (!Shape_cubicTo(s, x + w, y + h - cry + ky, x + w - crx + kx, y + h, x + w - crx, y + h))
        return false;
    if (!Shape_lineTo(s, x + crx, y + h))
        return false;
    if (!Shape_cubicTo(s, x + crx - kx, y + h, x, y + h - cry + ky, x, y + h - cry))
        return false;
    if (!Shape_lineTo(s, x, y + cry))
        return false;
    if (!Shape_cubicTo(s, x, y + cry - ky, x + crx - kx, y, x + crx, y))
        return false;
    return Shape_close(s);
}

bool Shape_addEllipse(Shape s, f32 cx, f32 cy, f32 rx, f32 ry)
{
    if (!s.pointer || !isfinite(cx) || !isfinite(cy) || !isfinite(rx) || !isfinite(ry) ||
        rx <= 0.0f || ry <= 0.0f) {
        return false;
    }

    f32 kx = rx * SHAPE_KAPPA;
    f32 ky = ry * SHAPE_KAPPA;
    if (!Shape_moveTo(s, cx + rx, cy))
        return false;
    if (!Shape_cubicTo(s, cx + rx, cy + ky, cx + kx, cy + ry, cx, cy + ry))
        return false;
    if (!Shape_cubicTo(s, cx - kx, cy + ry, cx - rx, cy + ky, cx - rx, cy))
        return false;
    if (!Shape_cubicTo(s, cx - rx, cy - ky, cx - kx, cy - ry, cx, cy - ry))
        return false;
    if (!Shape_cubicTo(s, cx + kx, cy - ry, cx + rx, cy - ky, cx + rx, cy))
        return false;
    return Shape_close(s);
}

bool Shape_addCircle(Shape s, f32 cx, f32 cy, f32 r)
{
    return Shape_addEllipse(s, cx, cy, r, r);
}

bool Shape_addPolygon(Shape s, const f32 *xy, u32 ptCount, bool closed)
{
    if (!s.pointer || !xy || ptCount == 0u)
        return false;

    if (!Shape_moveTo(s, xy[0], xy[1]))
        return false;

    for (u32 i = 1u; i < ptCount; i++) {
        if (!Shape_lineTo(s, xy[i * 2u], xy[i * 2u + 1u]))
            return false;
    }

    if (closed)
        return Shape_close(s);

    return true;
}

;;SETTER
fn Shape_setFillColor(Shape s, u32 rgba)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    Shape_setFillRGBAField(s, rgba);
    Shape_setHasFillField(s, true);
    Shape_setHasFillGradField(s, false);
}

;;SETTER
fn Shape_setFillGradient(Shape s, Gradient grad)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    Shape_setFillGradientField(s, grad);
    Shape_setHasFillField(s, true);
    Shape_setHasFillGradField(s, grad.kind != GRADIENT_NONE);
}

;;SETTER
fn Shape_setFillRule(Shape s, ShapeFillRule rule)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    Shape_setFillRuleField(s, rule);
}

;;SETTER
fn Shape_setStrokeColor(Shape s, u32 rgba)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    Shape_setStrokeRGBAField(s, rgba);
    Shape_setHasStrokeField(s, true);
    Shape_setHasStrokeGradField(s, false);
}

;;SETTER
fn Shape_setStrokeGradient(Shape s, Gradient grad)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED)
        return;

    Shape_setStrokeGradientField(s, grad);
    Shape_setHasStrokeField(s, true);
    Shape_setHasStrokeGradField(s, grad.kind != GRADIENT_NONE);
}

;;SETTER
fn Shape_setStrokeWidth(Shape s, f32 w)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED || !isfinite(w))
        return;

    Shape_setStrokeWidthField(s, w > 0.0f ? w : 0.0f);
}

;;SETTER
fn Shape_setOpacity(Shape s, f32 op)
{
    ShapeData *d = s.pointer;
    if (!d || d == FREED || !isfinite(op))
        return;

    f32 clamped = op < 0.0f ? 0.0f : (op > 1.0f ? 1.0f : op);
    Shape_setOpacityField(s, clamped);
}

u32 Shape_commandCount(Shape s)
{
    return Shape_cmdCountField(s);
}

;;GETTER
static ShapePt *FlatCtx_pts(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return nullptr;

    return (*ctx).pts;
}

;;SETTER
static fn FlatCtx_setPts(ShapeFlatCtx *ctx, ShapePt *v)
{
    if (!ctx)
        return;

    (*ctx).pts = v;
}

;;GETTER
static u32 FlatCtx_ptCount(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return 0u;

    return (*ctx).ptCount;
}

;;SETTER
static fn FlatCtx_setPtCount(ShapeFlatCtx *ctx, u32 v)
{
    if (!ctx)
        return;

    (*ctx).ptCount = v;
}

;;GETTER
static u32 FlatCtx_ptCap(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return 0u;

    return (*ctx).ptCap;
}

;;SETTER
static fn FlatCtx_setPtCap(ShapeFlatCtx *ctx, u32 v)
{
    if (!ctx)
        return;

    (*ctx).ptCap = v;
}

;;GETTER
static ShapeSubpath *FlatCtx_subs(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return nullptr;

    return (*ctx).subs;
}

;;SETTER
static fn FlatCtx_setSubs(ShapeFlatCtx *ctx, ShapeSubpath *v)
{
    if (!ctx)
        return;

    (*ctx).subs = v;
}

;;GETTER
static u32 FlatCtx_subCount(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return 0u;

    return (*ctx).subCount;
}

;;SETTER
static fn FlatCtx_setSubCount(ShapeFlatCtx *ctx, u32 v)
{
    if (!ctx)
        return;

    (*ctx).subCount = v;
}

;;GETTER
static u32 FlatCtx_subCap(const ShapeFlatCtx *ctx)
{
    if (!ctx)
        return 0u;

    return (*ctx).subCap;
}

;;SETTER
static fn FlatCtx_setSubCap(ShapeFlatCtx *ctx, u32 v)
{
    if (!ctx)
        return;

    (*ctx).subCap = v;
}

static bool flatPushPt(ShapeFlatCtx *ctx, f32 x, f32 y)
{
    u32 ptCount = FlatCtx_ptCount(ctx);
    u32 ptCap = FlatCtx_ptCap(ctx);
    ShapePt *pts = FlatCtx_pts(ctx);

    if (ptCount >= ptCap) {
        u32 nextCap = ptCap > 0u ? ptCap * 2u : 128u;
        ShapePt *nextPts = (ShapePt*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(ShapePt));
        if (!nextPts)
            return false;

        if (pts && ptCount > 0u)
            memcpy(nextPts, pts, (bytes) ptCount * sizeof(ShapePt));

        if (pts)
            MemoryArena_free(Darling_arena(), pts);

        FlatCtx_setPts(ctx, nextPts);
        FlatCtx_setPtCap(ctx, nextCap);
        pts = nextPts;
    }

    pts[ptCount].x = x;
    pts[ptCount].y = y;
    FlatCtx_setPtCount(ctx, ptCount + 1u);

    u32 subCount = FlatCtx_subCount(ctx);
    ShapeSubpath *subs = FlatCtx_subs(ctx);
    if (subCount > 0u && subs)
        subs[subCount - 1u].count++;

    return true;
}

static bool flatBeginSubpath(ShapeFlatCtx *ctx, f32 x, f32 y)
{
    u32 subCount = FlatCtx_subCount(ctx);
    u32 subCap = FlatCtx_subCap(ctx);
    ShapeSubpath *subs = FlatCtx_subs(ctx);

    if (subCount >= subCap) {
        u32 nextCap = subCap > 0u ? subCap * 2u : 16u;
        ShapeSubpath *nextSubs = (ShapeSubpath*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(ShapeSubpath));
        if (!nextSubs)
            return false;

        if (subs && subCount > 0u)
            memcpy(nextSubs, subs, (bytes) subCount * sizeof(ShapeSubpath));

        if (subs)
            MemoryArena_free(Darling_arena(), subs);

        FlatCtx_setSubs(ctx, nextSubs);
        FlatCtx_setSubCap(ctx, nextCap);
        subs = nextSubs;
    }

    subs[subCount].start = FlatCtx_ptCount(ctx);
    subs[subCount].count = 0u;
    subs[subCount].closed = false;
    FlatCtx_setSubCount(ctx, subCount + 1u);
    return flatPushPt(ctx, x, y);
}

static bool flattenQuad(ShapeFlatCtx *ctx, f32 x0, f32 y0, f32 x1, f32 y1,
                        f32 x2, f32 y2, u32 depth)
{
    f32 mx = (x0 + x2) * 0.5f;
    f32 my = (y0 + y2) * 0.5f;
    f32 dx = x1 - mx;
    f32 dy = y1 - my;
    if (depth >= SHAPE_MAX_CURVE_DEPTH || (dx * dx + dy * dy) <= (SHAPE_FLAT_TOL * SHAPE_FLAT_TOL))
        return flatPushPt(ctx, x2, y2);

    f32 x01 = (x0 + x1) * 0.5f;
    f32 y01 = (y0 + y1) * 0.5f;
    f32 x12 = (x1 + x2) * 0.5f;
    f32 y12 = (y1 + y2) * 0.5f;
    f32 x012 = (x01 + x12) * 0.5f;
    f32 y012 = (y01 + y12) * 0.5f;
    if (!flattenQuad(ctx, x0, y0, x01, y01, x012, y012, depth + 1u))
        return false;

    return flattenQuad(ctx, x012, y012, x12, y12, x2, y2, depth + 1u);
}

static f32 pointLineDistSq(f32 px, f32 py, f32 ax, f32 ay, f32 bx, f32 by)
{
    f32 vx = bx - ax;
    f32 vy = by - ay;
    f32 lenSq = vx * vx + vy * vy;
    if (lenSq <= 1e-8f) {
        f32 dx = px - ax;
        f32 dy = py - ay;
        return dx * dx + dy * dy;
    }

    f32 cross = (px - ax) * vy - (py - ay) * vx;
    return (cross * cross) / lenSq;
}

static bool flattenCubic(ShapeFlatCtx *ctx, f32 x0, f32 y0, f32 x1, f32 y1,
                         f32 x2, f32 y2, f32 x3, f32 y3, u32 depth)
{
    f32 d1 = pointLineDistSq(x1, y1, x0, y0, x3, y3);
    f32 d2 = pointLineDistSq(x2, y2, x0, y0, x3, y3);
    f32 tolSq = SHAPE_FLAT_TOL * SHAPE_FLAT_TOL;
    if (depth >= SHAPE_MAX_CURVE_DEPTH || (d1 <= tolSq && d2 <= tolSq))
        return flatPushPt(ctx, x3, y3);

    f32 x01 = (x0 + x1) * 0.5f;
    f32 y01 = (y0 + y1) * 0.5f;
    f32 x12 = (x1 + x2) * 0.5f;
    f32 y12 = (y1 + y2) * 0.5f;
    f32 x23 = (x2 + x3) * 0.5f;
    f32 y23 = (y2 + y3) * 0.5f;
    f32 x012 = (x01 + x12) * 0.5f;
    f32 y012 = (y01 + y12) * 0.5f;
    f32 x123 = (x12 + x23) * 0.5f;
    f32 y123 = (y12 + y23) * 0.5f;
    f32 x0123 = (x012 + x123) * 0.5f;
    f32 y0123 = (y012 + y123) * 0.5f;
    if (!flattenCubic(ctx, x0, y0, x01, y01, x012, y012, x0123, y0123, depth + 1u))
        return false;

    return flattenCubic(ctx, x0123, y0123, x123, y123, x23, y23, x3, y3, depth + 1u);
}

static f32 vecAngle(f32 ux, f32 uy, f32 vx, f32 vy)
{
    f32 dot = ux * vx + uy * vy;
    f32 len = sqrtf((ux * ux + uy * uy) * (vx * vx + vy * vy));
    if (len <= 1e-8f)
        return 0.0f;

    f32 c = dot / len;
    if (c < -1.0f)
        c = -1.0f;

    if (c > 1.0f)
        c = 1.0f;

    f32 sign = (ux * vy - uy * vx) < 0.0f ? -1.0f : 1.0f;
    return sign * acosf(c);
}

static bool flattenArc(ShapeFlatCtx *ctx, f32 x0, f32 y0, f32 rx, f32 ry,
                       f32 xAxisRotDeg, bool largeArc, bool sweep, f32 x, f32 y)
{
    if (fabsf(x - x0) <= 1e-5f && fabsf(y - y0) <= 1e-5f)
        return true;

    if (rx <= 1e-5f || ry <= 1e-5f)
        return flatPushPt(ctx, x, y);

    f32 phi = xAxisRotDeg * (SHAPE_PI / 180.0f);
    f32 cosPhi = cosf(phi);
    f32 sinPhi = sinf(phi);
    f32 dx2 = (x0 - x) * 0.5f;
    f32 dy2 = (y0 - y) * 0.5f;
    f32 x1p = cosPhi * dx2 + sinPhi * dy2;
    f32 y1p = -sinPhi * dx2 + cosPhi * dy2;

    f32 rxSq = rx * rx;
    f32 rySq = ry * ry;
    f32 x1pSq = x1p * x1p;
    f32 y1pSq = y1p * y1p;
    f32 lambda = x1pSq / rxSq + y1pSq / rySq;
    if (lambda > 1.0f) {
        f32 scale = sqrtf(lambda);
        rx *= scale;
        ry *= scale;
        rxSq = rx * rx;
        rySq = ry * ry;
    }

    f32 num = rxSq * rySq - rxSq * y1pSq - rySq * x1pSq;
    f32 den = rxSq * y1pSq + rySq * x1pSq;
    f32 factor = 0.0f;
    if (den > 1e-8f && num > 0.0f)
        factor = sqrtf(num / den);

    if (largeArc == sweep)
        factor = -factor;

    f32 cxp = factor * ((rx * y1p) / ry);
    f32 cyp = factor * (-(ry * x1p) / rx);
    f32 cx = cosPhi * cxp - sinPhi * cyp + (x0 + x) * 0.5f;
    f32 cy = sinPhi * cxp + cosPhi * cyp + (y0 + y) * 0.5f;

    f32 ux = (x1p - cxp) / rx;
    f32 uy = (y1p - cyp) / ry;
    f32 vx = (-x1p - cxp) / rx;
    f32 vy = (-y1p - cyp) / ry;
    f32 theta1 = vecAngle(1.0f, 0.0f, ux, uy);
    f32 dTheta = vecAngle(ux, uy, vx, vy);
    if (!sweep && dTheta > 0.0f)
        dTheta -= 2.0f * SHAPE_PI;

    if (sweep && dTheta < 0.0f)
        dTheta += 2.0f * SHAPE_PI;

    u32 steps = (u32) ceilf(fabsf(dTheta) / 0.14f);
    if (steps < 4u)
        steps = 4u;

    if (steps > 128u)
        steps = 128u;

    for (u32 i = 1u; i <= steps; i++) {
        f32 t = theta1 + dTheta * ((f32) i / (f32) steps);
        f32 ex = rx * cosf(t);
        f32 ey = ry * sinf(t);
        f32 px = cosPhi * ex - sinPhi * ey + cx;
        f32 py = sinPhi * ex + cosPhi * ey + cy;
        if (!flatPushPt(ctx, px, py))
            return false;
    }

    return true;
}

static bool shapeFlatten(Shape s, f32 scaleX, f32 scaleY,
                         f32 offsetX, f32 offsetY, ShapeFlatCtx *out)
{
    memset(out, 0, sizeof(ShapeFlatCtx));
    const ShapeCmd *cmds = Shape_cmdsField(s);
    u32 count = Shape_cmdCountField(s);
    if (!cmds || count == 0u)
        return true;

    f32 curX = 0.0f;
    f32 curY = 0.0f;
    f32 startX = 0.0f;
    f32 startY = 0.0f;
    bool hasCur = false;

    for (u32 i = 0u; i < count; i++) {
        ShapeCmd c = cmds[i];
        if (c.kind == SHAPE_CMD_MOVE) {
            f32 tx = c.x0 * scaleX + offsetX;
            f32 ty = c.y0 * scaleY + offsetY;
            if (!flatBeginSubpath(out, tx, ty))
                return false;

            curX = tx;
            curY = ty;
            startX = tx;
            startY = ty;
            hasCur = true;
        } else if (c.kind == SHAPE_CMD_LINE) {
            f32 tx = c.x0 * scaleX + offsetX;
            f32 ty = c.y0 * scaleY + offsetY;
            if (!hasCur) {
                if (!flatBeginSubpath(out, tx, ty))
                    return false;

                startX = tx;
                startY = ty;
                hasCur = true;
            } else {
                if (!flatPushPt(out, tx, ty))
                    return false;
            }
            curX = tx;
            curY = ty;
        } else if (c.kind == SHAPE_CMD_QUAD) {
            f32 cx = c.x0 * scaleX + offsetX;
            f32 cy = c.y0 * scaleY + offsetY;
            f32 tx = c.x1 * scaleX + offsetX;
            f32 ty = c.y1 * scaleY + offsetY;
            if (!hasCur) {
                if (!flatBeginSubpath(out, cx, cy))
                    return false;

                curX = cx;
                curY = cy;
                startX = cx;
                startY = cy;
                hasCur = true;
            }
            if (!flattenQuad(out, curX, curY, cx, cy, tx, ty, 0u))
                return false;

            curX = tx;
            curY = ty;
        } else if (c.kind == SHAPE_CMD_CUBIC) {
            f32 c1x = c.x0 * scaleX + offsetX;
            f32 c1y = c.y0 * scaleY + offsetY;
            f32 c2x = c.x1 * scaleX + offsetX;
            f32 c2y = c.y1 * scaleY + offsetY;
            f32 tx = c.x2 * scaleX + offsetX;
            f32 ty = c.y2 * scaleY + offsetY;
            if (!hasCur) {
                if (!flatBeginSubpath(out, c1x, c1y))
                    return false;

                curX = c1x;
                curY = c1y;
                startX = c1x;
                startY = c1y;
                hasCur = true;
            }
            if (!flattenCubic(out, curX, curY, c1x, c1y, c2x, c2y, tx, ty, 0u))
                return false;

            curX = tx;
            curY = ty;
        } else if (c.kind == SHAPE_CMD_ARC) {
            f32 tx = c.x2 * scaleX + offsetX;
            f32 ty = c.y2 * scaleY + offsetY;
            u32 flags = (u32) c.y1;
            bool largeArc = (flags & 1u) != 0u;
            bool sweep = (flags & 2u) != 0u;
            if (!hasCur) {
                if (!flatBeginSubpath(out, tx, ty))
                    return false;

                startX = tx;
                startY = ty;
                hasCur = true;
            } else {
                if (!flattenArc(out, curX, curY,
                                c.x0 * fabsf(scaleX), c.y0 * fabsf(scaleY),
                                c.x1, largeArc, sweep, tx, ty)) {
                    return false;
                }
            }
            curX = tx;
            curY = ty;
        } else if (c.kind == SHAPE_CMD_CLOSE) {
            u32 subCount = FlatCtx_subCount(out);
            ShapeSubpath *subs = FlatCtx_subs(out);
            if (hasCur && subCount > 0u && subs) {
                subs[subCount - 1u].closed = true;
                curX = startX;
                curY = startY;
            }
        }
    }

    return true;
}

static fn flatFree(ShapeFlatCtx *ctx)
{
    if (!ctx)
        return;

    ShapePt *pts = FlatCtx_pts(ctx);
    ShapeSubpath *subs = FlatCtx_subs(ctx);
    if (pts)
        MemoryArena_free(Darling_arena(), pts);

    if (subs)
        MemoryArena_free(Darling_arena(), subs);

    FlatCtx_setPts(ctx, nullptr);
    FlatCtx_setSubs(ctx, nullptr);
}

Rect Shape_bounds(Shape s)
{
    if (!s.pointer || Shape_cmdCountField(s) == 0u)
        return Rect(0.0f, 0.0f, 0.0f, 0.0f);

    ShapeFlatCtx flat;
    if (!shapeFlatten(s, 1.0f, 1.0f, 0.0f, 0.0f, &flat) || flat.ptCount == 0u) {
        flatFree(&flat);
        return Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }

    f32 minX = flat.pts[0].x;
    f32 minY = flat.pts[0].y;
    f32 maxX = minX;
    f32 maxY = minY;
    for (u32 i = 1u; i < flat.ptCount; i++) {
        f32 px = flat.pts[i].x;
        f32 py = flat.pts[i].y;
        if (px < minX)
            minX = px;
        if (py < minY)
            minY = py;
        if (px > maxX)
            maxX = px;
        if (py > maxY)
            maxY = py;
    }

    flatFree(&flat);
    return Rect(minX, minY, maxX - minX, maxY - minY);
}

static u32 lerpRGBA(u32 c0, u32 c1, f32 t)
{
    if (t <= 0.0f)
        return c0;

    if (t >= 1.0f)
        return c1;

    f32 r0 = (f32) ((c0 >> 24) & 0xFFu);
    f32 g0 = (f32) ((c0 >> 16) & 0xFFu);
    f32 b0 = (f32) ((c0 >> 8) & 0xFFu);
    f32 a0 = (f32) (c0 & 0xFFu);
    f32 r1 = (f32) ((c1 >> 24) & 0xFFu);
    f32 g1 = (f32) ((c1 >> 16) & 0xFFu);
    f32 b1 = (f32) ((c1 >> 8) & 0xFFu);
    f32 a1 = (f32) (c1 & 0xFFu);

    u32 r = (u32) (r0 + (r1 - r0) * t + 0.5f);
    u32 g = (u32) (g0 + (g1 - g0) * t + 0.5f);
    u32 b = (u32) (b0 + (b1 - b0) * t + 0.5f);
    u32 a = (u32) (a0 + (a1 - a0) * t + 0.5f);
    return (r << 24) | (g << 16) | (b << 8) | a;
}

static u32 evalGradient(Gradient grad, f32 nx, f32 ny)
{
    if (grad.stopCount == 0u)
        return 0u;

    if (grad.stopCount == 1u)
        return grad.colors[0];

    f32 t = 0.0f;
    if (grad.kind == GRADIENT_LINEAR) {
        f32 dx = cosf(grad.angleRad);
        f32 dy = sinf(grad.angleRad);
        t = (nx - 0.5f) * dx + (ny - 0.5f) * dy + 0.5f;
    } else if (grad.kind == GRADIENT_RADIAL) {
        f32 dx = nx - grad.centerX;
        f32 dy = ny - grad.centerY;
        f32 rad = grad.radius > 1e-4f ? grad.radius : 0.5f;
        t = sqrtf(dx * dx + dy * dy) / rad;
    } else if (grad.kind == GRADIENT_CONIC) {
        f32 ang = atan2f(ny - grad.centerY, nx - grad.centerX) - grad.angleRad;
        f32 twoPi = 2.0f * SHAPE_PI;
        ang = fmodf(ang, twoPi);
        if (ang < 0.0f)
            ang += twoPi;

        t = ang / twoPi;
    }

    if (t <= grad.positions[0])
        return grad.colors[0];

    u32 n = grad.stopCount;
    if (n > 4u)
        n = 4u;

    for (u32 i = 1u; i < n; i++) {
        if (t <= grad.positions[i]) {
            f32 p0 = grad.positions[i - 1u];
            f32 p1 = grad.positions[i];
            f32 span = p1 - p0;
            f32 localT = span > 1e-5f ? (t - p0) / span : 0.0f;
            return lerpRGBA(grad.colors[i - 1u], grad.colors[i], localT);
        }
    }

    return grad.colors[n - 1u];
}

static fn compositePixel(u8 *dst, u32 rgba, f32 cov)
{
    if (cov <= 0.0f)
        return;

    f32 srcA = ((f32) (rgba & 0xFFu) / 255.0f) * cov;
    if (srcA <= 0.0f)
        return;

    if (srcA > 1.0f)
        srcA = 1.0f;

    f32 sr = (f32) ((rgba >> 24) & 0xFFu);
    f32 sg = (f32) ((rgba >> 16) & 0xFFu);
    f32 sb = (f32) ((rgba >> 8) & 0xFFu);

    f32 dstA = (f32) dst[3] / 255.0f;
    f32 invA = 1.0f - srcA;
    f32 outA = srcA + dstA * invA;
    if (outA <= 1e-5f) {
        dst[0] = 0u;
        dst[1] = 0u;
        dst[2] = 0u;
        dst[3] = 0u;
        return;
    }

    f32 dr = (f32) dst[0];
    f32 dg = (f32) dst[1];
    f32 db = (f32) dst[2];
    f32 outR = (sr * srcA + dr * dstA * invA) / outA;
    f32 outG = (sg * srcA + dg * dstA * invA) / outA;
    f32 outB = (sb * srcA + db * dstA * invA) / outA;

    dst[0] = (u8) (outR < 0.0f ? 0.0f : (outR > 255.0f ? 255.0f : outR + 0.5f));
    dst[1] = (u8) (outG < 0.0f ? 0.0f : (outG > 255.0f ? 255.0f : outG + 0.5f));
    dst[2] = (u8) (outB < 0.0f ? 0.0f : (outB > 255.0f ? 255.0f : outB + 0.5f));
    f32 a255 = outA * 255.0f + 0.5f;
    dst[3] = (u8) (a255 > 255.0f ? 255.0f : a255);
}

static fn sortCrossings(ShapeCrossing *arr, u32 count)
{
    for (u32 i = 1u; i < count; i++) {
        ShapeCrossing key = arr[i];
        u32 j = i;
        while (j > 0u && arr[j - 1u].x > key.x) {
            arr[j] = arr[j - 1u];
            j--;
        }
        arr[j] = key;
    }
}

static fn accumulateFillSpan(f32 *rowCov, u32 dstW, f32 x0, f32 x1, f32 weight)
{
    if (x1 <= x0 || x1 <= 0.0f || x0 >= (f32) dstW)
        return;

    f32 cx0 = x0 < 0.0f ? 0.0f : x0;
    f32 cx1 = x1 > (f32) dstW ? (f32) dstW : x1;
    u32 pxStart = (u32) floorf(cx0);
    u32 pxEnd = (u32) floorf(cx1);
    if (pxEnd >= dstW)
        pxEnd = dstW - 1u;

    for (u32 px = pxStart; px <= pxEnd; px++) {
        f32 left = (f32) px;
        f32 right = left + 1.0f;
        f32 a = cx0 > left ? cx0 : left;
        f32 b = cx1 < right ? cx1 : right;
        if (b > a)
            rowCov[px] += (b - a) * weight;
    }
}

static fn rasterizeFillMask(const ShapeFlatCtx *flat, ShapeFillRule rule,
                            u32 dstW, u32 dstH, i32 minY, i32 maxY,
                            f32 *covBuf)
{
    u32 ptCount = FlatCtx_ptCount(flat);
    u32 subCount = FlatCtx_subCount(flat);
    const ShapePt *pts = FlatCtx_pts(flat);
    const ShapeSubpath *subs = FlatCtx_subs(flat);
    u32 crossCap = ptCount + subCount + 8u;
    ShapeCrossing *crossings = (ShapeCrossing*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) crossCap * sizeof(ShapeCrossing));
    if (!crossings)
        return;

    f32 subOffsets[4];
    subOffsets[0] = 0.125f;
    subOffsets[1] = 0.375f;
    subOffsets[2] = 0.625f;
    subOffsets[3] = 0.875f;

    for (i32 py = minY; py <= maxY; py++) {
        if (py < 0 || py >= (i32) dstH)
            continue;

        f32 *rowCov = covBuf + ((bytes) (u32) py * (bytes) dstW);
        for (u32 sIdx = 0u; sIdx < 4u; sIdx++) {
            f32 sy = (f32) py + subOffsets[sIdx];
            u32 crossCount = 0u;

            for (u32 si = 0u; si < subCount; si++) {
                ShapeSubpath sub = subs[si];
                if (sub.count < 2u)
                    continue;

                for (u32 vi = 0u; vi < sub.count; vi++) {
                    u32 viNext = (vi + 1u) % sub.count;
                    ShapePt p0 = pts[sub.start + vi];
                    ShapePt p1 = pts[sub.start + viNext];
                    if ((p0.y <= sy && p1.y > sy) || (p1.y <= sy && p0.y > sy)) {
                        f32 t = (sy - p0.y) / (p1.y - p0.y);
                        f32 ix = p0.x + t * (p1.x - p0.x);
                        if (crossCount < crossCap) {
                            crossings[crossCount].x = ix;
                            crossings[crossCount].dir = p1.y > p0.y ? 1 : -1;
                            crossCount++;
                        }
                    }
                }
            }

            if (crossCount < 2u)
                continue;

            sortCrossings(crossings, crossCount);
            if (rule == SHAPE_FILL_EVENODD) {
                for (u32 ci = 0u; ci + 1u < crossCount; ci += 2u)
                    accumulateFillSpan(rowCov, dstW, crossings[ci].x, crossings[ci + 1u].x, 0.25f);
            } else {
                i32 winding = 0;
                for (u32 ci = 0u; ci + 1u < crossCount; ci++) {
                    winding += crossings[ci].dir;
                    if (winding != 0)
                        accumulateFillSpan(rowCov, dstW, crossings[ci].x, crossings[ci + 1u].x, 0.25f);
                }
            }
        }
    }

    MemoryArena_free(Darling_arena(), crossings);
}

static fn stampStrokeSegment(f32 *covBuf, u32 dstW, u32 dstH,
                             ShapePt p0, ShapePt p1, f32 halfW)
{
    f32 minX = (p0.x < p1.x ? p0.x : p1.x) - halfW - 1.0f;
    f32 maxX = (p0.x > p1.x ? p0.x : p1.x) + halfW + 1.0f;
    f32 minY = (p0.y < p1.y ? p0.y : p1.y) - halfW - 1.0f;
    f32 maxY = (p0.y > p1.y ? p0.y : p1.y) + halfW + 1.0f;

    i32 x0 = (i32) floorf(minX);
    i32 x1 = (i32) ceilf(maxX);
    i32 y0 = (i32) floorf(minY);
    i32 y1 = (i32) ceilf(maxY);
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 >= (i32) dstW)
        x1 = (i32) dstW - 1;
    if (y1 >= (i32) dstH)
        y1 = (i32) dstH - 1;

    f32 vx = p1.x - p0.x;
    f32 vy = p1.y - p0.y;
    f32 lenSq = vx * vx + vy * vy;

    for (i32 py = y0; py <= y1; py++) {
        f32 fy = (f32) py + 0.5f;
        f32 *row = covBuf + ((bytes) (u32) py * (bytes) dstW);
        for (i32 px = x0; px <= x1; px++) {
            f32 fx = (f32) px + 0.5f;
            f32 t = 0.0f;
            if (lenSq > 1e-8f) {
                t = ((fx - p0.x) * vx + (fy - p0.y) * vy) / lenSq;
                if (t < 0.0f)
                    t = 0.0f;
                if (t > 1.0f)
                    t = 1.0f;
            }
            f32 cx = p0.x + t * vx;
            f32 cy = p0.y + t * vy;
            f32 dx = fx - cx;
            f32 dy = fy - cy;
            f32 dist = sqrtf(dx * dx + dy * dy);
            f32 cov = halfW + 0.5f - dist;
            if (cov > 1.0f)
                cov = 1.0f;
            if (cov > 0.0f && cov > row[px])
                row[px] = cov;
        }
    }
}

bool Shape_rasterize(Shape s, u8 *rgbaDst, u32 dstW, u32 dstH,
                     f32 scaleX, f32 scaleY, f32 offsetX, f32 offsetY)
{
    if (!s.pointer || !rgbaDst || dstW == 0u || dstH == 0u ||
        !isfinite(scaleX) || !isfinite(scaleY) ||
        !isfinite(offsetX) || !isfinite(offsetY)) {
        return false;
    }

    if (Shape_cmdCountField(s) == 0u)
        return true;

    f32 opacity = Shape_opacityField(s);
    if (opacity <= 0.0f)
        return true;

    bool doFill = Shape_hasFillField(s);
    bool doStroke = Shape_hasStrokeField(s) && Shape_strokeWidthField(s) > 0.0f;
    if (!doFill && !doStroke)
        return true;

    ShapeFlatCtx flat;
    if (!shapeFlatten(s, scaleX, scaleY, offsetX, offsetY, &flat) || flat.ptCount == 0u) {
        flatFree(&flat);
        return false;
    }

    f32 minX = flat.pts[0].x;
    f32 minY = flat.pts[0].y;
    f32 maxX = minX;
    f32 maxY = minY;
    for (u32 i = 1u; i < flat.ptCount; i++) {
        f32 px = flat.pts[i].x;
        f32 py = flat.pts[i].y;
        if (px < minX)
            minX = px;
        if (py < minY)
            minY = py;
        if (px > maxX)
            maxX = px;
        if (py > maxY)
            maxY = py;
    }

    f32 boxW = maxX - minX;
    f32 boxH = maxY - minY;
    if (boxW < 1e-4f)
        boxW = 1.0f;
    if (boxH < 1e-4f)
        boxH = 1.0f;

    bytes pixelCount = (bytes) dstW * (bytes) dstH;
    f32 *covBuf = (f32*) MemoryArena_alloc(Darling_arena(), 0, pixelCount * sizeof(f32));
    if (!covBuf) {
        flatFree(&flat);
        return false;
    }

    if (doFill) {
        memset(covBuf, 0, pixelCount * sizeof(f32));
        i32 iy0 = (i32) floorf(minY) - 1;
        i32 iy1 = (i32) ceilf(maxY) + 1;
        rasterizeFillMask(&flat, Shape_fillRuleField(s), dstW, dstH, iy0, iy1, covBuf);

        bool useGrad = Shape_hasFillGradField(s);
        Gradient grad = Shape_fillGradientField(s);
        u32 solidColor = Shape_fillRGBAField(s);

        for (u32 py = 0u; py < dstH; py++) {
            f32 ny = (((f32) py + 0.5f) - minY) / boxH;
            f32 *rowCov = covBuf + ((bytes) py * (bytes) dstW);
            u8 *dstRow = rgbaDst + ((bytes) py * (bytes) dstW * 4u);
            for (u32 px = 0u; px < dstW; px++) {
                f32 c = rowCov[px];
                if (c <= 0.0f)
                    continue;

                u32 rgba = solidColor;
                if (useGrad) {
                    f32 nx = (((f32) px + 0.5f) - minX) / boxW;
                    rgba = evalGradient(grad, nx, ny);
                }
                compositePixel(dstRow + (bytes) px * 4u, rgba, c * opacity);
            }
        }
    }

    if (doStroke) {
        memset(covBuf, 0, pixelCount * sizeof(f32));
        f32 avgScale = (fabsf(scaleX) + fabsf(scaleY)) * 0.5f;
        f32 halfW = Shape_strokeWidthField(s) * avgScale * 0.5f;
        if (halfW < 0.25f)
            halfW = 0.25f;

        for (u32 si = 0u; si < FlatCtx_subCount(&flat); si++) {
            const ShapeSubpath *subs = FlatCtx_subs(&flat);
            const ShapePt *pts = FlatCtx_pts(&flat);
            ShapeSubpath sub = subs[si];
            if (sub.count < 2u)
                continue;

            u32 segCount = sub.closed ? sub.count : sub.count - 1u;
            for (u32 vi = 0u; vi < segCount; vi++) {
                u32 viNext = (vi + 1u) % sub.count;
                stampStrokeSegment(covBuf, dstW, dstH,
                                   pts[sub.start + vi],
                                   pts[sub.start + viNext], halfW);
            }
        }

        bool useGrad = Shape_hasStrokeGradField(s);
        Gradient grad = Shape_strokeGradientField(s);
        u32 solidColor = Shape_strokeRGBAField(s);

        for (u32 py = 0u; py < dstH; py++) {
            f32 ny = (((f32) py + 0.5f) - minY) / boxH;
            f32 *rowCov = covBuf + ((bytes) py * (bytes) dstW);
            u8 *dstRow = rgbaDst + ((bytes) py * (bytes) dstW * 4u);
            for (u32 px = 0u; px < dstW; px++) {
                f32 c = rowCov[px];
                if (c <= 0.0f)
                    continue;

                u32 rgba = solidColor;
                if (useGrad) {
                    f32 nx = (((f32) px + 0.5f) - minX) / boxW;
                    rgba = evalGradient(grad, nx, ny);
                }
                compositePixel(dstRow + (bytes) px * 4u, rgba, c * opacity);
            }
        }
    }

    MemoryArena_free(Darling_arena(), covBuf);
    flatFree(&flat);
    return true;
}
