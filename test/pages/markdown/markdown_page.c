#include "vex.h"
#include "pages/markdown/markdown_page.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkdownPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing MarkdownPanel rendering real
 * Markdown with headings, bold/italic/inline code, fenced C23 code blocks,
 * blockquotes, lists, horizontal rules, and an embedded pipe TablePanel.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MarkdownPage (test/pages/markdown/markdown_page.c)
 * ============================================================================
 * Scrollable column hosting a live MarkdownPanel populated with rich C23
 * documentation Markdown.
 *
 * --CONSTRUCTORS-------------------------
 * public   MarkdownPage_3(...)       builds the MarkdownPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   MarkdownPage_destroy(...) frees page wrapper and unmounted root
 * public   MarkdownPage_panel(...)   returns root Panel
 *
 * --GETTERS------------------------------
 * private  mdGetRoot(...)            borrows root Panel
 *
 * --SETTERS------------------------------
 * private  mdSetRoot(...)            stores root Panel
 * private  mdSetFlow(...)            stores flow FlexPanel
 * private  mdSetPanel(...)           stores MarkdownPanel
 * ============================================================================
 */

;;GETTER
static Panel *mdGetRoot(const MarkdownPage *p)
{
    if (!p)
        return nullptr;

    return (*p).root;
}

;;SETTER
static fn mdSetRoot(MarkdownPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn mdSetFlow(MarkdownPage *p, FlexPanel *flow)
{
    if (p)
        (*p).flow = flow;
}

;;SETTER
static fn mdSetPanel(MarkdownPage *p, MarkdownPanel *mp)
{
    if (p)
        (*p).md = mp;
}

;;CONSTRUCTOR
MarkdownPage *MarkdownPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    MarkdownPage *page = (MarkdownPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(MarkdownPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(MarkdownPage));

    f32 pageH = height > 960.0f ? height : 960.0f;
    Panel *root = Panel(width, pageH);
    FlexPanel *flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root || !flow) {
        Panel_destroy(root);
        FlexPanel_destroy(flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_markdown");
    mdSetRoot(page, root);
    mdSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel *hdr = Panel(innerW, 68.0f);
    if (hdr) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label *t = Label("MarkdownPanel -- Live Block & Inline Renderer",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label *s = Label("Headings, bold/italic, inline code, fenced C23 blocks, blockquotes, lists, rules, and embedded TablePanel",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    MarkdownPanel *mp = MarkdownPanel(innerW, 780.0f);
    if (mp) {
        Panel_setRadius(mp, 12.0f);
        Panel_setBackground(mp, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(mp, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
        MarkdownPanel_setFontFamily(mp, "Helvetica Neue");
        MarkdownPanel_setMonoFamily(mp, "Menlo");
        MarkdownPanel_setBaseFontSize(mp, 16.0f);

        static string sampleMd =
            "# Darling C23 Architecture\n"
            "Welcome to **MarkdownPanel** with *UTF-8 word-wrapping* and `inline code` spans.\n\n"
            "## Key Design Laws\n"
            "- Single `MemoryArena` per repository backed by `re`'s `MemoryPool`\n"
            "- Zero `malloc`/`free` outside `vex/re/nio/mem.c`\n"
            "- Analytic SDF rounded corners via `Panel_setCornerRadii`\n\n"
            "> Hot paths allocate zero bytes and emit zero logs.\n\n"
            "---\n\n"
            "### Sample C23 Constructor\n"
            "```c\n"
            "Panel *card = Panel(320.0f, 180.0f);\n"
            "Panel_setRadius(card, 14.0f);\n"
            "Panel_setBackground(card, ColorRGBA_pack(19u, 26u, 42u, 255u));\n"
            "```\n\n"
            "### Layer Summary\n"
            "| Layer | Responsibility | Arena |\n"
            "| --- | --- | --- |\n"
            "| re | MemoryPool & OS primitives | Pool |\n"
            "| lifetime | Window, MenuBar, StatusBarItem | Lifetime_arena |\n"
            "| darling | Panels, Layouts, Overlays | Darling_arena |\n";

        MarkdownPanel_setMarkdown(mp, sampleMd);
        FlexPanel_add(flow, mp);
        mdSetPanel(page, mp);
    }

    return page;
}

;;DECONSTRUCT
fn MarkdownPage_destroy(MarkdownPage *page)
{
    if (!page)
        return;

    Panel *root = mdGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);

    MemoryArena_free(Darling_arena(), page);
}

Panel *MarkdownPage_panel(const MarkdownPage *page)
{
    return mdGetRoot(page);
}
