#ifndef DARLING_SHAPE_SHAPE_H
#define DARLING_SHAPE_SHAPE_H

/**
 * darling/shape/shape.h -- retained 2D vector path Shape and CPU rasterizer.
 */

#include "vex.h"
#include "collage.h"

;;CLASSNAME("ShapeFillRule")

/**
 * Winding rule used when rasterizing filled Shape subpaths.
 *
 * SHAPE_FILL_NONZERO - non-zero winding number rule
 * SHAPE_FILL_EVENODD - even-odd parity rule
 */
typedef enum ShapeFillRule {
    SHAPE_FILL_NONZERO = 0,
    SHAPE_FILL_EVENODD = 1
} ShapeFillRule;

;;CLASSNAME("Shape")

/** Retained 2D vector path with fill/stroke styling and 4x supersampled rasterizer. */
CLASS(Shape);
static inline Shape Shape_zero()
{
    Shape out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


Shape Shape_0();
#define Shape(...) CONSTRUCTOR_DISPATCH(Shape, __VA_ARGS__)
fn Shape_destroy(Shape *s);
fn Shape_clear(Shape s);

bool Shape_moveTo(Shape s, f32 x, f32 y);
bool Shape_lineTo(Shape s, f32 x, f32 y);
bool Shape_quadTo(Shape s, f32 cx, f32 cy, f32 x, f32 y);
bool Shape_cubicTo(Shape s, f32 c1x, f32 c1y, f32 c2x, f32 c2y, f32 x, f32 y);
bool Shape_arcTo(Shape s, f32 rx, f32 ry, f32 xAxisRotDeg, bool largeArc, bool sweep, f32 x, f32 y);
bool Shape_close(Shape s);

bool Shape_addRect(Shape s, f32 x, f32 y, f32 w, f32 h, f32 rx, f32 ry);
bool Shape_addCircle(Shape s, f32 cx, f32 cy, f32 r);
bool Shape_addEllipse(Shape s, f32 cx, f32 cy, f32 rx, f32 ry);
bool Shape_addPolygon(Shape s, const f32 *xy, u32 ptCount, bool closed);

fn Shape_setFillColor(Shape s, u32 rgba);
fn Shape_setFillGradient(Shape s, Gradient grad);
fn Shape_setFillRule(Shape s, ShapeFillRule rule);
fn Shape_setStrokeColor(Shape s, u32 rgba);
fn Shape_setStrokeGradient(Shape s, Gradient grad);
fn Shape_setStrokeWidth(Shape s, f32 w);
fn Shape_setOpacity(Shape s, f32 op);

Rect Shape_bounds(Shape s);
u32 Shape_commandCount(Shape s);

bool Shape_rasterize(Shape s, u8 *rgbaDst, u32 dstW, u32 dstH,
                     f32 scaleX, f32 scaleY, f32 offsetX, f32 offsetY);

#endif
