#ifndef DARLING_KIT_BADGE_INTERNAL_H
#define DARLING_KIT_BADGE_INTERNAL_H

/**
 * darling/kit/badge_internal.h -- internal storage layout for Badge inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/badge.h"

#define BADGE_TEXT_CAP 128u

/**
 * Badge storage inheriting Panel at offset 0.
 *
 * Panel base           - embedded host Panel Label label         - owned caption Label (mounted on base)
 * utf8 text[]          - NUL-terminated owned copy of badge text
 * BadgeVariant variant - active semantic variant
 */
struct BadgeData {
    ContentPanelData base;
    Label label;
    utf8 text[BADGE_TEXT_CAP];
    BadgeVariant variant;
};

#endif
