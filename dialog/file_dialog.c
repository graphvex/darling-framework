/** darling/dialog/file_dialog.c -- native OS FileDialog bridge with headless fallback. */

#include "vex.h"
#include "re/type/re_type.h"
#include "dialog/file_dialog_internal.h"
#include "lifetime/dialog/file_dialog.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: FileDialog ============================================================================
 * Native file open/save dialog wrapper delegating platform modal panels to
 * lifetime/window OsFileDialog_open and OsFileDialog_save. Safely returns
 * false in headless environments unless a deterministic override path is set
 * via FileDialog_setHeadlessMockPath for automated tests.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: FileDialog (dialog/file_dialog.c)
 * ============================================================================
 * Stateful and one-shot native file dialog API with headless test support.
 *
 * --FIELDS-------------------------------
 * private  FileDialogMode mode     OPEN or SAVE mode
 * private  utf8 title[]            dialog title text
 * private  utf8 defaultName[]      default save filename
 * private  utf8 filterExt[]        extension filter list
 * private  utf8 selectedPath[]     last chosen path
 * private  FileDialogSelectFn onSelectCb  selection callback
 * private  any onSelectUd          selection callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   FileDialog(...)         0/1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   FileDialog_destroy      frees FileDialog handle
 * public   FileDialog_show         runs open/save panel and fires callback
 * public   FileDialog_open         one-shot open dialog helper
 * public   FileDialog_save         one-shot save dialog helper
 * public   FileDialog_setHeadlessMockPath sets/clears headless mock path
 *
 * --GETTERS------------------------------
 * public   FileDialog_mode         returns FILE_DIALOG_OPEN/SAVE
 * public   FileDialog_title        returns title string
 * public   FileDialog_defaultName  returns default save filename
 * public   FileDialog_filterExt    returns filter extension string
 * public   FileDialog_path         returns last selected path
 * public   FileDialog_headlessMockPath returns active mock override path
 *
 * --SETTERS------------------------------
 * public   FileDialog_setMode      sets open/save mode
 * public   FileDialog_setTitle     sets dialog title
 * public   FileDialog_setDefaultName sets default save filename
 * public   FileDialog_setFilterExt sets extension filter
 * public   FileDialog_onSelect     registers selection callback
 * ============================================================================
 */

static utf8 s_headlessMockPath[FILE_DIALOG_PATH_CAP];

static fn fileDialogCopyBounded(utf8 *dst, bytes cap, string src)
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
FileDialogMode FileDialog_mode(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return FILE_DIALOG_OPEN;

    return (*d).mode;
}

;;SETTER
fn FileDialog_setMode(FileDialog fd, FileDialogMode mode)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return;

    (*d).mode = (mode == FILE_DIALOG_SAVE) ? FILE_DIALOG_SAVE : FILE_DIALOG_OPEN;
}

;;GETTER
string FileDialog_title(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;SETTER
fn FileDialog_setTitle(FileDialog fd, string title)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return;

    bytes i = 0u;
    if (title) {
        while (i + 1u < FILE_DIALOG_TITLE_CAP && title[i] != '\0') {
            (*d).title[i] = title[i];
            i++;
        }
    }
    while (i < FILE_DIALOG_TITLE_CAP) {
        (*d).title[i] = '\0';
        i++;
    }
}

;;GETTER
string FileDialog_defaultName(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).defaultName;
}

;;SETTER
fn FileDialog_setDefaultName(FileDialog fd, string defaultName)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return;

    bytes i = 0u;
    if (defaultName) {
        while (i + 1u < FILE_DIALOG_NAME_CAP && defaultName[i] != '\0') {
            (*d).defaultName[i] = defaultName[i];
            i++;
        }
    }
    while (i < FILE_DIALOG_NAME_CAP) {
        (*d).defaultName[i] = '\0';
        i++;
    }
}

;;GETTER
string FileDialog_filterExt(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).filterExt;
}

;;SETTER
fn FileDialog_setFilterExt(FileDialog fd, string filterExt)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return;

    bytes i = 0u;
    if (filterExt) {
        while (i + 1u < FILE_DIALOG_FILTER_CAP && filterExt[i] != '\0') {
            (*d).filterExt[i] = filterExt[i];
            i++;
        }
    }
    while (i < FILE_DIALOG_FILTER_CAP) {
        (*d).filterExt[i] = '\0';
        i++;
    }
}

