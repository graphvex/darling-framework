#ifndef DARLING_DIALOG_COLOR_DIALOG_H
#define DARLING_DIALOG_COLOR_DIALOG_H

/**
 * darling/dialog/color_dialog.h -- Dialog composition wrapping ColorPicker with Cancel and Apply action buttons.
 */

#include "vex.h"
#include "dialog/dialog.h"
#include "picker/color_picker.h"

;;CLASSNAME("ColorDialog")

CLASS(ColorDialog);
static inline ColorDialog ColorDialog_zero()
{
    ColorDialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

typedef fn (*ColorDialogApplyFn)(ColorDialog dialog, u32 rgba, any userdata);
typedef fn (*ColorDialogCancelFn)(ColorDialog dialog, any userdata);

ColorDialog ColorDialog_0();
ColorDialog ColorDialog_1(string title);
ColorDialog ColorDialog_2(string title, u32 initialRGBA);
#define ColorDialog(...) CONSTRUCTOR_DISPATCH(ColorDialog, __VA_ARGS__)

fn ColorDialog_destroy(ColorDialog *cd);

Dialog ColorDialog_dialog(ColorDialog cd);
ColorPicker ColorDialog_picker(ColorDialog cd);

fn ColorDialog_setColor(ColorDialog cd, u32 rgba);
u32 ColorDialog_color(ColorDialog cd);

fn ColorDialog_setMode(ColorDialog cd, DialogMode mode);
fn ColorDialog_setModal(ColorDialog cd, bool modal);
bool ColorDialog_show(ColorDialog cd, Frame parent);
fn ColorDialog_close(ColorDialog cd);

fn ColorDialog_onApply(ColorDialog cd, ColorDialogApplyFn callback, any userdata);
fn ColorDialog_onCancel(ColorDialog cd, ColorDialogCancelFn callback, any userdata);

#endif
