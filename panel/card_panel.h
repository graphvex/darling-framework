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

CardPanel *CardPanel_4(const utf8 *title, const utf8 *subtitle, f32 width, f32 height);
CardPanel *CardPanel_6(const TextAtlas *titleAtlas, const TextAtlas *subAtlas,
                       const utf8 *title, const utf8 *subtitle,
                       f32 width, f32 height);
#define CARD_PANEL_CHOOSER(_0, _1, _2, _3, _4, _5, _6, NAME, ...) NAME
#define CardPanel(...) CARD_PANEL_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, \
    CardPanel_6, CardPanel_4, CardPanel_4, CardPanel_4, CardPanel_4, CardPanel_4, CardPanel_4)(__VA_ARGS__)
fn CardPanel_destroy(CardPanel *card);

Panel *CardPanel_panel(const CardPanel *card);
Label *CardPanel_titleLabel(const CardPanel *card);
Label *CardPanel_subtitleLabel(const CardPanel *card);

fn CardPanel_setAccent(CardPanel *card, u32 accentRGBA);
fn CardPanel_setTitle(CardPanel *card, const utf8 *title);
fn CardPanel_setSubtitle(CardPanel *card, const utf8 *subtitle);
fn CardPanel_setSubtitleVisible(CardPanel *card, bool visible);
bool CardPanel_setBodyImage(CardPanel *card, GraphicsImage image, i32 offsetX, i32 offsetY);

#endif
