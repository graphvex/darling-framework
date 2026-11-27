#ifndef DARLING_BUTTON_TOGGLE_GROUP_H
#define DARLING_BUTTON_TOGGLE_GROUP_H

/**
 * darling/button/toggle_group.h -- segmented Button bar ToggleGroup inheriting
 * Panel at offset 0 supporting single-select and multi-select modes.
 */

#include "vex.h"
#include "panel/panel.h"
#include "button/button.h"

#define TOGGLE_GROUP_MAX_OPTIONS 16u

;;CLASSNAME("ToggleGroup")

typedef struct ToggleGroup ToggleGroup;
typedef fn (*ToggleGroupChangeFn)(ToggleGroup *group, i32 index, bool selected, any userdata);

ToggleGroup *ToggleGroup_0();
ToggleGroup *ToggleGroup_2(f32 width, f32 height);
#define ToggleGroup(...) CONSTRUCTOR_DISPATCH(ToggleGroup, __VA_ARGS__)

fn ToggleGroup_destroy(ToggleGroup *tg);

Panel *ToggleGroup_panel(const ToggleGroup *tg);

i32 ToggleGroup_addOption(ToggleGroup *tg, string label);
u32 ToggleGroup_optionCount(const ToggleGroup *tg);
string ToggleGroup_optionLabel(const ToggleGroup *tg, u32 idx);
Button *ToggleGroup_optionButton(const ToggleGroup *tg, u32 idx);

fn ToggleGroup_setMultiSelect(ToggleGroup *tg, bool multi);
bool ToggleGroup_isMultiSelect(const ToggleGroup *tg);

fn ToggleGroup_setSelected(ToggleGroup *tg, u32 idx, bool selected);
bool ToggleGroup_isSelected(const ToggleGroup *tg, u32 idx);
i32 ToggleGroup_selectedIndex(const ToggleGroup *tg);

fn ToggleGroup_onChange(ToggleGroup *tg, ToggleGroupChangeFn callback, any userdata);

#endif
