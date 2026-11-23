#ifndef DARLING_TEST_PAGES_TEXT_PAGE_H
#define DARLING_TEST_PAGES_TEXT_PAGE_H

/** darling/test/pages/text/text_page.h -- CoreText R8 glyph-atlas typography page. */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("TextPage")

typedef struct TextPage TextPage;

TextPage *TextPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TextPage(theme, width, height) TextPage_3((theme), (width), (height))
fn TextPage_destroy(TextPage *page);
Panel *TextPage_panel(const TextPage *page);

#endif
