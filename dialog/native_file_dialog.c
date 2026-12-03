#include "vex.h"
#include "re/type/re_type.h"
#include "dialog/native_file_dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: NativeFileDialog (darling/dialog/native_file_dialog.c)
 * ============================================================================
 * Cross-platform UI wrapper over re/io/dialog (macOS, Windows, Linux).
 * Launches pickers asynchronously on re's dedicated IoThread so Thread 0
 * never blocks during playback, animation, or resize, and exposes lock-guarded
 * polling and completion callbacks for UI panels.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: NativeFileDialog (dialog/native_file_dialog.c)
 * ============================================================================
 * Non-blocking cross-platform open/save/folder dialog handle for darling UI.
 *
 * --CONSTRUCTORS-------------------------
 * public   NativeFileDialog_0..2         constructs configured dialog handle
 *
 * --FUNCTIONS----------------------------
 * public   NativeFileDialog_destroy      frees dialog handle
 * public   NativeFileDialog_showAsync    dispatches picker onto re IoThread
 * public   NativeFileDialog_pollResult   consumes completed picker result
 * public   NativeFileDialog_setHeadlessMockPath sets CI mock override
 * private  nativeDialogOnIoDone          IoThread completion bridge
 *
 * --GETTERS------------------------------
 * public   NativeFileDialog_mode         returns open/save/folder mode
 * public   NativeFileDialog_title        returns title string
 * public   NativeFileDialog_defaultName  returns default save filename
 * public   NativeFileDialog_filterExt    returns extension filter
 * public   NativeFileDialog_isPending    true while picker is open
 * public   NativeFileDialog_path         returns last chosen path
 * public   NativeFileDialog_headlessMockPath returns active CI mock path
 *
 * --SETTERS------------------------------
 * public   NativeFileDialog_setMode      sets open/save/folder mode
 * public   NativeFileDialog_setTitle     sets title string
 * public   NativeFileDialog_setDefaultName sets default save filename
 * public   NativeFileDialog_setFilterExt sets extension filter
 * public   NativeFileDialog_onDone       registers completion callback
 * ============================================================================
 */

static fn nativeDialogCopy(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0;
}

;;GETTER
static pthread_mutex_t *nativeLockPtr(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return &(*d).lock;
}

;;GETTER
ReFileDialogMode NativeFileDialog_mode(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return RE_FILE_DIALOG_OPEN;

    return (*d).mode;
}

;;SETTER
fn NativeFileDialog_setMode(NativeFileDialog dlg, ReFileDialogMode mode)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return;

    (*d).mode = mode;
}

;;GETTER
string NativeFileDialog_title(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return "";

    return (string) (*d).title;
}

;;GETTER
static utf8 *nativeTitleMut(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).title;
}

;;SETTER
fn NativeFileDialog_setTitle(NativeFileDialog dlg, string title)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return;

    nativeDialogCopy(nativeTitleMut(dlg), RE_FILE_DIALOG_TITLE_CAP, title);
}

;;GETTER
string NativeFileDialog_defaultName(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return "";

    return (string) (*d).defaultName;
}

;;GETTER
static utf8 *nativeDefaultNameMut(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).defaultName;
}

;;SETTER
fn NativeFileDialog_setDefaultName(NativeFileDialog dlg, string defaultName)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return;

    nativeDialogCopy(nativeDefaultNameMut(dlg), RE_FILE_DIALOG_NAME_CAP, defaultName);
}

;;GETTER
string NativeFileDialog_filterExt(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return "";

    return (string) (*d).filterExt;
}

;;GETTER
static utf8 *nativeFilterExtMut(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).filterExt;
}

;;SETTER
fn NativeFileDialog_setFilterExt(NativeFileDialog dlg, string filterExt)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return;

    nativeDialogCopy(nativeFilterExtMut(dlg), RE_FILE_DIALOG_FILTER_CAP, filterExt);
}

;;GETTER
string NativeFileDialog_path(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return "";

    return (string) (*d).selectedPath;
}

;;GETTER
static utf8 *nativePathMut(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).selectedPath;
}

;;GETTER
static bool nativePendingRaw(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).pending;
}

;;SETTER
static fn nativeSetPending(NativeFileDialog dlg, bool pending)
{
    NativeFileDialogData *d = dlg.pointer;
    (*d).pending = pending;
}

;;GETTER
static bool nativeReadyRaw(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).ready;
}

;;SETTER
static fn nativeSetReady(NativeFileDialog dlg, bool ready)
{
    NativeFileDialogData *d = dlg.pointer;
    (*d).ready = ready;
}

;;GETTER
static bool nativeAcceptedRaw(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).accepted;
}

;;SETTER
static fn nativeSetAccepted(NativeFileDialog dlg, bool accepted)
{
    NativeFileDialogData *d = dlg.pointer;
    (*d).accepted = accepted;
}

;;GETTER
static NativeFileDialogDoneFn nativeOnDoneFn(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).onDone;
}

;;GETTER
static any nativeOnDoneUd(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    return (*d).onDoneUd;
}

;;SETTER
fn NativeFileDialog_onDone(NativeFileDialog dlg, NativeFileDialogDoneFn cb, any userdata)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return;

    pthread_mutex_lock(nativeLockPtr(dlg));
    (*d).onDone = cb;
    (*d).onDoneUd = userdata;
    pthread_mutex_unlock(nativeLockPtr(dlg));
}

