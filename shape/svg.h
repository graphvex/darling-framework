#ifndef DARLING_SHAPE_SVG_H
#define DARLING_SHAPE_SVG_H

/**
 * darling/shape/svg.h -- SVG 1.1 subset parser and GraphicsImage rasterizer.
 */

#include "vex.h"
#include "collage.h"
#include "shape/shape.h"

;;CLASSNAME("SvgDocument")

/** Parsed SVG document holding viewBox and retained Shape layers. */
CLASS(SvgDocument);
static inline SvgDocument SvgDocument_zero()
{
    SvgDocument out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


SvgDocument Svg_parse(string xml);
SvgDocument Svg_loadFile(string path);
fn Svg_destroy(SvgDocument doc);

Rect Svg_viewBox(SvgDocument doc);
u32 Svg_shapeCount(SvgDocument doc);
Shape Svg_shapeAt(SvgDocument doc, u32 idx);

bool Svg_rasterize(SvgDocument doc, Graphics g, ImageArena arena,
                   u32 w, u32 h, GraphicsImage *outImage);

#endif
