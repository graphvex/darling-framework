#ifndef DARLING_KIT_CHIP_INTERNAL_H
#define DARLING_KIT_CHIP_INTERNAL_H

/**
 * darling/kit/chip_internal.h -- internal storage layout for Chip inheriting
 * Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/chip.h"

#define CHIP_TEXT_CAP 128u

/**
 * Chip storage inheriting Panel at offset 0.
 *
 * Panel base              - embedded clickable filter chip Panel
 * Label *label            - owned caption Label
 * Panel *closeBtn         - optional child close button Panel ('x')
 * Label *closeLabel       - owned close button 'x' Label
 * utf8 text[]             - NUL-terminated owned copy of chip caption
 * bool removable          - true when close button is visible and active
 * bool selected           - active filter selection toggle
 * ChipClickFn onClickCb   - optional click callback
 * any onClickUd           - click callback userdata
 * ChipRemoveFn onRemoveCb - optional dismiss callback
 * any onRemoveUd          - dismiss callback userdata
 */
struct Chip {
    ContentPanel base;
    Label *label;
    Panel *closeBtn;
    Label *closeLabel;
    utf8 text[CHIP_TEXT_CAP];
    bool removable;
    bool selected;
    ChipClickFn onClickCb;
    any onClickUd;
    ChipRemoveFn onRemoveCb;
    any onRemoveUd;
};

#endif
