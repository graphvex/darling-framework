/** darling/panel/card_panel.c -- elevated CardPanel inheriting Panel at offset 0. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(CardPanelData, base) == 0, "CardPanel must inherit Panel at offset 0");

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
 * public   CardPanel_destroy          destroys detached CardPanel * --GETTERS------------------------------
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
static Panel CardPanel_baseMut(CardPanel c)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel CardPanel_baseConst(CardPanel c)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label CardPanel_titleField(CardPanel c)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn CardPanel_setTitleField(CardPanel c, Label l)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).titleLabel = l;
}

;;GETTER
static Label CardPanel_subField(CardPanel c)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).subtitleLabel;
}

;;SETTER
static fn CardPanel_setSubField(CardPanel c, Label l)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).subtitleLabel = l;
}

;;GETTER
static u32 CardPanel_accentField(CardPanel c)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return 0x60A5FAFFu;

    return (*d).accentRGBA;
}

;;SETTER
static fn CardPanel_setAccentField(CardPanel c, u32 rgba)
{
    CardPanelData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).accentRGBA = rgba;
}

/**
 * Keeps the top-right accent badge pinned to the card width on resize.
 * @param card         target CardPanel @param resolvedRect resolved rectangle of the card
 */
fn CardPanel_onResolveLayout(CardPanel card, Rect resolvedRect)
{
    if (!card.pointer || resolvedRect.width <= 24.0f)
        return;

    Panel p = CardPanel_baseMut(card);
    f32 ownUis = Panel_inheritedUiScale(p);
    if (ownUis < 0.05f)
        ownUis = 1.0f;

    f32 childUis = Panel_effectiveUiScale(p);
    if (childUis < 0.05f)
        childUis = 1.0f;

    u32 accent = CardPanel_accentField(card);
    Panel_setBadge(p, resolvedRect.width / ownUis - 22.0f, 20.0f, 6.0f,
                   accent, ColorRGBA_pack(255u, 255u, 255u, 90u));

    Label tl = CardPanel_titleField(card);
    Label sl = CardPanel_subField(card);
    f32 textMaxW = resolvedRect.width / childUis - 42.0f;
    if (textMaxW < 60.0f)
        textMaxW = 60.0f;
    if (tl.pointer) {
        Label_setMaxWidth(tl, textMaxW);
        Label_setOffset(tl, 16.0f, 12.0f);
    }
    if (sl.pointer) {
        f32 titleH = tl.pointer ? Label_height(tl) : 22.0f;
        Label_setMaxWidth(sl, textMaxW);
        Label_setOffset(sl, 16.0f, 12.0f + titleH + 6.0f);
    }
}

;;CONSTRUCTOR
CardPanel CardPanel_6(TextAtlas titleAtlas, TextAtlas subAtlas,
                       string title, string subtitle,
                       f32 width, f32 height)
{
    CardPanelData *d = (CardPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CardPanelData));
    if (!d)
        return CardPanel_zero();

    memset(d, 0, sizeof(CardPanelData));
    CardPanel c = CardPanel_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = d;
    Panel p = CardPanel_baseMut(c);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), width, height, PanelHandler_fromCard(c))) {
        MemoryArena_free(Darling_arena(), c.pointer);
        return CardPanel_zero();
    }

    Panel_setRadius(p, 16.0f);
    Panel_setBackground(p, ColorRGBA_pack(18u, 23u, 35u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.5f);
    Panel_setShadow(p, 0.0f, 6.0f, 14.0f, ColorRGBA_pack(0u, 0u, 0u, 115u));
    Panel_setPressLift(p, 2.0f);

    Label tl = titleAtlas.pointer
        ? Label(titleAtlas, title ? title : "", ColorRGBA_pack(224u, 235u, 255u, 255u))
        : Label(title ? title : "", ColorRGBA_pack(224u, 235u, 255u, 255u));
    Label sl = subAtlas.pointer
        ? Label(subAtlas, subtitle ? subtitle : "", ColorRGBA_pack(145u, 181u, 220u, 255u))
        : Label(subtitle ? subtitle : "", ColorRGBA_pack(145u, 181u, 220u, 255u));
    if (!tl.pointer || !sl.pointer) {
        Label_destroy(&tl);
        Label_destroy(&sl);
        Panel_destroy(&p);
        return CardPanel_zero();
    }

    if (!titleAtlas.pointer)
        Label_setFont(tl, "Helvetica Neue", 20.0f, true);

    if (!subAtlas.pointer)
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
        Panel_destroy(&p);
        return CardPanel_zero();
    }

    CardPanel_setTitleField(c, tl);
    CardPanel_setSubField(c, sl);
    CardPanel_setAccent(c, 0x60A5FAFFu);
    return c;
}

