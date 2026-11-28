#ifndef DARLING_RADIO_RADIO_GROUP_INTERNAL_H
#define DARLING_RADIO_RADIO_GROUP_INTERNAL_H

/**
 * darling/radio/radio_group_internal.h -- internal storage layout for
 * RadioGroup inheriting Panel at offset 0.
 */

#include "vex.h"
#include "radio/radio_group.h"
#include "panel/panel_element.h"

#define RADIO_ITEM_LABEL_CAP 64u

/**
 * Single mutually exclusive item slot inside a RadioGroup.
 *
 * RadioGroup *owner  - borrowed parent RadioGroup
 * Panel *row         - owned clickable item row Panel
 * Panel *ring        - owned outer circular radio ring Panel
 * Panel *dot         - owned inner filled selection dot Panel
 * Label *label       - owned item caption Label
 * u32 index          - zero-based item index
 * bool enabled       - interactive enabled flag
 * utf8 text[]        - cached NUL-terminated caption
 */
typedef struct RadioItemSlot {
    RadioGroup *owner;
    Panel *row;
    Panel *ring;
    Panel *dot;
    Label *label;
    u32 index;
    bool enabled;
    utf8 text[RADIO_ITEM_LABEL_CAP];
} RadioItemSlot;

/**
 * RadioGroup storage inheriting Panel at offset 0.
 *
 * Panel base                    - embedded container Panel
 * RadioItemSlot items[]         - fixed array of up to RADIO_GROUP_MAX_ITEMS
 * u32 itemCount                 - active item count
 * i32 selectedIndex             - active selected index (-1 = none)
 * bool horizontal               - false = vertical stack, true = horizontal row
 * f32 gap                       - spacing between items
 * RadioGroupChangeFn onChangeCb - optional selection change callback
 * any onChangeUd                - caller context forwarded to onChangeCb
 */
struct RadioGroup {
    ContentPanel base;
    RadioItemSlot items[RADIO_GROUP_MAX_ITEMS];
    u32 itemCount;
    i32 selectedIndex;
    bool horizontal;
    f32 gap;
    RadioGroupChangeFn onChangeCb;
    any onChangeUd;
};

#endif
