#ifndef DARLING_TEST_PAGES_MARKDOWN_PAGE_H
#define DARLING_TEST_PAGES_MARKDOWN_PAGE_H

/**
 * darling/test/pages/markdown/markdown_page.h -- placeholder page for upcoming
 * MarkdownPanel + UTF-8 word-wrapping.
 */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("MarkdownPage")

typedef struct MarkdownPage MarkdownPage;

MarkdownPage *MarkdownPage_3(const DemoTheme *theme, f32 width, f32 height);
#define MarkdownPage(theme, width, height) MarkdownPage_3((theme), (width), (height))
fn MarkdownPage_destroy(MarkdownPage *page);
Panel *MarkdownPage_panel(const MarkdownPage *page);

#endif
