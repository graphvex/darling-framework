#ifndef DARLING_DIALOG_ALERT_DIALOG_H
#define DARLING_DIALOG_ALERT_DIALOG_H

/**
 * darling/dialog/alert_dialog.h -- Confirmation / alert dialog composition over Dialog.
 */

#include "vex.h"
#include "dialog/dialog.h"

;;CLASSNAME("AlertDialog")

CLASS(AlertDialog);
static inline AlertDialog AlertDialog_zero()
{
    AlertDialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

typedef fn (*AlertDialogActionFn)(AlertDialog alert, any userdata);

AlertDialog AlertDialog_2(string title, string message);
AlertDialog AlertDialog_3(string title, string message, string confirmLabel);
#define AlertDialog(...) CONSTRUCTOR_DISPATCH(AlertDialog, __VA_ARGS__)
fn AlertDialog_destroy(AlertDialog *a);

fn AlertDialog_setMode(AlertDialog a, DialogMode mode);
fn AlertDialog_setModal(AlertDialog a, bool modal);
bool AlertDialog_show(AlertDialog a, Frame parent);
fn AlertDialog_close(AlertDialog a);

fn AlertDialog_onConfirm(AlertDialog a, AlertDialogActionFn cb, any userdata);
fn AlertDialog_onCancel(AlertDialog a, AlertDialogActionFn cb, any userdata);

Dialog AlertDialog_dialog(AlertDialog a);

#endif
