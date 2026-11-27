#ifndef DARLING_CANVAS_CANVAS_H
#define DARLING_CANVAS_CANVAS_H

/**
 * darling/canvas/canvas.h -- retained 2D vector drawing Canvas widget inheriting
 * Panel at offset 0 and delegating cached rasterization to an owned SvgPanel.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/svg_panel.h"

;;CLASSNAME("Canvas")

typedef struct Canvas Canvas;

Canvas *Canvas_0();
Canvas *Canvas_2(f32 width, f32 height);
#define Canvas(...) CONSTRUCTOR_DISPATCH(Canvas, __VA_ARGS__)
fn Canvas_destroy(Canvas *canvas);

Panel *Canvas_panel(const Canvas *canvas);
SvgPanel *Canvas_svgPanel(const Canvas *canvas);
fn Canvas_bindGraphics(Canvas *canvas, Graphics *g, VideoArena *arena);
fn Canvas_clear(Canvas *canvas);
u32 Canvas_shapeCount(const Canvas *canvas);

bool Canvas_drawRect(Canvas *canvas, f32 x, f32 y, f32 w, f32 h, f32 rx,
                     u32 fillRGBA, u32 strokeRGBA, f32 strokeW);
bool Canvas_drawCircle(Canvas *canvas, f32 cx, f32 cy, f32 r,
                       u32 fillRGBA, u32 strokeRGBA, f32 strokeW);
bool Canvas_drawLine(Canvas *canvas, f32 x0, f32 y0, f32 x1, f32 y1,
                     u32 colorRGBA, f32 strokeW);
bool Canvas_drawPolyline(Canvas *canvas, const f32 *xy, u32 ptCount,
                         u32 colorRGBA, f32 strokeW);
bool Canvas_drawPolygon(Canvas *canvas, const f32 *xy, u32 ptCount,
                        u32 fillRGBA, u32 strokeRGBA, f32 strokeW);

#endif
