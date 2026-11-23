/** darling/panel/card_panel.c -- elevated CardPanel widget over Panel + Label. */

#include "vex.h"
#include "panel/card_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

struct CardPanel {
    Panel *panel;
    Label *titleLabel;
    Label *subtitleLabel;
    u32 accentRGBA;
};

;;DEFINITION
/**
 * Elevated CardPanel widget combining a styled Panel with title and subtitle
 * Labels, accent badge, and hover/press visual feedback.
 */

;;OVERVIEW
/**
 * CLASS: CardPanel (panel/card_panel.c)
 * Wraps a Panel, title Label, subtitle Label, and accent RGBA color.
 */

;;GETTER
static Panel *CardPanel_panelField(const CardPanel *c)
{
    return c ? (*c).panel : nullptr;
}
;;SETTER
static fn CardPanel_setPanelField(CardPanel *c, Panel *p)
{
    if (c)
        (*c).panel = p;
}
;;GETTER
static Label *CardPanel_titleField(const CardPanel *c)
{
    return c ? (*c).titleLabel : nullptr;
}
;;SETTER
static fn CardPanel_setTitleField(CardPanel *c, Label *l)
{
    if (c)
        (*c).titleLabel = l;
}
;;GETTER
static Label *CardPanel_subField(const CardPanel *c)
{
    return c ? (*c).subtitleLabel : nullptr;
}
;;SETTER
static fn CardPanel_setSubField(CardPanel *c, Label *l)
{
    if (c)
        (*c).subtitleLabel = l;
}
;;SETTER
static fn CardPanel_setAccentField(CardPanel *c, u32 rgba)
{
    if (c)
        (*c).accentRGBA = rgba;
}

CardPanel *CardPanel_6(const TextAtlas *titleAtlas, const TextAtlas *subAtlas,
                       const utf8 *title, const utf8 *subtitle,
                       f32 width, f32 height) {
    CardPanel *c = (CardPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(CardPanel));
    if (!c)
        return nullptr;
    memset(c, 0, sizeof(CardPanel));

    Panel *p = Panel(width, height);
    if (!p) {
        MemoryArena_free(Darling_arena(), c);
        return nullptr;
    }

    Panel_setRadius(p, 16.0f);
    Panel_setBackground(p, ColorRGBA_pack(18u, 23u, 35u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.5f);
    Panel_setShadow(p, 0.0f, 6.0f, 14.0f, ColorRGBA_pack(0u, 0u, 0u, 115u));
    Panel_setPressLift(p, 2.0f);

    Label *tl = titleAtlas
        ? Label(titleAtlas, title ? title : "", ColorRGBA_pack(224u, 235u, 255u, 255u))
        : Label(title ? title : "", ColorRGBA_pack(224u, 235u, 255u, 255u));
    Label *sl = subAtlas
        ? Label(subAtlas, subtitle ? subtitle : "", ColorRGBA_pack(145u, 181u, 220u, 255u))
        : Label(subtitle ? subtitle : "", ColorRGBA_pack(145u, 181u, 220u, 255u));
    if (!tl || !sl) {
        Label_destroy(tl);
        Label_destroy(sl);
        Panel_destroy(p);
        MemoryArena_free(Darling_arena(), c);
        return nullptr;
    }
    if (!titleAtlas)
        Label_setFont(tl, "Comic Sans MS", 24.0f, true);
    if (!subAtlas)
        Label_setFont(sl, "Comic Sans MS", 14.0f, false);
    Label_setOffset(tl, 16.0f, 10.0f);
    Label_setOffset(sl, 16.0f, 46.0f);

    if (!Panel_addLabel(p, tl) || !Panel_addLabel(p, sl)) {
        Panel_destroy(p);
        MemoryArena_free(Darling_arena(), c);
        return nullptr;
    }

    CardPanel_setPanelField(c, p);
    CardPanel_setTitleField(c, tl);
    CardPanel_setSubField(c, sl);
    CardPanel_setAccent(c, 0x60A5FAFFu);
    return c;
}

CardPanel *CardPanel_4(const utf8 *title, const utf8 *subtitle, f32 width, f32 height) {
    return CardPanel_6(nullptr, nullptr, title, subtitle, width, height);
}

;;DECONSTRUCT
fn CardPanel_destroy(CardPanel *card) {
    if (!card)
        return;
    Panel *p = CardPanel_panelField(card);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p)) {
        Panel_destroy(p);
    }
    MemoryArena_free(Darling_arena(), card);
}

Panel *CardPanel_panel(const CardPanel *card)
{
    return CardPanel_panelField(card);
}
Label *CardPanel_titleLabel(const CardPanel *card)
{
    return CardPanel_titleField(card);
}
Label *CardPanel_subtitleLabel(const CardPanel *card)
{
    return CardPanel_subField(card);
}

fn CardPanel_setAccent(CardPanel *card, u32 accentRGBA) {
    if (!card)
        return;
    CardPanel_setAccentField(card, accentRGBA);
    Panel *p = CardPanel_panelField(card);
    if (!p)
        return;
    Panel_setBadge(p, Panel_width(p) - 22.0f, 20.0f, 6.0f,
                   accentRGBA, ColorRGBA_pack(255u, 255u, 255u, 90u));
    Panel_setHoverStyle(p, accentRGBA, 2.0f, -2.0f);
}

fn CardPanel_setTitle(CardPanel *card, const utf8 *title) {
    if (card)
        Label_setText(CardPanel_titleField(card), title);
}

fn CardPanel_setSubtitle(CardPanel *card, const utf8 *subtitle) {
    if (card)
        Label_setText(CardPanel_subField(card), subtitle);
}

fn CardPanel_setSubtitleVisible(CardPanel *card, bool visible) {
    if (card)
        Label_setVisible(CardPanel_subField(card), visible);
}

bool CardPanel_setBodyImage(CardPanel *card, GraphicsImage image, i32 offsetX, i32 offsetY) {
    if (!card)
        return false;
    Panel *p = CardPanel_panelField(card);
    Panel_clearImages(p);
    return Panel_addImage(p, image, offsetX, offsetY);
}
