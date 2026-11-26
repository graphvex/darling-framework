#ifndef DARLING_TEST_PAGES_PANELS_PAGE_H
#define DARLING_TEST_PAGES_PANELS_PAGE_H

/**
 * darling/test/pages/panels/panels_page.h -- showcase for deep Panel
 * hierarchy composition (6+ levels), sibling Z-order control, padding vs
 * margin insets, and translucent colored panel stacking.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("PanelsPage")

/**
 * State container for the Panel Composition & Hierarchy exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *zCardA        - sibling Z-order card A
 * Panel *zCardB        - sibling Z-order card B
 * Panel *zCardC        - sibling Z-order card C
 * Label *zReadout      - live Z-index readout
 * i32 zA               - Z-index for card A
 * i32 zB               - Z-index for card B
 * i32 zC               - Z-index for card C
 * utf8 readoutBuf[128] - formatted Z-order readout buffer
 */
typedef struct PanelsPage {
    Panel *root;
    FlexPanel *flow;
    Panel *zCardA;
    Panel *zCardB;
    Panel *zCardC;
    Label *zReadout;
    i32 zA;
    i32 zB;
    i32 zC;
    utf8 readoutBuf[128];
} PanelsPage;

PanelsPage *PanelsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define PanelsPage(theme, w, h) PanelsPage_3((theme), (w), (h))
fn PanelsPage_destroy(PanelsPage *page);
Panel *PanelsPage_panel(const PanelsPage *page);

#endif
