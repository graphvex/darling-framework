#ifndef DARLING_PANEL_SVG_PANEL_H
#define DARLING_PANEL_SVG_PANEL_H

/**
 * darling/panel/svg_panel.h -- retained SVG display Panel inheriting Panel
 * at offset 0 with GraphicsImage rasterization cache.
 */

#include "vex.h"
#include "panel/panel.h"
#include "shape/shape.h"
#include "shape/svg.h"

;;CLASSNAME("SvgPanel")

typedef struct SvgPanel SvgPanel;

SvgPanel *SvgPanel_0();
SvgPanel *SvgPanel_2(f32 width, f32 height);
#define SvgPanel(...) CONSTRUCTOR_DISPATCH(SvgPanel, __VA_ARGS__)
fn SvgPanel_destroy(SvgPanel *p);

Panel *SvgPanel_panel(const SvgPanel *p);
fn SvgPanel_bindGraphics(SvgPanel *p, Graphics *g, VideoArena *arena);

bool SvgPanel_setSvg(SvgPanel *p, string xml);
bool SvgPanel_loadFile(SvgPanel *p, string path);
bool SvgPanel_addShape(SvgPanel *p, Shape *shape);
fn SvgPanel_clear(SvgPanel *p);
u32 SvgPanel_shapeCount(const SvgPanel *p);
fn SvgPanel_setFitMode(SvgPanel *p, ImageFitMode fitMode);

#endif