static NativeFileDialog nativeDialogInit(ReFileDialogMode mode, string title)
{
    NativeFileDialogData *d = (NativeFileDialogData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(NativeFileDialogData));
    if (!d)
        return NativeFileDialog_zero();

    memset(d, 0, sizeof(NativeFileDialogData));
    NativeFileDialog dlg = NativeFileDialog_zero();
    dlg.id = TYPE_BYTE_ARRAY;
    dlg.pointer = d;
    pthread_mutex_init(nativeLockPtr(dlg), nullptr);
    NativeFileDialog_setMode(dlg, mode);
    if (title)
        NativeFileDialog_setTitle(dlg, title);
    else if (mode == RE_FILE_DIALOG_SAVE)
        NativeFileDialog_setTitle(dlg, "Save File");
    else if (mode == RE_FILE_DIALOG_FOLDER)
        NativeFileDialog_setTitle(dlg, "Select Folder");
    else
        NativeFileDialog_setTitle(dlg, "Open File");

    return dlg;
}

;;CONSTRUCTOR
NativeFileDialog NativeFileDialog_0()
{
    return nativeDialogInit(RE_FILE_DIALOG_OPEN, "Open File");
}

;;CONSTRUCTOR
NativeFileDialog NativeFileDialog_1(ReFileDialogMode mode)
{
    return nativeDialogInit(mode, nullptr);
}

;;CONSTRUCTOR
NativeFileDialog NativeFileDialog_2(ReFileDialogMode mode, string title)
{
    return nativeDialogInit(mode, title);
}

;;DECONSTRUCT
fn NativeFileDialog_destroy(NativeFileDialog *dlg)
{
    if (!dlg)
        return;
    NativeFileDialog _h = *dlg;
    if (!_h.pointer)
        return;

    pthread_mutex_destroy(nativeLockPtr(*dlg));
    (discard) Object_free(*dlg);
}

static fn nativeDialogOnIoDone(bool accepted, string path, any userdata)
{
    NativeFileDialog dlg = NativeFileDialog_zero();
    dlg.id = TYPE_BYTE_ARRAY;
    dlg.pointer = (NativeFileDialogData*) userdata;
    if (!dlg.pointer)
        return;

    pthread_mutex_lock(nativeLockPtr(dlg));
    if (accepted && path)
        nativeDialogCopy(nativePathMut(dlg), RE_FILE_DIALOG_PATH_CAP, path);
    else
        nativePathMut(dlg)[0] = 0;

    nativeSetAccepted(dlg, accepted);
    nativeSetPending(dlg, false);
    nativeSetReady(dlg, true);
    NativeFileDialogDoneFn cb = nativeOnDoneFn(dlg);
    any ud = nativeOnDoneUd(dlg);
    pthread_mutex_unlock(nativeLockPtr(dlg));

    if (cb)
        cb(dlg, accepted, accepted ? path : "", ud);
}

bool NativeFileDialog_showAsync(NativeFileDialog dlg)
{
    if (!dlg.pointer)
        return false;

    pthread_mutex_lock(nativeLockPtr(dlg));
    if (nativePendingRaw(dlg)) {
        pthread_mutex_unlock(nativeLockPtr(dlg));
        return false;
    }

    nativeSetPending(dlg, true);
    nativeSetReady(dlg, false);
    nativeSetAccepted(dlg, false);
    nativePathMut(dlg)[0] = 0;
    ReFileDialogMode mode = NativeFileDialog_mode(dlg);
    string title = NativeFileDialog_title(dlg);
    string defName = NativeFileDialog_defaultName(dlg);
    string filter = NativeFileDialog_filterExt(dlg);
    pthread_mutex_unlock(nativeLockPtr(dlg));

    bool queued = false;
    if (mode == RE_FILE_DIALOG_SAVE)
        queued = ReFileDialog_saveAsync(title, defName, filter, nativeDialogOnIoDone, dlg.pointer);
    else if (mode == RE_FILE_DIALOG_FOLDER)
        queued = ReFileDialog_folderAsync(title, nativeDialogOnIoDone, dlg.pointer);
    else
        queued = ReFileDialog_openAsync(title, filter, nativeDialogOnIoDone, dlg.pointer);

    if (!queued) {
        pthread_mutex_lock(nativeLockPtr(dlg));
        nativeSetPending(dlg, false);
        pthread_mutex_unlock(nativeLockPtr(dlg));
    }

    return queued;
}

;;GETTER
bool NativeFileDialog_isPending(NativeFileDialog dlg)
{
    NativeFileDialogData *d = dlg.pointer;
    if (!d || d == FREED)
        return false;

    pthread_mutex_t *mtx = nativeLockPtr((NativeFileDialog ) dlg);
    pthread_mutex_lock(mtx);
    bool pending = nativePendingRaw(dlg);
    pthread_mutex_unlock(mtx);
    return pending;
}

bool NativeFileDialog_pollResult(NativeFileDialog dlg, bool *outAccepted,
                                 utf8 *outPath, bytes cap)
{
    if (!dlg.pointer)
        return false;

    pthread_mutex_lock(nativeLockPtr(dlg));
    if (!nativeReadyRaw(dlg)) {
        pthread_mutex_unlock(nativeLockPtr(dlg));
        return false;
    }

    bool accepted = nativeAcceptedRaw(dlg);
    if (outAccepted)
        *outAccepted = accepted;

    if (outPath && cap > 0u) {
        if (accepted)
            nativeDialogCopy(outPath, cap, NativeFileDialog_path(dlg));
        else
            outPath[0] = 0;
    }

    nativeSetReady(dlg, false);
    pthread_mutex_unlock(nativeLockPtr(dlg));
    return true;
}

fn NativeFileDialog_setHeadlessMockPath(string path)
{
    ReFileDialog_setHeadlessMockPath(path);
}

string NativeFileDialog_headlessMockPath()
{
    return ReFileDialog_headlessMockPath();
}
