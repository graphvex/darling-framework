#ifndef DARLING_PANEL_TABLE_PANEL_H
#define DARLING_PANEL_TABLE_PANEL_H

/**
 * darling/panel/table_panel.h -- multi-column data-grid TablePanel with
 * sortable headers, draggable column dividers, zebra striping, row selection,
 * and X+Y ScrollPanel body over darling Panel.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("TableAlign")

/**
 * Horizontal text alignment for a TablePanel column.
 *
 * TABLE_ALIGN_LEFT   - left-aligned cell text
 * TABLE_ALIGN_CENTER - centered cell text
 * TABLE_ALIGN_RIGHT  - right-aligned cell text
 */
typedef enum TableAlign {
    TABLE_ALIGN_LEFT   = 0,
    TABLE_ALIGN_CENTER = 1,
    TABLE_ALIGN_RIGHT  = 2
} TableAlign;

;;CLASSNAME("TablePanel")

typedef struct TablePanel TablePanel;

typedef fn (*TableRowSelectFn)(TablePanel *table, i32 rowIndex, any userdata);
typedef fn (*TableSortFn)(TablePanel *table, u32 colIndex, bool ascending, any userdata);

TablePanel *TablePanel_0();
TablePanel *TablePanel_2(f32 width, f32 height);
#define TablePanel(...) CONSTRUCTOR_DISPATCH(TablePanel, __VA_ARGS__)
fn TablePanel_destroy(TablePanel *table);

Panel *TablePanel_panel(const TablePanel *table);

i32 TablePanel_addColumn(TablePanel *table, string title, f32 width,
                         TableAlign align, bool sortable);
i32 TablePanel_addRow(TablePanel *table, const string *cells, u32 cellCount);
fn TablePanel_setCellText(TablePanel *table, u32 row, u32 col, string text);
fn TablePanel_setCellPanelRaw(TablePanel *table, u32 row, u32 col, Panel *cell);
#define TablePanel_setCellPanel(table, row, col, cellLike) \
    TablePanel_setCellPanelRaw((table), (row), (col), Panel_as(cellLike))

fn TablePanel_sortByColumn(TablePanel *table, u32 col, bool ascending);
fn TablePanel_clearRows(TablePanel *table);

u32 TablePanel_columnCount(const TablePanel *table);
u32 TablePanel_rowCount(const TablePanel *table);
i32 TablePanel_selectedRow(const TablePanel *table);
fn TablePanel_setSelectedRow(TablePanel *table, i32 row);

fn TablePanel_setRowHeight(TablePanel *table, f32 height);
fn TablePanel_setHeaderHeight(TablePanel *table, f32 height);
fn TablePanel_setStriped(TablePanel *table, bool striped);

fn TablePanel_onRowSelect(TablePanel *table, TableRowSelectFn cb, any userdata);
fn TablePanel_onSort(TablePanel *table, TableSortFn cb, any userdata);

fn TablePanel_onResolveLayout(TablePanel *table, Rect resolvedRect);
fn TablePanel_onCleanup(TablePanel *table);

#endif
