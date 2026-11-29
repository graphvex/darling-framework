/** darling/panel/card_panel.c -- elevated CardPanel inheriting Panel at offset 0. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(CardPanel, base) == 0, "CardPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Elevated CardPanel widget inheriting Panel at offset 0 with title and
 * subtitle Labels, responsive accent badge, and hover/press visual feedback.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CardPanel (panel/card_panel.c)
 * ============================================================================
 * Styled card container inheriting Panel with title/subtitle Labels and accent.
 *
 * --CONSTRUCTORS-------------------------
 * public   CardPanel(...)             4/6-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   CardPanel_setBodyImage     replaces card body image
 * public   CardPanel_destroy          destroys detached CardPanel
 *
 * --GETTERS------------------------------
 * public   CardPanel_panel            returns base Panel pointer
 * public   CardPanel_titleLabel       headline Label getter
 * public   CardPanel_subtitleLabel    subhead Label getter
 *
 * --SETTERS------------------------------
 * public   CardPanel_setAccent        sets accent badge and hover border color
 * public   CardPanel_setTitle         updates headline text
 * public   CardPanel_setSubtitle      updates subhead text
 * public   CardPanel_setSubtitleVisible toggles subhead visibility
 * ============================================================================
 */

;;LAYERS
/**
 * <border>
 * <accent badge>
 * <children>
 * <title and subtitle labels>
 * <body image>
 * <panel>
 * <drop shadow>
 */

;;GETTER
static Panel *CardPanel_baseMut(CardPanel *c)
{
    if (!c)
        return nullptr;

    return (Panel*) &(*c).base;
}

;;GETTER
static const Panel *CardPanel_baseConst(const CardPanel *c)
{
    if (!c)
        return nullptr;

    return (Panel*) &(*c).base;
}

;;GETTER
static Label *CardPanel_titleField(const CardPanel *c)
{
    if (!c)
        return nullptr;

    return (*c).titleLabel;
}

;;SETTER
static fn CardPanel_setTitleField(CardPanel *c, Label *l)
{
    if (!c)
        return;

    (*c).titleLabel = l;
}

;;GETTER
static Label *CardPanel_subField(const CardPanel *c)
{
    if (!c)
        return nullptr;

    return (*c).subtitleLabel;
}

;;SETTER
static fn CardPanel_setSubField(CardPanel *c, Label *l)
{
    if (!c)
        return;

    (*c).subtitleLabel = l;
}

;;GETTER
static u32 CardPanel_accentField(const CardPanel *c)
{
    if (!c)
        return 0x60A5FAFFu;

    return (*c).accentRGBA;
}

;;SETTER
static fn CardPanel_setAccentField(CardPanel *c, u32 rgba)
{
    if (!c)
        return;

    (*c).accentRGBA = rgba;
}

/**
 * Keeps the top-right accent badge pinned to the card width on resize.
 * @param card         target CardPanel
 * @param resolvedRect resolved rectangle of the card
 */
fn CardPanel_onResolveLayout(CardPanel *card, Rect resolvedRect)
{
    if (!card || resolvedRect.width <= 24.0f)
        return;

    Panel *p = CardPanel_baseMut(card);
    f32 ownUis = Panel_inheritedUiScale(p);
    if (ownUis < 0.05f)
        ownUis = 1.0f;

    f32 childUis = Panel_effectiveUiScale(p);
    if (childUis < 0.05f)
        childUis = 1.0f;

    u32 accent = CardPanel_accentField(card);
    Panel_setBadge(p, resolvedRect.width / ownUis - 22.0f, 20.0f, 6.0f,
                   accent, ColorRGBA_pack(255u, 255u, 255u, 90u));

    Label *tl = CardPanel_titleField(card);
    Label *sl = CardPanel_subField(card);
    f32 textMaxW = resolvedRect.width / childUis - 42.0f;
    if (textMaxW < 60.0f)
        textMaxW = 60.0f;
    if (tl) {
        Label_setMaxWidth(tl, textMaxW);
        Label_setOffset(tl, 16.0f, 12.0f);
    }
    if (sl) {
        f32 titleH = tl ? Label_height(tl) : 22.0f;
        Label_setMaxWidth(sl, textMaxW);
        Label_setOffset(sl, 16.0f, 12.0f + titleH + 6.0f);
    }
}

