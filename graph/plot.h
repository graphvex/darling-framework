#ifndef DARLING_GRAPH_PLOT_H
#define DARLING_GRAPH_PLOT_H

/**
 * darling/graph/plot.h -- data visualization Plot widget inheriting Panel at
 * offset 0 wrapping Canvas with line, bar, area, and sparkline modes, gridlines,
 * axis bounds labels, legend pills, and NaN/Inf-safe bounds calculation.
 */

#include "vex.h"
#include "panel/panel.h"
#include "canvas/canvas.h"

;;CLASSNAME("PlotMode")

/**
 * Visualization mode for Plot data series rendering.
 *
 * PLOT_LINE      - gridlines, axes, legend, and multi-series polylines
 * PLOT_BAR       - gridlines, axes, legend, and grouped vertical bars
 * PLOT_AREA      - gridlines, axes, legend, and shaded area fills
 * PLOT_SPARKLINE - minimal full-bleed polyline/area without axes or legend
 */
typedef enum PlotMode {
    PLOT_LINE      = 0,
    PLOT_BAR       = 1,
    PLOT_AREA      = 2,
    PLOT_SPARKLINE = 3
} PlotMode;

;;CLASSNAME("Plot")

typedef struct Plot Plot;

Plot *Plot_0();
Plot *Plot_2(f32 width, f32 height);
#define Plot(...) CONSTRUCTOR_DISPATCH(Plot, __VA_ARGS__)
fn Plot_destroy(Plot *plot);

Panel *Plot_panel(const Plot *plot);
Canvas *Plot_canvas(const Plot *plot);
fn Plot_bindGraphics(Plot *plot, Graphics *g, ImageArena *arena);

i32 Plot_addSeries(Plot *plot, string name, const f32 *values, u32 count, u32 colorRGBA);
fn Plot_clear(Plot *plot);
fn Plot_setMode(Plot *plot, PlotMode mode);
PlotMode Plot_mode(const Plot *plot);
fn Plot_setTitle(Plot *plot, string title);

u32 Plot_seriesCount(const Plot *plot);
f32 Plot_minY(const Plot *plot);
f32 Plot_maxY(const Plot *plot);

#endif
