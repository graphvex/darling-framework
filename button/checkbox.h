#ifndef DARLING_BUTTON_CHECKBOX_H
#define DARLING_BUTTON_CHECKBOX_H

/**
 * darling/button/checkbox.h -- tri-state Checkbox widget inheriting Panel at
 * offset 0 with rounded indicator box, check/dash mark, and caption Label.
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

;;CLASSNAME("CheckState")

/**
 * Tri-state value for a Checkbox control.
 *
 * CHECK_UNCHECKED     - unchecked (off) state
 * CHECK_CHECKED       - checked (on) state
 * CHECK_INDETERMINATE - mixed/partial dash state
 */
typedef enum CheckState {
    CHECK_UNCHECKED     = 0,
    CHECK_CHECKED       = 1,
    CHECK_INDETERMINATE = 2
} CheckState;

;;CLASSNAME("Checkbox")

typedef struct Checkbox Checkbox;
typedef fn (*CheckboxChangeFn)(Checkbox *checkbox, CheckState state, any userdata);

Checkbox *Checkbox_0();
Checkbox *Checkbox_1(string label);
Checkbox *Checkbox_3(string label, f32 width, f32 height);
#define Checkbox(...) CONSTRUCTOR_DISPATCH(Checkbox, __VA_ARGS__)

fn Checkbox_destroy(Checkbox *cb);

Panel *Checkbox_panel(const Checkbox *cb);
Panel *Checkbox_box(const Checkbox *cb);
Label *Checkbox_label(const Checkbox *cb);

fn Checkbox_setState(Checkbox *cb, CheckState state);
CheckState Checkbox_state(const Checkbox *cb);
fn Checkbox_setChecked(Checkbox *cb, bool checked);
bool Checkbox_isChecked(const Checkbox *cb);
fn Checkbox_toggle(Checkbox *cb);

fn Checkbox_setText(Checkbox *cb, string label);
fn Checkbox_setTextArgs(Checkbox *cb, const PrintArg *args, bytes count);
#define Checkbox_setText(cb, ...) \
    Checkbox_setTextArgs((cb), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
string Checkbox_text(const Checkbox *cb);

fn Checkbox_onChange(Checkbox *cb, CheckboxChangeFn callback, any userdata);

#endif
