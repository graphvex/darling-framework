#ifndef DARLING_PICKER_COLOR_PICKER_H
#define DARLING_PICKER_COLOR_PICKER_H

/**
 * darling/picker/color_picker.h -- interactive HSVA ColorPicker widget
 * inheriting Panel at offset 0 with 2D gradient SV square, hue spectrum bar,
 * alpha bar, #RRGGBBAA hex readout, and preset ColorSwatch row.
 */

#include "vex.h"
#include "panel/panel.h"
#include "picker/color_swatch.h"
#include "label/label.h"

#define COLOR_PICKER_PRESET_COUNT 8u

;;CLASSNAME("ColorPicker")

typedef struct ColorPicker ColorPicker;
typedef fn (*ColorPickerChangeFn)(ColorPicker *picker, u32 rgba, any userdata);

ColorPicker *ColorPicker_0();
ColorPicker *ColorPicker_2(f32 width, f32 height);
#define ColorPicker(...) CONSTRUCTOR_DISPATCH(ColorPicker, __VA_ARGS__)

fn ColorPicker_destroy(ColorPicker *cp);

Panel *ColorPicker_panel(const ColorPicker *cp);

fn ColorPicker_setRGBA(ColorPicker *cp, u32 rgba);
u32 ColorPicker_rgba(const ColorPicker *cp);

fn ColorPicker_setHSVA(ColorPicker *cp, f32 hue, f32 sat, f32 val, f32 alpha);
f32 ColorPicker_hue(const ColorPicker *cp);
f32 ColorPicker_saturation(const ColorPicker *cp);
f32 ColorPicker_value(const ColorPicker *cp);
f32 ColorPicker_alpha(const ColorPicker *cp);

string ColorPicker_hex(const ColorPicker *cp);
ColorSwatch *ColorPicker_preview(const ColorPicker *cp);
ColorSwatch *ColorPicker_preset(const ColorPicker *cp, u32 index);

fn ColorPicker_onChange(ColorPicker *cp, ColorPickerChangeFn callback, any userdata);

#endif
