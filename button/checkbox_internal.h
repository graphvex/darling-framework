#ifndef DARLING_BUTTON_CHECKBOX_INTERNAL_H
#define DARLING_BUTTON_CHECKBOX_INTERNAL_H

/**
 * darling/button/checkbox_internal.h -- internal storage layout for Checkbox
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "button/checkbox.h"
#include "panel/panel_element.h"

/**
 * Checkbox storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded hit and focus host Panel
 * Panel *box                  - owned rounded square indicator Panel
 * Panel *mark                 - owned inner check/dash visual mark Panel
 * Label *label                - owned caption Label
 * f32 rawWidth                - requested width or SIZE_AUTO
 * f32 rawHeight               - requested height or SIZE_AUTO
 * CheckState state            - current CHECK_UNCHECKED / CHECKED / INDETERMINATE
 * CheckboxChangeFn onChangeCb - optional user state-change callback
 * any onChangeUd              - caller context forwarded to onChangeCb
 */
struct Checkbox {
    ContentPanel base;
    Panel *box;
    Panel *mark;
    Label *label;
    f32 rawWidth;
    f32 rawHeight;
    CheckState state;
    CheckboxChangeFn onChangeCb;
    any onChangeUd;
};

#endif
