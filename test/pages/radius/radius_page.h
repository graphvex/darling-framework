#ifndef DARLING_TEST_PAGES_RADIUS_PAGE_H
#define DARLING_TEST_PAGES_RADIUS_PAGE_H

/**
 * darling/test/pages/radius/radius_page.h -- showcase for per-corner variadic
 * CornerRadius shapes (pill, leaf, speech bubble, folder tab, over-clamped
 * circle) plus a live interactive TL/TR/BR/BL editor.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("RadiusPage")

/**
 * State container for the Corner Radius exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *liveCard      - interactive per-corner radius preview card
 * Label *readout       - live TL/TR/BR/BL value readout
 * f32 tl / tr / br / bl - active per-corner radii in pixels
 * utf8 readoutBuf[]    - formatted readout string buffer
 */
typedef struct RadiusPage {
    Panel *root;
    FlexPanel *flow;
    Panel *liveCard;
    Label *readout;
    f32 tl;
    f32 tr;
    f32 br;
    f32 bl;
    utf8 readoutBuf[128];
} RadiusPage;

RadiusPage *RadiusPage_3(const DemoTheme *theme, f32 width, f32 height);
#define RadiusPage(theme, w, h) RadiusPage_3((theme), (w), (h))
fn RadiusPage_destroy(RadiusPage *page);
Panel *RadiusPage_panel(const RadiusPage *page);

#endif
