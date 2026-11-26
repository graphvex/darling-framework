#include "vex.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: AlertDialog
 * ============================================================================
 * High-level confirmation and alert dialog composition owning a Dialog,
 * message Label, and Cancel/Confirm action buttons.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: AlertDialog (dialog/alert_dialog.c)
 * ============================================================================
 * Presents a message and Confirm/Cancel buttons inside a Dialog.
 *
 * --FIELDS-------------------------------
 * private  Dialog *dialog               owns Dialog, 1:1
 * private  FlexPanel *root              owns FlexPanel, 1:1 content root
 * private  Label *messageLabel          owns Label, 1:1 message display
 * private  FlexPanel *buttonRow         owns FlexPanel, 1:1 action bar
 * private  Button *cancelButton         owns Button, 1:1 cancel action
 * private  Button *confirmButton        owns Button, 1:1 confirm action
 * private  utf8 message[]               NUL-terminated message body
 * private  utf8 confirmLabel[]          NUL-terminated confirm label
 * private  AlertDialogActionFn onConfirm optional confirm callback
 * private  any confirmUserdata          caller context for onConfirm
 * private  AlertDialogActionFn onCancel optional cancel callback
 * private  any cancelUserdata           caller context for onCancel
 *
 * --CONSTRUCTORS-------------------------
 * public   AlertDialog_2(title, msg)    alert dialog with default "OK" confirm
 * public   AlertDialog_3(title, msg, ok) alert dialog with custom confirm label
 *
 * --FUNCTIONS----------------------------
 * public   AlertDialog_destroy          closes and frees AlertDialog + widgets
 * public   AlertDialog_show             shows underlying Dialog on parent Frame
 * public   AlertDialog_close            closes underlying Dialog
 * private  alertCopyText                bounded UTF-8 string copy helper
 * private  alertOnConfirmClick          closes dialog and fires onConfirm
 * private  alertOnCancelClick           closes dialog and fires onCancel
 *
 * --GETTERS------------------------------
 * public   AlertDialog_dialog           returns underlying Dialog *
 *
 * --SETTERS------------------------------
 * public   AlertDialog_setMode          forwards DialogMode to Dialog
 * public   AlertDialog_setModal         forwards modal flag to Dialog
 * public   AlertDialog_onConfirm        registers confirm callback
 * public   AlertDialog_onCancel         registers cancel callback
 * ============================================================================
 */

;;GETTER
Dialog *AlertDialog_dialog(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).dialog;
}

;;SETTER
static fn AlertDialog_setDialogField(AlertDialog *a, Dialog *dialog)
{
    if (a)
        (*a).dialog = dialog;
}

;;GETTER
static FlexPanel *AlertDialog_rootField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).root;
}

;;SETTER
static fn AlertDialog_setRootField(AlertDialog *a, FlexPanel *root)
{
    if (a)
        (*a).root = root;
}

;;GETTER
static string AlertDialog_messageField(const AlertDialog *a)
{
    if (!a)
        return "";

    return (*a).message;
}

;;SETTER
static fn AlertDialog_setMessageField(AlertDialog *a, string message)
{
    if (!a)
        return;

    if (!message) {
        (*a).message[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_MESSAGE_CAP && message[i] != '\0') {
        (*a).message[i] = message[i];
        i++;
    }
    (*a).message[i] = '\0';
}

;;GETTER
static string AlertDialog_confirmLabelField(const AlertDialog *a)
{
    if (!a)
        return "OK";

    return (*a).confirmLabel;
}

;;SETTER
static fn AlertDialog_setConfirmLabelField(AlertDialog *a, string label)
{
    if (!a)
        return;

    if (!label) {
        (*a).confirmLabel[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_BTN_LABEL_CAP && label[i] != '\0') {
        (*a).confirmLabel[i] = label[i];
        i++;
    }
    (*a).confirmLabel[i] = '\0';
}

;;SETTER
static fn AlertDialog_setMessageLabelField(AlertDialog *a, Label *label)
{
    if (a)
        (*a).messageLabel = label;
}

;;GETTER
static FlexPanel *AlertDialog_buttonRowField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).buttonRow;
}

;;SETTER
static fn AlertDialog_setButtonRowField(AlertDialog *a, FlexPanel *row)
{
    if (a)
        (*a).buttonRow = row;
}

;;GETTER
static Button *AlertDialog_cancelButtonField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).cancelButton;
}

;;SETTER
static fn AlertDialog_setCancelButtonField(AlertDialog *a, Button *btn)
{
    if (a)
        (*a).cancelButton = btn;
}

;;GETTER
static Button *AlertDialog_confirmButtonField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).confirmButton;
}

;;SETTER
static fn AlertDialog_setConfirmButtonField(AlertDialog *a, Button *btn)
{
    if (a)
        (*a).confirmButton = btn;
}

;;GETTER
static AlertDialogActionFn AlertDialog_onConfirmField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).onConfirm;
}

;;GETTER
static any AlertDialog_confirmUserdataField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).confirmUserdata;
}

;;SETTER
fn AlertDialog_onConfirm(AlertDialog *a, AlertDialogActionFn cb, any userdata)
{
    if (!a)
        return;

    (*a).onConfirm = cb;
    (*a).confirmUserdata = userdata;
}

;;GETTER
static AlertDialogActionFn AlertDialog_onCancelField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).onCancel;
}

;;GETTER
static any AlertDialog_cancelUserdataField(const AlertDialog *a)
{
    if (!a)
        return nullptr;

    return (*a).cancelUserdata;
}

;;SETTER
fn AlertDialog_onCancel(AlertDialog *a, AlertDialogActionFn cb, any userdata)
{
    if (!a)
        return;

    (*a).onCancel = cb;
    (*a).cancelUserdata = userdata;
}

