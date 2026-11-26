#ifndef DARLING_TEST_PAGES_FILTERS_PAGE_H
#define DARLING_TEST_PAGES_FILTERS_PAGE_H

/**
 * darling/test/pages/filters/filters_page.h -- live GPU ElementFilter showcase
 * covering all 8 CSS filter ops (blur, brightness, contrast, saturation,
 * grayscale, hueRotate, invert, sepia) across Element, Backdrop, and Child scopes.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("FiltersPage")

/**
 * State container for the GPU Filters exhibit.
 *
 * Panel *root                  - scrollable root panel
 * FlexPanel *flow              - vertical page flow
 * ElementFilter *gallery[8]    - preset ElementFilters for the 8-card gallery
 * ElementFilter *labFilter     - interactive ElementFilter modified by lab buttons
 * Panel *labTarget             - target card in the interactive lab
 * Label *labReadout            - formatted readout of all 8 filter parameters + scope
 * Button *scopeBtns[3]         - Element / Backdrop / Child scope selector buttons
 * Button *blurModeBtns[4]      - DualKawase / Gaussian / Kawase / Box blur mode buttons
 * u32 scopeIndex               - 0 = Element, 1 = Backdrop, 2 = Child
 * PanelBlurMode blurMode       - active blur mode (0 = DualKawase .. 3 = Box)
 * f32 blur / bright / contrast - interactive parameter values
 * f32 sat / gray / hue         - interactive parameter values
 * f32 inv / sep                - interactive parameter values
 * utf8 readoutBuf[]            - formatted readout buffer
 */
typedef struct FiltersPage {
    Panel *root;
    FlexPanel *flow;
    ElementFilter *gallery[8];
    ElementFilter *labFilter;
    Panel *labTarget;
    Label *labReadout;
    Button *scopeBtns[3];
    Button *blurModeBtns[4];
    u32 scopeIndex;
    PanelBlurMode blurMode;
    f32 blur;
    f32 bright;
    f32 contrast;
    f32 sat;
    f32 gray;
    f32 hue;
    f32 inv;
    f32 sep;
    utf8 readoutBuf[200];
} FiltersPage;

FiltersPage *FiltersPage_3(const DemoTheme *theme, f32 width, f32 height);
#define FiltersPage(theme, w, h) FiltersPage_3((theme), (w), (h))
fn FiltersPage_destroy(FiltersPage *page);
Panel *FiltersPage_panel(const FiltersPage *page);
Panel *FiltersPage_labTarget(const FiltersPage *page);

#endif
