#ifndef DARLING_TEST_PAGES_COLLAPSE_LIST_PAGE_H
#define DARLING_TEST_PAGES_COLLAPSE_LIST_PAGE_H

/**
 * darling/test/pages/collapse_list/collapse_list_page.h -- showcase for
 * CollapseListPanel hierarchical file-explorer tree with badges, Expand All /
 * Collapse All controls, and selected node readout.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "list/collapse_list_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("CollapseListPage")

/**
 * State container for the CollapseListPanel exhibit.
 *
 * Panel *root             - scrollable root panel
 * FlexPanel *flow         - vertical page flow
 * CollapseListPanel *tree - hierarchical file-explorer tree
 * Label *readout          - selected node readout
 * utf8 readoutBuf[]       - formatted readout string buffer
 */
typedef struct CollapseListPage {
    Panel *root;
    FlexPanel *flow;
    CollapseListPanel *tree;
    Label *readout;
    utf8 readoutBuf[160];
} CollapseListPage;

CollapseListPage *CollapseListPage_3(const DemoTheme *theme, f32 width, f32 height);
#define CollapseListPage(theme, w, h) CollapseListPage_3((theme), (w), (h))
fn CollapseListPage_destroy(CollapseListPage *page);
Panel *CollapseListPage_panel(const CollapseListPage *page);

#endif
