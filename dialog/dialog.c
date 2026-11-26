#include "vex.h"
#include "dialog/dialog_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Dialog
 * ============================================================================
 * Dual-mode dialog presenter owned by darling/dialog. Supports both an in-frame
 * draggable floating card mounted on Frame_overlay(parent) and an external OS
 * child Frame glued via Window_attachChild with optional modal key blocking.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Dialog (dialog/dialog.c)
 * ============================================================================
 * Manages lifecycle, title chrome, modality, and close notifications for a
 * single dialog presentation over a borrowed content Panel.
 *
 * --FIELDS-------------------------------
 * private  DialogMode mode        in-frame overlay or external child window
 * private  bool modal             blocks parent input when true
 * private  bool open              true while currently shown
 * private  bool closing           re-entrancy guard during close
 * private  f32 width              dialog width in logical pixels
 * private  f32 height             dialog height in logical pixels
 * private  utf8 title[]           NUL-terminated title text
 * private  Panel *content         borrows Panel, 1:1, detached on close
 * private  Frame *parentFrame     borrows Frame, 1:1 while open
 * private  Panel *card            owns Panel, 1:1 in-frame card
 * private  Panel *titleBar        owns Panel, 1:1 draggable title chrome
 * private  Label *titleLabel      owns Label, 1:1 title text
 * private  Button *closeButton    owns Button, 1:1 close X button
 * private  Panel *bodySlot        owns Panel, 1:1 content host
 * private  Frame *childFrame      owns Frame, 1:1 external window
 * private  DialogCloseFn onClose  optional close callback
 * private  any userdata           caller context for onClose
 *
 * --CONSTRUCTORS-------------------------
 * public   Dialog_0()             default 420x240 in-frame dialog
 * public   Dialog_3(title, w, h)  titled, sized dialog
 *
 * --FUNCTIONS----------------------------
 * public   Dialog_destroy         closes if open and frees Dialog storage
 * public   Dialog_show            opens in-frame card or external child Frame
 * public   Dialog_close           tears down active presentation and fires hook
 * private  dialogCopyText         bounded UTF-8 string copy helper
 * private  dialogOnTitleDrag      moves in-frame card during title-bar drag
 * private  dialogOnCloseButton    closes dialog when X button is clicked
 * private  dialogOnOverlayDismiss closes dialog when OverlayRoot dismisses it
 * private  dialogShowInFrame      mounts floating card onto OverlayRoot
 * private  dialogShowWindow       mounts external child Frame on parent
 *
 * --GETTERS------------------------------
 * public   Dialog_mode            returns current DialogMode
 * public   Dialog_isModal         returns modal flag
 * public   Dialog_title           returns title string
 * public   Dialog_isOpen          returns true if currently open
 * public   Dialog_panel           returns in-frame card Panel (or nullptr)
 * public   Dialog_childFrame      returns external child Frame (or nullptr)
 *
 * --SETTERS------------------------------
 * public   Dialog_setMode         sets presentation mode
 * public   Dialog_setModal        sets modal flag
 * public   Dialog_setTitle        updates title text
 * public   Dialog_setContentRaw   binds borrowed content Panel
 * public   Dialog_onClose         registers close callback and userdata
 * ============================================================================
 */

;;GETTER
DialogMode Dialog_mode(const Dialog *d)
{
    if (!d)
        return DIALOG_MODE_IN_FRAME;

    return (*d).mode;
}

;;SETTER
fn Dialog_setMode(Dialog *d, DialogMode mode)
{
    if (!d)
        return;

    (*d).mode = mode;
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

;;SETTER
fn Dialog_setContentRaw(Dialog *d, Panel *content)
{
    if (!d)
        return;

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
Panel *Dialog_panel(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).card;
}

;;SETTER
static fn Dialog_setCardField(Dialog *d, Panel *card)
{
    if (d)
        (*d).card = card;
}

;;GETTER
static Panel *Dialog_titleBarField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).titleBar;
}

;;SETTER
static fn Dialog_setTitleBarField(Dialog *d, Panel *titleBar)
{
    if (d)
        (*d).titleBar = titleBar;
}

;;GETTER
static Label *Dialog_titleLabelField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).titleLabel;
}

;;SETTER
static fn Dialog_setTitleLabelField(Dialog *d, Label *titleLabel)
{
    if (d)
        (*d).titleLabel = titleLabel;
}

;;GETTER
static Button *Dialog_closeButtonField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).closeButton;
}

;;SETTER
static fn Dialog_setCloseButtonField(Dialog *d, Button *closeButton)
{
    if (d)
        (*d).closeButton = closeButton;
}

;;GETTER
static Panel *Dialog_bodySlotField(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).bodySlot;
}

;;SETTER
static fn Dialog_setBodySlotField(Dialog *d, Panel *bodySlot)
{
    if (d)
        (*d).bodySlot = bodySlot;
}

;;GETTER
Frame *Dialog_childFrame(const Dialog *d)
{
    if (!d)
        return nullptr;

    return (*d).childFrame;
}

