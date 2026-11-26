#ifndef DARLING_TEST_PAGES_LIST_PAGE_H
#define DARLING_TEST_PAGES_LIST_PAGE_H

/**
 * darling/test/pages/list/list_page.h -- showcase for ListPanel in vertical,
 * horizontal, and wrapping orientations with live spacing controls and
 * selection readout.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "list/list_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("ListPage")

/**
 * State container for the ListPanel exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * ListPanel *vertList  - LIST_VERTICAL showcase list
 * ListPanel *horizList - LIST_HORIZONTAL showcase list
 * ListPanel *wrapList  - LIST_WRAP showcase list
 * Label *readout       - live spacing and selection readout
 * f32 spacingH         - vertical item spacing in pixels
 * f32 spacingW         - horizontal item spacing in pixels
 * utf8 readoutBuf[]    - formatted readout string buffer
 */
typedef struct ListPage {
    Panel *root;
    FlexPanel *flow;
    ListPanel *vertList;
    ListPanel *horizList;
    ListPanel *wrapList;
    Label *readout;
    f32 spacingH;
    f32 spacingW;
    utf8 readoutBuf[160];
} ListPage;

ListPage *ListPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ListPage(theme, w, h) ListPage_3((theme), (w), (h))
fn ListPage_destroy(ListPage *page);
Panel *ListPage_panel(const ListPage *page);

#endif
