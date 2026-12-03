#include "vex.h"
#include "pages/markdown/markdown_page.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkdownPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing MarkdownPanel rendering three
 * switchable dialects: Default (CommonMark + forgiving tables), GitHub
 * (strict GFM tables, [!NOTE]/[!WARNING] alerts, interactive task checkboxes,
 * and strikethrough), and Discord (clickable ||spoilers||, -# subtext,
 * __underline__, <t:unix:R> timestamps, @/# mentions, and literal pipes).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MarkdownPage (test/pages/markdown/markdown_page.c)
 * ============================================================================
 * Scrollable column hosting interactive flavor switcher controls and a live
 * MarkdownPanel widget.
 *
 * --CONSTRUCTORS-------------------------
 * public   MarkdownPage_3(...)           builds the MarkdownPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   MarkdownPage_destroy(...)     frees page wrapper and unmounted root
 * public   MarkdownPage_panel(...)       returns root Panel  public   MarkdownPage_markdownPanel    returns live MarkdownPanel widget
 * private  mdSampleForFlavor(...)        returns curated Markdown sample text
 * private  mdApplyFlavor(...)            switches flavor and updates UI state
 * private  onFlavorDefault(...)          selects MARKDOWN_FLAVOR_DEFAULT
 * private  onFlavorGithub(...)           selects MARKDOWN_FLAVOR_GITHUB
 * private  onFlavorDiscord(...)          selects MARKDOWN_FLAVOR_DISCORD
 *
 * --GETTERS------------------------------
 * private  mdGetRoot(...)                borrows root Panel  private  mdGetPanel(...)               borrows MarkdownPanel  private  mdGetFlavorBtn(...)           borrows flavor Button 0..2
 * private  mdGetReadout(...)             borrows active flavor Label 
 * --SETTERS------------------------------
 * private  mdSetRoot(...)                stores root Panel  private  mdSetFlow(...)                stores flow FlexPanel  private  mdSetPanel(...)               stores MarkdownPanel  private  mdSetFlavorBtn(...)           stores flavor Button 0..2
 * private  mdSetReadout(...)             stores active flavor Label  private  mdSetActiveFlavor(...)        stores active MarkdownFlavor
 * ============================================================================
 */

;;GETTER
static Panel mdGetRoot(const MarkdownPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn mdSetRoot(MarkdownPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn mdSetFlow(MarkdownPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static MarkdownPanel mdGetPanel(const MarkdownPage *p)
{
    if (!p)
        return MarkdownPanel_zero();

    return (*p).md;
}

;;SETTER
static fn mdSetPanel(MarkdownPage *p, MarkdownPanel mp)
{
    if (p)
        (*p).md = mp;
}

;;GETTER
static Button mdGetFlavorBtn(const MarkdownPage *p, u32 idx)
{
    if (!p || idx >= 3u)
        return Button_zero();

    return (*p).flavorBtns[idx];
}

;;SETTER
static fn mdSetFlavorBtn(MarkdownPage *p, u32 idx, Button btn)
{
    if (p && idx < 3u)
        (*p).flavorBtns[idx] = btn;
}

;;GETTER
static Label mdGetReadout(const MarkdownPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).flavorReadout;
}

;;SETTER
static fn mdSetReadout(MarkdownPage *p, Label lbl)
{
    if (p)
        (*p).flavorReadout = lbl;
}

;;SETTER
static fn mdSetActiveFlavor(MarkdownPage *p, MarkdownFlavor flavor)
{
    if (p)
        (*p).activeFlavor = flavor;
}

static string mdSampleForFlavor(MarkdownFlavor flavor)
{
    if (flavor == MARKDOWN_FLAVOR_GITHUB) {
        return
            "# GitHub Flavored Markdown (Strict GFM)\n"
            "Supports GFM callouts, interactive task checkboxes, ~~strikethrough~~, and strict pipe tables.\n\n"
            "> [!NOTE]\n"
            "> Strict GFM alerts highlight architectural notes with semantic borders and inline formatting.\n\n"
            "> [!WARNING]\n"
            "> Purposefully malformed pipe tables below are rejected when separator rows or column counts do not match.\n\n"
            "## Release Checklist (Click Boxes to Toggle)\n"
            "- [x] Enforce single `MemoryArena` per repository\n"
            "- [ ] Verify strict GFM table validation across dialects\n"
            "- [x] Replace legacy ~~Class_create~~ constructors with `CONSTRUCTOR_DISPATCH`\n\n"
            "## Valid Strict GFM Table\n"
            "| Target | ABI | Status |\n"
            "| :--- | :---: | ---: |\n"
            "| Apple Silicon | arm64 | Ready |\n"
            "| Linux x86_64 | amd64 | Ready |\n\n"
            "## Malformed Tables (Visibly Refused by Strict GFM)\n"
            "| Missing | Separator | Columns |\n"
            "| Plain | Text | Fallback |\n\n"
            "| Two Cols | Header |\n"
            "| --- | --- | --- |\n"
            "| Mismatched | Separator |\n";
    }

    if (flavor == MARKDOWN_FLAVOR_DISCORD) {
        return
            "# Discord Flavor Showcase\n"
            "-# Edited <t:1764200000:R> in #darling-ui by @vex\n\n"
            "Hello @vex -- check #darling-ui for __underlined spec notes__ and click ||redacted secret key|| to reveal!\n\n"
            "Scheduled milestone: <t:1764200000:R> with ||second hidden token|| inline.\n\n"
            "> Discord quote bar with __underline__ and ||spoiler inside quote||.\n\n"
            "### Pipe Syntax Stays Plain Text (No Tables in Discord)\n"
            "| a | b |\n"
            "| --- | --- |\n"
            "| literal | pipes |\n";
    }

    return
        "# Darling C23 Architecture\n"
        "Welcome to **MarkdownPanel * with *UTF-8 word-wrapping* and `inline code` spans.\n\n"
        "## Key Design Laws\n"
        "- Single `MemoryArena` per repository backed by `re`'s `MemoryPool`\n"
        "- Zero `malloc`/`free` outside `vex/re/nio/mem.c`\n"
        "- Analytic SDF rounded corners via `Panel_setCornerRadii`\n\n"
        "> Hot paths allocate zero bytes and emit zero logs.\n\n"
        "---\n\n"
        "### Sample C23 Constructor\n"
        "```c\n"
        "Panel card = Panel(320.0f, 180.0f);\n"
        "Panel_setRadius(card, 6.0f);\n"
        "Panel_setBackground(card, ColorRGBA_pack(19u, 26u, 42u, 255u));\n"
        "```\n\n"
        "### Layer Summary (Forgiving Pipe Table)\n"
        "| Layer | Responsibility | Arena |\n"
        "| --- | --- | --- |\n"
        "| re | MemoryPool & OS primitives | Pool |\n"
        "| lifetime | Window, MenuBar, StatusBarItem | Lifetime_arena |\n"
        "| darling | Panels, Layouts, Overlays | Darling_arena |\n";
}

static fn mdApplyFlavor(MarkdownPage *page, MarkdownFlavor flavor)
{
    if (!page)
        return;

    mdSetActiveFlavor(page, flavor);
    for (u32 i = 0u; i < 3u; i++) {
        Button b = mdGetFlavorBtn(page, i);
        if (b.pointer)
            Button_setActive(b, i == (u32) flavor);
    }

    Label ro = mdGetReadout(page);
    if (ro.pointer) {
        string label = flavor == MARKDOWN_FLAVOR_GITHUB ? "Flavor: GITHUB (Strict GFM)"
                     : flavor == MARKDOWN_FLAVOR_DISCORD ? "Flavor: DISCORD (Spoilers)"
                     : "Flavor: DEFAULT (CommonMark)";
        Label_setText(ro, label);
    }

    MarkdownPanel mp = mdGetPanel(page);
    if (mp.pointer) {
        MarkdownPanel_setFlavor(mp, flavor);
        MarkdownPanel_setMarkdown(mp, mdSampleForFlavor(flavor));
    }
}

static fn onFlavorDefault([[maybe_unused]] Button btn, any ud)
{
    mdApplyFlavor((MarkdownPage*) ud, MARKDOWN_FLAVOR_DEFAULT);
}

static fn onFlavorGithub([[maybe_unused]] Button btn, any ud)
{
    mdApplyFlavor((MarkdownPage*) ud, MARKDOWN_FLAVOR_GITHUB);
}

static fn onFlavorDiscord([[maybe_unused]] Button btn, any ud)
{
    mdApplyFlavor((MarkdownPage*) ud, MARKDOWN_FLAVOR_DISCORD);
}

static Button makeMdFlavorBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 36.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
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

    f32 pageH = height > 1200.0f ? height : 1200.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_markdown");
    mdSetRoot(page, root);
    mdSetFlow(page, flow);

    Panel flowPanel = FlexPanel_panel(flow);
    Panel_setRadius(flowPanel, 0.0f);
    Panel_setBackground(flowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flowPanel, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flowPanel);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("MarkdownPanel -- Flavored Block & Inline Renderer",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Switch between CommonMark Default, strict GitHub (GFM alerts + task lists), and Discord (spoilers + subtext)",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel flavorBar = Panel(innerW, 88.0f);
    if (flavorBar.pointer) {
        Panel_setRadius(flavorBar, 6.0f);
        Panel_setBackground(flavorBar, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(flavorBar, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.5f);

        FlexPanel btnRow = FlexPanel(FLEX_ROW, innerW - 28.0f, 36.0f);
        if (btnRow.pointer) {
            Panel rowPanel = FlexPanel_panel(btnRow);
            Panel_setLocation(rowPanel, 14.0f, 10.0f);
            Panel_setBackground(rowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(btnRow, 10.0f);
            FlexPanel_setAlign(btnRow, FLEX_CENTER);

            Button b0 = makeMdFlavorBtn("Default (CommonMark)", onFlavorDefault, page);
            Button b1 = makeMdFlavorBtn("GitHub (Strict GFM)", onFlavorGithub, page);
            Button b2 = makeMdFlavorBtn("Discord (Spoilers)", onFlavorDiscord, page);
            mdSetFlavorBtn(page, 0u, b0);
            mdSetFlavorBtn(page, 1u, b1);
            mdSetFlavorBtn(page, 2u, b2);
            if (b0.pointer)
                FlexPanel_add(btnRow, b0);
            if (b1.pointer)
                FlexPanel_add(btnRow, b1);
            if (b2.pointer)
                FlexPanel_add(btnRow, b2);

            Panel_add(flavorBar, rowPanel);
        }

        Label ro = Label("Flavor: DEFAULT (CommonMark)", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 56.0f);
            Panel_addLabel(flavorBar, ro);
            mdSetReadout(page, ro);
        }
        FlexPanel_add(flow, flavorBar);
    }

    MarkdownPanel mp = MarkdownPanel(innerW, 920.0f);
    if (mp.pointer) {
        Panel mpPanel = MarkdownPanel_panel(mp);
        Panel_setRadius(mpPanel, 6.0f);
        Panel_setBackground(mpPanel, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(mpPanel, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
        MarkdownPanel_setFontFamily(mp, "Helvetica Neue");
        MarkdownPanel_setMonoFamily(mp, "Menlo");
        MarkdownPanel_setBaseFontSize(mp, 16.0f);

        FlexPanel_add(flow, mpPanel);
        mdSetPanel(page, mp);
    }

    mdApplyFlavor(page, MARKDOWN_FLAVOR_DEFAULT);
    return page;
}

;;DECONSTRUCT
fn MarkdownPage_destroy(MarkdownPage *page)
{
    if (!page)
        return;

    Panel root = mdGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel MarkdownPage_panel(const MarkdownPage *page)
{
    return mdGetRoot(page);
}

MarkdownPanel MarkdownPage_markdownPanel(const MarkdownPage *page)
{
    return mdGetPanel(page);
}
