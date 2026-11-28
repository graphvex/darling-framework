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
typedef struct SvgDocument SvgDocument;

SvgDocument *Svg_parse(string xml);
SvgDocument *Svg_loadFile(string path);
fn Svg_destroy(SvgDocument *doc);

Rect Svg_viewBox(const SvgDocument *doc);
u32 Svg_shapeCount(const SvgDocument *doc);
const Shape *Svg_shapeAt(const SvgDocument *doc, u32 idx);

bool Svg_rasterize(const SvgDocument *doc, Graphics *g, ImageArena *arena,
                   u32 w, u32 h, GraphicsImage *outImage);

#endif
