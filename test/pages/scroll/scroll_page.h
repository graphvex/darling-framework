#ifndef DARLING_TEST_PAGES_SCROLL_PAGE_H
#define DARLING_TEST_PAGES_SCROLL_PAGE_H

/**
 * darling/test/pages/scroll/scroll_page.h -- comprehensive ScrollPanel showcase
 * featuring recursive nested scrolling (inner ScrollPanel inside outer
 * ScrollPanel proving edge-latch chaining), plus vertical DEADSTOP, horizontal
 * INERTIA, 2D pannable STRETCH, pixel-snapped BLIT, and custom styled thumbs.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/scroll_panel.h"
#include "label/label.h"

;;CLASSNAME("ScrollPage")

/**
 * State container for the ScrollPanel exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * ScrollPanel *outerSp - outer recursive ScrollPanel
 * ScrollPanel *innerSp - inner nested ScrollPanel mounted inside outerSp
 * Label *chainReadout  - live readout of outer vs inner scroll Y offsets
 * utf8 readoutBuf[]    - formatted offset string buffer
 */
typedef struct ScrollPage {
    Panel *root;
    FlexPanel *flow;
    ScrollPanel *outerSp;
    ScrollPanel *innerSp;
    ScrollPanel *stickySp;
    Panel *pinnedHeader;
    Panel *pinnedFab;
    Panel *firstStickyRow;
    Label *chainReadout;
    utf8 readoutBuf[160];
} ScrollPage;

ScrollPage *ScrollPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ScrollPage(theme, w, h) ScrollPage_3((theme), (w), (h))
fn ScrollPage_destroy(ScrollPage *page);
Panel *ScrollPage_panel(const ScrollPage *page);
ScrollPanel *ScrollPage_outerScroll(const ScrollPage *page);
ScrollPanel *ScrollPage_innerScroll(const ScrollPage *page);
ScrollPanel *ScrollPage_stickyScroll(const ScrollPage *page);
Panel *ScrollPage_pinnedHeader(const ScrollPage *page);
Panel *ScrollPage_pinnedFab(const ScrollPage *page);
Panel *ScrollPage_firstStickyRow(const ScrollPage *page);

#endif
