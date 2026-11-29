#ifndef DARLING_DIALOG_DIALOG_H
#define DARLING_DIALOG_DIALOG_H

/**
 * darling/dialog/dialog.h -- In-frame overlay card and external child Frame dialog.
 */

#include "vex.h"
#include "frame/frame.h"
#include "panel/panel.h"

;;CLASSNAME("DialogMode")

/**
 * Presentation mode for a Dialog.
 *
 * DIALOG_MODE_WINDOW   - native OS child Frame/NSWindow attached via Window_attachChild (default)
 * DIALOG_MODE_IN_FRAME - compatibility alias mapped to native OS child Frame/NSWindow
 */
typedef enum DialogMode {
    DIALOG_MODE_WINDOW   = 0,
    DIALOG_MODE_IN_FRAME = 1
} DialogMode;

;;CLASSNAME("Dialog")
;;INHERITS(Frame)

typedef struct Dialog Dialog;
typedef fn (*DialogCloseFn)(Dialog *dialog, any userdata);

Dialog *Dialog_0();
Dialog *Dialog_3(string title, f32 width, f32 height);
#define Dialog(...) CONSTRUCTOR_DISPATCH(Dialog, __VA_ARGS__)
fn Dialog_destroy(Dialog *d);

Frame *Dialog_frame(const Dialog *d);
fn Dialog_setMode(Dialog *d, DialogMode mode);
DialogMode Dialog_mode(const Dialog *d);

fn Dialog_setModal(Dialog *d, bool modal);
bool Dialog_isModal(const Dialog *d);

fn Dialog_setTitle(Dialog *d, string title);
string Dialog_title(const Dialog *d);

fn Dialog_setContentRaw(Dialog *d, Panel *content);
#define Dialog_setContent(d, contentLike) \
    Dialog_setContentRaw((d), Panel_as(contentLike))

bool Dialog_show(Dialog *d, Frame *parent);
fn Dialog_close(Dialog *d);
bool Dialog_isOpen(const Dialog *d);

fn Dialog_onClose(Dialog *d, DialogCloseFn cb, any userdata);

Panel *Dialog_panel(const Dialog *d);
Frame *Dialog_childFrame(const Dialog *d);

#endif
