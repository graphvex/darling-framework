#include "vex.h"
#include "pages/dialogs/dialogs_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DialogsPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing In-Frame Modal, In-Frame
 * Non-Modal, External OS Window Modal Dialogs, AlertDialog, OptionDialog,
 * and InputDialog with live status readout.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: DialogsPage (test/pages/dialogs/dialogs_page.c)
 * ============================================================================
 * Scrollable column hosting launch buttons for six dialog variants and a live
 * status readout.
 *
 * --CONSTRUCTORS-------------------------
 * public   DialogsPage_3(...)       builds the Dialogs exhibit
 *
 * --FUNCTIONS----------------------------
 * public   DialogsPage_destroy(...) frees owned dialogs, page, and unmounted root
 * public   DialogsPage_panel(...)   returns root Panel
 * public   DialogsPage_bindFrame(...) stores host Frame for dialog presentation
 * private  dlgSetStatus(...)        updates status readout label
 *
 * --GETTERS------------------------------
 * private  dlgGetRoot(...)          borrows root Panel
 * private  dlgGetFrame(...)         borrows host Frame
 * private  dlgGetInModal(...)       borrows in-frame modal Dialog
 * private  dlgGetInNonModal(...)    borrows in-frame non-modal Dialog
 * private  dlgGetWinModal(...)      borrows external window modal Dialog
 * private  dlgGetAlert(...)         borrows AlertDialog
 * private  dlgGetOption(...)        borrows OptionDialog
 * private  dlgGetInput(...)         borrows InputDialog
 * private  dlgGetReadout(...)       borrows readout Label
 * private  dlgGetBuf(...)           borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  dlgSetRoot(...)          stores root Panel
 * private  dlgSetFlow(...)          stores flow FlexPanel
 * private  dlgSetFrame(...)         stores host Frame
 * private  dlgSetInModal(...)       stores in-frame modal Dialog
 * private  dlgSetInNonModal(...)    stores in-frame non-modal Dialog
 * private  dlgSetWinModal(...)      stores external window modal Dialog
 * private  dlgSetAlert(...)         stores AlertDialog
 * private  dlgSetOption(...)        stores OptionDialog
 * private  dlgSetInput(...)         stores InputDialog
 * private  dlgSetReadout(...)       stores readout Label
 * ============================================================================
 */

;;GETTER
static Panel *dlgGetRoot(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).root;
}

;;SETTER
static fn dlgSetRoot(DialogsPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn dlgSetFlow(DialogsPage *p, FlexPanel *flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static Frame *dlgGetFrame(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).frame;
}

;;SETTER
static fn dlgSetFrame(DialogsPage *p, Frame *frame)
{
    if (p)
        (*p).frame = frame;
}

;;GETTER
static Dialog *dlgGetInModal(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).inFrameModal;
}

;;SETTER
static fn dlgSetInModal(DialogsPage *p, Dialog *d)
{
    if (p)
        (*p).inFrameModal = d;
}

;;GETTER
static Dialog *dlgGetInNonModal(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).inFrameNonModal;
}

;;SETTER
static fn dlgSetInNonModal(DialogsPage *p, Dialog *d)
{
    if (p)
        (*p).inFrameNonModal = d;
}

;;GETTER
static Dialog *dlgGetWinModal(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).windowModal;
}

;;SETTER
static fn dlgSetWinModal(DialogsPage *p, Dialog *d)
{
    if (p)
        (*p).windowModal = d;
}

;;GETTER
static ColorPicker *dlgGetColorPicker(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).colorPicker;
}

;;SETTER
static fn dlgSetColorPicker(DialogsPage *p, ColorPicker *cp)
{
    if (p)
        (*p).colorPicker = cp;
}

;;GETTER
static AlertDialog *dlgGetAlert(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).alertDlg;
}

;;SETTER
static fn dlgSetAlert(DialogsPage *p, AlertDialog *a)
{
    if (p)
        (*p).alertDlg = a;
}

;;GETTER
static OptionDialog *dlgGetOption(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).optionDlg;
}

;;SETTER
static fn dlgSetOption(DialogsPage *p, OptionDialog *o)
{
    if (p)
        (*p).optionDlg = o;
}

;;GETTER
static InputDialog *dlgGetInput(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).inputDlg;
}

;;SETTER
static fn dlgSetInput(DialogsPage *p, InputDialog *i)
{
    if (p)
        (*p).inputDlg = i;
}

;;GETTER
static Label *dlgGetReadout(const DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readout;
}

