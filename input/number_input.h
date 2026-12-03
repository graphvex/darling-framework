#ifndef DARLING_INPUT_NUMBER_INPUT_H
#define DARLING_INPUT_NUMBER_INPUT_H

/**
 * darling/input/number_input.h -- numeric stepper NumberInput widget inheriting
 * Panel at offset 0 with decrement/increment buttons, formatted readout, and
 * poison-safe clamping.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("NumberInput")



typedef fn (*NumberInputChangeFn)(NumberInput ni, f32 value, any userdata);

NumberInput NumberInput_0();
NumberInput NumberInput_2(f32 width, f32 height);
#define NumberInput(...) CONSTRUCTOR_DISPATCH(NumberInput, __VA_ARGS__)

fn NumberInput_destroy(NumberInput *ni);
Panel NumberInput_panel(NumberInput ni);

fn NumberInput_setRange(NumberInput ni, f32 minVal, f32 maxVal);
fn NumberInput_setStep(NumberInput ni, f32 step);
fn NumberInput_setPrecision(NumberInput ni, u32 decimals);
fn NumberInput_setValue(NumberInput ni, f32 val);
f32 NumberInput_value(NumberInput ni);
f32 NumberInput_min(NumberInput ni);
f32 NumberInput_max(NumberInput ni);
f32 NumberInput_step(NumberInput ni);
u32 NumberInput_precision(NumberInput ni);

fn NumberInput_onChange(NumberInput ni, NumberInputChangeFn cb, any userdata);

#endif
