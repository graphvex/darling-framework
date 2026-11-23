#ifndef DARLING_TEST_PAGES_WIDGETS_PAGE_H
#define DARLING_TEST_PAGES_WIDGETS_PAGE_H

/**
 * darling/test/pages/widgets/widgets_page.h -- TabPanel, ScrollPanel, FlexPanel,
 * CardPanel, and Button composition showcase page.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"
#include "panel/tab_panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("WidgetsPage")

typedef struct WidgetsPage WidgetsPage;

WidgetsPage *WidgetsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define WidgetsPage(theme, width, height) WidgetsPage_3((theme), (width), (height))
fn WidgetsPage_destroy(WidgetsPage *page);
Panel *WidgetsPage_panel(const WidgetsPage *page);
ScrollPanel *WidgetsPage_scroll(const WidgetsPage *page);
TabPanel *WidgetsPage_tabs(const WidgetsPage *page);
Panel *WidgetsPage_scrollDownButtonPanel(const WidgetsPage *page);

#endif
