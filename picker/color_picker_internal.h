#ifndef DARLING_PICKER_COLOR_PICKER_INTERNAL_H
#define DARLING_PICKER_COLOR_PICKER_INTERNAL_H

/**
 * darling/picker/color_picker_internal.h -- internal storage layout for
 * ColorPicker inheriting Panel at offset 0.
 */

#include "vex.h"
#include "picker/color_picker.h"
#include "panel/panel_element.h"

/**
 * Clickable preset swatch binding inside a ColorPicker.
 *
 * ColorPicker *owner - borrowed parent ColorPicker
 * ColorSwatch *swatch - owned preset ColorSwatch
 * u32 rgba           - preset RGBA8 color
 */
typedef struct ColorPickerPresetSlot {
    ColorPicker *owner;
    ColorSwatch *swatch;
    u32 rgba;
} ColorPickerPresetSlot;

/**
 * ColorPicker storage inheriting Panel at offset 0.
 *
 * Panel base                     - embedded container Panel
 * Panel *svArea                  - owned 2D Saturation/Value interactive Panel
 * Panel *svHueLayer              - owned horizontal white-to-hue gradient Panel
 * Panel *svValLayer              - owned vertical transparent-to-black Panel
 * Panel *svCursor                - owned circular SV selection cursor Panel
 * Panel *hueBar                  - owned horizontal hue spectrum bar Panel
 * Panel *hueLeft                 - owned 0..180 degree rainbow segment
 * Panel *hueRight                - owned 180..360 degree rainbow segment
 * Panel *hueThumb                - owned hue cursor thumb Panel
 * Panel *alphaBar                - owned horizontal alpha bar Panel
 * Panel *alphaGrad               - owned alpha gradient overlay Panel
 * Panel *alphaThumb              - owned alpha cursor thumb Panel
 * ColorSwatch *preview           - owned active color preview swatch
 * Label *hexLabel                - owned #RRGGBBAA readout Label
 * ColorPickerPresetSlot presets[] - owned preset swatch slots
 * f32 hue                        - HSV hue in [0.0, 360.0)
 * f32 sat                        - HSV saturation in [0.0, 1.0]
 * f32 val                        - HSV value in [0.0, 1.0]
 * f32 alpha                      - opacity in [0.0, 1.0]
 * u32 rgba                       - packed RGBA8 color
 * utf8 hexBuf[12]                - formatted "#RRGGBBAA" text buffer
 * f32 dragScreenX                - last drag screen X
 * f32 dragScreenY                - last drag screen Y
 * ColorPickerChangeFn onChangeCb - optional color change callback
 * any onChangeUd                 - caller context forwarded to onChangeCb
 */
struct ColorPicker {
    ContentPanel base;
    Panel *svArea;
    Panel *svHueLayer;
    Panel *svValLayer;
    Panel *svCursor;
    Panel *hueBar;
    Panel *hueLeft;
    Panel *hueRight;
    Panel *hueThumb;
    Panel *alphaBar;
    Panel *alphaGrad;
    Panel *alphaThumb;
    ColorSwatch *preview;
    Label *hexLabel;
    ColorPickerPresetSlot presets[COLOR_PICKER_PRESET_COUNT];
    f32 hue;
    f32 sat;
    f32 val;
    f32 alpha;
    u32 rgba;
    utf8 hexBuf[12];
    f32 dragScreenX;
    f32 dragScreenY;
    ColorPickerChangeFn onChangeCb;
    any onChangeUd;
};

#endif
