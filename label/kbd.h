#ifndef DARLING_LABEL_KBD_H
#define DARLING_LABEL_KBD_H

/**
 * darling/label/kbd.h -- styled keyboard shortcut keycap pill Kbd widget
 * inheriting Panel at offset 0 with Menlo monospace typography and 3D bottom
 * keycap border depth.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Kbd")



Kbd Kbd_0();
Kbd Kbd_1(string keys);
#define Kbd(...) CONSTRUCTOR_DISPATCH(Kbd, __VA_ARGS__)
fn Kbd_destroy(Kbd *kbd);

Panel Kbd_panel(Kbd kbd);
fn Kbd_setKeys(Kbd kbd, string keys);
string Kbd_keys(Kbd kbd);

#endif
