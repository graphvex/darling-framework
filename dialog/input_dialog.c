#include "vex.h"
#include "re/type/re_type.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: InputDialog ============================================================================
 * Text input prompt dialog composition owning a Dialog, prompt Label, value
 * display box, quick-fill preset chips, and Submit/Cancel action buttons.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: InputDialog (dialog/input_dialog.c)
 * ============================================================================
 * Presents a text prompt with editable/preset value display and Submit/Cancel.
 *
 * --FIELDS-------------------------------
 * private  Dialog dialog               owns Dialog, 1:1
 * private  FlexPanel root              owns FlexPanel, 1:1 content root
 * private  Label promptLabel           owns Label, 1:1 prompt text
 * private  Panel valueBox              owns Panel, 1:1 input value frame
 * private  Label valueLabel            owns Label, 1:1 current value text
 * private  FlexPanel presetRow         owns FlexPanel, 1:1 quick-fill chip bar
 * private  InputDialogPreset presets[]  3 quick-fill preset chips
 * private  FlexPanel buttonRow         owns FlexPanel, 1:1 Submit/Cancel bar
 * private  Button cancelButton         owns Button, 1:1 cancel action
 * private  Button submitButton         owns Button, 1:1 submit action
 * private  utf8 prompt[]                NUL-terminated prompt text
 * private  utf8 value[]                 NUL-terminated current value
 * private  InputDialogSubmitFn onSubmit optional submit callback
 * private  any submitUserdata           caller context for onSubmit
 * private  InputDialogCancelFn onCancel optional cancel callback
 * private  any cancelUserdata           caller context for onCancel
 *
 * --CONSTRUCTORS-------------------------
 * public   InputDialog_3(t, p, def)     input dialog with title, prompt, default
 *
 * --FUNCTIONS----------------------------
 * public   InputDialog_destroy          closes and frees InputDialog + widgets
 * public   InputDialog_show             shows underlying Dialog on parent Frame public   InputDialog_close            closes underlying Dialog private  inputCopyText                bounded UTF-8 string copy helper
 * private  inputOnPresetClick           fills value from preset chip
 * private  inputOnSubmitClick           closes dialog and fires onSubmit
 * private  inputOnCancelClick           closes dialog and fires onCancel
 *
 * --GETTERS------------------------------
 * public   InputDialog_dialog           returns underlying Dialog * public   InputDialog_value            returns current value string
 *
 * --SETTERS------------------------------
 * public   InputDialog_setMode          forwards DialogMode to Dialog public   InputDialog_setModal         forwards modal flag to Dialog public   InputDialog_setValue         updates current value and label
 * public   InputDialog_onSubmit         registers submit callback
 * public   InputDialog_onCancel         registers cancel callback
 * ============================================================================
 */

;;GETTER
Dialog InputDialog_dialog(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return Dialog_zero();

    return (*d).dialog;
}

;;SETTER
static fn InputDialog_setDialogField(InputDialog i, Dialog dialog)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).dialog = dialog;
}

;;GETTER
static FlexPanel InputDialog_rootField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).root;
}

;;SETTER
static fn InputDialog_setRootField(InputDialog i, FlexPanel root)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).root = root;
}

;;GETTER
static string InputDialog_promptField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).prompt;
}

;;SETTER
static fn InputDialog_setPromptField(InputDialog i, string prompt)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return;

    if (!prompt) {
        (*d).prompt[0] = '\0';
        return;
    }

    bytes idx = 0u;
    while (idx + 1u < DIALOG_MESSAGE_CAP && prompt[idx] != '\0') {
        (*d).prompt[idx] = prompt[idx];
        idx++;
    }
    (*d).prompt[idx] = '\0';
}

;;SETTER
static fn InputDialog_setPromptLabelField(InputDialog i, Label label)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).promptLabel = label;
}

;;SETTER
static fn InputDialog_setValueBoxField(InputDialog i, Panel box)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).valueBox = box;
}

;;GETTER
static Label InputDialog_valueLabelField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).valueLabel;
}

;;SETTER
static fn InputDialog_setValueLabelField(InputDialog i, Label label)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).valueLabel = label;
}

