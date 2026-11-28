#ifndef DARLING_INPUT_KNOB_INTERNAL_H
#define DARLING_INPUT_KNOB_INTERNAL_H

/**
 * darling/input/knob_internal.h -- internal storage layout for Knob
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "input/knob.h"
#include "panel/panel_element.h"

/**
 * Knob storage inheriting Panel at offset 0.
 *
 * Panel base              - embedded circular dial ring Panel
 * Panel *pip              - owned rotating indicator pip Panel
 * Label *valueLabel       - owned centered numeric value readout Label
 * f32 minVal              - minimum dial range bound
 * f32 maxVal              - maximum dial range bound
 * f32 currentVal          - current clamped value
 * KnobChangeFn onChangeCb - optional value change callback
 * any onChangeUd          - caller context forwarded to onChangeCb
 */
struct Knob {
    ContentPanel base;
    Panel *pip;
    Label *valueLabel;
    f32 minVal;
    f32 maxVal;
    f32 currentVal;
    KnobChangeFn onChangeCb;
    any onChangeUd;
};

#endif
