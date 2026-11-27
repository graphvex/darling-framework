#ifndef DARLING_KIT_PILL_H
#define DARLING_KIT_PILL_H

/**
 * darling/kit/pill.h -- compact rounded capsule Pill widget inheriting Panel
 * at offset 0 with explicit fill and text RGBA8 colors.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Pill")

typedef struct Pill Pill;

Pill *Pill_0();
Pill *Pill_1(string text);
Pill *Pill_3(string text, u32 fillRGBA, u32 textRGBA);
#define Pill(...) CONSTRUCTOR_DISPATCH(Pill, __VA_ARGS__)
fn Pill_destroy(Pill *pill);

Panel *Pill_panel(const Pill *pill);
fn Pill_setText(Pill *pill, string text);
string Pill_text(const Pill *pill);
fn Pill_setColors(Pill *pill, u32 fillRGBA, u32 textRGBA);

#endif
