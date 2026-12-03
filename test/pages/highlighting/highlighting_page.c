/**
 * darling/test/pages/highlighting/highlighting_page.c -- interactive showcase
 * for Label drag-selection highlighting, word/char/newline wrapping, underlines,
 * mnemonics, and ligatures.
 */

#include "vex.h"
#include "pages/highlighting/highlighting_page.h"
#include "panel/flex_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

struct HighlightingPage {
    Panel root;
    FlexPanel pageFlow;
    Label selectLabel;
    Label dragStatus;
    utf8 statusBuf[128];
};

;;DEFINITION
/** Interactive showcase for scope-based TextDragEvent, balanced hitboxes, and Label features. */

;;OVERVIEW
/**
 * CLASS: HighlightingPage (test/pages/highlighting/highlighting_page.c)
 * Strictly nested FlexPanel(FLEX_COLUMN) hosting a multi-label TextDragEvent
 * scope card (9px/20px/32px) and underline/mnemonic/ligature/wrap demos.
 */

;;GETTER
static Panel highlightGetRoot(const HighlightingPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn HighlightingPage_setRoot(HighlightingPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;GETTER
static FlexPanel highlightGetFlow(const HighlightingPage *p)
{
    return p ? (*p).pageFlow : FlexPanel_zero();
}
;;SETTER
static fn HighlightingPage_setFlow(HighlightingPage *p, FlexPanel flow)
{
    if (p)
        (*p).pageFlow = flow;
}
;;SETTER
static fn HighlightingPage_setSelectLabel(HighlightingPage *p, Label lbl)
{
    if (p)
        (*p).selectLabel = lbl;
}
;;GETTER
static Label highlightGetStatus(const HighlightingPage *p)
{
    return p ? (*p).dragStatus : Label_zero();
}
;;SETTER
static fn HighlightingPage_setStatus(HighlightingPage *p, Label lbl)
{
    if (p)
        (*p).dragStatus = lbl;
}
;;GETTER
static utf8 *highlightGetStatusBuf(HighlightingPage *p)
{
    return p ? (*p).statusBuf : nullptr;
}

;;GETTER
static bool textDragIsDragging(const TextDragEvent *ev)
{
    return ev ? (*ev).dragging : false;
}
;;GETTER
static u32 textDragSelectedLabels(const TextDragEvent *ev)
{
    return ev ? (*ev).selectedLabels : 0u;
}
;;GETTER
static i32 textDragAnchorIndex(const TextDragEvent *ev)
{
    return ev ? (*ev).anchorIndex : 0;
}
;;GETTER
static i32 textDragFocusIndex(const TextDragEvent *ev)
{
    return ev ? (*ev).focusIndex : 0;
}

/** Updates the TextDragEvent status readout whenever the user drags inside scopeCard. */
static fn onScopeTextDrag([[maybe_unused]] Panel panel, const TextDragEvent *ev, any ud) {
    HighlightingPage *page = (HighlightingPage*) ud;
    if (!page || !ev)
        return;
    Label st = highlightGetStatus(page);
    utf8 *buf = highlightGetStatusBuf(page);
    if (!st.pointer || !buf)
        return;
    snprintf(buf, 128u, "TextDragEvent: %s | labels=%u | span=[%d..%d]",
             textDragIsDragging(ev) ? "dragging" : "released",
             textDragSelectedLabels(ev), textDragAnchorIndex(ev), textDragFocusIndex(ev));
    Label_setText(st, buf);
}

/** Builds the strictly nested Highlighting & Scope TextDragEvent showcase page. */
;;CONSTRUCTOR
HighlightingPage *HighlightingPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    HighlightingPage *page = (HighlightingPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(HighlightingPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(HighlightingPage));

    f32 pageH = height > 840.0f ? height : 840.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setTag(root, "page_highlighting");
    HighlightingPage_setRoot(page, root);
    HighlightingPage_setFlow(page, flow);

    Panel_setRadius(FlexPanel_panel(flow), 0.0f);
    Panel_setBackground(FlexPanel_panel(flow), ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(FlexPanel_panel(flow), true);
    FlexPanel_setPadding(flow, 24.0f, 18.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel headerBox = Panel(innerW, 84.0f);
    if (headerBox.pointer) {
        Panel_setBackground(headerBox, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label hdr = Label("Text Highlighting & Scope Drag", ColorRGBA_pack(236u, 243u, 255u, 255u));
        Label sub = Label("Drag anywhere inside the scope card (even from margins) across 9px, 20px, and 32px text",
                           ColorRGBA_pack(148u, 174u, 214u, 255u));
        if (hdr.pointer) {
            Label_setFont(hdr, "Comic Sans MS", 34.0f, true);
            Label_setOffset(hdr, 0.0f, 0.0f);
            Panel_addLabel(headerBox, hdr);
        }
        if (sub.pointer) {
            Label_setFont(sub, "Comic Sans MS", 20.0f, false);
            Label_setOffset(sub, 0.0f, 48.0f);
            Panel_addLabel(headerBox, sub);
        }
        FlexPanel_add(flow, headerBox);
    }

    Panel selectCard = Panel(innerW, 286.0f);
    if (selectCard.pointer) {
        Panel_setRadius(selectCard, 6.0f);
        Panel_setBackground(selectCard, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(selectCard, 0x60A5FAFFu, 1.5f);
        Panel_onTextDrag(selectCard, onScopeTextDrag, page);

        Label tiny = Label("9px tiny caption -- balanced 24px vertical grab band so single-digit text stays easy to hit.",
                            ColorRGBA_pack(148u, 174u, 214u, 255u));
        Label sel = Label(
            "Drag-select across this word-wrapped paragraph or pull straight down from the tiny caption into the large header below.",
            ColorRGBA_pack(226u, 236u, 255u, 255u));
        Label big = Label("32px Large Header (non-scalar capped hitbox)",
                           ColorRGBA_pack(250u, 204u, 21u, 255u));
        Label status = Label("TextDragEvent: bare (drag anywhere in this card)",
                              ColorRGBA_pack(52u, 211u, 153u, 255u));
        f32 sy = 20.0f;
        if (tiny.pointer) {
            Label_setFont(tiny, "Helvetica Neue", 9.0f, false);
            Label_setHighlightable(tiny, true);
            Label_setOffset(tiny, 22.0f, sy);
            Panel_addLabel(selectCard, tiny);
            sy += Label_height(tiny) + 20.0f;
        }
        if (sel.pointer) {
            Label_setFont(sel, "Comic Sans MS", 22.0f, false);
            Label_setWrap(sel, LABEL_WRAP_WORD);
            Label_setMaxWidth(sel, innerW - 44.0f);
            Label_setHighlightable(sel, true);
            Label_setOffset(sel, 22.0f, sy);
            Panel_addLabel(selectCard, sel);
            HighlightingPage_setSelectLabel(page, sel);
            sy += Label_height(sel) + 18.0f;
        }
        if (big.pointer) {
            Label_setFont(big, "Helvetica Neue", 32.0f, true);
            Label_setHighlightable(big, true);
            Label_setOffset(big, 22.0f, sy);
            Panel_addLabel(selectCard, big);
            sy += Label_height(big) + 18.0f;
        }
        if (status.pointer) {
            Label_setFont(status, "Menlo", 14.0f, false);
            Label_setOffset(status, 22.0f, sy);
            Panel_addLabel(selectCard, status);
            HighlightingPage_setStatus(page, status);
        }
        FlexPanel_add(flow, selectCard);
    }

    Panel featCard = Panel(innerW, 290.0f);
    if (featCard.pointer) {
        Panel_setRadius(featCard, 6.0f);
        Panel_setBackground(featCard, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(featCard, 0xFBBF24FFu, 1.5f);

        Label uLbl = Label("Underlined Label (Label_setUnderline)", ColorRGBA_pack(250u, 204u, 21u, 255u));
        Label mLbl = Label("Save Document (Mnemonic 'S')", ColorRGBA_pack(52u, 211u, 153u, 255u));
        Label ligLbl = Label("Ligatures: fi fl ff == != <= >=\nExplicit newline (LABEL_WRAP_NONE)",
                              ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label charLbl = Label("CharacterWrapWithoutSpacesDemo1234567890",
                               ColorRGBA_pack(244u, 114u, 182u, 255u));

        f32 y = 18.0f;
        if (uLbl.pointer) {
            Label_setFont(uLbl, "Comic Sans MS", 24.0f, false);
            Label_setUnderline(uLbl, true);
            Label_setOffset(uLbl, 20.0f, y);
            Panel_addLabel(featCard, uLbl);
            y += Label_height(uLbl) + 10.0f;
        }
        if (mLbl.pointer) {
            Label_setFont(mLbl, "Comic Sans MS", 24.0f, false);
            Label_setMnemonic(mLbl, 'S');
            Label_setOffset(mLbl, 20.0f, y);
            Panel_addLabel(featCard, mLbl);
            y += Label_height(mLbl) + 10.0f;
        }
        if (ligLbl.pointer) {
            Label_setFont(ligLbl, "Menlo", 20.0f, false);
            Label_setLigatures(ligLbl, true);
            Label_setWrap(ligLbl, LABEL_WRAP_NONE);
            Label_setOffset(ligLbl, 20.0f, y);
            Panel_addLabel(featCard, ligLbl);
            y += Label_height(ligLbl) + 10.0f;
        }
        if (charLbl.pointer) {
            Label_setFont(charLbl, "Menlo", 20.0f, false);
            Label_setWrap(charLbl, LABEL_WRAP_CHAR);
            Label_setMaxWidth(charLbl, 360.0f);
            Label_setOffset(charLbl, 20.0f, y);
            Panel_addLabel(featCard, charLbl);
        }
        FlexPanel_add(flow, featCard);
    }

    return page;
}

;;DECONSTRUCT
fn HighlightingPage_destroy(HighlightingPage *page) {
    if (!page)
        return;
    FlexPanel _fl = highlightGetFlow(page);
    FlexPanel_destroy(&_fl);
    Panel root = highlightGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);
    MemoryArena_free(Darling_arena(), page);
}

Panel HighlightingPage_panel(const HighlightingPage *page) {
    return page ? highlightGetRoot(page) : Panel_zero();
}