;;GETTER
string FileDialog_path(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).selectedPath;
}

;;GETTER
static utf8 *FileDialog_pathMut(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).selectedPath;
}

;;GETTER
static FileDialogSelectFn FileDialog_onSelectFnField(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectCb;
}

;;GETTER
static any FileDialog_onSelectUdField(FileDialog fd)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectUd;
}

;;SETTER
fn FileDialog_onSelect(FileDialog fd, FileDialogSelectFn callback, any userdata)
{
    FileDialogData *d = fd.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSelectCb = callback;
    (*d).onSelectUd = userdata;
}

static FileDialog FileDialog_init(FileDialogMode mode, string title)
{
    FileDialogData *d = (FileDialogData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(FileDialogData));
    if (!d)
        return FileDialog_zero();

    memset(d, 0, sizeof(FileDialogData));
    FileDialog fd = FileDialog_zero();
    fd.id = TYPE_BYTE_ARRAY;
    fd.pointer = d;
    FileDialog_setMode(fd, mode);
    FileDialog_setTitle(fd, title ? title : (mode == FILE_DIALOG_SAVE ? "Save File" : "Open File"));
    return fd;
}

;;CONSTRUCTOR
FileDialog FileDialog_0()
{
    return FileDialog_init(FILE_DIALOG_OPEN, "Open File");
}

;;CONSTRUCTOR
FileDialog FileDialog_1(FileDialogMode mode)
{
    return FileDialog_init(mode, nullptr);
}

;;CONSTRUCTOR
FileDialog FileDialog_2(FileDialogMode mode, string title)
{
    return FileDialog_init(mode, title);
}

;;DECONSTRUCT
fn FileDialog_destroy(FileDialog *fd)
{
    if (fd)
        (discard) Object_free(*fd);
}

bool FileDialog_show(FileDialog fd)
{
    if (!fd.pointer)
        return false;

    utf8 *out = FileDialog_pathMut(fd);
    bool ok = false;
    if (FileDialog_mode(fd) == FILE_DIALOG_SAVE) {
        ok = FileDialog_save(FileDialog_title(fd),
                             FileDialog_defaultName(fd),
                             FileDialog_filterExt(fd),
                             out, FILE_DIALOG_PATH_CAP);
    } else {
        ok = FileDialog_open(FileDialog_title(fd),
                             FileDialog_filterExt(fd),
                             out, FILE_DIALOG_PATH_CAP);
    }

    if (ok) {
        FileDialogSelectFn cb = FileDialog_onSelectFnField(fd);
        if (cb)
            cb(fd, FileDialog_path(fd), FileDialog_onSelectUdField(fd));
    }

    return ok;
}

static bool fileDialogTryMock(utf8 *outPath, bytes cap)
{
    if (!outPath || cap == 0u)
        return false;

    if (s_headlessMockPath[0] == '\0')
        return false;

    bytes len = strlen(s_headlessMockPath);
    if (len >= cap)
        return false;

    memcpy(outPath, s_headlessMockPath, len);
    outPath[len] = 0;
    return true;
}

bool FileDialog_open(string title, string filterExt, utf8 *outPath, bytes cap)
{
    if (!outPath || cap == 0u)
        return false;

    outPath[0] = 0;
    if (fileDialogTryMock(outPath, cap))
        return true;

    return OsFileDialog_open(title, filterExt, outPath, cap);
}

bool FileDialog_save(string title, string defaultName, string filterExt,
                     utf8 *outPath, bytes cap)
{
    if (!outPath || cap == 0u)
        return false;

    outPath[0] = 0;
    if (fileDialogTryMock(outPath, cap))
        return true;

    return OsFileDialog_save(title, defaultName, filterExt, outPath, cap);
}

fn FileDialog_setHeadlessMockPath(string path)
{
    fileDialogCopyBounded(s_headlessMockPath, FILE_DIALOG_PATH_CAP, path);
}

string FileDialog_headlessMockPath()
{
    return s_headlessMockPath;
}
