#include "vex.h"
#include "re/type/re_type.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: AlertDialog ============================================================================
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
 * private  Dialog dialog               owns Dialog, 1:1
 * private  FlexPanel root              owns FlexPanel, 1:1 content root
 * private  Label messageLabel          owns Label, 1:1 message display
 * private  FlexPanel buttonRow         owns FlexPanel, 1:1 action bar
 * private  Button cancelButton         owns Button, 1:1 cancel action
 * private  Button confirmButton        owns Button, 1:1 confirm action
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
 * public   AlertDialog_show             shows underlying Dialog on parent Frame public   AlertDialog_close            closes underlying Dialog private  alertCopyText                bounded UTF-8 string copy helper
 * private  alertOnConfirmClick          closes dialog and fires onConfirm
 * private  alertOnCancelClick           closes dialog and fires onCancel
 *
 * --GETTERS------------------------------
 * public   AlertDialog_dialog           returns underlying Dialog *
 * --SETTERS------------------------------
 * public   AlertDialog_setMode          forwards DialogMode to Dialog public   AlertDialog_setModal         forwards modal flag to Dialog public   AlertDialog_onConfirm        registers confirm callback
 * public   AlertDialog_onCancel         registers cancel callback
 * ============================================================================
 */

;;GETTER
Dialog AlertDialog_dialog(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return Dialog_zero();

    return (*d).dialog;
}

;;SETTER
static fn AlertDialog_setDialogField(AlertDialog a, Dialog dialog)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).dialog = dialog;
}

;;GETTER
static FlexPanel AlertDialog_rootField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).root;
}

;;SETTER
static fn AlertDialog_setRootField(AlertDialog a, FlexPanel root)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).root = root;
}

;;GETTER
static string AlertDialog_messageField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).message;
}

;;SETTER
static fn AlertDialog_setMessageField(AlertDialog a, string message)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return;

    if (!message) {
        (*d).message[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_MESSAGE_CAP && message[i] != '\0') {
        (*d).message[i] = message[i];
        i++;
    }
    (*d).message[i] = '\0';
}

;;GETTER
static string AlertDialog_confirmLabelField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return "OK";

    return (*d).confirmLabel;
}

;;SETTER
static fn AlertDialog_setConfirmLabelField(AlertDialog a, string label)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return;

    if (!label) {
        (*d).confirmLabel[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_BTN_LABEL_CAP && label[i] != '\0') {
        (*d).confirmLabel[i] = label[i];
        i++;
    }
    (*d).confirmLabel[i] = '\0';
}

;;SETTER
static fn AlertDialog_setMessageLabelField(AlertDialog a, Label label)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).messageLabel = label;
}

;;GETTER
static FlexPanel AlertDialog_buttonRowField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).buttonRow;
}

;;SETTER
static fn AlertDialog_setButtonRowField(AlertDialog a, FlexPanel row)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).buttonRow = row;
}

;;GETTER
static Button AlertDialog_cancelButtonField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).cancelButton;
}

;;SETTER
static fn AlertDialog_setCancelButtonField(AlertDialog a, Button btn)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).cancelButton = btn;
}

;;GETTER
static Button AlertDialog_confirmButtonField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).confirmButton;
}

;;SETTER
static fn AlertDialog_setConfirmButtonField(AlertDialog a, Button btn)
{
    AlertDialogData *d = a.pointer;
    if (d && d != FREED)
        (*d).confirmButton = btn;
}

;;GETTER
static AlertDialogActionFn AlertDialog_onConfirmField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onConfirm;
}

;;GETTER
static any AlertDialog_confirmUserdataField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).confirmUserdata;
}

;;SETTER
fn AlertDialog_onConfirm(AlertDialog a, AlertDialogActionFn cb, any userdata)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).onConfirm = cb;
    (*d).confirmUserdata = userdata;
}

;;GETTER
static AlertDialogActionFn AlertDialog_onCancelField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onCancel;
}

;;GETTER
static any AlertDialog_cancelUserdataField(AlertDialog a)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).cancelUserdata;
}

;;SETTER
fn AlertDialog_onCancel(AlertDialog a, AlertDialogActionFn cb, any userdata)
{
    AlertDialogData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).onCancel = cb;
    (*d).cancelUserdata = userdata;
}

static fn alertOnConfirmClick(Button button, any userdata)
{
    (discard) button;
    AlertDialog a = AlertDialog_zero();
    a.id = TYPE_BYTE_ARRAY;
    a.pointer = (AlertDialogData*) userdata;
    if (!a.pointer)
        return;

    AlertDialogActionFn cb = AlertDialog_onConfirmField(a);
    any ud = AlertDialog_confirmUserdataField(a);
    AlertDialog_close(a);
    if (cb)
        cb(a, ud);
}

