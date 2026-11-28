#include "vex.h"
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
static pthread_mutex_t *nativeLockPtr(NativeFileDialog *dlg)
{
    return &(*dlg).lock;
}

;;GETTER
ReFileDialogMode NativeFileDialog_mode(const NativeFileDialog *dlg)
{
    if (!dlg)
        return RE_FILE_DIALOG_OPEN;

    return (*dlg).mode;
}

;;SETTER
fn NativeFileDialog_setMode(NativeFileDialog *dlg, ReFileDialogMode mode)
{
    if (!dlg)
        return;

    (*dlg).mode = mode;
}

;;GETTER
string NativeFileDialog_title(const NativeFileDialog *dlg)
{
    if (!dlg)
        return "";

    return (string) (*dlg).title;
}

;;GETTER
static utf8 *nativeTitleMut(NativeFileDialog *dlg)
{
    return (*dlg).title;
}

;;SETTER
fn NativeFileDialog_setTitle(NativeFileDialog *dlg, string title)
{
    if (!dlg)
        return;

    nativeDialogCopy(nativeTitleMut(dlg), RE_FILE_DIALOG_TITLE_CAP, title);
}

;;GETTER
string NativeFileDialog_defaultName(const NativeFileDialog *dlg)
{
    if (!dlg)
        return "";

    return (string) (*dlg).defaultName;
}

;;GETTER
static utf8 *nativeDefaultNameMut(NativeFileDialog *dlg)
{
    return (*dlg).defaultName;
}

;;SETTER
fn NativeFileDialog_setDefaultName(NativeFileDialog *dlg, string defaultName)
{
    if (!dlg)
        return;

    nativeDialogCopy(nativeDefaultNameMut(dlg), RE_FILE_DIALOG_NAME_CAP, defaultName);
}

;;GETTER
string NativeFileDialog_filterExt(const NativeFileDialog *dlg)
{
    if (!dlg)
        return "";

    return (string) (*dlg).filterExt;
}

;;GETTER
static utf8 *nativeFilterExtMut(NativeFileDialog *dlg)
{
    return (*dlg).filterExt;
}

;;SETTER
fn NativeFileDialog_setFilterExt(NativeFileDialog *dlg, string filterExt)
{
    if (!dlg)
        return;

    nativeDialogCopy(nativeFilterExtMut(dlg), RE_FILE_DIALOG_FILTER_CAP, filterExt);
}

;;GETTER
string NativeFileDialog_path(const NativeFileDialog *dlg)
{
    if (!dlg)
        return "";

    return (string) (*dlg).selectedPath;
}

;;GETTER
static utf8 *nativePathMut(NativeFileDialog *dlg)
{
    return (*dlg).selectedPath;
}

;;GETTER
static bool nativePendingRaw(const NativeFileDialog *dlg)
{
    return (*dlg).pending;
}

;;SETTER
static fn nativeSetPending(NativeFileDialog *dlg, bool pending)
{
    (*dlg).pending = pending;
}

;;GETTER
static bool nativeReadyRaw(const NativeFileDialog *dlg)
{
    return (*dlg).ready;
}

;;SETTER
static fn nativeSetReady(NativeFileDialog *dlg, bool ready)
{
    (*dlg).ready = ready;
}

;;GETTER
static bool nativeAcceptedRaw(const NativeFileDialog *dlg)
{
    return (*dlg).accepted;
}

;;SETTER
static fn nativeSetAccepted(NativeFileDialog *dlg, bool accepted)
{
    (*dlg).accepted = accepted;
}

;;GETTER
static NativeFileDialogDoneFn nativeOnDoneFn(const NativeFileDialog *dlg)
{
    return (*dlg).onDone;
}

;;GETTER
static any nativeOnDoneUd(const NativeFileDialog *dlg)
{
    return (*dlg).onDoneUd;
}

;;SETTER
fn NativeFileDialog_onDone(NativeFileDialog *dlg, NativeFileDialogDoneFn cb, any userdata)
{
    if (!dlg)
        return;

    pthread_mutex_lock(nativeLockPtr(dlg));
    (*dlg).onDone = cb;
    (*dlg).onDoneUd = userdata;
    pthread_mutex_unlock(nativeLockPtr(dlg));
}

static NativeFileDialog *nativeDialogInit(ReFileDialogMode mode, string title)
{
    NativeFileDialog *dlg = (NativeFileDialog*) MemoryArena_alloc(
        Darling_arena(), 0, sizeof(NativeFileDialog));
    if (!dlg)
        return nullptr;

    memset(dlg, 0, sizeof(NativeFileDialog));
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
NativeFileDialog *NativeFileDialog_0()
{
    return nativeDialogInit(RE_FILE_DIALOG_OPEN, "Open File");
}

;;CONSTRUCTOR
NativeFileDialog *NativeFileDialog_1(ReFileDialogMode mode)
{
    return nativeDialogInit(mode, nullptr);
}

;;CONSTRUCTOR
NativeFileDialog *NativeFileDialog_2(ReFileDialogMode mode, string title)
{
    return nativeDialogInit(mode, title);
}

;;DECONSTRUCT
fn NativeFileDialog_destroy(NativeFileDialog *dlg)
{
    if (!dlg)
        return;

    pthread_mutex_destroy(nativeLockPtr(dlg));
    MemoryArena_free(Darling_arena(), dlg);
}

static fn nativeDialogOnIoDone(bool accepted, string path, any userdata)
{
    NativeFileDialog *dlg = (NativeFileDialog*) userdata;
    if (!dlg)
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

bool NativeFileDialog_showAsync(NativeFileDialog *dlg)
{
    if (!dlg)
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
        queued = ReFileDialog_saveAsync(title, defName, filter, nativeDialogOnIoDone, dlg);
    else if (mode == RE_FILE_DIALOG_FOLDER)
        queued = ReFileDialog_folderAsync(title, nativeDialogOnIoDone, dlg);
    else
        queued = ReFileDialog_openAsync(title, filter, nativeDialogOnIoDone, dlg);

    if (!queued) {
        pthread_mutex_lock(nativeLockPtr(dlg));
        nativeSetPending(dlg, false);
        pthread_mutex_unlock(nativeLockPtr(dlg));
    }

    return queued;
}

;;GETTER
bool NativeFileDialog_isPending(const NativeFileDialog *dlg)
{
    if (!dlg)
        return false;

    pthread_mutex_t *mtx = nativeLockPtr((NativeFileDialog*) dlg);
    pthread_mutex_lock(mtx);
    bool pending = nativePendingRaw(dlg);
    pthread_mutex_unlock(mtx);
    return pending;
}

bool NativeFileDialog_pollResult(NativeFileDialog *dlg, bool *outAccepted,
                                 utf8 *outPath, bytes cap)
{
    if (!dlg)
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
