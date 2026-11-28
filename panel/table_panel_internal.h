#ifndef DARLING_PANEL_TABLE_PANEL_INTERNAL_H
#define DARLING_PANEL_TABLE_PANEL_INTERNAL_H

/**
 * darling/panel/table_panel_internal.h -- internal storage for TablePanel
 * embedding Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/table_panel.h"

#define TABLE_TITLE_CAP 96u
#define TABLE_CELL_CAP  192u

/**
 * Column descriptor owned by TablePanel.
 *
 * TablePanel *owner   - back-pointer to owning TablePanel
 * u32 colIndex        - 0-based column index
 * utf8 title[]        - NUL-terminated column header title
 * f32 width           - column width in Frame units
 * TableAlign align    - horizontal alignment for cells in this column
 * bool sortable       - true when clicking header sorts by this column
 * Panel *headerCell   - clickable header cell Panel inside headerBar
 * Label *headerLabel  - header title + sort indicator Label
 * Panel *divider      - draggable right-edge column resize handle
 */
typedef struct TableColumn {
    TablePanel *owner;
    u32 colIndex;
    utf8 title[TABLE_TITLE_CAP];
    f32 width;
    TableAlign align;
    bool sortable;
    Panel *headerCell;
    Label *headerLabel;
    Panel *divider;
} TableColumn;

/**
 * Single cell storage inside a TableRow.
 *
 * utf8 text[]       - NUL-terminated cell string
 * Panel *cellBox    - cell container Panel inside rowPanel
 * Label *label      - text Label when using text mode
 * Panel *customView - optional custom Panel replacing text label
 */
typedef struct TableCell {
    utf8 text[TABLE_CELL_CAP];
    Panel *cellBox;
    Label *label;
    Panel *customView;
} TableCell;

/**
 * Row record owned by TablePanel.
 *
 * TableCell *cells - growable arena-allocated array of cells
 * u32 cellCap      - allocated cell capacity
 * Panel *rowPanel  - mounted row Panel inside bodyScroll content
 */
typedef struct TableRow {
    TableCell *cells;
    u32 cellCap;
    Panel *rowPanel;
} TableRow;

/**
 * TablePanel storage inheriting Panel at offset 0.
 *
 * Panel base                 - embedded host Panel
 * Panel *headerClip          - clipped top header viewport Panel
 * Panel *headerBar           - horizontally offset header strip inside headerClip
 * ScrollPanel *bodyScroll    - X+Y scrollable body viewport
 * TableColumn *columns       - growable column array
 * u32 columnCount            - active column count
 * u32 columnCap              - allocated column capacity
 * TableRow *rows             - growable row array
 * u32 rowCount               - active row count
 * u32 rowCap                 - allocated row capacity
 * i32 selectedRow            - selected row index (-1 = none)
 * i32 sortColumn             - currently sorted column (-1 = none)
 * bool sortAscending         - current sort direction
 * f32 rowHeight              - body row height in Frame units
 * f32 headerHeight           - header bar height in Frame units
 * bool striped               - zebra striping toggle
 * TableRowSelectFn onSelectCb - optional row selection callback
 * any onSelectUd             - row selection callback userdata
 * TableSortFn onSortCb       - optional sort callback
 * any onSortUd               - sort callback userdata
 */
struct TablePanel {
    ContentPanel base;
    Panel *headerClip;
    Panel *headerBar;
    ScrollPanel *bodyScroll;
    TableColumn *columns;
    u32 columnCount;
    u32 columnCap;
    TableRow *rows;
    u32 rowCount;
    u32 rowCap;
    i32 selectedRow;
    i32 sortColumn;
    bool sortAscending;
    f32 rowHeight;
    f32 headerHeight;
    bool striped;
    TableRowSelectFn onSelectCb;
    any onSelectUd;
    TableSortFn onSortCb;
    any onSortUd;
};

#endif
