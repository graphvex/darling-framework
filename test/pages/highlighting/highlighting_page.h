#ifndef DARLING_TEST_PAGES_HIGHLIGHTING_PAGE_H
#define DARLING_TEST_PAGES_HIGHLIGHTING_PAGE_H

/**
 * darling/test/pages/highlighting/highlighting_page.h -- placeholder page for
 * upcoming glyph hit-testing and drag-selection highlighting.
 */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("HighlightingPage")

typedef struct HighlightingPage HighlightingPage;

HighlightingPage *HighlightingPage_3(const DemoTheme *theme, f32 width, f32 height);
#define HighlightingPage(theme, width, height) HighlightingPage_3((theme), (width), (height))
fn HighlightingPage_destroy(HighlightingPage *page);
Panel *HighlightingPage_panel(const HighlightingPage *page);

#endif
