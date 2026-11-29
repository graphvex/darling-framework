#include "vex.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(Dialog, base) == 0, "Dialog must inherit Frame at offset 0");

;;INHERITS(Frame)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Dialog
 * ============================================================================
 * Native OS child-window Dialog inheriting Frame at offset 0:
 *   Image > GraphicsBackingImage > Surface > CompositeSurface > Frame > Dialog.
 * Presents directly as an OS child NSWindow attached to its parent Frame via
 * Frame_add(parent, dialog) or Dialog_show(dialog, parent), with zero fake
 * custom titlebar panels and native + Frame-level modality enforcement.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Dialog (dialog/dialog.c)
 * ============================================================================
 * Native OS child-window dialog inheriting Frame at offset 0.
 *
 * --FIELDS-------------------------------
 * public   Frame base             embedded Frame at offset 0
 * private  DialogMode mode        native window presentation mode
 * private  bool modal             blocks parent Frame input while open
 * private  bool open              true while currently shown
 * private  bool closing           re-entrancy guard during close
 * private  f32 width              dialog width in logical pixels
 * private  f32 height             dialog height in logical pixels
 * private  utf8 title[]           NUL-terminated title text
 * private  Panel *content         borrows Panel, 1:1, detached on close
 * private  Frame *parentFrame     borrows parent Frame, 1:1 while open
 * private  DialogCloseFn onClose  optional close callback
 * private  any userdata           caller context for onClose
 *
 * --CONSTRUCTORS-------------------------
 * public   Dialog_0()             default 420x240 native child window dialog
 * public   Dialog_3(title, w, h)  titled, sized native child window dialog
 *
 * --FUNCTIONS----------------------------
 * public   Dialog_destroy         closes if open and frees Dialog + base Frame
 * public   Dialog_show            attaches and opens native child window on parent
 * public   Dialog_close           closes native child window and fires onClose
 * public   Frame_addDialog        Java-style Frame_add(frame, dialog) entry
 * public   Frame_removeDialog     Java-style Frame_remove(frame, dialog) entry
 *
 * --GETTERS------------------------------
 * public   Dialog_frame           returns embedded base Frame *
 * public   Dialog_childFrame      returns embedded base Frame *
 * public   Dialog_panel           returns borrowed content Panel *
 * public   Dialog_mode            returns current DialogMode
 * public   Dialog_isModal         returns modal flag
 * public   Dialog_title           returns title string
 * public   Dialog_isOpen          returns true if currently open
 *
 * --SETTERS------------------------------
 * public   Dialog_setMode         sets presentation mode
 * public   Dialog_setModal        sets modal flag
 * public   Dialog_setTitle        updates native window title
 * public   Dialog_setContentRaw   binds borrowed content Panel
 * public   Dialog_onClose         registers close callback and userdata
 * ============================================================================
 */

;;GETTER
Frame *Dialog_frame(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (Frame*) &(*d).base;
}

;;GETTER
Frame *Dialog_childFrame(const Dialog *d)
{
    return Dialog_frame(d);
}

;;GETTER
DialogMode Dialog_mode(const Dialog *d)
{
    if (!d)
        return DIALOG_MODE_WINDOW;

    return (*d).mode;
}

;;SETTER
fn Dialog_setMode(Dialog *d, DialogMode mode)
{
    if (!d)
        return;

    (discard) mode;
    (*d).mode = DIALOG_MODE_WINDOW;
}

;;GETTER
bool Dialog_isModal(const Dialog *d)
{
    if (!d)
        return false;

    return (*d).modal;
}

;;SETTER
fn Dialog_setModal(Dialog *d, bool modal)
{
    if (!d)
        return;

    (*d).modal = modal;
    Frame_setChildModal(Dialog_frame(d), modal);
}

;;GETTER
string Dialog_title(const Dialog *d)
{
    if (!d)
        return "";

    return (*d).title;
}

;;GETTER
bool Dialog_isOpen(const Dialog *d)
{
    if (!d)
        return false;

    return (*d).open;
}

;;SETTER
static fn Dialog_setOpenField(Dialog *d, bool open)
{
    if (d)
        (*d).open = open;
}

;;GETTER
static bool Dialog_isClosingField(const Dialog *d)
{
    if (!d)
        return false;

    return (*d).closing;
}

;;SETTER
static fn Dialog_setClosingField(Dialog *d, bool closing)
{
    if (d)
        (*d).closing = closing;
}

;;GETTER
static f32 Dialog_widthField(const Dialog *d)
{
    if (!d)
        return DIALOG_DEFAULT_WIDTH;

    return (*d).width;
}

;;SETTER
static fn Dialog_setWidthField(Dialog *d, f32 width)
{
    if (d)
        (*d).width = width;
}

;;GETTER
static f32 Dialog_heightField(const Dialog *d)
{
    if (!d)
        return DIALOG_DEFAULT_HEIGHT;

    return (*d).height;
}

;;SETTER
static fn Dialog_setHeightField(Dialog *d, f32 height)
{
    if (d)
        (*d).height = height;
}

;;GETTER
static Panel *Dialog_contentField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).content;
}

;;GETTER
Panel *Dialog_panel(const Dialog *d)
{
    return Dialog_contentField(d);
}

