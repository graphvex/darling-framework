#ifndef DARLING_DIALOG_COLOR_DIALOG_INTERNAL_H
#define DARLING_DIALOG_COLOR_DIALOG_INTERNAL_H

/**
 * darling/dialog/color_dialog_internal.h -- internal storage layout for
 * ColorDialog composition.
 */

#include "vex.h"
#include "dialog/color_dialog.h"
#include "panel/flex_panel.h"
#include "button/button.h"

/**
 * Internal storage for ColorDialog.
 *
 * Dialog *dialog               - owned base Dialog (340 x 390)
 * FlexPanel *root              - owned vertical layout content container
 * ColorPicker *picker          - owned HSVA ColorPicker widget
 * FlexPanel *buttonRow         - owned Cancel/Apply action row
 * Button *cancelButton         - owned Cancel action Button
 * Button *applyButton          - owned Apply action Button
 * u32 acceptedRGBA             - last applied/configured RGBA8 color
 * ColorDialogApplyFn onApply   - optional apply callback
 * any applyUserdata            - caller context for onApply
 * ColorDialogCancelFn onCancel - optional cancel callback
 * any cancelUserdata           - caller context for onCancel
 */
struct ColorDialog {
    Dialog *dialog;
    FlexPanel *root;
    ColorPicker *picker;
    FlexPanel *buttonRow;
    Button *cancelButton;
    Button *applyButton;
    u32 acceptedRGBA;
    ColorDialogApplyFn onApply;
    any applyUserdata;
    ColorDialogCancelFn onCancel;
    any cancelUserdata;
};

#endif
