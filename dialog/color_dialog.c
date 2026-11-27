/** darling/dialog/color_dialog.c -- ColorPicker dialog composition over Dialog. */

#include "vex.h"
#include "dialog/color_dialog_internal.h"
#include "dialog/dialog_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

#define COLOR_DIALOG_WIDTH   340.0f
#define COLOR_DIALOG_HEIGHT  390.0f

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ColorDialog
 * ============================================================================
 * Modal or floating color selection dialog owning a Dialog(340, 390), a
 * ColorPicker widget, and Cancel/Apply action buttons.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ColorDialog (dialog/color_dialog.c)
 * ============================================================================
 * Dialog composition presenting a ColorPicker with Cancel and Apply actions.
 *
 * --CONSTANTS----------------------------
 * private  COLOR_DIALOG_WIDTH        default dialog width (340.0)
 * private  COLOR_DIALOG_HEIGHT       default dialog height (390.0)
 *
 * --FIELDS-------------------------------
 * private  Dialog *dialog            owns Dialog, 1:1
 * private  FlexPanel *root           owns FlexPanel content root, 1:1
 * private  ColorPicker *picker       owns ColorPicker widget, 1:1
 * private  FlexPanel *buttonRow      owns FlexPanel action row, 1:1
 * private  Button *cancelButton      owns Cancel Button, 1:1
 * private  Button *applyButton       owns Apply Button, 1:1
 * private  u32 acceptedRGBA          last accepted/configured RGBA8 color
 * private  ColorDialogApplyFn onApply   apply callback
 * private  any applyUserdata         apply callback userdata
 * private  ColorDialogCancelFn onCancel cancel callback
 * private  any cancelUserdata        cancel callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ColorDialog(...)          0/1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ColorDialog_destroy       closes and frees ColorDialog + widgets
 * public   ColorDialog_show          shows Dialog on parent Frame
 * public   ColorDialog_close         closes Dialog
 *
 * --GETTERS------------------------------
 * public   ColorDialog_dialog        returns underlying Dialog *
 * public   ColorDialog_picker        returns embedded ColorPicker *
 * public   ColorDialog_color         returns active RGBA8 color
 *
 * --SETTERS------------------------------
 * public   ColorDialog_setColor      sets picker and accepted RGBA8 color
 * public   ColorDialog_setMode       forwards DialogMode to Dialog
 * public   ColorDialog_setModal      forwards modal flag to Dialog
 * public   ColorDialog_onApply       registers apply callback
 * public   ColorDialog_onCancel      registers cancel callback
 * ============================================================================
 */

;;GETTER
Dialog *ColorDialog_dialog(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).dialog;
}

;;GETTER
ColorPicker *ColorDialog_picker(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).picker;
}

;;GETTER
static FlexPanel *ColorDialog_rootField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).root;
}

;;GETTER
static FlexPanel *ColorDialog_buttonRowField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).buttonRow;
}

;;GETTER
static Button *ColorDialog_cancelBtnField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).cancelButton;
}

;;GETTER
static Button *ColorDialog_applyBtnField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).applyButton;
}

;;SETTER
static fn ColorDialog_setWidgetFields(ColorDialog *cd, Dialog *d, FlexPanel *root,
                                      ColorPicker *picker, FlexPanel *btnRow,
                                      Button *cancelBtn, Button *applyBtn)
{
    if (!cd)
        return;

    (*cd).dialog = d;
    (*cd).root = root;
    (*cd).picker = picker;
    (*cd).buttonRow = btnRow;
    (*cd).cancelButton = cancelBtn;
    (*cd).applyButton = applyBtn;
}

;;GETTER
static u32 ColorDialog_acceptedField(const ColorDialog *cd)
{
    if (!cd)
        return 0u;

    return (*cd).acceptedRGBA;
}

;;SETTER
static fn ColorDialog_setAcceptedField(ColorDialog *cd, u32 rgba)
{
    if (!cd)
        return;

    (*cd).acceptedRGBA = rgba;
}

