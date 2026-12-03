#include "vex.h"
#include "re/type/re_type.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(DialogData, base) == 0, "Dialog must inherit Frame at offset 0");

;;INHERITS(Frame)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Dialog  ============================================================================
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
 * private  Panel content         borrows Panel, 1:1, detached on close
 * private  Frame parentFrame     borrows parent Frame, 1:1 while open
 * private  DialogCloseFn onClose  optional close callback
 * private  any userdata           caller context for onClose
 *
 * --CONSTRUCTORS-------------------------
 * public   Dialog_0()             default 420x240 native child window dialog
 * public   Dialog_3(title, w, h)  titled, sized native child window dialog
 *
 * --FUNCTIONS----------------------------
 * public   Dialog_destroy         closes if open and frees Dialog + base Frame  public   Dialog_show            attaches and opens native child window on parent
 * public   Dialog_close           closes native child window and fires onClose
 * public   Frame_addDialog        Java-style Frame_add(frame, dialog) entry
 * public   Frame_removeDialog     Java-style Frame_remove(frame, dialog) entry
 *
 * --GETTERS------------------------------
 * public   Dialog_frame           returns embedded base Frame 
 * public   Dialog_childFrame      returns embedded base Frame 
 * public   Dialog_panel           returns borrowed content Panel 
 * public   Dialog_mode            returns current DialogMode
 * public   Dialog_isModal         returns modal flag
 * public   Dialog_title           returns title string
 * public   Dialog_isOpen          returns true if currently open
 *
 * --SETTERS------------------------------
 * public   Dialog_setMode         sets presentation mode
 * public   Dialog_setModal        sets modal flag
 * public   Dialog_setTitle        updates native window title
 * public   Dialog_setContentRaw   binds borrowed content Panel  public   Dialog_onClose         registers close callback and userdata
 * ============================================================================
 */

;;GETTER
Frame Dialog_frame(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return Frame_zero();

    Frame out = Frame_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*_d).base;
    return out;
}

;;GETTER
Frame Dialog_childFrame(Dialog d)
{
    return Dialog_frame(d);
}

;;GETTER
DialogMode Dialog_mode(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return DIALOG_MODE_WINDOW;

    return (*_d).mode;
}

;;SETTER
fn Dialog_setMode(Dialog d, DialogMode mode)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return;

    (discard) mode;
    (*_d).mode = DIALOG_MODE_WINDOW;
}

;;GETTER
bool Dialog_isModal(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).modal;
}

;;SETTER
fn Dialog_setModal(Dialog d, bool modal)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).modal = modal;
    Frame_setChildModal(Dialog_frame(d), modal);
}

;;GETTER
string Dialog_title(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return "";

    return (*_d).title;
}

;;GETTER
bool Dialog_isOpen(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).open;
}

;;SETTER
static fn Dialog_setOpenField(Dialog d, bool open)
{
    DialogData *_d = d.pointer;
    if (_d && _d != FREED)
        (*_d).open = open;
}

;;GETTER
static bool Dialog_isClosingField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).closing;
}

;;SETTER
static fn Dialog_setClosingField(Dialog d, bool closing)
{
    DialogData *_d = d.pointer;
    if (_d && _d != FREED)
        (*_d).closing = closing;
}

;;GETTER
static f32 Dialog_widthField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return DIALOG_DEFAULT_WIDTH;

    return (*_d).width;
}

;;SETTER
static fn Dialog_setWidthField(Dialog d, f32 width)
{
    DialogData *_d = d.pointer;
    if (_d && _d != FREED)
        (*_d).width = width;
}

;;GETTER
static f32 Dialog_heightField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return DIALOG_DEFAULT_HEIGHT;

    return (*_d).height;
}

;;SETTER
static fn Dialog_setHeightField(Dialog d, f32 height)
{
    DialogData *_d = d.pointer;
    if (_d && _d != FREED)
        (*_d).height = height;
}

;;GETTER
static Panel Dialog_contentField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    return (*_d).content;
}

;;GETTER
Panel Dialog_panel(Dialog d)
{
    return Dialog_contentField(d);
}

;;SETTER
fn Dialog_setContentRaw(Dialog d, Panel content)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return;

    if (Dialog_isOpen(d)) {
        Frame f = Dialog_frame(d);
        Panel prev = Dialog_contentField(d);
        if (prev.pointer)
            (discard) (Frame_remove)(f, prev);
        if (content.pointer) {
            Panel_setFillParent(content, true);
            (discard) (Frame_add)(f, content);
        }
    }
    (*_d).content = content;
}

;;GETTER
static Frame Dialog_parentFrameField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return Frame_zero();

    return (*_d).parentFrame;
}

;;SETTER
static fn Dialog_setParentFrameField(Dialog d, Frame parent)
{
    DialogData *_d = d.pointer;
    if (_d && _d != FREED)
        (*_d).parentFrame = parent;
}

;;GETTER
static DialogCloseFn Dialog_onCloseField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onClose;
}

;;GETTER
static any Dialog_userdataField(Dialog d)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).userdata;
}

