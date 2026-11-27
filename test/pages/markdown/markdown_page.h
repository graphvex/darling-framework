#ifndef DARLING_TEST_PAGES_MARKDOWN_PAGE_H
#define DARLING_TEST_PAGES_MARKDOWN_PAGE_H

/**
 * darling/test/pages/markdown/markdown_page.h -- showcase for live
 * MarkdownPanel rendering Default (CommonMark), GitHub (strict GFM + alerts +
 * interactive task lists), and Discord (clickable spoilers, subtext, underline,
 * timestamps, and mentions) dialects.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/markdown_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("MarkdownPage")

/**
 * State container for the MarkdownPanel exhibit.
 *
 * Panel *root                  - scrollable root panel
 * FlexPanel *flow              - vertical page flow
 * MarkdownPanel *md            - live MarkdownPanel widget
 * Button *flavorBtns[3]        - flavor switcher buttons (Default/GitHub/Discord)
 * Label *flavorReadout         - active flavor badge label
 * MarkdownFlavor activeFlavor  - currently active MarkdownFlavor
 */
typedef struct MarkdownPage {
    Panel *root;
    FlexPanel *flow;
    MarkdownPanel *md;
    Button *flavorBtns[3];
    Label *flavorReadout;
    MarkdownFlavor activeFlavor;
} MarkdownPage;

MarkdownPage *MarkdownPage_3(const DemoTheme *theme, f32 width, f32 height);
#define MarkdownPage(theme, width, height) MarkdownPage_3((theme), (width), (height))
fn MarkdownPage_destroy(MarkdownPage *page);
Panel *MarkdownPage_panel(const MarkdownPage *page);
MarkdownPanel *MarkdownPage_markdownPanel(const MarkdownPage *page);

#endif
