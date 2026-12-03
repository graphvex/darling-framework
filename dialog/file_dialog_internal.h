#ifndef DARLING_DIALOG_FILE_DIALOG_INTERNAL_H
#define DARLING_DIALOG_FILE_DIALOG_INTERNAL_H

/**
 * darling/dialog/file_dialog_internal.h -- internal storage layout for
 * FileDialog wrapper.
 */

#include "vex.h"
#include "dialog/file_dialog.h"

#define FILE_DIALOG_TITLE_CAP  128u
#define FILE_DIALOG_NAME_CAP   128u
#define FILE_DIALOG_FILTER_CAP 128u
#define FILE_DIALOG_PATH_CAP   1024u

/**
 * FileDialog handle storage allocated from Darling_arena.
 *
 * FileDialogMode mode          - FILE_DIALOG_OPEN or FILE_DIALOG_SAVE
 * utf8 title[]                 - dialog title text
 * utf8 defaultName[]           - default filename for save mode
 * utf8 filterExt[]             - comma-separated extension filter
 * utf8 selectedPath[]          - last selected UTF-8 file path
 * FileDialogSelectFn onSelectCb - optional selection callback
 * any onSelectUd               - caller context forwarded to onSelectCb
 */
struct FileDialogData {
    FileDialogMode mode;
    utf8 title[FILE_DIALOG_TITLE_CAP];
    utf8 defaultName[FILE_DIALOG_NAME_CAP];
    utf8 filterExt[FILE_DIALOG_FILTER_CAP];
    utf8 selectedPath[FILE_DIALOG_PATH_CAP];
    FileDialogSelectFn onSelectCb;
    any onSelectUd;
};

#endif
