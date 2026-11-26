#ifndef DARLING_TEST_PAGES_ANCHORING_PAGE_H
#define DARLING_TEST_PAGES_ANCHORING_PAGE_H

/**
 * darling/test/pages/anchoring/anchoring_page.h -- interactive drag-resizable
 * anchor stage showcasing all 9 PanelAnchor + pivot points, 4-edge stickiness,
 * margin/padding insets, and a min/max location-clamped draggable puck.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "label/label.h"
#include "app/demo_shell.h"

;;CLASSNAME("AnchoringPage")

/**
 * State container for the interactive Anchors showcase page.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *pageFlow  - vertical page flow
 * Panel *stage         - drag-resizable 9-point anchor stage (Panel_setResizable)
 * Panel *badges[9]     - all 9 PanelAnchor + pivot badges inside stage
 * Label *stageReadout  - live stage width x height readout
 * utf8 sizeBuf[]       - formatted size string buffer
 */
typedef struct AnchoringPage {
    Panel *root;
    FlexPanel *pageFlow;
    Panel *stage;
    Panel *badges[9];
    Label *stageReadout;
    utf8 sizeBuf[128];
} AnchoringPage;

AnchoringPage *AnchoringPage_3(const DemoTheme *theme, f32 width, f32 height);
#define AnchoringPage(theme, width, height) AnchoringPage_3((theme), (width), (height))
fn AnchoringPage_destroy(AnchoringPage *page);
Panel *AnchoringPage_panel(const AnchoringPage *page);
Panel *AnchoringPage_anchorBox(const AnchoringPage *page, u32 index);
Panel *AnchoringPage_stage(const AnchoringPage *page);

#endif
