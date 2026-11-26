#ifndef DARLING_TEST_PAGES_TRANSFORMS_PAGE_H
#define DARLING_TEST_PAGES_TRANSFORMS_PAGE_H

/**
 * darling/test/pages/transforms/transforms_page.h -- interactive showcase for
 * Panel scale vs uiScale (small to LARGE), rotation, pivot, and aspect lock.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("TransformsPage")

/**
 * State container for the interactive Transforms exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *sandboxCard   - live transform target card
 * Label *readout       - live parameter telemetry label
 * Button *lockBtn      - lockAspectRatio toggle button
 * f32 scaleX / scaleY  - geometry scale multiplier
 * f32 uiScale          - uniform UI scale multiplier
 * f32 rotationDeg      - clockwise rotation angle in degrees
 * u32 pivotIndex       - active pivot preset index (0..2)
 * bool aspectLocked    - Panel_setLockAspectRatio state
 * utf8 readoutBuf[]    - formatted readout string buffer
 */
typedef struct TransformsPage {
    Panel *root;
    FlexPanel *flow;
    Panel *sandboxCard;
    Label *readout;
    Button *lockBtn;
    f32 scaleX;
    f32 scaleY;
    f32 uiScale;
    f32 rotationX;
    f32 rotationY;
    f32 rotationDeg;
    u32 pivotIndex;
    bool aspectLocked;
    utf8 readoutBuf[192];
} TransformsPage;

TransformsPage *TransformsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TransformsPage(theme, w, h) TransformsPage_3((theme), (w), (h))
fn TransformsPage_destroy(TransformsPage *page);
Panel *TransformsPage_panel(const TransformsPage *page);
Panel *TransformsPage_sandboxCard(const TransformsPage *page);

#endif