;;SETTER
static fn dlgSetReadout(DialogsPage *p, Label *label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static utf8 *dlgGetBuf(DialogsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn dlgSetStatus(DialogsPage *p, string msg)
{
    if (!p)
        return;

    Label *ro = dlgGetReadout(p);
    utf8 *buf = dlgGetBuf(p);
    if (ro && buf) {
        snprintf(buf, 160u, "%s", msg ? msg : "");
        Label_setText(ro, buf);
    }
}

static fn onDlgClosed([[maybe_unused]] Dialog *d, any ud)
{
    dlgSetStatus((DialogsPage*) ud, "Dialog closed");
}

static fn onAlertConfirm([[maybe_unused]] AlertDialog *a, any ud)
{
    dlgSetStatus((DialogsPage*) ud, "AlertDialog: Confirmed");
}

static fn onAlertCancel([[maybe_unused]] AlertDialog *a, any ud)
{
    dlgSetStatus((DialogsPage*) ud, "AlertDialog: Cancelled");
}

static fn onOptionSelected([[maybe_unused]] OptionDialog *o, i32 index, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Label *ro = dlgGetReadout(p);
    utf8 *buf = dlgGetBuf(p);
    if (ro && buf) {
        snprintf(buf, 160u, "OptionDialog: Selected option #%d", index);
        Label_setText(ro, buf);
    }
}

static fn onInputSubmitted([[maybe_unused]] InputDialog *i, string value, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Label *ro = dlgGetReadout(p);
    utf8 *buf = dlgGetBuf(p);
    if (ro && buf) {
        snprintf(buf, 160u, "InputDialog submitted: '%s'", value ? value : "");
        Label_setText(ro, buf);
    }
}

static fn onInputCancelled([[maybe_unused]] InputDialog *i, any ud)
{
    dlgSetStatus((DialogsPage*) ud, "InputDialog: Cancelled");
}

static fn onOpenInModal([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    Dialog *d = dlgGetInModal(p);
    if (d && Frame_add(f, d))
        dlgSetStatus(p, "Opened Native OS Modal Dialog via Frame_add");
}

static fn onOpenInNonModal([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    Dialog *d = dlgGetInNonModal(p);
    if (d && Frame_add(f, d))
        dlgSetStatus(p, "Opened Native OS Non-Modal Dialog via Frame_add");
}

static fn onOpenWinModal([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    Dialog *d = dlgGetWinModal(p);
    if (d && Frame_add(f, d))
        dlgSetStatus(p, "Opened Native OS Color Picker Dialog via Frame_add");
}

static fn onOpenAlert([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    AlertDialog *a = dlgGetAlert(p);
    if (a && AlertDialog_show(a, f))
        dlgSetStatus(p, "Opened AlertDialog");
}

static fn onOpenOption([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    OptionDialog *o = dlgGetOption(p);
    if (o && OptionDialog_show(o, f))
        dlgSetStatus(p, "Opened OptionDialog");
}

static fn onOpenInput([[maybe_unused]] Button *b, any ud)
{
    DialogsPage *p = (DialogsPage*) ud;
    Frame *f = dlgGetFrame(p);
    if (!f) {
        dlgSetStatus(p, "Frame not bound yet");
        return;
    }

    InputDialog *i = dlgGetInput(p);
    if (i && InputDialog_show(i, f))
        dlgSetStatus(p, "Opened InputDialog");
}

static Button *makeDlgBtn(string label, ButtonClickFn cb, any ud)
{
    Button *b = Button(label, 280.0f, 44.0f);
    if (!b)
        return nullptr;

    Button_setFont(b, "Helvetica Neue", 16.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static Panel *makeDlgBody(string line1, string line2)
{
    Panel *body = Panel(340.0f, 110.0f);
    if (!body)
        return nullptr;

    Panel_setBackground(body, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Label *l1 = Label(line1, ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *l2 = Label(line2, ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (l1) {
        Label_setFont(l1, "Helvetica Neue", 16.0f, true);
        Label_setOffset(l1, 16.0f, 18.0f);
        Panel_addLabel(body, l1);
    }
    if (l2) {
        Label_setFont(l2, "Helvetica Neue", 14.0f, false);
        Label_setOffset(l2, 16.0f, 48.0f);
        Panel_addLabel(body, l2);
    }
    return body;
}

;;CONSTRUCTOR
DialogsPage *DialogsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    DialogsPage *page = (DialogsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(DialogsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(DialogsPage));

    f32 pageH = height > 760.0f ? height : 760.0f;
    Panel *root = Panel(width, pageH);
    FlexPanel *flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root || !flow) {
        Panel_destroy(root);
        FlexPanel_destroy(flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_dialogs");
    dlgSetRoot(page, root);
    dlgSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel *hdr = Panel(innerW, 68.0f);
    if (hdr) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label *t = Label("Dialogs -- Native OS Child Frames (Frame_add)",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label *s = Label("Every Dialog inherits Frame and opens as a real OS child NSWindow -- zero fake titlebar panels",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel *roBar = Panel(innerW, 48.0f);
    if (roBar) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label *ro = Label("Click any button below to open a native OS child Dialog window",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 14.0f);
            Panel_addLabel(roBar, ro);
            dlgSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Dialog *dInModal = Dialog("Modal OS Dialog", 380.0f, 160.0f);
    if (dInModal) {
        Dialog_setModal(dInModal, true);
        Dialog_setContent(dInModal, makeDlgBody("Native OS Modal Window", "Blocks parent Frame input until closed."));
        Dialog_onClose(dInModal, onDlgClosed, page);
        dlgSetInModal(page, dInModal);
    }

    Dialog *dInNonModal = Dialog("Non-Modal OS Dialog", 380.0f, 160.0f);
    if (dInNonModal) {
        Dialog_setModal(dInNonModal, false);
        Dialog_setContent(dInNonModal, makeDlgBody("Native OS Utility Window", "Parent Frame remains interactive."));
        Dialog_onClose(dInNonModal, onDlgClosed, page);
        dlgSetInNonModal(page, dInNonModal);
    }

    Dialog *dWinModal = Dialog("Color Picker", 300.0f, 250.0f);
    if (dWinModal) {
        Dialog_setModal(dWinModal, false);
        ColorPicker *picker = ColorPicker(300.0f, 250.0f);
        if (picker) {
            Dialog_setContent(dWinModal, picker);
            dlgSetColorPicker(page, picker);
        }
        Dialog_onClose(dWinModal, onDlgClosed, page);
        dlgSetWinModal(page, dWinModal);
    }

    AlertDialog *alert = AlertDialog("Confirm Action", "Apply workspace configuration changes?", "Apply");
    if (alert) {
        AlertDialog_setModal(alert, true);
        AlertDialog_onConfirm(alert, onAlertConfirm, page);
        AlertDialog_onCancel(alert, onAlertCancel, page);
        dlgSetAlert(page, alert);
    }

    OptionDialog *opt = OptionDialog("Select Build Profile", "Choose target optimization profile:");
    if (opt) {
        OptionDialog_setModal(opt, true);
        OptionDialog_addOption(opt, "Debug (Sanitizers)");
        OptionDialog_addOption(opt, "ReleaseFast (-O2)");
        OptionDialog_addOption(opt, "Headless Verification");
        OptionDialog_onSelect(opt, onOptionSelected, page);
        dlgSetOption(page, opt);
    }

    InputDialog *inp = InputDialog("Rename Module", "Enter new module identifier:", "darling_widget");
    if (inp) {
        InputDialog_setModal(inp, true);
        InputDialog_onSubmit(inp, onInputSubmitted, page);
        InputDialog_onCancel(inp, onInputCancelled, page);
        dlgSetInput(page, inp);
    }

    Panel *gridCard = Panel(innerW, 280.0f);
    if (gridCard) {
        Panel_setRadius(gridCard, 6.0f);
        Panel_setBackground(gridCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(gridCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        FlexPanel *row1 = FlexPanel(FLEX_ROW, innerW - 36.0f, 52.0f);
        if (row1) {
            Panel_setLocation(row1, 18.0f, 28.0f);
            Panel_setBackground(row1, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row1, 16.0f);
            Button *b0 = makeDlgBtn("Modal OS Window Dialog", onOpenInModal, page);
            Button *b1 = makeDlgBtn("Non-Modal OS Dialog", onOpenInNonModal, page);
            Button *b2 = makeDlgBtn("Color Picker Dialog", onOpenWinModal, page);
            if (b0)
                FlexPanel_add(row1, b0);
            if (b1)
                FlexPanel_add(row1, b1);
            if (b2)
                FlexPanel_add(row1, b2);
            Panel_add(gridCard, row1);
        }

        FlexPanel *row2 = FlexPanel(FLEX_ROW, innerW - 36.0f, 52.0f);
        if (row2) {
            Panel_setLocation(row2, 18.0f, 110.0f);
            Panel_setBackground(row2, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row2, 16.0f);
            Button *b3 = makeDlgBtn("AlertDialog", onOpenAlert, page);
            Button *b4 = makeDlgBtn("OptionDialog", onOpenOption, page);
            Button *b5 = makeDlgBtn("InputDialog", onOpenInput, page);
            if (b3)
                FlexPanel_add(row2, b3);
            if (b4)
                FlexPanel_add(row2, b4);
            if (b5)
                FlexPanel_add(row2, b5);
            Panel_add(gridCard, row2);
        }

        FlexPanel_add(flow, gridCard);
    }

    return page;
}

;;DECONSTRUCT
fn DialogsPage_destroy(DialogsPage *page)
{
    if (!page)
        return;

    Dialog_destroy(dlgGetInModal(page));
    Dialog_destroy(dlgGetInNonModal(page));
    Dialog_destroy(dlgGetWinModal(page));
    ColorPicker_destroy(dlgGetColorPicker(page));
    AlertDialog_destroy(dlgGetAlert(page));
    OptionDialog_destroy(dlgGetOption(page));
    InputDialog_destroy(dlgGetInput(page));

    Panel *root = dlgGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);

    MemoryArena_free(Darling_arena(), page);
}

Panel *DialogsPage_panel(const DialogsPage *page)
{
    return dlgGetRoot(page);
}

fn DialogsPage_bindFrame(DialogsPage *page, Frame *frame)
{
    if (page)
        dlgSetFrame(page, frame);
}