;;GETTER
static FlexPanel InputDialog_presetRowField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).presetRow;
}

;;SETTER
static fn InputDialog_setPresetRowField(InputDialog i, FlexPanel row)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).presetRow = row;
}

;;GETTER
static FlexPanel InputDialog_buttonRowField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).buttonRow;
}

;;SETTER
static fn InputDialog_setButtonRowField(InputDialog i, FlexPanel row)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).buttonRow = row;
}

;;GETTER
static Button InputDialog_cancelButtonField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).cancelButton;
}

;;SETTER
static fn InputDialog_setCancelButtonField(InputDialog i, Button btn)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).cancelButton = btn;
}

;;GETTER
static Button InputDialog_submitButtonField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).submitButton;
}

;;SETTER
static fn InputDialog_setSubmitButtonField(InputDialog i, Button btn)
{
    InputDialogData *d = i.pointer;
    if (d && d != FREED)
        (*d).submitButton = btn;
}

;;GETTER
string InputDialog_value(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).value;
}

;;SETTER
static fn InputDialog_setValueField(InputDialog i, string value)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return;

    if (!value) {
        (*d).value[0] = '\0';
        return;
    }

    bytes idx = 0u;
    while (idx + 1u < DIALOG_INPUT_CAP && value[idx] != '\0') {
        (*d).value[idx] = value[idx];
        idx++;
    }
    (*d).value[idx] = '\0';
}

fn InputDialog_setValue(InputDialog i, string value)
{
    if (!i.pointer)
        return;

    InputDialog_setValueField(i, value ? value : "");
    Label lbl = InputDialog_valueLabelField(i);
    if (lbl.pointer)
        Label_setText(lbl, InputDialog_value(i));
}

;;GETTER
static InputDialogSubmitFn InputDialog_onSubmitField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSubmit;
}

;;GETTER
static any InputDialog_submitUserdataField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).submitUserdata;
}

;;SETTER
fn InputDialog_onSubmit(InputDialog i, InputDialogSubmitFn cb, any userdata)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSubmit = cb;
    (*d).submitUserdata = userdata;
}

;;GETTER
static InputDialogCancelFn InputDialog_onCancelField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onCancel;
}

;;GETTER
static any InputDialog_cancelUserdataField(InputDialog i)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).cancelUserdata;
}

;;SETTER
fn InputDialog_onCancel(InputDialog i, InputDialogCancelFn cb, any userdata)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED)
        return;

    (*d).onCancel = cb;
    (*d).cancelUserdata = userdata;
}

;;GETTER
static InputDialogPreset *InputDialog_presetPtr(InputDialog i, u32 index)
{
    InputDialogData *d = i.pointer;
    if (!d || d == FREED || index >= 3u)
        return nullptr;

    return &(*d).presets[index];
}

;;GETTER
static InputDialog InputPreset_owner(const InputDialogPreset *preset)
{
    if (!preset)
        return InputDialog_zero();

    return (*preset).owner;
}

;;GETTER
static string InputPreset_text(const InputDialogPreset *preset)
{
    if (!preset)
        return "";

    return (*preset).text;
}

;;GETTER
static Button InputPreset_button(const InputDialogPreset *preset)
{
    if (!preset)
        return Button_zero();

    return (*preset).button;
}

;;SETTER
static fn InputPreset_init(InputDialogPreset *preset, InputDialog owner, Button btn, string text)
{
    if (!preset)
        return;

    (*preset).owner = owner;
    (*preset).button = btn;
    string src = text ? text : "";
    bytes idx = 0u;
    while (idx + 1u < DIALOG_INPUT_CAP && src[idx] != '\0') {
        (*preset).text[idx] = src[idx];
        idx++;
    }
    (*preset).text[idx] = '\0';
}

static fn inputOnPresetClick(Button button, any userdata)
{
    (discard) button;
    InputDialogPreset *preset = (InputDialogPreset*) userdata;
    if (!preset)
        return;

    InputDialog i = InputPreset_owner(preset);
    if (!i.pointer)
        return;

    InputDialog_setValue(i, InputPreset_text(preset));
}

