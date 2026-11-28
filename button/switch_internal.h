#ifndef DARLING_BUTTON_SWITCH_INTERNAL_H
#define DARLING_BUTTON_SWITCH_INTERNAL_H

/**
 * darling/button/switch_internal.h -- internal storage layout for Switch
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "button/switch.h"
#include "panel/panel_element.h"

/**
 * Switch storage inheriting Panel at offset 0.
 *
 * Panel base                - embedded hit and focus host Panel
 * Panel *track              - owned pill track Panel
 * Panel *thumb              - owned sliding circular thumb Panel
 * Label *label              - owned caption Label beside track
 * f32 rawWidth              - requested width or SIZE_AUTO
 * f32 rawHeight             - requested height or SIZE_AUTO
 * bool on                   - logical boolean toggle state
 * f32 animPos               - interpolated thumb position in [0.0, 1.0]
 * SwitchChangeFn onChangeCb - optional change callback
 * any onChangeUd            - caller context forwarded to onChangeCb
 */
struct Switch {
    ContentPanel base;
    Panel *track;
    Panel *thumb;
    Label *label;
    f32 rawWidth;
    f32 rawHeight;
    bool on;
    f32 animPos;
    SwitchChangeFn onChangeCb;
    any onChangeUd;
};

#endif