;;SETTER
static fn Dialog_setChildFrameField(Dialog *d, Frame *childFrame)
{
    if (d)
        (*d).childFrame = childFrame;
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
    string current = Dialog_title(d);
    Label *lbl = Dialog_titleLabelField(d);
    if (lbl)
        Label_setText(lbl, current);

    Frame *cf = Dialog_childFrame(d);
    if (cf)
        Frame_setTitle(cf, current);
}

static fn dialogOnTitleDrag(Panel *panel, f32 dx, f32 dy, any userdata)
{
    (discard) panel;
    Dialog *d = (Dialog*) userdata;
    if (!d)
        return;

    Panel *card = Dialog_panel(d);
    if (!card)
        return;

    f32 nx = Panel_locationX(card) + dx;
    f32 ny = Panel_locationY(card) + dy;
    Panel_setLocation(card, nx, ny);
}

static fn dialogOnCloseButton(Button *button, any userdata)
{
    (discard) button;
    Dialog *d = (Dialog*) userdata;
    if (!d)
        return;

    Dialog_close(d);
}

static fn dialogOnOverlayDismiss(OverlayRoot *root, Panel *content, any userdata)
{
    (discard) root;
    (discard) content;
    Dialog *d = (Dialog*) userdata;
    if (!d)
        return;

    Dialog_close(d);
}

static fn dialogCleanupInFrameCard(Dialog *d)
{
    if (!d)
        return;

    Panel *bodySlot = Dialog_bodySlotField(d);
    Panel *content = Dialog_contentField(d);
    if (bodySlot && content)
        Panel_remove(bodySlot, content);

    Panel *titleBar = Dialog_titleBarField(d);
    Button *closeBtn = Dialog_closeButtonField(d);
    if (titleBar && closeBtn) {
        Panel_remove(titleBar, Button_panel(closeBtn));
        Button_destroy(closeBtn);
    }

    Panel *card = Dialog_panel(d);
    if (card)
        Panel_destroy(card);

    Dialog_setCloseButtonField(d, nullptr);
    Dialog_setTitleLabelField(d, nullptr);
    Dialog_setTitleBarField(d, nullptr);
    Dialog_setBodySlotField(d, nullptr);
    Dialog_setCardField(d, nullptr);
}

static bool dialogShowInFrame(Dialog *d, Frame *parent)
{
    OverlayRoot *ov = Frame_overlay(parent);
    if (!ov)
        return false;

    f32 w = Dialog_widthField(d);
    f32 h = Dialog_heightField(d);
    if (w <= 0.0f)
        w = DIALOG_DEFAULT_WIDTH;
    if (h <= 0.0f)
        h = DIALOG_DEFAULT_HEIGHT;

    Panel *card = Panel(w, h);
    if (!card)
        return false;

    Rect rootRect = Frame_root(parent);
    f32 cx = (rootRect.width > w) ? (rootRect.width - w) * 0.5f : 0.0f;
    f32 cy = (rootRect.height > h) ? (rootRect.height - h) * 0.5f : 0.0f;
    Panel_setLocation(card, cx, cy);
    Panel_setBackground(card, 0x1E222AFFu);
    Panel_setBorder(card, 0x3A4252FFu, 1.5f);
    Panel_setRadius(card, 10.0f);
    Panel_setShadow(card, 0.0f, 8.0f, 24.0f, 0x00000099u);
    Panel_setClipsChildren(card, true);

    Panel *titleBar = Panel(w, DIALOG_TITLEBAR_HEIGHT);
    if (!titleBar) {
        Panel_destroy(card);
        return false;
    }
    Panel_setLocation(titleBar, 0.0f, 0.0f);
    Panel_setBackground(titleBar, 0x272C36FFu);
    Panel_onDrag(titleBar, dialogOnTitleDrag, d);

    Label *titleLbl = Label(Dialog_title(d), 0xF1F5F9FFu);
    if (titleLbl) {
        Label_setFontSize(titleLbl, 14.0f);
        Label_setOffset(titleLbl, 14.0f, 10.0f);
        Panel_addLabel(titleBar, titleLbl);
    }

    Button *closeBtn = Button("X", 28.0f, 24.0f);
    if (closeBtn) {
        f32 bx = (w > 36.0f) ? (w - 36.0f) : 4.0f;
        Panel_setLocation(Button_panel(closeBtn), bx, 7.0f);
        Button_setColors(closeBtn, 0x333A48FFu, 0xDC2626FFu, 0x991B1BFFu);
        Button_setTextColor(closeBtn, 0xF8FAFCFFu);
        Button_onClick(closeBtn, dialogOnCloseButton, d);
        Panel_add(titleBar, Button_panel(closeBtn));
    }

    f32 bodyH = (h > DIALOG_TITLEBAR_HEIGHT) ? (h - DIALOG_TITLEBAR_HEIGHT) : 0.0f;
    Panel *bodySlot = Panel(w, bodyH);
    if (!bodySlot) {
        if (closeBtn) {
            Panel_remove(titleBar, Button_panel(closeBtn));
            Button_destroy(closeBtn);
        }
        Panel_destroy(titleBar);
        Panel_destroy(card);
        return false;
    }
    Panel_setLocation(bodySlot, 0.0f, DIALOG_TITLEBAR_HEIGHT);
    Panel_setClipsChildren(bodySlot, true);

    Panel *content = Dialog_contentField(d);
    if (content)
        Panel_add(bodySlot, content);

    Panel_add(card, titleBar);
    Panel_add(card, bodySlot);

    Dialog_setCardField(d, card);
    Dialog_setTitleBarField(d, titleBar);
    Dialog_setTitleLabelField(d, titleLbl);
    Dialog_setCloseButtonField(d, closeBtn);
    Dialog_setBodySlotField(d, bodySlot);
    Dialog_setParentFrameField(d, parent);
    Dialog_setOpenField(d, true);

    bool modal = Dialog_isModal(d);
    u32 scrimRGBA = modal ? 0x00000088u : 0u;
    if (!OverlayRoot_pushRaw(ov, card, modal, !modal, scrimRGBA, dialogOnOverlayDismiss, d)) {
        Dialog_setOpenField(d, false);
        Dialog_setParentFrameField(d, nullptr);
        dialogCleanupInFrameCard(d);
        return false;
    }

    return true;
}

