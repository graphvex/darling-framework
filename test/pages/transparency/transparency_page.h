#ifndef DARLING_TEST_PAGES_TRANSPARENCY_PAGE_H
#define DARLING_TEST_PAGES_TRANSPARENCY_PAGE_H

/**
 * darling/test/pages/transparency/transparency_page.h -- interactive exhibit
 * for Panel_setOpacity, recursive subtree opacity inheritance, and
 * translucent glass / overlay stacking.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/card_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("TransparencyPage")

/**
 * State container for the Transparency & Opacity Propagation exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *subtreeBox    - parent container demonstrating inherited opacity
 * Label *subtreeMeta   - live subtree opacity readout label
 * f32 subtreeOpacity   - current interactive subtree opacity in [0.05, 1.0]
 * utf8 metaBuf[]       - formatted opacity readout buffer
 */
typedef struct TransparencyPage {
    Panel *root;
    FlexPanel *flow;
    Panel *subtreeBox;
    Label *subtreeMeta;
    f32 subtreeOpacity;
    utf8 metaBuf[96];
} TransparencyPage;

TransparencyPage *TransparencyPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TransparencyPage(theme, w, h) TransparencyPage_3((theme), (w), (h))
fn TransparencyPage_destroy(TransparencyPage *page);
Panel *TransparencyPage_panel(const TransparencyPage *page);
Panel *TransparencyPage_subtreeBox(const TransparencyPage *page);

#endif
