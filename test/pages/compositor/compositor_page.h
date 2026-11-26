#ifndef DARLING_TEST_PAGES_COMPOSITOR_PAGE_H
#define DARLING_TEST_PAGES_COMPOSITOR_PAGE_H

/**
 * darling/test/pages/compositor/compositor_page.h -- live compositor showcase:
 * draggable frosted-glass backdropFilter panels over real photography and text,
 * live Z-order collision push-down (Panel_setZ), and a 17-mode W3C
 * PanelBlendMode interactive switcher.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("CompositorPage")

/**
 * State container for the live Compositor exhibit.
 *
 * Panel *root               - scrollable root panel
 * FlexPanel *flow           - vertical page flow
 * ElementFilter *glassBlur  - frosted glass backdrop filter (blur 14)
 * ElementFilter *prismBlur  - tinted prismatic backdrop filter (blur 8 + hue + sat)
 * Panel *glassCard          - draggable frosted glass panel
 * Panel *prismCard          - draggable prismatic glass panel
 * Panel *stackCards[3]      - 3 overlapping draggable Z-order cards
 * Label *zReadout           - live Z-index telemetry label
 * Panel *blendLayer         - overlapping draggable blend-mode layer
 * Label *blendReadout       - active W3C blend mode readout
 * PanelBlendMode blendMode  - current W3C blend mode (0..16)
 * i32 topZ                  - monotonic Z counter for bring-to-front demo
 * utf8 zBuf[] / blendBuf[]  - formatted label buffers
 */
typedef struct CompositorPage {
    Panel *root;
    FlexPanel *flow;
    ElementFilter *glassBlur;
    ElementFilter *prismBlur;
    Panel *glassCard;
    Panel *prismCard;
    Panel *stackCards[3];
    Label *zReadout;
    Panel *blendLayer;
    Label *blendReadout;
    PanelBlendMode blendMode;
    i32 topZ;
    utf8 zBuf[128];
    utf8 blendBuf[128];
} CompositorPage;

CompositorPage *CompositorPage_3(const DemoTheme *theme, f32 width, f32 height);
#define CompositorPage(theme, w, h) CompositorPage_3((theme), (w), (h))
fn CompositorPage_destroy(CompositorPage *page);
Panel *CompositorPage_panel(const CompositorPage *page);
Panel *CompositorPage_glassCard(const CompositorPage *page);
Panel *CompositorPage_blendLayer(const CompositorPage *page);

#endif