static fn inputOnSubmitClick(Button button, any userdata)
{
    (discard) button;
    InputDialog i = InputDialog_zero();
    i.id = TYPE_BYTE_ARRAY;
    i.pointer = (InputDialogData*) userdata;
    if (!i.pointer)
        return;

    InputDialogSubmitFn cb = InputDialog_onSubmitField(i);
    any ud = InputDialog_submitUserdataField(i);
    string val = InputDialog_value(i);
    InputDialog_close(i);
    if (cb)
        cb(i, val, ud);
}

static fn inputOnCancelClick(Button button, any userdata)
{
    (discard) button;
    InputDialog i = InputDialog_zero();
    i.id = TYPE_BYTE_ARRAY;
    i.pointer = (InputDialogData*) userdata;
    if (!i.pointer)
        return;

    InputDialogCancelFn cb = InputDialog_onCancelField(i);
    any ud = InputDialog_cancelUserdataField(i);
    InputDialog_close(i);
    if (cb)
        cb(i, ud);
}

;;CONSTRUCTOR
InputDialog InputDialog_3(string title, string prompt, string defaultValue)
{
    InputDialogData *allocData = (InputDialogData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(InputDialogData));
    if (!allocData)
    {
        return InputDialog_zero();
    }
    memset(allocData, 0, sizeof(InputDialogData));
    InputDialog i = InputDialog_zero();
    i.id = TYPE_BYTE_ARRAY;
    i.pointer = allocData;
    InputDialog_setPromptField(i, prompt ? prompt : "Enter value:");
    InputDialog_setValueField(i, defaultValue ? defaultValue : "");

    Dialog d = Dialog(title ? title : "Input", 440.0f, 250.0f);
    FlexPanel root = FlexPanel(FLEX_COLUMN, 440.0f, 212.0f);
    if (!d.pointer || !root.pointer) {
        if (root.pointer)
            FlexPanel_destroy(&root);
        if (d.pointer)
            Dialog_destroy(&d);
        MemoryArena_free(Darling_arena(), i.pointer);
        return InputDialog_zero();
    }

    FlexPanel_setPadding(root, 18.0f, 14.0f);
    FlexPanel_setGap(root, 10.0f);
    FlexPanel_setAlign(root, FLEX_STRETCH);

    Label promptLbl = Label(InputDialog_promptField(i), 0xCBD5E1FFu);
    if (promptLbl.pointer) {
        Label_setFontSize(promptLbl, 14.0f);
        Label_setMaxWidth(promptLbl, 404.0f);
        Label_setWrap(promptLbl, LABEL_WRAP_WORD);
        Panel_addLabel(FlexPanel_panel(root), promptLbl);
    }

    Panel valueBox = Panel(404.0f, 34.0f);
    Label valueLbl = Label(InputDialog_value(i), 0xF8FAFCFFu);
    if (valueBox.pointer) {
        Panel_setBackground(valueBox, 0x11151CFFu);
        Panel_setBorder(valueBox, 0x475569FFu, 1.0f);
        Panel_setRadius(valueBox, 6.0f);
        if (valueLbl.pointer) {
            Label_setFontSize(valueLbl, 14.0f);
            Label_setOffset(valueLbl, 10.0f, 8.0f);
            Panel_addLabel(valueBox, valueLbl);
        }
        FlexPanel_add(root, valueBox);
    }

    string presetLabels[3];
    presetLabels[0] = (defaultValue && defaultValue[0] != '\0') ? defaultValue : "Alpha";
    presetLabels[1] = "Beta";
    presetLabels[2] = "Release";

    FlexPanel presetRow = FlexPanel(FLEX_ROW, 404.0f, 28.0f);
    if (presetRow.pointer) {
        FlexPanel_setGap(presetRow, 8.0f);
        FlexPanel_setAlign(presetRow, FLEX_CENTER);
        for (u32 idx = 0u; idx < 3u; idx++) {
            InputDialogPreset *preset = InputDialog_presetPtr(i, idx);
            Button chip = Button(presetLabels[idx], 96.0f, 26.0f);
            if (preset && chip.pointer) {
                InputPreset_init(preset, i, chip, presetLabels[idx]);
                Button_setFontSize(chip, 12.0f);
                Button_setColors(chip, 0x262D3BFFu, 0x364154FFu, 0x1B202BFFu);
                Button_setTextColor(chip, 0x94A3B8FFu);
                Button_onClick(chip, inputOnPresetClick, preset);
                FlexPanel_add(presetRow, Button_panel(chip));
            }
        }
        FlexPanel_layout(presetRow);
        FlexPanel_add(root, presetRow);
    }

    FlexPanel btnRow = FlexPanel(FLEX_ROW, 404.0f, 36.0f);
    Button cancelBtn = Button("Cancel", 104.0f, 34.0f);
    Button submitBtn = Button("Submit", 116.0f, 34.0f);
    if (btnRow.pointer) {
        FlexPanel_setGap(btnRow, 12.0f);
        FlexPanel_setAlign(btnRow, FLEX_CENTER);
        if (cancelBtn.pointer) {
            Button_setColors(cancelBtn, 0x334155FFu, 0x475569FFu, 0x1E293BFFu);
            Button_setTextColor(cancelBtn, 0xF8FAFCFFu);
            Button_onClick(cancelBtn, inputOnCancelClick, i.pointer);
            FlexPanel_add(btnRow, Button_panel(cancelBtn));
        }
        if (submitBtn.pointer) {
            Button_setColors(submitBtn, 0x2563EBFFu, 0x3B82F6FFu, 0x1D4ED8FFu);
            Button_setTextColor(submitBtn, 0xFFFFFFFFu);
            Button_onClick(submitBtn, inputOnSubmitClick, i.pointer);
            FlexPanel_add(btnRow, Button_panel(submitBtn));
        }
        FlexPanel_layout(btnRow);
        FlexPanel_add(root, btnRow);
    }

    FlexPanel_layout(root);
    Dialog_setContent(d, root);

    InputDialog_setDialogField(i, d);
    InputDialog_setRootField(i, root);
    InputDialog_setPromptLabelField(i, promptLbl);
    InputDialog_setValueBoxField(i, valueBox);
    InputDialog_setValueLabelField(i, valueLbl);
    InputDialog_setPresetRowField(i, presetRow);
    InputDialog_setButtonRowField(i, btnRow);
    InputDialog_setCancelButtonField(i, cancelBtn);
    InputDialog_setSubmitButtonField(i, submitBtn);

    return i;
}

