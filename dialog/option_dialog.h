#ifndef DARLING_DIALOG_OPTION_DIALOG_H
#define DARLING_DIALOG_OPTION_DIALOG_H

/**
 * darling/dialog/option_dialog.h -- Multi-choice option dialog composition over Dialog.
 */

#include "vex.h"
#include "dialog/dialog.h"

#define OPTION_DIALOG_MAX_OPTIONS 6u

;;CLASSNAME("OptionDialog")

CLASS(OptionDialog);
static inline OptionDialog OptionDialog_zero()
{
    OptionDialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

typedef fn (*OptionDialogSelectFn)(OptionDialog dialog, i32 index, any userdata);

OptionDialog OptionDialog_2(string title, string message);
#define OptionDialog(...) CONSTRUCTOR_DISPATCH(OptionDialog, __VA_ARGS__)
fn OptionDialog_destroy(OptionDialog *o);

bool OptionDialog_addOption(OptionDialog o, string label);
fn OptionDialog_setMode(OptionDialog o, DialogMode mode);
fn OptionDialog_setModal(OptionDialog o, bool modal);
bool OptionDialog_show(OptionDialog o, Frame parent);
fn OptionDialog_close(OptionDialog o);

i32 OptionDialog_selectedIndex(OptionDialog o);
fn OptionDialog_onSelect(OptionDialog o, OptionDialogSelectFn cb, any userdata);

Dialog OptionDialog_dialog(OptionDialog o);

#endif
