#ifndef DARLING_DIALOG_NATIVE_FILE_DIALOG_INTERNAL_H
#define DARLING_DIALOG_NATIVE_FILE_DIALOG_INTERNAL_H

#include "dialog/native_file_dialog.h"
#include <pthread.h>

/**
 * Internal state for darling's async cross-platform NativeFileDialog.
 *
 * pthread_mutex_t lock          - guards async completion state and path
 * ReFileDialogMode mode         - open, save, or folder picker mode
 * utf8 title[]                  - dialog prompt text
 * utf8 defaultName[]            - default save filename
 * utf8 filterExt[]              - comma/semicolon extension filter list
 * utf8 selectedPath[]           - last chosen path
 * NativeFileDialogDoneFn onDone - optional completion callback
 * any onDoneUd                  - callback userdata
 * bool pending                  - true while IoThread is showing the picker
 * bool ready                    - true once result is ready for pollResult
 * bool accepted                 - true if user selected a path
 */
struct NativeFileDialogData {
    pthread_mutex_t lock;
    ReFileDialogMode mode;
    utf8 title[RE_FILE_DIALOG_TITLE_CAP];
    utf8 defaultName[RE_FILE_DIALOG_NAME_CAP];
    utf8 filterExt[RE_FILE_DIALOG_FILTER_CAP];
    utf8 selectedPath[RE_FILE_DIALOG_PATH_CAP];
    NativeFileDialogDoneFn onDone;
    any onDoneUd;
    bool pending;
    bool ready;
    bool accepted;
};

#endif
