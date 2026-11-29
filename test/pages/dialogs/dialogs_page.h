#ifndef DARLING_TEST_PAGES_DIALOGS_PAGE_H
#define DARLING_TEST_PAGES_DIALOGS_PAGE_H

/**
 * darling/test/pages/dialogs/dialogs_page.h -- showcase for native OS child
 * window Dialogs added via Frame_add(frame, dialog): Modal, Non-Modal,
 * ColorPicker Dialog, AlertDialog, OptionDialog, and InputDialog.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "dialog/dialog.h"
#include "dialog/alert_dialog.h"
#include "dialog/option_dialog.h"
#include "dialog/input_dialog.h"
#include "picker/color_picker.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("DialogsPage")

/**
 * State container for the Dialogs exhibit.
 *
 * Panel *root               - scrollable root panel
 * FlexPanel *flow           - vertical page flow
 * Frame *frame              - borrowed host Frame for adding child dialogs
 * Dialog *inFrameModal      - native OS child window modal dialog
 * Dialog *inFrameNonModal   - native OS child window non-modal dialog
 * Dialog *windowModal       - native OS child window ColorPicker dialog
 * ColorPicker *colorPicker  - owned ColorPicker hosted inside windowModal
 * AlertDialog *alertDlg     - confirmation alert dialog
 * OptionDialog *optionDlg   - multi-choice option dialog
 * InputDialog *inputDlg     - text prompt input dialog
 * Label *readout            - live dialog status readout
 * utf8 readoutBuf[]         - formatted readout string buffer
 */
typedef struct DialogsPage {
    Panel *root;
    FlexPanel *flow;
    Frame *frame;
    Dialog *inFrameModal;
    Dialog *inFrameNonModal;
    Dialog *windowModal;
    ColorPicker *colorPicker;
    AlertDialog *alertDlg;
    OptionDialog *optionDlg;
    InputDialog *inputDlg;
    Label *readout;
    utf8 readoutBuf[160];
} DialogsPage;

DialogsPage *DialogsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define DialogsPage(theme, w, h) DialogsPage_3((theme), (w), (h))
fn DialogsPage_destroy(DialogsPage *page);
Panel *DialogsPage_panel(const DialogsPage *page);
fn DialogsPage_bindFrame(DialogsPage *page, Frame *frame);

#endif
