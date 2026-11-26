#ifndef DARLING_TEST_PAGES_SCALE_PAGE_H
#define DARLING_TEST_PAGES_SCALE_PAGE_H

/**
 * darling/test/pages/scale/scale_page.h -- showcase for uniform scale,
 * anisotropic scale, UI scale (glyph and border scaling), and combined
 * Rotation + Scale + UI Scale nested-child inheritance.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("ScalePage")

/**
 * State container for the Scale & UI Scale exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *comboCard     - interactive nested-child parent card
 * Label *readout       - live scale / uiScale / rotZ readout
 * f32 scaleX           - horizontal scale factor
 * f32 scaleY           - vertical scale factor
 * f32 uiScale          - UI scale factor
 * f32 rotZ             - Z rotation in degrees
 * utf8 readoutBuf[160] - formatted transform readout buffer
 */
typedef struct ScalePage {
    Panel *root;
    FlexPanel *flow;
    Panel *comboCard;
    Label *readout;
    f32 scaleX;
    f32 scaleY;
    f32 uiScale;
    f32 rotZ;
    utf8 readoutBuf[160];
} ScalePage;

ScalePage *ScalePage_3(const DemoTheme *theme, f32 width, f32 height);
#define ScalePage(theme, w, h) ScalePage_3((theme), (w), (h))
fn ScalePage_destroy(ScalePage *page);
Panel *ScalePage_panel(const ScalePage *page);

#endif