static bool dialogShowWindow(Dialog *d, Frame *parent)
{
    f32 w = Dialog_widthField(d);
    f32 h = Dialog_heightField(d);
    if (w <= 0.0f)
        w = DIALOG_DEFAULT_WIDTH;
    if (h <= 0.0f)
        h = DIALOG_DEFAULT_HEIGHT;

    Window *pWin = Frame_window(parent);
    Frame *child = nullptr;
    if (!pWin)
        child = Frame_headless((i32) w, (i32) h);
    else
        child = Frame(Dialog_title(d), (i32) w, (i32) h);

    if (!child)
        return false;

    Frame_setTitle(child, Dialog_title(d));
    Panel *content = Dialog_contentField(d);
    if (content)
        Frame_setContentPanel(child, content);

    Frame_registerChildFrame(parent, child);

    Window *cWin = Frame_window(child);
    if (pWin && cWin) {
        Window_attachChild(pWin, cWin);
        if (Dialog_isModal(d))
            Window_setKeyEnabled(pWin, false);
    }

    Dialog_setChildFrameField(d, child);
    Dialog_setParentFrameField(d, parent);
    Dialog_setOpenField(d, true);

    return true;
}

;;CONSTRUCTOR
Dialog *Dialog_3(string title, f32 width, f32 height)
{
    Dialog *d = (Dialog*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Dialog));
    if (!d)
        return nullptr;

    memset(d, 0, sizeof(Dialog));
    Dialog_setMode(d, DIALOG_MODE_IN_FRAME);
    Dialog_setModal(d, true);
    Dialog_setWidthField(d, (width > 0.0f) ? width : DIALOG_DEFAULT_WIDTH);
    Dialog_setHeightField(d, (height > 0.0f) ? height : DIALOG_DEFAULT_HEIGHT);
    Dialog_setTitle(d, title ? title : "Dialog");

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

    MemoryArena_free(Darling_arena(), d);
}

bool Dialog_show(Dialog *d, Frame *parent)
{
    if (!d || !parent)
        return false;

    if (Dialog_isOpen(d))
        return true;

    if (Dialog_mode(d) == DIALOG_MODE_WINDOW)
        return dialogShowWindow(d, parent);

    return dialogShowInFrame(d, parent);
}

fn Dialog_close(Dialog *d)
{
    if (!d || !Dialog_isOpen(d) || Dialog_isClosingField(d))
        return;

    Dialog_setClosingField(d, true);
    Frame *parent = Dialog_parentFrameField(d);

    if (Dialog_mode(d) == DIALOG_MODE_IN_FRAME) {
        if (parent) {
            OverlayRoot *ov = Frame_overlay(parent);
            Panel *card = Dialog_panel(d);
            if (ov && card)
                OverlayRoot_removeRaw(ov, card);
        }
        dialogCleanupInFrameCard(d);
    } else {
        Frame *child = Dialog_childFrame(d);
        if (parent && child) {
            Window *pWin = Frame_window(parent);
            Window *cWin = Frame_window(child);
            if (pWin && cWin) {
                if (Dialog_isModal(d))
                    Window_setKeyEnabled(pWin, true);
                Window_detachChild(pWin, cWin);
            }
            Frame_unregisterChildFrame(parent, child);
        }
        if (child) {
            if (Dialog_contentField(d))
                Frame_removePanels(child);
            Frame_destroy(child);
        }
        Dialog_setChildFrameField(d, nullptr);
    }

    Dialog_setParentFrameField(d, nullptr);
    Dialog_setOpenField(d, false);
    Dialog_setClosingField(d, false);

    DialogCloseFn cb = Dialog_onCloseField(d);
    if (cb)
        cb(d, Dialog_userdataField(d));
}
