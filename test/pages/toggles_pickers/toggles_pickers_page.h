#ifndef DARLING_TEST_PAGES_TOGGLES_PICKERS_PAGE_H
#define DARLING_TEST_PAGES_TOGGLES_PICKERS_PAGE_H

/**
 * darling/test/pages/toggles_pickers/toggles_pickers_page.h -- showcase for
 * tri-state Checkboxes, animated Switches, RadioGroup, ToggleGroup,
 * RangeSlider, rotary Knob, ScrollBar synced with ScrollPanel, ColorPicker,
 * ColorSwatch presets, DatePicker, ColorDialog, and FileDialog.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/scroll_panel.h"
#include "button/button.h"
#include "button/checkbox.h"
#include "button/switch.h"
#include "button/toggle_group.h"
#include "radio/radio_group.h"
#include "input/range_slider.h"
#include "input/knob.h"
#include "input/scroll_bar.h"
#include "picker/color_swatch.h"
#include "picker/color_picker.h"
#include "picker/date_picker.h"
#include "dialog/color_dialog.h"
#include "dialog/file_dialog.h"
#include "label/label.h"

;;CLASSNAME("TogglesPickersPage")

/**
 * State container for the Toggles, Dials & Pickers exhibit.
 *
 * Panel *root              - scrollable root panel
 * FlexPanel *flow          - vertical page flow
 * Frame *frame             - borrowed host Frame for ColorDialog presentation
 * Checkbox *cbChecked      - checked Checkbox sample
 * Checkbox *cbMixed        - indeterminate tri-state Checkbox sample
 * Checkbox *cbUnchecked    - unchecked Checkbox sample
 * Switch *swPrimary        - primary animated Switch
 * Switch *swSecondary      - secondary animated Switch
 * RadioGroup *radioGroup   - mutually exclusive RadioGroup
 * ToggleGroup *toggleGroup - segmented ToggleGroup bar
 * RangeSlider *rangeSlider - dual-thumb interval RangeSlider
 * Knob *knob               - rotary dial Knob
 * ScrollPanel *miniScroll  - inner ScrollPanel synced with ScrollBar
 * ScrollBar *scrollBar     - vertical ScrollBar bound to miniScroll
 * ColorPicker *colorPicker - interactive HSVA ColorPicker
 * ColorSwatch *swatches[]  - standalone preset ColorSwatch chips
 * DatePicker *datePicker   - interactive monthly calendar DatePicker
 * ColorDialog *colorDlg    - owned modal ColorDialog instance
 * FileDialog *fileDlg      - owned FileDialog bridge instance
 * Label *readout           - live interaction readout label
 * utf8 readoutBuf[]        - formatted readout string buffer
 */
typedef struct TogglesPickersPage {
    Panel *root;
    FlexPanel *flow;
    Frame *frame;
    Checkbox *cbChecked;
    Checkbox *cbMixed;
    Checkbox *cbUnchecked;
    Switch *swPrimary;
    Switch *swSecondary;
    RadioGroup *radioGroup;
    ToggleGroup *toggleGroup;
    RangeSlider *rangeSlider;
    Knob *knob;
    ScrollPanel *miniScroll;
    ScrollBar *scrollBar;
    ColorPicker *colorPicker;
    ColorSwatch *swatches[6];
    DatePicker *datePicker;
    ColorDialog *colorDlg;
    FileDialog *fileDlg;
    Label *readout;
    utf8 readoutBuf[256];
} TogglesPickersPage;

/**
 * Constructs the Toggles & Pickers showcase exhibit.
 * @param theme  shared DemoTheme assets and atlases
 * @param width  initial page width in logical pixels
 * @param height initial page height in logical pixels
 * @return newly allocated TogglesPickersPage, or nullptr on failure
 */
TogglesPickersPage *TogglesPickersPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TogglesPickersPage(theme, w, h) TogglesPickersPage_3((theme), (w), (h))

/**
 * Destroys owned non-child dialogs, the page wrapper, and unmounted root tree.
 * @param page page instance to destroy
 */
fn TogglesPickersPage_destroy(TogglesPickersPage *page);

/**
 * Returns the root Panel of the exhibit.
 * @param page page instance
 * @return root Panel pointer, or nullptr if page is nullptr
 */
Panel *TogglesPickersPage_panel(const TogglesPickersPage *page);

/**
 * Binds the host Frame for presenting ColorDialog overlays.
 * @param page  page instance
 * @param frame host Frame pointer (or nullptr to unbind)
 */
fn TogglesPickersPage_bindFrame(TogglesPickersPage *page, Frame *frame);

#endif
