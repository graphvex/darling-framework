#ifndef DARLING_TEST_PAGES_WIDGETS_PAGE_H
#define DARLING_TEST_PAGES_WIDGETS_PAGE_H

/**
 * darling/test/pages/widgets/widgets_page.h -- responsive TabPanel, LayoutPanel,
 * ScrollPanel, FlexPanel, CardPanel, and Button composition showcase page.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"
#include "panel/flex_panel.h"
#include "panel/layout_panel.h"
#include "panel/tab_panel.h"
#include "panel/card_panel.h"
#include "button/button.h"
#include "app/demo_shell.h"

;;CLASSNAME("WidgetsPage")

/**
 * State container for the responsive Controls & Tabs showcase page.
 *
 * Panel *root          - root panel stretched by outer ScrollPanel/LayoutPanel
 * TabPanel *tabs       - 4-edge sticky TabPanel resizing with the page
 * LayoutPanel *tabSplit - inner LayoutPanel("0[1|2]") splitting list and controls
 * ScrollPanel *scroll  - responsive scrollable row list
 * FlexPanel *list      - FLEX_STRETCH column of rows
 * FlexPanel *controls  - anchored right control column
 * Button *upBtn / downBtn / topBtn - list scroll control buttons
 * CardPanel *cards[3]  - draggable CardPanels inside Card Grid tab
 */
typedef struct WidgetsPage {
    Panel *root;
    TabPanel *tabs;
    LayoutPanel *tabSplit;
    ScrollPanel *scroll;
    FlexPanel *list;
    FlexPanel *controls;
    Button *upBtn;
    Button *downBtn;
    Button *topBtn;
    CardPanel *cards[3];
} WidgetsPage;

WidgetsPage *WidgetsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define WidgetsPage(theme, width, height) WidgetsPage_3((theme), (width), (height))
fn WidgetsPage_destroy(WidgetsPage *page);
Panel *WidgetsPage_panel(const WidgetsPage *page);
ScrollPanel *WidgetsPage_scroll(const WidgetsPage *page);
TabPanel *WidgetsPage_tabs(const WidgetsPage *page);
Panel *WidgetsPage_scrollDownButtonPanel(const WidgetsPage *page);

#endif
