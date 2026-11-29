#ifndef DARLING_KIT_STAT_CARD_H
#define DARLING_KIT_STAT_CARD_H

/**
 * darling/kit/stat_card.h -- dashboard KPI StatCard widget inheriting Panel at
 * offset 0 with title, primary metric value, semantic trend delta pill, and
 * optional sparkline content slot.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("StatCard")

typedef struct StatCard StatCard;

StatCard *StatCard_4(string title, string value, string delta, bool positive);
StatCard *StatCard_6(string title, string value, string delta, bool positive,
                     f32 width, f32 height);
#define StatCard(...) CONSTRUCTOR_DISPATCH(StatCard, __VA_ARGS__)
fn StatCard_destroy(StatCard *card);

Panel *StatCard_panel(const StatCard *card);
fn StatCard_setTitle(StatCard *card, string title);
fn StatCard_setTitleArgs(StatCard *card, const PrintArg *args, bytes count);
#define StatCard_setTitle(card, ...) \
    StatCard_setTitleArgs((card), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn StatCard_setValue(StatCard *card, string value);
fn StatCard_setValueArgs(StatCard *card, const PrintArg *args, bytes count);
#define StatCard_setValue(card, ...) \
    StatCard_setValueArgs((card), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn StatCard_setDelta(StatCard *card, string delta, bool positive);
fn StatCard_setSparkline(StatCard *card, Panel *sparkline);
#ifndef DARLING_PANEL_IMPL
#define StatCard_setSparkline(card, spark) \
    (StatCard_setSparkline)((card), Panel_as(spark))
#endif

string StatCard_title(const StatCard *card);
string StatCard_value(const StatCard *card);
string StatCard_delta(const StatCard *card);
bool StatCard_isPositive(const StatCard *card);

#endif
