#include "vex.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: OptionDialog
 * ============================================================================
 * Multi-choice option dialog composition owning a Dialog, prompt Label, and
 * up to OPTION_DIALOG_MAX_OPTIONS (6) clickable option Buttons.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: OptionDialog (dialog/option_dialog.c)
 * ============================================================================
 * Presents a prompt and a list of up to 6 selectable action buttons.
 *
 * --FIELDS-------------------------------
 * private  Dialog *dialog               owns Dialog, 1:1
 * private  FlexPanel *root              owns FlexPanel, 1:1 content root
 * private  Label *messageLabel          owns Label, 1:1 prompt display
 * private  FlexPanel *optionsCol        owns FlexPanel, 1:1 button column
 * private  OptionDialogSlot slots[]     up to 6 option button slots
 * private  u32 optionCount              active option count (0..6)
 * private  i32 selectedIndex            selected option index (-1 if none)
 * private  utf8 message[]               NUL-terminated message text
 * private  OptionDialogSelectFn onSelect optional selection callback
 * private  any selectUserdata           caller context for onSelect
 *
 * --CONSTRUCTORS-------------------------
 * public   OptionDialog_2(title, msg)   option dialog with prompt message
 *
 * --FUNCTIONS----------------------------
 * public   OptionDialog_destroy         closes and frees OptionDialog + widgets
 * public   OptionDialog_addOption       appends an option button (max 6)
 * public   OptionDialog_show            shows underlying Dialog on parent Frame
 * public   OptionDialog_close           closes underlying Dialog
 * private  optionCopyText               bounded UTF-8 string copy helper
 * private  optionOnSlotClick            records index, closes, fires onSelect
 *
 * --GETTERS------------------------------
 * public   OptionDialog_dialog          returns underlying Dialog *
 * public   OptionDialog_selectedIndex   returns selected index (-1 if none)
 *
 * --SETTERS------------------------------
 * public   OptionDialog_setMode         forwards DialogMode to Dialog
 * public   OptionDialog_setModal        forwards modal flag to Dialog
 * public   OptionDialog_onSelect        registers selection callback
 * ============================================================================
 */

;;GETTER
Dialog *OptionDialog_dialog(const OptionDialog *o)
{
    if (!o)
        return nullptr;

    return (*o).dialog;
}

;;SETTER
static fn OptionDialog_setDialogField(OptionDialog *o, Dialog *dialog)
{
    if (o)
        (*o).dialog = dialog;
}

;;GETTER
static FlexPanel *OptionDialog_rootField(const OptionDialog *o)
{
    if (!o)
        return nullptr;

    return (*o).root;
}

;;SETTER
static fn OptionDialog_setRootField(OptionDialog *o, FlexPanel *root)
{
    if (o)
        (*o).root = root;
}

;;GETTER
static string OptionDialog_messageField(const OptionDialog *o)
{
    if (!o)
        return "";

    return (*o).message;
}