;;CONSTRUCTOR
CardPanel *CardPanel_6(const TextAtlas *titleAtlas, const TextAtlas *subAtlas,
                       string title, string subtitle,
                       f32 width, f32 height)
{
    CardPanel *c = (CardPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(CardPanel));
    if (!c)
        return nullptr;

    memset(c, 0, sizeof(CardPanel));
    Panel *p = CardPanel_baseMut(c);
    if (!ContentPanel_initBase((ContentPanel*) p, width, height, PanelHandler_fromCard(c))) {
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
        return nullptr;
    }

    if (!titleAtlas)
        Label_setFont(tl, "Helvetica Neue", 20.0f, true);

    if (!subAtlas)
        Label_setFont(sl, "Helvetica Neue", 15.0f, false);

    Label_setWrap(tl, LABEL_WRAP_WORD);
    Label_setWrap(sl, LABEL_WRAP_WORD);
    f32 initMaxW = width > 52.0f ? width - 42.0f : 80.0f;
    Label_setMaxWidth(tl, initMaxW);
    Label_setMaxWidth(sl, initMaxW);

    f32 titleH = Label_height(tl);
    Label_setOffset(tl, 16.0f, 12.0f);
    Label_setOffset(sl, 16.0f, 12.0f + titleH + 6.0f);

    if (!Panel_addLabel(p, tl) || !Panel_addLabel(p, sl)) {
        Panel_destroy(p);
        return nullptr;
    }

    CardPanel_setTitleField(c, tl);
    CardPanel_setSubField(c, sl);
    CardPanel_setAccent(c, 0x60A5FAFFu);
    return c;
}

;;CONSTRUCTOR
CardPanel *CardPanel_4(string title, string subtitle, f32 width, f32 height)
{
    return CardPanel_6(nullptr, nullptr, title, subtitle, width, height);
}

;;DECONSTRUCT
fn CardPanel_destroy(CardPanel *card)
{
    if (!card)
        return;

    Panel *p = CardPanel_baseMut(card);
    if (!Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

Panel *CardPanel_panel(const CardPanel *card)
{
    return (Panel*) CardPanel_baseConst(card);
}

Label *CardPanel_titleLabel(const CardPanel *card)
{
    return CardPanel_titleField(card);
}

Label *CardPanel_subtitleLabel(const CardPanel *card)
{
    return CardPanel_subField(card);
}

fn CardPanel_setAccent(CardPanel *card, u32 accentRGBA)
{
    if (!card)
        return;

    CardPanel_setAccentField(card, accentRGBA);
    Panel *p = CardPanel_baseMut(card);
    Panel_setBadge(p, Panel_width(p) - 22.0f, 20.0f, 6.0f,
                   accentRGBA, ColorRGBA_pack(255u, 255u, 255u, 90u));
    Panel_setHoverStyle(p, accentRGBA, 2.0f, -2.0f);
}

fn (CardPanel_setTitle)(CardPanel *card, string title)
{
    if (!card)
        return;

    Label *tl = CardPanel_titleField(card);
    Label *sl = CardPanel_subField(card);
    Label_setText(tl, title);
    if (tl && sl)
        Label_setOffset(sl, 16.0f, 10.0f + Label_height(tl) + 4.0f);
}

fn CardPanel_setTitleArgs(CardPanel *card, const PrintArg *args, bytes count)
{
    if (!card)
        return;

    Label *tl = CardPanel_titleField(card);
    Label *sl = CardPanel_subField(card);
    Label_setTextArgs(tl, args, count);
    if (tl && sl)
        Label_setOffset(sl, 16.0f, 10.0f + Label_height(tl) + 4.0f);
}

fn (CardPanel_setSubtitle)(CardPanel *card, string subtitle)
{
    if (!card)
        return;

    Label_setText(CardPanel_subField(card), subtitle);
}

fn CardPanel_setSubtitleArgs(CardPanel *card, const PrintArg *args, bytes count)
{
    if (!card)
        return;

    Label_setTextArgs(CardPanel_subField(card), args, count);
}

fn CardPanel_setSubtitleVisible(CardPanel *card, bool visible)
{
    if (!card)
        return;

    Label_setVisible(CardPanel_subField(card), visible);
}

bool CardPanel_setBodyImage(CardPanel *card, GraphicsImage image, i32 offsetX, i32 offsetY)
{
    if (!card)
        return false;

    Panel *p = CardPanel_baseMut(card);
    Panel_clearImages(p);
    return Panel_addImage(p, image, offsetX, offsetY);
}
