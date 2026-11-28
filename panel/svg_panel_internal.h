#ifndef DARLING_PANEL_SVG_PANEL_INTERNAL_H
#define DARLING_PANEL_SVG_PANEL_INTERNAL_H

/**
 * darling/panel/svg_panel_internal.h -- internal SvgPanel layout inheriting
 * Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/svg_panel.h"

/**
 * SvgPanel storage inheriting Panel at offset 0.
 *
 * Panel base              - embedded host Panel
 * SvgDocument *doc        - owned parsed SVG document (or nullptr)
 * Shape **extraShapes     - owned array of custom Shape pointers
 * u32 extraCount          - active custom shape count
 * u32 extraCap            - allocated custom shape capacity
 * Graphics *graphics      - borrowed Graphics device for raster cache
 * ImageArena *videoArena  - borrowed ImageArena for raster cache
 * GraphicsImage cachedImg - cached rasterized GraphicsImage
 * u32 cachedW             - cached pixel width
 * u32 cachedH             - cached pixel height
 * ImageFitMode fitMode    - image fit policy (CONTAIN or STRETCH)
 * bool dirty              - true when raster cache needs rebuild
 */
struct SvgPanel {
    LeafPanel base;
    SvgDocument *doc;
    Shape **extraShapes;
    u32 extraCount;
    u32 extraCap;
    Graphics *graphics;
    ImageArena *videoArena;
    GraphicsImage cachedImg;
    u32 cachedW;
    u32 cachedH;
    ImageFitMode fitMode;
    bool dirty;
};

fn SvgPanel_onResolveLayout(SvgPanel *p, Rect resolvedRect);
fn SvgPanel_onCleanup(SvgPanel *p);

#endif