;;SETTER
static fn OptionDialog_setMessageField(OptionDialog *o, string message)
{
    if (!o)
        return;

    if (!message) {
        (*o).message[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < DIALOG_MESSAGE_CAP && message[i] != '\0') {
        (*o).message[i] = message[i];
        i++;
    }
    (*o).message[i] = '\0';
}

;;SETTER
static fn OptionDialog_setMessageLabelField(OptionDialog *o, Label *label)
{
    if (o)
        (*o).messageLabel = label;
}

;;GETTER
static FlexPanel *OptionDialog_optionsColField(const OptionDialog *o)
{
    if (!o)
        return nullptr;

    return (*o).optionsCol;
}

;;SETTER
static fn OptionDialog_setOptionsColField(OptionDialog *o, FlexPanel *col)
{
    if (o)
        (*o).optionsCol = col;
}

;;GETTER
static u32 OptionDialog_optionCountField(const OptionDialog *o)
{
    if (!o)
        return 0u;

    return (*o).optionCount;
}

;;SETTER
static fn OptionDialog_setOptionCountField(OptionDialog *o, u32 count)
{
    if (o)
        (*o).optionCount = count;
}

;;GETTER
i32 OptionDialog_selectedIndex(const OptionDialog *o)
{
    if (!o)
        return -1;

    return (*o).selectedIndex;
}

;;SETTER
static fn OptionDialog_setSelectedIndexField(OptionDialog *o, i32 index)
{
    if (o)
        (*o).selectedIndex = index;
}

;;GETTER
static OptionDialogSelectFn OptionDialog_onSelectField(const OptionDialog *o)
{
    if (!o)
        return nullptr;

    return (*o).onSelect;
}

;;GETTER
static any OptionDialog_selectUserdataField(const OptionDialog *o)
{
    if (!o)
        return nullptr;

    return (*o).selectUserdata;
}

;;SETTER
fn OptionDialog_onSelect(OptionDialog *o, OptionDialogSelectFn cb, any userdata)
{
    if (!o)
        return;

    (*o).onSelect = cb;
    (*o).selectUserdata = userdata;
}

;;GETTER
static OptionDialogSlot *OptionDialog_slotPtr(OptionDialog *o, u32 index)
{
    if (!o || index >= OPTION_DIALOG_MAX_OPTIONS)
        return nullptr;

    return &(*o).slots[index];
}

;;GETTER
static OptionDialog *OptionSlot_owner(const OptionDialogSlot *slot)
{
    if (!slot)
        return nullptr;

    return (*slot).owner;
}

;;GETTER
static i32 OptionSlot_index(const OptionDialogSlot *slot)
{
    if (!slot)
        return -1;

    return (*slot).index;
}

;;GETTER
static Button *OptionSlot_button(const OptionDialogSlot *slot)
{
    if (!slot)
        return nullptr;

    return (*slot).button;
}

;;SETTER
static fn OptionSlot_init(OptionDialogSlot *slot, OptionDialog *owner, Button *btn, i32 index, string label)
{
    if (!slot)
        return;

    (*slot).owner = owner;
    (*slot).button = btn;
    (*slot).index = index;
    string src = label ? label : "Option";
    bytes i = 0u;
    while (i + 1u < DIALOG_BTN_LABEL_CAP && src[i] != '\0') {
        (*slot).label[i] = src[i];
        i++;
    }
    (*slot).label[i] = '\0';
}

static fn optionOnSlotClick(Button *button, any userdata)
{
    (discard) button;
    OptionDialogSlot *slot = (OptionDialogSlot*) userdata;
    if (!slot)
        return;

    OptionDialog *o = OptionSlot_owner(slot);
    if (!o)
        return;

    i32 idx = OptionSlot_index(slot);
    OptionDialog_setSelectedIndexField(o, idx);

    OptionDialogSelectFn cb = OptionDialog_onSelectField(o);
    any ud = OptionDialog_selectUserdataField(o);
    OptionDialog_close(o);
    if (cb)
        cb(o, idx, ud);
}

;;CONSTRUCTOR
OptionDialog *OptionDialog_2(string title, string message)
{
    OptionDialog *o = (OptionDialog*) MemoryArena_alloc(Darling_arena(), 0, sizeof(OptionDialog));
    if (!o)
        return nullptr;

    memset(o, 0, sizeof(OptionDialog));
    OptionDialog_setSelectedIndexField(o, -1);
    OptionDialog_setMessageField(o, message ? message : "");

    Dialog *d = Dialog(title ? title : "Choose Option", 420.0f, 340.0f);
    FlexPanel *root = FlexPanel(FLEX_COLUMN, 420.0f, 302.0f);
    if (!d || !root) {
        if (root)
            FlexPanel_destroy(root);
        if (d)
            Dialog_destroy(d);
        MemoryArena_free(Darling_arena(), o);
        return nullptr;
    }

    FlexPanel_setPadding(root, 18.0f, 16.0f);
    FlexPanel_setGap(root, 12.0f);
    FlexPanel_setAlign(root, FLEX_STRETCH);

    Label *msgLbl = Label(OptionDialog_messageField(o), 0xCBD5E1FFu);
    if (msgLbl) {
        Label_setFontSize(msgLbl, 14.0f);
        Label_setMaxWidth(msgLbl, 384.0f);
        Label_setWrap(msgLbl, LABEL_WRAP_WORD);
        Panel_addLabel(FlexPanel_panel(root), msgLbl);
    }

    FlexPanel *col = FlexPanel(FLEX_COLUMN, 384.0f, 220.0f);
    if (col) {
        FlexPanel_setGap(col, 8.0f);
        FlexPanel_setAlign(col, FLEX_STRETCH);
        FlexPanel_add(root, col);
    }

    FlexPanel_layout(root);
    Dialog_setContent(d, root);

    OptionDialog_setDialogField(o, d);
    OptionDialog_setRootField(o, root);
    OptionDialog_setMessageLabelField(o, msgLbl);
    OptionDialog_setOptionsColField(o, col);

    return o;
}

;;DECONSTRUCT
fn OptionDialog_destroy(OptionDialog *o)
{
    if (!o)
        return;

    Dialog *d = OptionDialog_dialog(o);
    if (d)
        Dialog_destroy(d);

    FlexPanel *col = OptionDialog_optionsColField(o);
    u32 count = OptionDialog_optionCountField(o);
    for (u32 i = 0u; i < count; i++) {
        OptionDialogSlot *slot = OptionDialog_slotPtr(o, i);
        Button *btn = OptionSlot_button(slot);
        if (col && btn) {
            Panel_remove(FlexPanel_panel(col), Button_panel(btn));
            Button_destroy(btn);
        }
    }

    FlexPanel *root = OptionDialog_rootField(o);
    if (root)
        FlexPanel_destroy(root);

    MemoryArena_free(Darling_arena(), o);
}

bool OptionDialog_addOption(OptionDialog *o, string label)
{
    if (!o)
        return false;

    u32 count = OptionDialog_optionCountField(o);
    if (count >= OPTION_DIALOG_MAX_OPTIONS)
        return false;

    FlexPanel *col = OptionDialog_optionsColField(o);
    if (!col)
        return false;

    OptionDialogSlot *slot = OptionDialog_slotPtr(o, count);
    if (!slot)
        return false;

    Button *btn = Button(label ? label : "Option", 384.0f, 32.0f);
    if (!btn)
        return false;

    OptionSlot_init(slot, o, btn, (i32) count, label);
    Button_setColors(btn, 0x2D3544FFu, 0x3B475CFFu, 0x1E2530FFu);
    Button_setTextColor(btn, 0xF1F5F9FFu);
    Button_onClick(btn, optionOnSlotClick, slot);

    FlexPanel_add(col, Button_panel(btn));
    FlexPanel_layout(col);
    FlexPanel_layout(OptionDialog_rootField(o));

    OptionDialog_setOptionCountField(o, count + 1u);

    return true;
}

fn OptionDialog_setMode(OptionDialog *o, DialogMode mode)
{
    Dialog_setMode(OptionDialog_dialog(o), mode);
}

fn OptionDialog_setModal(OptionDialog *o, bool modal)
{
    Dialog_setModal(OptionDialog_dialog(o), modal);
}

bool OptionDialog_show(OptionDialog *o, Frame *parent)
{
    return Dialog_show(OptionDialog_dialog(o), parent);
}

fn OptionDialog_close(OptionDialog *o)
{
    Dialog_close(OptionDialog_dialog(o));
}
