#ifndef DARLING_GRAPH_PLOT_INTERNAL_H
#define DARLING_GRAPH_PLOT_INTERNAL_H

/**
 * darling/graph/plot_internal.h -- internal storage layout for Plot inheriting
 * Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "graph/plot.h"

#define PLOT_NAME_CAP     64u
#define PLOT_TITLE_CAP    128u
#define PLOT_AXIS_TXT_CAP 32u

/**
 * Single data series owned by Plot.
 *
 * utf8 name[]    - NUL-terminated series name for legend
 * f32 *values    - arena-owned copy of sample values
 * u32 count      - number of samples
 * u32 colorRGBA  - packed RGBA8 series stroke/fill color
 */
typedef struct PlotSeries {
    utf8 name[PLOT_NAME_CAP];
    f32 *values;
    u32 count;
    u32 colorRGBA;
} PlotSeries;

/**
 * Plot storage inheriting Panel at offset 0.
 *
 * Panel base          - embedded chart container Panel
 * Canvas *canvas      - owned child vector Canvas
 * Panel *legendRow    - owned child legend pill container Panel
 * Label *titleLabel   - optional chart title Label
 * Label *axisLabels[] - min, mid, max Y-axis Labels
 * utf8 title[]        - NUL-terminated owned title text
 * utf8 axisTexts[][]  - NUL-terminated owned axis value buffers
 * PlotSeries *series  - arena-owned growable series array
 * u32 seriesCount     - active series count
 * u32 seriesCap       - allocated series capacity
 * PlotMode mode       - rendering mode (LINE / BAR / AREA / SPARKLINE)
 * f32 minY            - computed NaN/Inf-safe minimum Y bound
 * f32 maxY            - computed NaN/Inf-safe maximum Y bound
 * f32 lastW           - width used for last chart rebuild
 * f32 lastH           - height used for last chart rebuild
 * bool dirty          - true when series or mode changed
 */
struct Plot {
    ContentPanel base;
    Canvas *canvas;
    Panel *legendRow;
    Label *titleLabel;
    Label *axisLabels[3];
    utf8 title[PLOT_TITLE_CAP];
    utf8 axisTexts[3][PLOT_AXIS_TXT_CAP];
    PlotSeries *series;
    u32 seriesCount;
    u32 seriesCap;
    PlotMode mode;
    f32 minY;
    f32 maxY;
    f32 lastW;
    f32 lastH;
    bool dirty;
};

#endif
