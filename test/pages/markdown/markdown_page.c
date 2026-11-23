/**
 * darling/test/pages/markdown/markdown_page.c -- placeholder page for
 * darling/panel/markdown_panel once UTF-8 + line-wrapping land in collage/text.
 */

#include "vex.h"
#include "pages/markdown/markdown_page.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct MarkdownPage {
    Panel *root;
};

;;DEFINITION
/** Placeholder demo page for upcoming MarkdownPanel and UTF-8 word wrapping. */

;;OVERVIEW
/**
 * CLASS: MarkdownPage (test/pages/markdown/markdown_page.c)
 * Renders a planned-subsystem card describing upcoming MarkdownPanel milestones.
 */

;;GETTER
static Panel *markdownGetRoot(const MarkdownPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn MarkdownPage_setRoot(MarkdownPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

/** Builds the Markdown placeholder page. */
;;CONSTRUCTOR
MarkdownPage *MarkdownPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    MarkdownPage *page = (MarkdownPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(MarkdownPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(MarkdownPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_markdown");
    MarkdownPage_setRoot(page, root);

    Label *hdr = Label("Markdown (Planned)", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("Placeholder slot -- waiting on UTF-8 word-wrap + MarkdownPanel",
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
        Panel_setBorder(card, 0xA78BFAFFu, 1.5f);
        Panel_setBadge(card, width - 74.0f, 22.0f, 6.0f, 0xA78BFAFFu, ColorRGBA_pack(255u, 255u, 255u, 90u));

        Label *l1 = Label("Next milestones to light up this page:", ColorRGBA_pack(196u, 181u, 253u, 255u));
        Label *l2 = Label("1. Add UTF-8 + multi-line wrapping to collage/text",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l3 = Label("2. Implement MarkdownPanel over FlexPanel + ScrollPanel",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l4 = Label("3. Render headings, lists, inline code, and links live",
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
fn MarkdownPage_destroy(MarkdownPage *page) {
    if (!page)
        return;
    Panel *root = markdownGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *MarkdownPage_panel(const MarkdownPage *page) {
    return page ? markdownGetRoot(page) : nullptr;
}