;;DECONSTRUCT
fn InputDialog_destroy(InputDialog *i)
{
    if (!i)
        return;
    InputDialog _h = *i;
    if (!_h.pointer)
        return;

    Dialog d = InputDialog_dialog(*i);
    if (d.pointer)
        Dialog_destroy(&d);

    FlexPanel presetRow = InputDialog_presetRowField(*i);
    for (u32 idx = 0u; idx < 3u; idx++) {
        InputDialogPreset *preset = InputDialog_presetPtr(*i, idx);
        Button chip = InputPreset_button(preset);
        if (presetRow.pointer && chip.pointer) {
            Panel_remove(FlexPanel_panel(presetRow), Button_panel(chip));
            Button_destroy(&chip);
        }
    }

    FlexPanel btnRow = InputDialog_buttonRowField(*i);
    Button cancelBtn = InputDialog_cancelButtonField(*i);
    Button submitBtn = InputDialog_submitButtonField(*i);
    if (btnRow.pointer && cancelBtn.pointer) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(cancelBtn));
        Button_destroy(&cancelBtn);
    }
    if (btnRow.pointer && submitBtn.pointer) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(submitBtn));
        Button_destroy(&submitBtn);
    }

    FlexPanel root = InputDialog_rootField(*i);
    if (root.pointer)
        FlexPanel_destroy(&root);

    (discard) Object_free(*i);
}

fn InputDialog_setMode(InputDialog i, DialogMode mode)
{
    Dialog_setMode(InputDialog_dialog(i), mode);
}

fn InputDialog_setModal(InputDialog i, bool modal)
{
    Dialog_setModal(InputDialog_dialog(i), modal);
}

bool InputDialog_show(InputDialog i, Frame parent)
{
    return Dialog_show(InputDialog_dialog(i), parent);
}

fn InputDialog_close(InputDialog i)
{
    Dialog_close(InputDialog_dialog(i));
}
