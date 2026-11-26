#ifndef DARLING_TEST_PAGES_SHADOWS_PAGE_H
#define DARLING_TEST_PAGES_SHADOWS_PAGE_H

/**
 * darling/test/pages/shadows/shadows_page.h -- showcase for analytic drop
 * shadows: elevation ladder, directional offsets, colored neon glows, rotated
 * shadows, asymmetric radii, and hover-lift shadow expansion.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"

;;CLASSNAME("ShadowsPage")

/**
 * State container for the Shadows exhibit.
 *
 * Panel *root     - scrollable root panel
 * FlexPanel *flow - vertical page flow
 */
typedef struct ShadowsPage {
    Panel *root;
    FlexPanel *flow;
} ShadowsPage;

ShadowsPage *ShadowsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ShadowsPage(theme, w, h) ShadowsPage_3((theme), (w), (h))
fn ShadowsPage_destroy(ShadowsPage *page);
Panel *ShadowsPage_panel(const ShadowsPage *page);

#endif