static fn alertOnCancelClick(Button button, any userdata)
{
    (discard) button;
    AlertDialog a = AlertDialog_zero();
    a.id = TYPE_BYTE_ARRAY;
    a.pointer = (AlertDialogData*) userdata;
    if (!a.pointer)
        return;

    AlertDialogActionFn cb = AlertDialog_onCancelField(a);
    any ud = AlertDialog_cancelUserdataField(a);
    AlertDialog_close(a);
    if (cb)
        cb(a, ud);
}

;;CONSTRUCTOR
AlertDialog AlertDialog_3(string title, string message, string confirmLabel)
{
    AlertDialogData *allocData = (AlertDialogData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(AlertDialogData));
    if (!allocData)
    {
        return AlertDialog_zero();
    }
    memset(allocData, 0, sizeof(AlertDialogData));
    AlertDialog a = AlertDialog_zero();
    a.id = TYPE_BYTE_ARRAY;
    a.pointer = allocData;
    AlertDialog_setMessageField(a, message ? message : "");
    AlertDialog_setConfirmLabelField(a, confirmLabel ? confirmLabel : "OK");

    Dialog d = Dialog(title ? title : "Alert", 420.0f, 200.0f);
    FlexPanel root = FlexPanel(FLEX_COLUMN, 420.0f, 162.0f);
    if (!d.pointer || !root.pointer) {
        if (root.pointer)
            FlexPanel_destroy(&root);
        if (d.pointer)
            Dialog_destroy(&d);
        MemoryArena_free(Darling_arena(), a.pointer);
        return AlertDialog_zero();
    }

    FlexPanel_setPadding(root, 18.0f, 16.0f);
    FlexPanel_setGap(root, 16.0f);
    FlexPanel_setAlign(root, FLEX_STRETCH);

    Label msgLbl = Label(AlertDialog_messageField(a), 0xCBD5E1FFu);
    if (msgLbl.pointer) {
        Label_setFontSize(msgLbl, 14.0f);
        Label_setMaxWidth(msgLbl, 384.0f);
        Label_setWrap(msgLbl, LABEL_WRAP_WORD);
        Panel_addLabel(FlexPanel_panel(root), msgLbl);
    }

    FlexPanel btnRow = FlexPanel(FLEX_ROW, 384.0f, 36.0f);
    Button cancelBtn = Button("Cancel", 104.0f, 34.0f);
    Button confirmBtn = Button(AlertDialog_confirmLabelField(a), 116.0f, 34.0f);

    if (btnRow.pointer) {
        FlexPanel_setGap(btnRow, 12.0f);
        FlexPanel_setAlign(btnRow, FLEX_CENTER);
        if (cancelBtn.pointer) {
            Button_setColors(cancelBtn, 0x334155FFu, 0x475569FFu, 0x1E293BFFu);
            Button_setTextColor(cancelBtn, 0xF8FAFCFFu);
            Button_onClick(cancelBtn, alertOnCancelClick, a.pointer);
            FlexPanel_add(btnRow, Button_panel(cancelBtn));
        }
        if (confirmBtn.pointer) {
            Button_setColors(confirmBtn, 0x2563EBFFu, 0x3B82F6FFu, 0x1D4ED8FFu);
            Button_setTextColor(confirmBtn, 0xFFFFFFFFu);
            Button_onClick(confirmBtn, alertOnConfirmClick, a.pointer);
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
AlertDialog AlertDialog_2(string title, string message)
{
    return AlertDialog_3(title, message, "OK");
}

;;DECONSTRUCT
fn AlertDialog_destroy(AlertDialog *a)
{
    if (!a)
        return;
    AlertDialog _h = *a;
    if (!_h.pointer)
        return;

    Dialog d = AlertDialog_dialog(*a);
    if (d.pointer)
        Dialog_destroy(&d);

    FlexPanel btnRow = AlertDialog_buttonRowField(*a);
    Button cancelBtn = AlertDialog_cancelButtonField(*a);
    Button confirmBtn = AlertDialog_confirmButtonField(*a);
    if (btnRow.pointer && cancelBtn.pointer) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(cancelBtn));
        Button_destroy(&cancelBtn);
    }
    if (btnRow.pointer && confirmBtn.pointer) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(confirmBtn));
        Button_destroy(&confirmBtn);
    }

    FlexPanel root = AlertDialog_rootField(*a);
    if (root.pointer)
        FlexPanel_destroy(&root);

    (discard) Object_free(*a);
}

fn AlertDialog_setMode(AlertDialog a, DialogMode mode)
{
    Dialog_setMode(AlertDialog_dialog(a), mode);
}

fn AlertDialog_setModal(AlertDialog a, bool modal)
{
    Dialog_setModal(AlertDialog_dialog(a), modal);
}

bool AlertDialog_show(AlertDialog a, Frame parent)
{
    return Dialog_show(AlertDialog_dialog(a), parent);
}

fn AlertDialog_close(AlertDialog a)
{
    Dialog_close(AlertDialog_dialog(a));
}
