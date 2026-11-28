#ifndef DARLING_INPUT_NUMBER_INPUT_INTERNAL_H
#define DARLING_INPUT_NUMBER_INPUT_INTERNAL_H

/**
 * darling/input/number_input_internal.h -- internal storage layout for
 * NumberInput inheriting Panel at offset 0.
 */

#include "vex.h"
#include "input/number_input.h"
#include "panel/panel_element.h"
#include "button/button.h"

#define NUMBER_INPUT_DISPLAY_CAP 64u

/**
 * NumberInput storage inheriting Panel at offset 0.
 *
 * Panel base                      - embedded host Panel at offset 0
 * Button *decBtn                  - owned '-' decrement Button
 * Button *incBtn                  - owned '+' increment Button
 * Label *valueLabel               - owned centered formatted numeric Label
 * f32 minVal                      - sanitized minimum range bound
 * f32 maxVal                      - sanitized maximum range bound
 * f32 step                        - sanitized step increment (> 0)
 * f32 currentVal                  - clamped finite numeric value
 * u32 decimals                    - fractional display precision in 0..6
 * utf8 displayBuf[]               - NUL-terminated formatted number string
 * NumberInputChangeFn onChangeCb  - value change callback
 * any onChangeUd                  - change callback userdata
 */
struct NumberInput {
    ContentPanel base;
    Button *decBtn;
    Button *incBtn;
    Label *valueLabel;
    f32 minVal;
    f32 maxVal;
    f32 step;
    f32 currentVal;
    u32 decimals;
    utf8 displayBuf[NUMBER_INPUT_DISPLAY_CAP];
    NumberInputChangeFn onChangeCb;
    any onChangeUd;
};

#endif
