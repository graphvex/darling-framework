#ifndef DARLING_TEST_PAGES_DIALOGS_PAGE_H
#define DARLING_TEST_PAGES_DIALOGS_PAGE_H

/**
 * darling/test/pages/dialogs/dialogs_page.h -- showcase for In-Frame Modal,
 * In-Frame Non-Modal, External OS Window Modal Dialogs, AlertDialog,
 * OptionDialog, and InputDialog.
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
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("DialogsPage")

/**
 * State container for the Dialogs exhibit.
 *
 * Panel *root               - scrollable root panel
 * FlexPanel *flow           - vertical page flow
 * Frame *frame              - borrowed host Frame for showing dialogs
 * Dialog *inFrameModal      - in-frame modal dialog instance
 * Dialog *inFrameNonModal   - in-frame non-modal dialog instance
 * Dialog *windowModal       - external OS child window modal dialog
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