;;CONSTRUCTOR
CardPanel CardPanel_4(string title, string subtitle, f32 width, f32 height)
{
    TextAtlas emptyAtlas;
    emptyAtlas.id = 0;
    emptyAtlas.pointer = nullptr;
    return CardPanel_6(emptyAtlas, emptyAtlas, title, subtitle, width, height);
}

;;DECONSTRUCT
fn CardPanel_destroy(CardPanel *card)
{
    if (!card)
        return;

    Panel p = CardPanel_baseMut(*card);
    if (!Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

Panel CardPanel_panel(CardPanel card)
{
    return (Panel ) CardPanel_baseConst(card);
}

Label CardPanel_titleLabel(CardPanel card)
{
    return CardPanel_titleField(card);
}

Label CardPanel_subtitleLabel(CardPanel card)
{
    return CardPanel_subField(card);
}

fn CardPanel_setAccent(CardPanel card, u32 accentRGBA)
{
    if (!card.pointer)
        return;

    CardPanel_setAccentField(card, accentRGBA);
    Panel p = CardPanel_baseMut(card);
    Panel_setBadge(p, Panel_width(p) - 22.0f, 20.0f, 6.0f,
                   accentRGBA, ColorRGBA_pack(255u, 255u, 255u, 90u));
    Panel_setHoverStyle(p, accentRGBA, 2.0f, -2.0f);
}

fn (CardPanel_setTitle)(CardPanel card, string title)
{
    if (!card.pointer)
        return;

    Label tl = CardPanel_titleField(card);
    Label sl = CardPanel_subField(card);
    Label_setText(tl, title);
    if (tl.pointer && sl.pointer)
        Label_setOffset(sl, 16.0f, 10.0f + Label_height(tl) + 4.0f);
}

fn CardPanel_setTitleArgs(CardPanel card, const PrintArg *args, bytes count)
{
    if (!card.pointer)
        return;

    Label tl = CardPanel_titleField(card);
    Label sl = CardPanel_subField(card);
    Label_setTextArgs(tl, args, count);
    if (tl.pointer && sl.pointer)
        Label_setOffset(sl, 16.0f, 10.0f + Label_height(tl) + 4.0f);
}

fn (CardPanel_setSubtitle)(CardPanel card, string subtitle)
{
    if (!card.pointer)
        return;

    Label_setText(CardPanel_subField(card), subtitle);
}

fn CardPanel_setSubtitleArgs(CardPanel card, const PrintArg *args, bytes count)
{
    if (!card.pointer)
        return;

    Label_setTextArgs(CardPanel_subField(card), args, count);
}

fn CardPanel_setSubtitleVisible(CardPanel card, bool visible)
{
    if (!card.pointer)
        return;

    Label_setVisible(CardPanel_subField(card), visible);
}

bool CardPanel_setBodyImage(CardPanel card, GraphicsImage image, i32 offsetX, i32 offsetY)
{
    if (!card.pointer)
        return false;

    Panel p = CardPanel_baseMut(card);
    Panel_clearImages(p);
    return Panel_addImage(p, image, offsetX, offsetY);
}
