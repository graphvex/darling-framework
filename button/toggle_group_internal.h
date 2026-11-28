#ifndef DARLING_BUTTON_TOGGLE_GROUP_INTERNAL_H
#define DARLING_BUTTON_TOGGLE_GROUP_INTERNAL_H

/**
 * darling/button/toggle_group_internal.h -- internal storage layout for
 * ToggleGroup inheriting Panel at offset 0.
 */

#include "vex.h"
#include "button/toggle_group.h"
#include "panel/panel_element.h"

#define TOGGLE_OPTION_LABEL_CAP 64u

/**
 * Single segmented option slot owned by a ToggleGroup.
 *
 * ToggleGroup *owner    - borrowed parent ToggleGroup
 * Button *button        - owned child Button
 * u32 index             - zero-based option index
 * bool selected         - current selection state
 * utf8 label[]          - cached NUL-terminated label text
 */
typedef struct ToggleOptionSlot {
    ToggleGroup *owner;
    Button *button;
    u32 index;
    bool selected;
    utf8 label[TOGGLE_OPTION_LABEL_CAP];
} ToggleOptionSlot;

/**
 * ToggleGroup storage inheriting Panel at offset 0.
 *
 * Panel base                   - embedded pill track Panel
 * ToggleOptionSlot options[]   - fixed array of up to TOGGLE_GROUP_MAX_OPTIONS
 * u32 optionCount              - active option count
 * bool multiSelect             - false = exclusive radio-style, true = multi
 * ToggleGroupChangeFn onChangeCb - optional selection-change callback
 * any onChangeUd               - caller context forwarded to onChangeCb
 */
struct ToggleGroup {
    ContentPanel base;
    ToggleOptionSlot options[TOGGLE_GROUP_MAX_OPTIONS];
    u32 optionCount;
    bool multiSelect;
    ToggleGroupChangeFn onChangeCb;
    any onChangeUd;
};

#endif
