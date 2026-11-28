#ifndef DARLING_KIT_STAT_CARD_INTERNAL_H
#define DARLING_KIT_STAT_CARD_INTERNAL_H

/**
 * darling/kit/stat_card_internal.h -- internal storage layout for StatCard
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/stat_card.h"

#define STAT_CARD_TEXT_CAP 128u

/**
 * StatCard storage inheriting Panel at offset 0.
 *
 * Panel base            - embedded card surface Panel
 * Label *titleLabel     - owned muted KPI title Label
 * Label *valueLabel     - owned large KPI value Label
 * Panel *deltaPill      - owned tinted container Panel for trend badge
 * Label *deltaLabel     - owned trend delta Label inside deltaPill
 * Panel *sparkline      - optional mounted sparkline/chart child Panel
 * utf8 title[]          - NUL-terminated owned title text
 * utf8 value[]          - NUL-terminated owned value text
 * utf8 delta[]          - NUL-terminated owned delta text
 * bool positive         - true for positive trend color, false for negative
 */
struct StatCard {
    ContentPanel base;
    Label *titleLabel;
    Label *valueLabel;
    Panel *deltaPill;
    Label *deltaLabel;
    Panel *sparkline;
    utf8 title[STAT_CARD_TEXT_CAP];
    utf8 value[STAT_CARD_TEXT_CAP];
    utf8 delta[STAT_CARD_TEXT_CAP];
    bool positive;
};

#endif
