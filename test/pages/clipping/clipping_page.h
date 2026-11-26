#ifndef DARLING_TEST_PAGES_CLIPPING_PAGE_H
#define DARLING_TEST_PAGES_CLIPPING_PAGE_H

/**
 * darling/test/pages/clipping/clipping_page.h -- showcase for 4-edge
 * Panel_setClipChildren (ALL, L+R, U+D, Left-Only) plus nested double clipping
 * and clipped hit-test rejection.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("ClippingPage")

/**
 * State container for the Clipping exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *nestedClipBox - outer clipped box for hit-rejection test
 * Button *clippedBtn   - overhanging button inside nestedClipBox
 * Label *hitStatus     - live click counter readout
 * u32 validClicks      - count of unclipped clicks received by clippedBtn
 * utf8 statusBuf[]     - formatted click counter string
 */
typedef struct ClippingPage {
    Panel *root;
    FlexPanel *flow;
    Panel *nestedClipBox;
    Button *clippedBtn;
    Label *hitStatus;
    u32 validClicks;
    utf8 statusBuf[128];
} ClippingPage;

ClippingPage *ClippingPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ClippingPage(theme, w, h) ClippingPage_3((theme), (w), (h))
fn ClippingPage_destroy(ClippingPage *page);
Panel *ClippingPage_panel(const ClippingPage *page);
Panel *ClippingPage_nestedBox(const ClippingPage *page);
Panel *ClippingPage_clippedButtonPanel(const ClippingPage *page);
u32 ClippingPage_clickCount(const ClippingPage *page);

#endif