;;GETTER
static ColorDialogApplyFn ColorDialog_onApplyField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).onApply;
}

;;GETTER
static any ColorDialog_applyUdField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).applyUserdata;
}

;;SETTER
fn ColorDialog_onApply(ColorDialog *cd, ColorDialogApplyFn callback, any userdata)
{
    if (!cd)
        return;

    (*cd).onApply = callback;
    (*cd).applyUserdata = userdata;
}

;;GETTER
static ColorDialogCancelFn ColorDialog_onCancelField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).onCancel;
}

;;GETTER
static any ColorDialog_cancelUdField(const ColorDialog *cd)
{
    if (!cd)
        return nullptr;

    return (*cd).cancelUserdata;
}

;;SETTER
fn ColorDialog_onCancel(ColorDialog *cd, ColorDialogCancelFn callback, any userdata)
{
    if (!cd)
        return;

    (*cd).onCancel = callback;
    (*cd).cancelUserdata = userdata;
}

static fn colorDialogOnApplyClick([[maybe_unused]] Button *btn, any userdata)
{
    ColorDialog *cd = (ColorDialog*) userdata;
    if (!cd)
        return;

    u32 chosen = ColorPicker_rgba(ColorDialog_picker(cd));
    ColorDialog_setAcceptedField(cd, chosen);

    ColorDialogApplyFn cb = ColorDialog_onApplyField(cd);
    any ud = ColorDialog_applyUdField(cd);
    ColorDialog_close(cd);
    if (cb)
        cb(cd, chosen, ud);
}

static fn colorDialogOnCancelClick([[maybe_unused]] Button *btn, any userdata)
{
    ColorDialog *cd = (ColorDialog*) userdata;
    if (!cd)
        return;

    ColorDialogCancelFn cb = ColorDialog_onCancelField(cd);
    any ud = ColorDialog_cancelUdField(cd);
    ColorDialog_close(cd);
    if (cb)
        cb(cd, ud);
}

static ColorDialog *ColorDialog_init(string title, u32 initialRGBA)
{
    ColorDialog *cd = (ColorDialog*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ColorDialog));
    if (!cd)
        return nullptr;

    memset(cd, 0, sizeof(ColorDialog));
    f32 bodyH = COLOR_DIALOG_HEIGHT - DIALOG_TITLEBAR_HEIGHT;
    Dialog *d = Dialog(title ? title : "Choose Color", COLOR_DIALOG_WIDTH, COLOR_DIALOG_HEIGHT);
    FlexPanel *root = FlexPanel(FLEX_COLUMN, COLOR_DIALOG_WIDTH, bodyH);
    ColorPicker *picker = ColorPicker(COLOR_DIALOG_WIDTH - 24.0f, 282.0f);
    FlexPanel *btnRow = FlexPanel(FLEX_ROW, COLOR_DIALOG_WIDTH - 24.0f, 34.0f);
    Button *cancelBtn = Button("Cancel", 96.0f, 32.0f);
    Button *applyBtn = Button("Apply", 96.0f, 32.0f);

    if (!d || !root || !picker || !btnRow || !cancelBtn || !applyBtn) {
        Button_destroy(applyBtn);
        Button_destroy(cancelBtn);
        FlexPanel_destroy(btnRow);
        ColorPicker_destroy(picker);
        FlexPanel_destroy(root);
        Dialog_destroy(d);
        MemoryArena_free(Darling_arena(), cd);
        return nullptr;
    }

    ColorPicker_setRGBA(picker, initialRGBA);
    FlexPanel_setPadding(root, 12.0f, 10.0f);
    FlexPanel_setGap(root, 10.0f);
    FlexPanel_setAlign(root, FLEX_STRETCH);

    FlexPanel_setGap(btnRow, 10.0f);
    FlexPanel_setAlign(btnRow, FLEX_CENTER);

    Button_setColors(cancelBtn, 0x334155FFu, 0x475569FFu, 0x1E293BFFu);
    Button_setTextColor(cancelBtn, 0xF8FAFCFFu);
    Button_onClick(cancelBtn, colorDialogOnCancelClick, cd);

    Button_setColors(applyBtn, 0x2563EBFFu, 0x3B82F6FFu, 0x1D4ED8FFu);
    Button_setTextColor(applyBtn, 0xFFFFFFFFu);
    Button_onClick(applyBtn, colorDialogOnApplyClick, cd);

    FlexPanel_add(btnRow, Button_panel(cancelBtn));
    FlexPanel_add(btnRow, Button_panel(applyBtn));
    FlexPanel_layout(btnRow);

    FlexPanel_add(root, ColorPicker_panel(picker));
    FlexPanel_add(root, btnRow);
    FlexPanel_layout(root);

    Dialog_setContent(d, root);
    ColorDialog_setWidgetFields(cd, d, root, picker, btnRow, cancelBtn, applyBtn);
    ColorDialog_setAcceptedField(cd, initialRGBA);
    return cd;
}