;;SETTER
fn Dialog_onClose(Dialog d, DialogCloseFn cb, any userdata)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onClose = cb;
    (*_d).userdata = userdata;
}

;;SETTER
static fn Dialog_setTitleField(Dialog d, string title)
{
    DialogData *_d = d.pointer;
    if (!_d || _d == FREED)
        return;

    if (!title) {
        (*_d).title[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_TITLE_CAP && title[i] != '\0') {
        (*_d).title[i] = title[i];
        i++;
    }
    (*_d).title[i] = '\0';
}

fn Dialog_setTitle(Dialog d, string title)
{
    if (!d.pointer)
        return;

    Dialog_setTitleField(d, title);
    Frame_setTitle(Dialog_frame(d), Dialog_title(d));
}

static fn dialogOnNativeWindowClosed([[maybe_unused]] Frame child, any userdata)
{
    Dialog d = Dialog_zero();
    d.id = TYPE_BYTE_ARRAY;
    d.pointer = (DialogData*) userdata;
    if (d.pointer)
        Dialog_close(d);
}

;;CONSTRUCTOR
Dialog Dialog_3(string title, f32 width, f32 height)
{
    DialogData *data = (DialogData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(DialogData));
    if (!data)
        return Dialog_zero();

    memset(data, 0, sizeof(DialogData));
    Dialog d = Dialog_zero();
    d.id = TYPE_BYTE_ARRAY;
    d.pointer = data;
    f32 w = (width > 0.0f) ? width : DIALOG_DEFAULT_WIDTH;
    f32 h = (height > 0.0f) ? height : DIALOG_DEFAULT_HEIGHT;
    string useTitle = title ? title : "Dialog";

    if (!Frame_initInPlace(Dialog_frame(d), useTitle, (i32) w, (i32) h)) {
        MemoryArena_free(Darling_arena(), d.pointer);
        return Dialog_zero();
    }

    Dialog_setMode(d, DIALOG_MODE_WINDOW);
    Dialog_setModal(d, true);
    Dialog_setWidthField(d, w);
    Dialog_setHeightField(d, h);
    Dialog_setTitle(d, useTitle);
    Frame_setChildClosedHook(Dialog_frame(d), dialogOnNativeWindowClosed, d.pointer);
    return d;
}

;;CONSTRUCTOR
Dialog Dialog_0()
{
    return Dialog_3("Dialog", DIALOG_DEFAULT_WIDTH, DIALOG_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Dialog_destroy(Dialog *d)
{
    if (!d)
        return;
    Dialog _h = *d;
    if (!_h.pointer)
        return;

    if (Dialog_isOpen(*d))
        Dialog_close(*d);

    Frame f = Dialog_frame(*d);
    Panel content = Dialog_contentField(*d);
    if (content.pointer)
        (discard) (Frame_remove)(f, content);

    Frame_deinitInPlace(f);
    (discard) Object_free(*d);
}

bool Dialog_show(Dialog d, Frame parent)
{
    if (!d.pointer || !parent.pointer)
        return false;

    if (Dialog_isOpen(d))
        return true;

    Frame child = Dialog_frame(d);
    f32 w = Dialog_widthField(d);
    f32 h = Dialog_heightField(d);
    Frame_setTitle(child, Dialog_title(d));
    Frame_setSize(child, (i32) w, (i32) h);

    Panel content = Dialog_contentField(d);
    if (content.pointer) {
        Panel_setFillParent(content, true);
        (discard) (Frame_add)(child, content);
    }

    Frame_setChildClosedHook(child, dialogOnNativeWindowClosed, d.pointer);
    if (!Frame_openChildWindow(child, parent, Dialog_isModal(d))) {
        if (content.pointer)
            (discard) (Frame_remove)(child, content);
        return false;
    }

    Dialog_setParentFrameField(d, parent);
    Dialog_setOpenField(d, true);
    return true;
}

fn Dialog_close(Dialog d)
{
    if (!d.pointer || !Dialog_isOpen(d) || Dialog_isClosingField(d))
        return;

    Dialog_setClosingField(d, true);
    Frame parent = Dialog_parentFrameField(d);
    Frame child = Dialog_frame(d);

    Frame_closeChildWindow(child, parent);

    Panel content = Dialog_contentField(d);
    if (content.pointer)
        (discard) (Frame_remove)(child, content);

    Dialog_setParentFrameField(d, Frame_zero());
    Dialog_setOpenField(d, false);
    Dialog_setClosingField(d, false);

    DialogCloseFn cb = Dialog_onCloseField(d);
    if (cb)
        cb(d, Dialog_userdataField(d));
}

bool Frame_addDialog(Frame frame, Dialog dialog)
{
    if (!frame.pointer || !dialog.pointer)
        return false;

    return Dialog_show(dialog, frame);
}

bool Frame_removeDialog(Frame frame, Dialog dialog)
{
    if (!frame.pointer || !dialog.pointer)
        return false;

    if (Dialog_parentFrameField(dialog).pointer != frame.pointer)
        return false;

    Dialog_close(dialog);
    return true;
}
