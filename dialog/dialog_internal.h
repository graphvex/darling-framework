#ifndef DARLING_DIALOG_DIALOG_INTERNAL_H
#define DARLING_DIALOG_DIALOG_INTERNAL_H

#include "dialog/dialog.h"
#include "dialog/alert_dialog.h"
#include "dialog/option_dialog.h"
#include "dialog/input_dialog.h"
#include "button/button.h"
#include "label/label.h"
#include "panel/flex_panel.h"

#define DIALOG_TITLE_CAP       128u
#define DIALOG_MESSAGE_CAP     512u
#define DIALOG_BTN_LABEL_CAP    64u
#define DIALOG_INPUT_CAP       256u
#define DIALOG_DEFAULT_WIDTH   420.0f
#define DIALOG_DEFAULT_HEIGHT  240.0f
#define DIALOG_TITLEBAR_HEIGHT  38.0f

/**
 * Internal storage for Dialog.
 *
 * DialogMode mode        - presentation mode (in-frame overlay or child window)
 * bool modal             - true to block parent input when open
 * bool open              - true while dialog is currently mounted/visible
 * bool closing           - re-entrancy guard during teardown
 * f32 width              - requested dialog width in logical pixels
 * f32 height             - requested dialog height in logical pixels
 * utf8 title[]           - NUL-terminated title text
 * Panel *content         - borrowed user content Panel
 * Frame *parentFrame     - borrowed parent Frame while open
 * Panel *card            - owned in-frame floating card Panel
 * Panel *titleBar        - owned title bar Panel inside card
 * Label *titleLabel      - owned title Label inside titleBar
 * Button *closeButton    - owned close X Button inside titleBar
 * Panel *bodySlot        - owned body container Panel inside card
 * Frame *childFrame      - owned external child Frame in window mode
 * DialogCloseFn onClose  - optional close callback
 * any userdata           - caller context passed to onClose
 */
struct Dialog {
    DialogMode mode;
    bool modal;
    bool open;
    bool closing;
    f32 width;
    f32 height;
    utf8 title[DIALOG_TITLE_CAP];
    Panel *content;
    Frame *parentFrame;
    Panel *card;
    Panel *titleBar;
    Label *titleLabel;
    Button *closeButton;
    Panel *bodySlot;
    Frame *childFrame;
    DialogCloseFn onClose;
    any userdata;
};

/**
 * Internal storage for AlertDialog.
 *
 * Dialog *dialog               - owned base Dialog
 * FlexPanel *root              - owned vertical layout container
 * Label *messageLabel          - owned message Label
 * FlexPanel *buttonRow         - owned horizontal action row
 * Button *cancelButton         - owned cancel Button
 * Button *confirmButton        - owned confirm Button
 * utf8 message[]               - NUL-terminated message body
 * utf8 confirmLabel[]          - NUL-terminated confirm button text
 * AlertDialogActionFn onConfirm - optional confirm callback
 * any confirmUserdata          - caller context for onConfirm
 * AlertDialogActionFn onCancel - optional cancel callback
 * any cancelUserdata           - caller context for onCancel
 */
struct AlertDialog {
    Dialog *dialog;
    FlexPanel *root;
    Label *messageLabel;
    FlexPanel *buttonRow;
    Button *cancelButton;
    Button *confirmButton;
    utf8 message[DIALOG_MESSAGE_CAP];
    utf8 confirmLabel[DIALOG_BTN_LABEL_CAP];
    AlertDialogActionFn onConfirm;
    any confirmUserdata;
    AlertDialogActionFn onCancel;
    any cancelUserdata;
};

/**
 * Internal storage for a single OptionDialog choice slot.
 *
 * OptionDialog *owner          - borrowed parent OptionDialog
 * Button *button               - owned choice Button
 * i32 index                    - zero-based choice index
 * utf8 label[]                 - NUL-terminated option label
 */
typedef struct OptionDialogSlot {
    OptionDialog *owner;
    Button *button;
    i32 index;
    utf8 label[DIALOG_BTN_LABEL_CAP];
} OptionDialogSlot;

/**
 * Internal storage for OptionDialog.
 *
 * Dialog *dialog               - owned base Dialog
 * FlexPanel *root              - owned vertical layout container
 * Label *messageLabel          - owned prompt message Label
 * FlexPanel *optionsCol        - owned vertical list of option buttons
 * OptionDialogSlot slots[]     - fixed array of up to OPTION_DIALOG_MAX_OPTIONS choices
 * u32 optionCount              - active option count
 * i32 selectedIndex            - last selected index (-1 if none)
 * utf8 message[]               - NUL-terminated message text
 * OptionDialogSelectFn onSelect - optional selection callback
 * any selectUserdata           - caller context for onSelect
 */
struct OptionDialog {
    Dialog *dialog;
    FlexPanel *root;
    Label *messageLabel;
    FlexPanel *optionsCol;
    OptionDialogSlot slots[OPTION_DIALOG_MAX_OPTIONS];
    u32 optionCount;
    i32 selectedIndex;
    utf8 message[DIALOG_MESSAGE_CAP];
    OptionDialogSelectFn onSelect;
    any selectUserdata;
};

/**
 * Internal storage for a single InputDialog quick-fill preset chip.
 *
 * InputDialog *owner           - borrowed parent InputDialog
 * Button *button               - owned chip Button
 * utf8 text[]                  - NUL-terminated preset text
 */
typedef struct InputDialogPreset {
    InputDialog *owner;
    Button *button;
    utf8 text[DIALOG_INPUT_CAP];
} InputDialogPreset;

/**
 * Internal storage for InputDialog.
 *
 * Dialog *dialog               - owned base Dialog
 * FlexPanel *root              - owned vertical layout container
 * Label *promptLabel           - owned prompt Label
 * Panel *valueBox              - owned input value display box
 * Label *valueLabel            - owned value text Label inside valueBox
 * FlexPanel *presetRow         - owned quick-fill preset chip row
 * InputDialogPreset presets[]  - quick-fill preset buttons
 * FlexPanel *buttonRow         - owned submit/cancel row
 * Button *cancelButton         - owned cancel Button
 * Button *submitButton         - owned submit Button
 * utf8 prompt[]                - NUL-terminated prompt text
 * utf8 value[]                 - NUL-terminated current input value
 * InputDialogSubmitFn onSubmit - optional submit callback
 * any submitUserdata           - caller context for onSubmit
 * InputDialogCancelFn onCancel - optional cancel callback
 * any cancelUserdata           - caller context for onCancel
 */
struct InputDialog {
    Dialog *dialog;
    FlexPanel *root;
    Label *promptLabel;
    Panel *valueBox;
    Label *valueLabel;
    FlexPanel *presetRow;
    InputDialogPreset presets[3];
    FlexPanel *buttonRow;
    Button *cancelButton;
    Button *submitButton;
    utf8 prompt[DIALOG_MESSAGE_CAP];
    utf8 value[DIALOG_INPUT_CAP];
    InputDialogSubmitFn onSubmit;
    any submitUserdata;
    InputDialogCancelFn onCancel;
    any cancelUserdata;
};

#endif