;;CONSTRUCTOR
ColorDialog *ColorDialog_0()
{
    return ColorDialog_init("Choose Color", 0x3B82F6FFu);
}

;;CONSTRUCTOR
ColorDialog *ColorDialog_1(string title)
{
    return ColorDialog_init(title, 0x3B82F6FFu);
}

;;CONSTRUCTOR
ColorDialog *ColorDialog_2(string title, u32 initialRGBA)
{
    return ColorDialog_init(title, initialRGBA);
}

;;DECONSTRUCT
fn ColorDialog_destroy(ColorDialog *cd)
{
    if (!cd)
        return;

    Dialog *d = ColorDialog_dialog(cd);
    if (d)
        Dialog_destroy(d);

    FlexPanel *btnRow = ColorDialog_buttonRowField(cd);
    Button *cancelBtn = ColorDialog_cancelBtnField(cd);
    Button *applyBtn = ColorDialog_applyBtnField(cd);
    if (btnRow && cancelBtn) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(cancelBtn));
        Button_destroy(cancelBtn);
    }
    if (btnRow && applyBtn) {
        Panel_remove(FlexPanel_panel(btnRow), Button_panel(applyBtn));
        Button_destroy(applyBtn);
    }

    FlexPanel *root = ColorDialog_rootField(cd);
    ColorPicker *picker = ColorDialog_picker(cd);
    if (root && picker) {
        Panel_remove(FlexPanel_panel(root), ColorPicker_panel(picker));
        ColorPicker_destroy(picker);
    }

    if (root)
        FlexPanel_destroy(root);

    MemoryArena_free(Darling_arena(), cd);
}

fn ColorDialog_setColor(ColorDialog *cd, u32 rgba)
{
    if (!cd)
        return;

    ColorDialog_setAcceptedField(cd, rgba);
    ColorPicker_setRGBA(ColorDialog_picker(cd), rgba);
}

u32 ColorDialog_color(const ColorDialog *cd)
{
    if (!cd)
        return 0u;

    ColorPicker *picker = ColorDialog_picker(cd);
    if (picker)
        return ColorPicker_rgba(picker);

    return ColorDialog_acceptedField(cd);
}

fn ColorDialog_setMode(ColorDialog *cd, DialogMode mode)
{
    Dialog_setMode(ColorDialog_dialog(cd), mode);
}

fn ColorDialog_setModal(ColorDialog *cd, bool modal)
{
    Dialog_setModal(ColorDialog_dialog(cd), modal);
}

bool ColorDialog_show(ColorDialog *cd, Frame *parent)
{
    return Dialog_show(ColorDialog_dialog(cd), parent);
}

fn ColorDialog_close(ColorDialog *cd)
{
    Dialog_close(ColorDialog_dialog(cd));
}
