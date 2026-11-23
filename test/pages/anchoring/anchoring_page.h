#ifndef DARLING_TEST_PAGES_ANCHORING_PAGE_H
#define DARLING_TEST_PAGES_ANCHORING_PAGE_H

/** darling/test/pages/anchoring/anchoring_page.h -- 9-point PanelAnchor + FlexPanel page. */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("AnchoringPage")

typedef struct AnchoringPage AnchoringPage;

AnchoringPage *AnchoringPage_3(const DemoTheme *theme, f32 width, f32 height);
#define AnchoringPage(theme, width, height) AnchoringPage_3((theme), (width), (height))
fn AnchoringPage_destroy(AnchoringPage *page);
Panel *AnchoringPage_panel(const AnchoringPage *page);
Panel *AnchoringPage_anchorBox(const AnchoringPage *page, u32 index);

#endif
