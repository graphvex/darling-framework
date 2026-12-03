#ifndef DARLING_DIALOG_INPUT_DIALOG_H
#define DARLING_DIALOG_INPUT_DIALOG_H

/**
 * darling/dialog/input_dialog.h -- Text prompt dialog composition over Dialog.
 */

#include "vex.h"
#include "dialog/dialog.h"

;;CLASSNAME("InputDialog")

CLASS(InputDialog);
static inline InputDialog InputDialog_zero()
{
    InputDialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

typedef fn (*InputDialogSubmitFn)(InputDialog dialog, string value, any userdata);
typedef fn (*InputDialogCancelFn)(InputDialog dialog, any userdata);

InputDialog InputDialog_3(string title, string prompt, string defaultValue);
#define InputDialog(...) CONSTRUCTOR_DISPATCH(InputDialog, __VA_ARGS__)
fn InputDialog_destroy(InputDialog *i);

fn InputDialog_setMode(InputDialog i, DialogMode mode);
fn InputDialog_setModal(InputDialog i, bool modal);
bool InputDialog_show(InputDialog i, Frame parent);
fn InputDialog_close(InputDialog i);

string InputDialog_value(InputDialog i);
fn InputDialog_setValue(InputDialog i, string value);

fn InputDialog_onSubmit(InputDialog i, InputDialogSubmitFn cb, any userdata);
fn InputDialog_onCancel(InputDialog i, InputDialogCancelFn cb, any userdata);

Dialog InputDialog_dialog(InputDialog i);

#endif
