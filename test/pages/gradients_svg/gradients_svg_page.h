#ifndef DARLING_TEST_PAGES_GRADIENTS_SVG_PAGE_H
#define DARLING_TEST_PAGES_GRADIENTS_SVG_PAGE_H

/**
 * darling/test/pages/gradients_svg/gradients_svg_page.h -- showcase for
 * GPU linear/radial/conic gradients, Shape vector primitives, and live
 * parsed SVG rendering via SvgPanel.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/svg_panel.h"
#include "shape/shape.h"
#include "label/label.h"

;;CLASSNAME("GradientsSvgPage")

/**
 * State container for the Gradients, Shapes & SVG exhibit.
 *
 * Panel *root     - scrollable root panel
 * FlexPanel *flow - vertical page flow
 */
typedef struct GradientsSvgPage {
    Panel *root;
    FlexPanel *flow;
} GradientsSvgPage;

GradientsSvgPage *GradientsSvgPage_3(const DemoTheme *theme, f32 width, f32 height);
#define GradientsSvgPage(theme, w, h) GradientsSvgPage_3((theme), (w), (h))
fn GradientsSvgPage_destroy(GradientsSvgPage *page);
Panel *GradientsSvgPage_panel(const GradientsSvgPage *page);

#endif