;;SETTER
fn Dialog_setContentRaw(Dialog *d, Panel *content)
{
    if (!d)
        return;

    if (Dialog_isOpen(d)) {
        Frame *f = Dialog_frame(d);
        Panel *prev = Dialog_contentField(d);
        if (prev)
            (discard) (Frame_remove)(f, prev);
        if (content) {
            Panel_setFillParent(content, true);
            (discard) (Frame_add)(f, content);
        }
    }
    (*d).content = content;
}

;;GETTER
static Frame *Dialog_parentFrameField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).parentFrame;
}

;;SETTER
static fn Dialog_setParentFrameField(Dialog *d, Frame *parent)
{
    if (d)
        (*d).parentFrame = parent;
}

;;GETTER
static DialogCloseFn Dialog_onCloseField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).onClose;
}

;;GETTER
static any Dialog_userdataField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).userdata;
}

;;SETTER
fn Dialog_onClose(Dialog *d, DialogCloseFn cb, any userdata)
{
    if (!d)
        return;

    (*d).onClose = cb;
    (*d).userdata = userdata;
}

;;SETTER
static fn Dialog_setTitleField(Dialog *d, string title)
{
    if (!d)
        return;

    if (!title) {
        (*d).title[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_TITLE_CAP && title[i] != '\0') {
        (*d).title[i] = title[i];
        i++;
    }
    (*d).title[i] = '\0';
}

fn Dialog_setTitle(Dialog *d, string title)
{
    if (!d)
        return;

    Dialog_setTitleField(d, title);
    Frame_setTitle(Dialog_frame(d), Dialog_title(d));
}

static fn dialogOnNativeWindowClosed([[maybe_unused]] Frame *child, any userdata)
{
    Dialog *d = (Dialog*) userdata;
    if (d)
        Dialog_close(d);
}

;;CONSTRUCTOR
Dialog *Dialog_3(string title, f32 width, f32 height)
{
    Dialog *d = (Dialog*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Dialog));
    if (!d)
        return nullptr;

    memset(d, 0, sizeof(Dialog));
    f32 w = (width > 0.0f) ? width : DIALOG_DEFAULT_WIDTH;
    f32 h = (height > 0.0f) ? height : DIALOG_DEFAULT_HEIGHT;
    string useTitle = title ? title : "Dialog";

    if (!Frame_initInPlace(Dialog_frame(d), useTitle, (i32) w, (i32) h)) {
        MemoryArena_free(Darling_arena(), d);
        return nullptr;
    }

    Dialog_setMode(d, DIALOG_MODE_WINDOW);
    Dialog_setModal(d, true);
    Dialog_setWidthField(d, w);
    Dialog_setHeightField(d, h);
    Dialog_setTitle(d, useTitle);
    Frame_setChildClosedHook(Dialog_frame(d), dialogOnNativeWindowClosed, d);
    return d;
}

;;CONSTRUCTOR
Dialog *Dialog_0()
{
    return Dialog_3("Dialog", DIALOG_DEFAULT_WIDTH, DIALOG_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Dialog_destroy(Dialog *d)
{
    if (!d)
        return;

    if (Dialog_isOpen(d))
        Dialog_close(d);

    Frame *f = Dialog_frame(d);
    Panel *content = Dialog_contentField(d);
    if (content)
        (discard) (Frame_remove)(f, content);

    Frame_deinitInPlace(f);
    MemoryArena_free(Darling_arena(), d);
}

bool Dialog_show(Dialog *d, Frame *parent)
{
    if (!d || !parent)
        return false;

    if (Dialog_isOpen(d))
        return true;

    Frame *child = Dialog_frame(d);
    f32 w = Dialog_widthField(d);
    f32 h = Dialog_heightField(d);
    Frame_setTitle(child, Dialog_title(d));
    Frame_setSize(child, (i32) w, (i32) h);

    Panel *content = Dialog_contentField(d);
    if (content) {
        Panel_setFillParent(content, true);
        (discard) (Frame_add)(child, content);
    }

    Frame_setChildClosedHook(child, dialogOnNativeWindowClosed, d);
    if (!Frame_openChildWindow(child, parent, Dialog_isModal(d))) {
        if (content)
            (discard) (Frame_remove)(child, content);
        return false;
    }

    Dialog_setParentFrameField(d, parent);
    Dialog_setOpenField(d, true);
    return true;
}

fn Dialog_close(Dialog *d)
{
    if (!d || !Dialog_isOpen(d) || Dialog_isClosingField(d))
        return;

    Dialog_setClosingField(d, true);
    Frame *parent = Dialog_parentFrameField(d);
    Frame *child = Dialog_frame(d);

    Frame_closeChildWindow(child, parent);

    Panel *content = Dialog_contentField(d);
    if (content)
        (discard) (Frame_remove)(child, content);

    Dialog_setParentFrameField(d, nullptr);
    Dialog_setOpenField(d, false);
    Dialog_setClosingField(d, false);

    DialogCloseFn cb = Dialog_onCloseField(d);
    if (cb)
        cb(d, Dialog_userdataField(d));
}

bool Frame_addDialog(Frame *frame, Dialog *dialog)
{
    if (!frame || !dialog)
        return false;

    return Dialog_show(dialog, frame);
}

bool Frame_removeDialog(Frame *frame, Dialog *dialog)
{
    if (!frame || !dialog)
        return false;

    if (Dialog_parentFrameField(dialog) != frame)
        return false;

    Dialog_close(dialog);
    return true;
}
