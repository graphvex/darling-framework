#ifndef DARLING_BUTTON_SWITCH_H
#define DARLING_BUTTON_SWITCH_H

/**
 * darling/button/switch.h -- animated pill Switch toggle inheriting Panel at
 * offset 0 with sliding circular thumb, optional Label, and Space/click toggle.
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

;;CLASSNAME("Switch")

typedef struct Switch Switch;
typedef fn (*SwitchChangeFn)(Switch *sw, bool on, any userdata);

Switch *Switch_0();
Switch *Switch_1(string label);
Switch *Switch_3(string label, f32 width, f32 height);
#define Switch(...) CONSTRUCTOR_DISPATCH(Switch, __VA_ARGS__)

fn Switch_destroy(Switch *sw);

Panel *Switch_panel(const Switch *sw);
Panel *Switch_track(const Switch *sw);
Panel *Switch_thumb(const Switch *sw);
Label *Switch_label(const Switch *sw);

fn Switch_setOn(Switch *sw, bool on);
bool Switch_isOn(const Switch *sw);
fn Switch_toggle(Switch *sw);

fn Switch_setText(Switch *sw, string label);
fn Switch_setTextArgs(Switch *sw, const PrintArg *args, bytes count);
#define Switch_setText(sw, ...) \
    Switch_setTextArgs((sw), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
string Switch_text(const Switch *sw);

fn Switch_onChange(Switch *sw, SwitchChangeFn callback, any userdata);

#endif
