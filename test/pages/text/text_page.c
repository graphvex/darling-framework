/**
 * darling/test/pages/text/text_page.c -- showcases CoreText R8 glyph atlases
 * across multiple families, weights, sizes, and colors via Swing-style Labels.
 */

#include "vex.h"
#include "pages/text/text_page.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct TextPage {
    Panel *root;
};

;;DEFINITION
/** Showcases CoreText R8 glyph atlases across font families, weights, and sizes. */

;;OVERVIEW
/**
 * CLASS: TextPage (test/pages/text/text_page.c)
 * Mounts three typography specimen cards demonstrating Label_setFont and scaling.
 */

;;GETTER
static Panel *textGetRoot(const TextPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn TextPage_setRoot(TextPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

/** Helper to add a styled specimen card with a header and two sample lines. */
static bool addSpecimen(Panel *parent, f32 x, f32 y, f32 w, f32 h, u32 borderRGBA,
                        const utf8 *tagText,
                        const utf8 *line1Family, f32 line1Size, bool line1Bold,
                        const utf8 *line1Text, u32 line1RGBA,
                        const utf8 *line2Family, f32 line2Size, bool line2Bold,
                        const utf8 *line2Text, u32 line2RGBA) {
    Panel *card = Panel(w, h);
    if (!card)
        return false;
    Panel_setOffset(card, x, y);
    Panel_setRadius(card, 12.0f);
    Panel_setBackground(card, ColorRGBA_pack(24u, 33u, 52u, 255u));
    Panel_setBorder(card, borderRGBA, 1.5f);

    Label *tag = Label(tagText, ColorRGBA_pack(148u, 174u, 214u, 255u));
    Label *l1 = Label(line1Text, line1RGBA);
    Label *l2 = Label(line2Text, line2RGBA);
    if (tag) {
        Label_setFont(tag, "Comic Sans MS", 14.0f, false);
        Label_setOffset(tag, 18.0f, 12.0f);
        Panel_addLabel(card, tag);
    }
    if (l1) {
        Label_setFont(l1, line1Family, line1Size, line1Bold);
        Label_setOffset(l1, 18.0f, 38.0f);
        Panel_addLabel(card, l1);
    }
    if (l2) {
        Label_setFont(l2, line2Family, line2Size, line2Bold);
        Label_setOffset(l2, 18.0f, 88.0f);
        Panel_addLabel(card, l2);
    }
    return Panel_add(parent, card);
}

/** Builds the Text & Typography showcase page. */
;;CONSTRUCTOR
TextPage *TextPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    TextPage *page = (TextPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TextPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(TextPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_text");
    TextPage_setRoot(page, root);

    Label *hdr = Label("Text & Typography", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("CoreText R8_UNORM glyph atlases scaled by Frame_scale + Label_setFont",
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

    f32 cardW = width - 48.0f;
    addSpecimen(root, 24.0f, 92.0f, cardW, 134.0f, 0x60A5FAFFu,
                "Comic Sans MS (34pt Bold + 18pt Regular)",
                "Comic Sans MS", 34.0f, true, "The quick brown fox jumps over 123!",
                ColorRGBA_pack(250u, 204u, 21u, 255u),
                "Comic Sans MS", 18.0f, false, "Real CoreText outlines baked into a 1-byte R8 alpha atlas.",
                ColorRGBA_pack(226u, 236u, 255u, 255u));

    addSpecimen(root, 24.0f, 242.0f, cardW, 134.0f, 0x34D399FFu,
                "Helvetica Neue (22pt Regular)",
                "Helvetica Neue", 22.0f, false, "Clean UI sans-serif specimen: Aa Bb Cc 0123456789",
                ColorRGBA_pack(167u, 243u, 208u, 255u),
                "Comic Sans MS", 14.0f, false, "Bilinear alpha filtering + linear-light premultiplied blending.",
                ColorRGBA_pack(186u, 212u, 242u, 255u));

    addSpecimen(root, 24.0f, 392.0f, cardW, 134.0f, 0xF472B6FFu,
                "Menlo Monospace (16pt Regular)",
                "Menlo", 16.0f, false, "Panel *p = Panel(320.0f, 180.0f);  // zero arrow sugar",
                ColorRGBA_pack(249u, 168u, 212u, 255u),
                "Menlo", 15.0f, false, "Label *l = Label(\"Auto\"); Label_setFontSize(l, 18.0f);",
                ColorRGBA_pack(196u, 181u, 253u, 255u));

    return page;
}

;;DECONSTRUCT
fn TextPage_destroy(TextPage *page) {
    if (!page)
        return;
    Panel *root = textGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *TextPage_panel(const TextPage *page) {
    return page ? textGetRoot(page) : nullptr;
}
