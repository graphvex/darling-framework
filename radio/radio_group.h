#ifndef DARLING_RADIO_RADIO_GROUP_H
#define DARLING_RADIO_RADIO_GROUP_H

/**
 * darling/radio/radio_group.h -- mutually exclusive RadioGroup widget
 * inheriting Panel at offset 0 with circular ring/dot indicators and vertical
 * or horizontal layout.
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

#define RADIO_GROUP_MAX_ITEMS 32u

;;CLASSNAME("RadioGroup")

typedef struct RadioGroup RadioGroup;
typedef fn (*RadioGroupChangeFn)(RadioGroup *group, i32 selectedIndex, any userdata);

RadioGroup *RadioGroup_0();
RadioGroup *RadioGroup_2(f32 width, f32 height);
#define RadioGroup(...) CONSTRUCTOR_DISPATCH(RadioGroup, __VA_ARGS__)

fn RadioGroup_destroy(RadioGroup *rg);

Panel *RadioGroup_panel(const RadioGroup *rg);

i32 RadioGroup_addItem(RadioGroup *rg, string label);
u32 RadioGroup_itemCount(const RadioGroup *rg);
string RadioGroup_itemLabel(const RadioGroup *rg, u32 index);

fn RadioGroup_setItemEnabled(RadioGroup *rg, u32 index, bool enabled);
bool RadioGroup_isItemEnabled(const RadioGroup *rg, u32 index);

fn RadioGroup_setHorizontal(RadioGroup *rg, bool horizontal);
bool RadioGroup_isHorizontal(const RadioGroup *rg);
fn RadioGroup_setGap(RadioGroup *rg, f32 gap);

fn RadioGroup_setSelectedIndex(RadioGroup *rg, i32 index);
i32 RadioGroup_selectedIndex(const RadioGroup *rg);

fn RadioGroup_onChange(RadioGroup *rg, RadioGroupChangeFn callback, any userdata);

#endif
