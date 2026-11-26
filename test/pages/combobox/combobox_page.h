#ifndef DARLING_TEST_PAGES_COMBOBOX_PAGE_H
#define DARLING_TEST_PAGES_COMBOBOX_PAGE_H

/**
 * darling/test/pages/combobox/combobox_page.h -- showcase for ComboBox
 * dropdowns inside a clipped ScrollPanel, proving OverlayRoot popups escape
 * scroll/clip bounds cleanly.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/scroll_panel.h"
#include "combo/combo_box.h"
#include "label/label.h"

;;CLASSNAME("ComboBoxPage")

/**
 * State container for the ComboBox exhibit.
 *
 * Panel *root       - scrollable root panel
 * FlexPanel *flow   - vertical page flow
 * Frame *frame      - borrowed host Frame for OverlayRoot popups
 * ComboBox *boxA    - primary dropdown inside ScrollPanel
 * ComboBox *boxB    - secondary dropdown inside ScrollPanel
 * ComboBox *boxC    - third dropdown inside ScrollPanel
 * Label *readout    - active selection readout label
 * utf8 readoutBuf[] - formatted readout string buffer
 */
typedef struct ComboBoxPage {
    Panel *root;
    FlexPanel *flow;
    Frame *frame;
    ComboBox *boxA;
    ComboBox *boxB;
    ComboBox *boxC;
    Label *readout;
    utf8 readoutBuf[160];
} ComboBoxPage;

ComboBoxPage *ComboBoxPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ComboBoxPage(theme, w, h) ComboBoxPage_3((theme), (w), (h))
fn ComboBoxPage_destroy(ComboBoxPage *page);
Panel *ComboBoxPage_panel(const ComboBoxPage *page);
fn ComboBoxPage_bindFrame(ComboBoxPage *page, Frame *frame);

#endif
