#ifndef DARLING_KIT_SEPARATOR_H
#define DARLING_KIT_SEPARATOR_H

/**
 * darling/kit/separator.h -- horizontal or vertical hairline Separator divider
 * inheriting Panel at offset 0 and respecting Theme_color(THEME_COLOR_BORDER).
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Separator")

typedef struct Separator Separator;

Separator *Separator_0();
Separator *Separator_2(bool vertical, f32 length);
#define Separator(...) CONSTRUCTOR_DISPATCH(Separator, __VA_ARGS__)
fn Separator_destroy(Separator *sep);

Panel *Separator_panel(const Separator *sep);
fn Separator_setVertical(Separator *sep, bool vertical);
bool Separator_isVertical(const Separator *sep);
fn Separator_setLength(Separator *sep, f32 length);
fn Separator_setThickness(Separator *sep, f32 thickness);
fn Separator_setColor(Separator *sep, u32 rgba);

#endif
