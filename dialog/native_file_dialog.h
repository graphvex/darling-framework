#ifndef DARLING_DIALOG_NATIVE_FILE_DIALOG_H
#define DARLING_DIALOG_NATIVE_FILE_DIALOG_H

/**
 * darling/dialog/native_file_dialog.h -- cross-platform NativeFileDialog wrapper aggregating macOS, Windows, and Linux pickers over re/io/dialog.
 * Runs asynchronously on re's dedicated IoThread so Thread 0 never pauses.
 */

#include "vex.h"
#include "re/io/dialog/re_file_dialog.h"

;;CLASSNAME("NativeFileDialog")

CLASS(NativeFileDialog);
static inline NativeFileDialog NativeFileDialog_zero()
{
    NativeFileDialog out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

typedef fn (*NativeFileDialogDoneFn)(NativeFileDialog dialog, bool accepted,
                                     string path, any userdata);

NativeFileDialog NativeFileDialog_0();
NativeFileDialog NativeFileDialog_1(ReFileDialogMode mode);
NativeFileDialog NativeFileDialog_2(ReFileDialogMode mode, string title);
#define NativeFileDialog(...) CONSTRUCTOR_DISPATCH(NativeFileDialog, __VA_ARGS__)
fn NativeFileDialog_destroy(NativeFileDialog *dlg);

fn NativeFileDialog_setMode(NativeFileDialog dlg, ReFileDialogMode mode);
ReFileDialogMode NativeFileDialog_mode(NativeFileDialog dlg);

fn NativeFileDialog_setTitle(NativeFileDialog dlg, string title);
string NativeFileDialog_title(NativeFileDialog dlg);

fn NativeFileDialog_setDefaultName(NativeFileDialog dlg, string defaultName);
string NativeFileDialog_defaultName(NativeFileDialog dlg);

fn NativeFileDialog_setFilterExt(NativeFileDialog dlg, string filterExt);
string NativeFileDialog_filterExt(NativeFileDialog dlg);

fn NativeFileDialog_onDone(NativeFileDialog dlg, NativeFileDialogDoneFn cb, any userdata);

bool NativeFileDialog_showAsync(NativeFileDialog dlg);
bool NativeFileDialog_isPending(NativeFileDialog dlg);
bool NativeFileDialog_pollResult(NativeFileDialog dlg, bool *outAccepted,
                                 utf8 *outPath, bytes cap);
string NativeFileDialog_path(NativeFileDialog dlg);

fn NativeFileDialog_setHeadlessMockPath(string path);
string NativeFileDialog_headlessMockPath();

#endif
