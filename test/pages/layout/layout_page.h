#ifndef DARLING_TEST_PAGES_LAYOUT_PAGE_H
#define DARLING_TEST_PAGES_LAYOUT_PAGE_H

/**
 * darling/test/pages/layout/layout_page.h -- interactive SplitPanel Studio
 * showcasing SPLIT_ROW / SPLIT_COLUMN nesting, 3-pane divider ratios,
 * anchor locking, non-resizable rigid sliding, and zero-gap divider drags.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/split_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("LayoutPage")

typedef struct LayoutPage LayoutPage;

/**
 * State container for the SplitPanel Studio exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * SplitPanel *studio   - interactive top-level 3-pane SplitPanel
 * SplitPanel *nested   - nested SPLIT_COLUMN SplitPanel inside pane 2
 * Label *readout       - live orientation/anchor/ratio readout
 * Button *anchorBtn    - pane 0 anchor toggle button
 * Button *resizeBtn    - pane 1 resizable toggle button
 * Button *orientBtn    - orientation toggle button
 * bool leftAnchored    - whether pane 0 is anchored
 * bool midResizable    - whether pane 1 is resizable
 * utf8 readoutBuf[]    - formatted status readout buffer
 */
struct LayoutPage {
    Panel *root;
    FlexPanel *flow;
    SplitPanel *studio;
    SplitPanel *nested;
    Label *readout;
    Button *anchorBtn;
    Button *resizeBtn;
    Button *orientBtn;
    bool leftAnchored;
    bool midResizable;
    utf8 readoutBuf[200];
};

LayoutPage *LayoutPage_3(const DemoTheme *theme, f32 width, f32 height);
#define LayoutPage(theme, w, h) LayoutPage_3((theme), (w), (h))
fn LayoutPage_destroy(LayoutPage *page);
Panel *LayoutPage_panel(const LayoutPage *page);
SplitPanel *LayoutPage_studio(const LayoutPage *page);
bool LayoutPage_splitActive(LayoutPage *page, bool vertical);

#endif
