#ifndef DARLING_TEST_PAGES_BORDERS_PAGE_H
#define DARLING_TEST_PAGES_BORDERS_PAGE_H

/**
 * darling/test/pages/borders/borders_page.h -- showcase for uniform borders
 * (0.5px hairline to 12px), translucent borders, hover-animated borders, and
 * true per-edge CSS borders via Panel_setBorderWidths.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"

;;CLASSNAME("BordersPage")

/**
 * State container for the Borders exhibit.
 *
 * Panel *root     - scrollable root panel
 * FlexPanel *flow - vertical page flow
 */
typedef struct BordersPage {
    Panel *root;
    FlexPanel *flow;
} BordersPage;

BordersPage *BordersPage_3(const DemoTheme *theme, f32 width, f32 height);
#define BordersPage(theme, w, h) BordersPage_3((theme), (w), (h))
fn BordersPage_destroy(BordersPage *page);
Panel *BordersPage_panel(const BordersPage *page);

#endif
