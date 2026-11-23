#ifndef DARLING_TEST_PAGES_IMAGES_PAGE_H
#define DARLING_TEST_PAGES_IMAGES_PAGE_H

/** darling/test/pages/images/images_page.h -- GPU image & compositor scope blur page. */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("ImagesPage")

typedef struct ImagesPage ImagesPage;

ImagesPage *ImagesPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ImagesPage(theme, width, height) ImagesPage_3((theme), (width), (height))
fn ImagesPage_destroy(ImagesPage *page);
Panel *ImagesPage_panel(const ImagesPage *page);
GraphicsImage ImagesPage_scopeImage(const ImagesPage *page, u32 index);

#endif
