#ifndef DARLING_TEST_PAGES_TABLE_PAGE_H
#define DARLING_TEST_PAGES_TABLE_PAGE_H

/**
 * darling/test/pages/table/table_page.h -- showcase for TablePanel with
 * 5 sortable/resizable columns, 14 rows, zebra striping, and selection readout.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/table_panel.h"
#include "label/label.h"

;;CLASSNAME("TablePage")

/**
 * State container for the TablePanel exhibit.
 *
 * Panel *root       - scrollable root panel
 * FlexPanel *flow   - vertical page flow
 * TablePanel *table - 5-column data grid
 * Label *readout    - active sort and row selection readout
 * utf8 readoutBuf[] - formatted readout string buffer
 */
typedef struct TablePage {
    Panel *root;
    FlexPanel *flow;
    TablePanel *table;
    Label *readout;
    utf8 readoutBuf[160];
} TablePage;

TablePage *TablePage_3(const DemoTheme *theme, f32 width, f32 height);
#define TablePage(theme, w, h) TablePage_3((theme), (w), (h))
fn TablePage_destroy(TablePage *page);
Panel *TablePage_panel(const TablePage *page);

#endif