static fn alertOnConfirmClick(Button *button, any userdata)
{
    (discard) button;
    AlertDialog *a = (AlertDialog*) userdata;
    if (!a)
        return;

    AlertDialogActionFn cb = AlertDialog_onConfirmField(a);
    any ud = AlertDialog_confirmUserdataField(a);
    AlertDialog_close(a);
    if (cb)
        cb(a, ud);
}

static fn alertOnCancelClick(Button *button, any userdata)
{
    (discard) button;
    AlertDialog *a = (AlertDialog*) userdata;
    if (!a)
        return;

    AlertDialogActionFn cb = AlertDialog_onCancelField(a);
    any ud = AlertDialog_cancelUserdataField(a);
    AlertDialog_close(a);
    if (cb)
        cb(a, ud);
}

;;CONSTRUCTOR
AlertDialog *AlertDialog_3(string title, string message, string confirmLabel)
{
    AlertDialog *a = (AlertDialog*) MemoryArena_alloc(Darling_arena(), 0, sizeof(AlertDialog));
    if (!a)
        return nullptr;

    memset(a, 0, sizeof(AlertDialog));
    AlertDialog_setMessageField(a, message ? message : "");
    AlertDialog_setConfirmLabelField(a, confirmLabel ? confirmLabel : "OK");

    Dialog *d = Dialog(title ? title : "Alert", 420.0f, 200.0f);
    FlexPanel *root = FlexPanel(FLEX_COLUMN, 420.0f, 162.0f);
    if (!d || !root) {
        if (root)
            FlexPanel_destroy(root);
        if (d)
            Dialog_destroy(d);
        MemoryArena_free(Darling_arena(), a);
        return nullptr;
    }

    FlexPanel_setPadding(root, 18.0f, 16.0f);
    FlexPanel_setGap(root, 16.0f);
    FlexPanel_setAlign(root, FLEX_STRETCH);

    Label *msgLbl = Label(AlertDialog_messageField(a), 0xCBD5E1FFu);
    if (msgLbl) {
        Label_setFontSize(msgLbl, 14.0f);
        Label_setMaxWidth(msgLbl, 384.0f);
        Label_setWrap(msgLbl, LABEL_WRAP_WORD);
        Panel_addLabel(FlexPanel_panel(root), msgLbl);
    }

    FlexPanel *btnRow = FlexPanel(FLEX_ROW, 384.0f, 36.0f);
    Button *cancelBtn = Button("Cancel", 104.0f, 34.0f);
    Button *confirmBtn = Button(AlertDialog_confirmLabelField(a), 116.0f, 34.0f);

    if (btnRow) {
        FlexPanel_setGap(btnRow, 12.0f);
        FlexPanel_setAlign(btnRow, FLEX_CENTER);
        if (cancelBtn) {
            Button_setColors(cancelBtn, 0x334155FFu, 0x475569FFu, 0x1E293BFFu);
            Button_setTextColor(cancelBtn, 0xF8FAFCFFu);
            Button_onClick(cancelBtn, alertOnCancelClick, a);
            FlexPanel_add(btnRow, Button_panel(cancelBtn));
        }
        if (confirmBtn) {
            Button_setColors(confirmBtn, 0x2563EBFFu, 0x3B82F6FFu, 0x1D4ED8FFu);
            Button_setTextColor(confirmBtn, 0xFFFFFFFFu);
            Button_onClick(confirmBtn, alertOnConfirmClick, a);
            FlexPanel_add(btnRow, Button_panel(confirmBtn));
        }
        FlexPanel_layout(btnRow);
        FlexPanel_add(root, btnRow);
    }

    FlexPanel_layout(root);
    Dialog_setContent(d, root);

    AlertDialog_setDialogField(a, d);
    AlertDialog_setRootField(a, root);
    AlertDialog_setMessageLabelField(a, msgLbl);
    AlertDialog_setButtonRowField(a, btnRow);
    AlertDialog_setCancelButtonField(a, cancelBtn);
    AlertDialog_setConfirmButtonField(a, confirmBtn);

    return a;
}

;;CONSTRUCTOR
AlertDialog *AlertDialog_2(string title, string message)
{
    return AlertDialog_3(title, message, "OK");
}

;;DECONSTRUCT
fn AlertDialog_destroy(AlertDialog *a)
{
    if (!a)
        return;

    Dialog *d = AlertDialog_dialog(a);
    if (d)
        Dialog_destroy(d);

    FlexPanel *btnRow = AlertDialog_buttonRowField(a);
    Button *cancelBtn = AlertDialog_cancelButtonField(a);
    Button *confirmBtn = AlertDialog_confirmButtonField(a);
    if (btnRow && cancelBtn) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(cancelBtn));
        Button_destroy(cancelBtn);
    }
    if (btnRow && confirmBtn) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(confirmBtn));
        Button_destroy(confirmBtn);
    }

    FlexPanel *root = AlertDialog_rootField(a);
    if (root)
        FlexPanel_destroy(root);

    MemoryArena_free(Darling_arena(), a);
}

fn AlertDialog_setMode(AlertDialog *a, DialogMode mode)
{
    Dialog_setMode(AlertDialog_dialog(a), mode);
}

fn AlertDialog_setModal(AlertDialog *a, bool modal)
{
    Dialog_setModal(AlertDialog_dialog(a), modal);
}

bool AlertDialog_show(AlertDialog *a, Frame *parent)
{
    return Dialog_show(AlertDialog_dialog(a), parent);
}

fn AlertDialog_close(AlertDialog *a)
{
    Dialog_close(AlertDialog_dialog(a));
}
