#ifndef DARLING_INPUT_KNOB_H
#define DARLING_INPUT_KNOB_H

/**
 * darling/input/knob.h -- rotary dial Knob widget inheriting Panel at offset 0
 * with cosf/sinf indicator pip, vertical drag, scroll adjustment, and numeric
 * value readout Label.
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

;;CLASSNAME("Knob")

typedef struct Knob Knob;
typedef fn (*KnobChangeFn)(Knob *knob, f32 value, any userdata);

Knob *Knob_0();
Knob *Knob_1(f32 size);
#define Knob(...) CONSTRUCTOR_DISPATCH(Knob, __VA_ARGS__)

fn Knob_destroy(Knob *knob);

Panel *Knob_panel(const Knob *knob);
Panel *Knob_pip(const Knob *knob);
Label *Knob_valueLabel(const Knob *knob);

fn Knob_setRange(Knob *knob, f32 minVal, f32 maxVal);
fn Knob_setValue(Knob *knob, f32 val);
f32 Knob_value(const Knob *knob);
f32 Knob_min(const Knob *knob);
f32 Knob_max(const Knob *knob);

fn Knob_onChange(Knob *knob, KnobChangeFn callback, any userdata);

#endif
