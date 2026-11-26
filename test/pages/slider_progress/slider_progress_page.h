#ifndef DARLING_TEST_PAGES_SLIDER_PROGRESS_PAGE_H
#define DARLING_TEST_PAGES_SLIDER_PROGRESS_PAGE_H

/**
 * darling/test/pages/slider_progress/slider_progress_page.h -- showcase for
 * vertical Control-Center thumbless Sliders (gradient + image fill), horizontal
 * Sliders with modular handles, and determinate/indeterminate ProgressBars.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "input/slider.h"
#include "feedback/progress_bar.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("SliderProgressPage")

/**
 * State container for the Slider & ProgressBar exhibit.
 *
 * Panel *root              - scrollable root panel
 * FlexPanel *flow          - vertical page flow
 * Slider *volSlider        - vertical thumbless volume slider (gradient fill)
 * Slider *brightSlider     - vertical thumbless brightness slider (image fill)
 * ProgressBar *detBar      - determinate progress bar with step controls
 * ProgressBar *indetBar    - indeterminate animated progress bar
 * Label *readout           - live value readout label
 * f32 detValue             - current determinate progress value (0..1)
 * bool indetActive         - whether indeterminate mode is active
 * utf8 readoutBuf[]        - formatted readout string buffer
 */
typedef struct SliderProgressPage {
    Panel *root;
    FlexPanel *flow;
    Slider *volSlider;
    Slider *brightSlider;
    ProgressBar *detBar;
    ProgressBar *indetBar;
    Label *readout;
    f32 detValue;
    bool indetActive;
    utf8 readoutBuf[160];
} SliderProgressPage;

SliderProgressPage *SliderProgressPage_3(const DemoTheme *theme, f32 width, f32 height);
#define SliderProgressPage(theme, w, h) SliderProgressPage_3((theme), (w), (h))
fn SliderProgressPage_destroy(SliderProgressPage *page);
Panel *SliderProgressPage_panel(const SliderProgressPage *page);

#endif
