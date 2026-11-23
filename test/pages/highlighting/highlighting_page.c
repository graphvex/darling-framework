/**
 * darling/test/pages/highlighting/highlighting_page.c -- placeholder page for
 * text selection, caret placement, and highlight quads.
 */

#include "vex.h"
#include "pages/highlighting/highlighting_page.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct HighlightingPage {
    Panel *root;
};

;;DEFINITION
/** Placeholder demo page for upcoming glyph hit-testing and text highlighting. */

;;OVERVIEW
/**
 * CLASS: HighlightingPage (test/pages/highlighting/highlighting_page.c)
 * Renders a planned-subsystem card describing upcoming text selection milestones.
 */

;;GETTER
static Panel *highlightGetRoot(const HighlightingPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn HighlightingPage_setRoot(HighlightingPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

/** Builds the Highlighting placeholder page. */
;;CONSTRUCTOR
HighlightingPage *HighlightingPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    HighlightingPage *page = (HighlightingPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(HighlightingPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(HighlightingPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_highlighting");
    HighlightingPage_setRoot(page, root);

    Label *hdr = Label("Text Highlighting (Planned)", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("Placeholder slot -- waiting on glyph-index hit-testing in collage/text",
                       ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (hdr) {
        Label_setFont(hdr, "Comic Sans MS", 24.0f, true);
        Label_setOffset(hdr, 24.0f, 18.0f);
        Panel_addLabel(root, hdr);
    }
    if (sub) {
        Label_setFont(sub, "Comic Sans MS", 14.0f, false);
        Label_setOffset(sub, 24.0f, 52.0f);
        Panel_addLabel(root, sub);
    }

    Panel *card = Panel(width - 48.0f, 220.0f);
    if (card) {
        Panel_setOffset(card, 24.0f, 108.0f);
        Panel_setRadius(card, 12.0f);
        Panel_setBackground(card, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(card, 0xFBBF24FFu, 1.5f);
        Panel_setBadge(card, width - 74.0f, 22.0f, 6.0f, 0xFBBF24FFu, ColorRGBA_pack(255u, 255u, 255u, 90u));

        Label *l1 = Label("Next milestones to light up this page:", ColorRGBA_pack(250u, 204u, 21u, 255u));
        Label *l2 = Label("1. Expose TextAtlas_hitIndex(atlas, text, x) in collage/text",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l3 = Label("2. Add drag-select anchor/focus range + selection RectBatch quad",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l4 = Label("3. Wire keyboard focus + copy shortcut in darling/frame",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        if (l1) { Label_setFont(l1, "Comic Sans MS", 18.0f, false); Label_setOffset(l1, 20.0f, 22.0f); Panel_addLabel(card, l1); }
        if (l2) { Label_setFont(l2, "Comic Sans MS", 14.0f, false); Label_setOffset(l2, 20.0f, 68.0f); Panel_addLabel(card, l2); }
        if (l3) { Label_setFont(l3, "Comic Sans MS", 14.0f, false); Label_setOffset(l3, 20.0f, 102.0f); Panel_addLabel(card, l3); }
        if (l4) { Label_setFont(l4, "Comic Sans MS", 14.0f, false); Label_setOffset(l4, 20.0f, 136.0f); Panel_addLabel(card, l4); }
        Panel_add(root, card);
    }

    return page;
}

;;DECONSTRUCT
fn HighlightingPage_destroy(HighlightingPage *page) {
    if (!page)
        return;
    Panel *root = highlightGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *HighlightingPage_panel(const HighlightingPage *page) {
    return page ? highlightGetRoot(page) : nullptr;
}
