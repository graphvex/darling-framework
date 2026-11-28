#ifndef DARLING_CANVAS_CANVAS_INTERNAL_H
#define DARLING_CANVAS_CANVAS_INTERNAL_H

/**
 * darling/canvas/canvas_internal.h -- internal storage layout for Canvas
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "canvas/canvas.h"

/**
 * Canvas storage inheriting Panel at offset 0.
 *
 * Panel base    - embedded host Panel
 * SvgPanel *svg - owned child SvgPanel handling Shape raster cache
 * f32 viewW     - logical coordinate width mapped to [0, viewW]
 * f32 viewH     - logical coordinate height mapped to [0, viewH]
 */
struct Canvas {
    ContentPanel base;
    SvgPanel *svg;
    f32 viewW;
    f32 viewH;
};

#endif
