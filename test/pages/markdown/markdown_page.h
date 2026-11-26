#ifndef DARLING_TEST_PAGES_MARKDOWN_PAGE_H
#define DARLING_TEST_PAGES_MARKDOWN_PAGE_H

/**
 * darling/test/pages/markdown/markdown_page.h -- showcase for live
 * MarkdownPanel rendering headings, inline formatting, code blocks, lists,
 * blockquotes, horizontal rules, and embedded pipe tables.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/markdown_panel.h"
#include "label/label.h"

;;CLASSNAME("MarkdownPage")

/**
 * State container for the MarkdownPanel exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * MarkdownPanel *md    - live MarkdownPanel widget
 */
typedef struct MarkdownPage {
    Panel *root;
    FlexPanel *flow;
    MarkdownPanel *md;
} MarkdownPage;

MarkdownPage *MarkdownPage_3(const DemoTheme *theme, f32 width, f32 height);
#define MarkdownPage(theme, width, height) MarkdownPage_3((theme), (width), (height))
fn MarkdownPage_destroy(MarkdownPage *page);
Panel *MarkdownPage_panel(const MarkdownPage *page);

#endif
