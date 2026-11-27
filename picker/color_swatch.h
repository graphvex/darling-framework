#ifndef DARLING_PICKER_COLOR_SWATCH_H
#define DARLING_PICKER_COLOR_SWATCH_H

/**
 * darling/picker/color_swatch.h -- clickable ColorSwatch chip inheriting Panel
 * at offset 0 with checkerboard alpha hint, border, and selection ring.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("ColorSwatch")

typedef struct ColorSwatch ColorSwatch;
typedef fn (*ColorSwatchClickFn)(ColorSwatch *swatch, u32 rgba, any userdata);

ColorSwatch *ColorSwatch_0();
ColorSwatch *ColorSwatch_1(u32 rgba);
ColorSwatch *ColorSwatch_2(u32 rgba, f32 size);
#define ColorSwatch(...) CONSTRUCTOR_DISPATCH(ColorSwatch, __VA_ARGS__)

fn ColorSwatch_destroy(ColorSwatch *cs);

Panel *ColorSwatch_panel(const ColorSwatch *cs);

fn ColorSwatch_setColor(ColorSwatch *cs, u32 rgba);
u32 ColorSwatch_color(const ColorSwatch *cs);

fn ColorSwatch_setSelected(ColorSwatch *cs, bool selected);
bool ColorSwatch_isSelected(const ColorSwatch *cs);

fn ColorSwatch_onClick(ColorSwatch *cs, ColorSwatchClickFn callback, any userdata);

#endif
