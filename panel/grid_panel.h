#ifndef DARLING_PANEL_GRID_PANEL_H
#define DARLING_PANEL_GRID_PANEL_H

/**
 * darling/panel/grid_panel.h -- uniform multi-column 2D grid layout container over Panel.
 * Places child Panels into a fixed-column grid with configurable horizontal and
 * vertical gaps and outer padding, automatically reflowing on resize.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("GridPanel")

typedef struct GridPanel GridPanel;

GridPanel *GridPanel_0();
GridPanel *GridPanel_1(u32 columns);
GridPanel *GridPanel_3(u32 columns, f32 width, f32 height);
#define GridPanel(...) CONSTRUCTOR_DISPATCH(GridPanel, __VA_ARGS__)
fn GridPanel_destroy(GridPanel *grid);

Panel *GridPanel_panel(const GridPanel *grid);
bool GridPanel_add(GridPanel *grid, Panel *child);
bool GridPanel_remove(GridPanel *grid, Panel *child);
#ifndef DARLING_PANEL_IMPL
#define GridPanel_add(grid, child) (GridPanel_add)((grid), Panel_as(child))
#define GridPanel_remove(grid, child) (GridPanel_remove)((grid), Panel_as(child))
#endif
fn GridPanel_setColumns(GridPanel *grid, u32 columns);
u32 GridPanel_columns(const GridPanel *grid);
fn GridPanel_setGap(GridPanel *grid, f32 gapX, f32 gapY);
fn GridPanel_setPadding(GridPanel *grid, f32 padX, f32 padY);
fn GridPanel_setRowHeight(GridPanel *grid, f32 rowHeight);
f32 GridPanel_rowHeight(const GridPanel *grid);
fn GridPanel_layout(GridPanel *grid);

#endif
