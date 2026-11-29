#ifndef DARLING_KIT_CHIP_H
#define DARLING_KIT_CHIP_H

/**
 * darling/kit/chip.h -- selectable and optionally removable filter Chip widget
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Chip")

typedef struct Chip Chip;
typedef fn (*ChipClickFn)(Chip *chip, any userdata);
typedef fn (*ChipRemoveFn)(Chip *chip, any userdata);

Chip *Chip_1(string text);
Chip *Chip_2(string text, bool removable);
#define Chip(...) CONSTRUCTOR_DISPATCH(Chip, __VA_ARGS__)
fn Chip_destroy(Chip *chip);

Panel *Chip_panel(const Chip *chip);
fn Chip_setText(Chip *chip, string text);
fn Chip_setTextArgs(Chip *chip, const PrintArg *args, bytes count);
#define Chip_setText(chip, ...) \
    Chip_setTextArgs((chip), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
string Chip_text(const Chip *chip);
fn Chip_setSelected(Chip *chip, bool selected);
bool Chip_isSelected(const Chip *chip);
fn Chip_setRemovable(Chip *chip, bool removable);
bool Chip_isRemovable(const Chip *chip);
fn Chip_onClick(Chip *chip, ChipClickFn cb, any userdata);
fn Chip_onRemove(Chip *chip, ChipRemoveFn cb, any userdata);

#endif
