#ifndef DARLING_PANEL_CARD_PANEL_H
#define DARLING_PANEL_CARD_PANEL_H

/**
 * darling/panel/card_panel.h -- elevated CardPanel with title/subtitle Labels,
 * accent badge, hover/drag styling, and body content over darling Panel.
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

;;CLASSNAME("CardPanel")

typedef struct CardPanel CardPanel;

CardPanel *CardPanel_4(string title, string subtitle, f32 width, f32 height);
CardPanel *CardPanel_6(const TextAtlas *titleAtlas, const TextAtlas *subAtlas,
                       string title, string subtitle,
                       f32 width, f32 height);
#define CardPanel(...) CONSTRUCTOR_DISPATCH(CardPanel, __VA_ARGS__)
fn CardPanel_destroy(CardPanel *card);

Panel *CardPanel_panel(const CardPanel *card);
Label *CardPanel_titleLabel(const CardPanel *card);
Label *CardPanel_subtitleLabel(const CardPanel *card);

fn CardPanel_setAccent(CardPanel *card, u32 accentRGBA);
fn CardPanel_setTitle(CardPanel *card, string title);
fn CardPanel_setTitleArgs(CardPanel *card, const PrintArg *args, bytes count);
#define CardPanel_setTitle(card, ...) \
    CardPanel_setTitleArgs((card), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn CardPanel_setSubtitle(CardPanel *card, string subtitle);
fn CardPanel_setSubtitleArgs(CardPanel *card, const PrintArg *args, bytes count);
#define CardPanel_setSubtitle(card, ...) \
    CardPanel_setSubtitleArgs((card), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn CardPanel_setSubtitleVisible(CardPanel *card, bool visible);
bool CardPanel_setBodyImage(CardPanel *card, GraphicsImage image, i32 offsetX, i32 offsetY);

#endif
