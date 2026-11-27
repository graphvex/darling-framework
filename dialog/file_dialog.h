#ifndef DARLING_DIALOG_FILE_DIALOG_H
#define DARLING_DIALOG_FILE_DIALOG_H

/**
 * darling/dialog/file_dialog.h -- native OS FileDialog bridge with headless
 * fallback and optional test mock path override.
 */

#include "vex.h"

;;CLASSNAME("FileDialogMode")

/**
 * Operation mode for FileDialog.
 *
 * FILE_DIALOG_OPEN - file chooser open dialog
 * FILE_DIALOG_SAVE - file chooser save dialog
 */
typedef enum FileDialogMode {
    FILE_DIALOG_OPEN = 0,
    FILE_DIALOG_SAVE = 1
} FileDialogMode;

;;CLASSNAME("FileDialog")

typedef struct FileDialog FileDialog;
typedef fn (*FileDialogSelectFn)(FileDialog *dialog, string path, any userdata);

FileDialog *FileDialog_0();
FileDialog *FileDialog_1(FileDialogMode mode);
FileDialog *FileDialog_2(FileDialogMode mode, string title);
#define FileDialog(...) CONSTRUCTOR_DISPATCH(FileDialog, __VA_ARGS__)

fn FileDialog_destroy(FileDialog *fd);

fn FileDialog_setMode(FileDialog *fd, FileDialogMode mode);
FileDialogMode FileDialog_mode(const FileDialog *fd);

fn FileDialog_setTitle(FileDialog *fd, string title);
string FileDialog_title(const FileDialog *fd);

fn FileDialog_setDefaultName(FileDialog *fd, string defaultName);
string FileDialog_defaultName(const FileDialog *fd);

fn FileDialog_setFilterExt(FileDialog *fd, string filterExt);
string FileDialog_filterExt(const FileDialog *fd);

string FileDialog_path(const FileDialog *fd);
bool FileDialog_show(FileDialog *fd);
fn FileDialog_onSelect(FileDialog *fd, FileDialogSelectFn callback, any userdata);

bool FileDialog_open(string title, string filterExt, utf8 *outPath, bytes cap);
bool FileDialog_save(string title, string defaultName, string filterExt,
                     utf8 *outPath, bytes cap);

fn FileDialog_setHeadlessMockPath(string path);
string FileDialog_headlessMockPath();

#endif
