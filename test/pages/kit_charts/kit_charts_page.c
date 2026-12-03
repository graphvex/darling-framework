#include "vex.h"
#include "pages/kit_charts/kit_charts_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: KitChartsPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing the Darling UI Kit (Badge, Pill,
 * Chip, Avatar, Kbd, StatCard, Separator, Breadcrumb, Pagination), disclosure
 * containers (Accordion, SectionPanel), multi-span RichLabel, live vector
 * Canvas, multi-mode Plot (Line / Bar / Area / Sparkline), and Dark / Light /
 * High-Contrast Theme token comparison strips.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: KitChartsPage (test/pages/kit_charts/kit_charts_page.c)
 * ============================================================================
 * Scrollable column hosting six cohesive cards covering status badges/pills/
 * chips/avatars/kbd, KPI stat cards with embedded sparkline, navigation &
 * collapsible containers, rich text spans, live vector Canvas + multi-mode
 * Plot, and Dark/Light/High-Contrast Theme token badges.
 *
 * --FIELDS-------------------------------
 * private  Panel root         owns Panel tree, 1:1
 * private  FlexPanel flow         borrows vertical FlexPanel child, 1:1
 * private  Chip chips[]      borrows 4 Chip children, 1:N
 * private  Breadcrumb bc           borrows Breadcrumb child, 1:1
 * private  Pagination pg           borrows Pagination child, 1:1
 * private  Accordion accordion    borrows Accordion child, 1:1
 * private  SectionPanel sec          borrows SectionPanel child, 1:1
 * private  RichLabel richLabel    borrows RichLabel child, 1:1
 * private  Canvas canvas       borrows Canvas child, 1:1
 * private  Plot plot         borrows Plot child, 1:1
 * private  Label readout      borrows readout Label child, 1:1
 * private  utf8          readoutBuf[] formatted readout buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   KitChartsPage_3(...)       builds the UI Kit & Charts exhibit
 *
 * --FUNCTIONS----------------------------
 * public   KitChartsPage_destroy(...) frees page wrapper and unmounted root
 * public   KitChartsPage_panel(...)   returns root Panel  private  kcSyncStatus(...)          writes status text to readout
 * private  addKcLabel(...)            adds styled card heading Label  private  makeKcBtn(...)             builds compact action Button  private  makeSectionBody(...)       builds compact Panel for Accordion/Section
 * private  populateBreadcrumb(...)    populates 4-level Breadcrumb path
 * private  buildThemeStripCard(...)   builds Dark/Light/HC Theme badge preview
 * private  onChipClick(...)           toggles Chip selection state
 * private  onChipRemove(...)          hides removable Chip and updates readout
 * private  onRestoreChips(...)        restores visibility on all Chips
 * private  onBreadcrumbClick(...)     pops Breadcrumb path to clicked item
 * private  onResetBreadcrumb(...)     restores full 4-item Breadcrumb path
 * private  onPaginationChange(...)    reports selected page number
 * private  onAccordionChange(...)     reports expanded Accordion section
 * private  onSectionToggle(...)       reports SectionPanel collapse/expand
 * private  onRichLinkClick(...)       reports clicked RichLabel URL
 * private  onRichSpoilerToggle(...)   reports RichLabel spoiler toggle
 * private  setChartMode(...)          switches PlotMode and updates readout
 * private  onModeLine(...)            switches Plot to PLOT_LINE
 * private  onModeBar(...)             switches Plot to PLOT_BAR
 * private  onModeArea(...)            switches Plot to PLOT_AREA
 * private  onModeSpark(...)           switches Plot to PLOT_SPARKLINE
 *
 * --GETTERS------------------------------
 * public   KitChartsPage_plot(...)      borrows Plot widget
 * public   KitChartsPage_richLabel(...) borrows RichLabel widget
 * private  kcThemeGraphics(...)         borrows Graphics from DemoTheme
 * private  kcThemeArena(...)            borrows ImageArena from DemoTheme
 * private  kcGetRoot(...)               borrows root Panel  private  kcGetChip(...)               borrows Chip at index
 * private  kcGetBreadcrumb(...)         borrows Breadcrumb  private  kcGetPlot(...)               borrows Plot  private  kcGetRichLabel(...)          borrows RichLabel  private  kcGetReadout(...)            borrows readout Label  private  kcGetBuf(...)                borrows readoutBuf
 *
 * --SETTERS------------------------------
 * private  kcSetRoot(...)               stores root Panel  private  kcSetFlow(...)               stores flow FlexPanel  private  kcSetChip(...)               stores Chip at index
 * private  kcSetBreadcrumb(...)         stores Breadcrumb  private  kcSetPagination(...)         stores Pagination  private  kcSetAccordion(...)          stores Accordion  private  kcSetSection(...)            stores SectionPanel  private  kcSetRichLabel(...)          stores RichLabel  private  kcSetCanvas(...)             stores Canvas  private  kcSetPlot(...)               stores Plot  private  kcSetReadout(...)            stores readout Label  ============================================================================
 */

;;GETTER
static Graphics kcThemeGraphics(const DemoTheme *t)
{
    if (!t)
    {
        Graphics _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).graphics;
}

;;GETTER
static ImageArena kcThemeArena(const DemoTheme *t)
{
    if (!t)
    {
        ImageArena _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).assetArena;
}

;;GETTER
static Panel kcGetRoot(const KitChartsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn kcSetRoot(KitChartsPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn kcSetFlow(KitChartsPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Chip kcGetChip(const KitChartsPage *p, u32 idx)
{
    if (!p || idx >= 4u)
        return Chip_zero();

    return (*p).chips[idx];
}

;;SETTER
static fn kcSetChip(KitChartsPage *p, u32 idx, Chip chip)
{
    if (!p || idx >= 4u)
        return;

    (*p).chips[idx] = chip;
}

;;GETTER
static Breadcrumb kcGetBreadcrumb(const KitChartsPage *p)
{
    if (!p)
        return Breadcrumb_zero();

    return (*p).bc;
}

;;SETTER
static fn kcSetBreadcrumb(KitChartsPage *p, Breadcrumb bc)
{
    if (!p)
        return;

    (*p).bc = bc;
}

;;SETTER
static fn kcSetPagination(KitChartsPage *p, Pagination pg)
{
    if (!p)
        return;

    (*p).pg = pg;
}

;;SETTER
static fn kcSetAccordion(KitChartsPage *p, Accordion acc)
{
    if (!p)
        return;

    (*p).accordion = acc;
}

;;SETTER
static fn kcSetSection(KitChartsPage *p, SectionPanel sec)
{
    if (!p)
        return;

    (*p).sec = sec;
}

;;GETTER
static RichLabel kcGetRichLabel(const KitChartsPage *p)
{
    if (!p)
        return RichLabel_zero();

    return (*p).richLabel;
}

;;SETTER
static fn kcSetRichLabel(KitChartsPage *p, RichLabel rl)
{
    if (!p)
        return;

    (*p).richLabel = rl;
}

;;SETTER
static fn kcSetCanvas(KitChartsPage *p, Canvas cv)
{
    if (!p)
        return;

    (*p).canvas = cv;
}

;;GETTER
static Plot kcGetPlot(const KitChartsPage *p)
{
    if (!p)
        return Plot_zero();

    return (*p).plot;
}

;;SETTER
static fn kcSetPlot(KitChartsPage *p, Plot plot)
{
    if (!p)
        return;

    (*p).plot = plot;
}

;;GETTER
static Label kcGetReadout(const KitChartsPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn kcSetReadout(KitChartsPage *p, Label label)
{
    if (!p)
        return;

    (*p).readout = label;
}

;;GETTER
static utf8 *kcGetBuf(KitChartsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn kcSyncStatus(KitChartsPage *p, string msg)
{
    if (!p)
        return;

    Label ro = kcGetReadout(p);
    utf8 *buf = kcGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 256u, "%s", msg ? msg : "");
        Label_setText(ro, buf);
    }
}

static fn addKcLabel(Panel parent, string text, f32 x, f32 y)
{
    if (!parent.pointer || !text)
        return;

    Label lbl = Label(text, ColorRGBA_pack(190u, 215u, 250u, 255u));
    if (!lbl.pointer)
        return;

    Label_setFont(lbl, "Helvetica Neue", 15.0f, true);
    Label_setOffset(lbl, x, y);
    Panel_addLabel(parent, lbl);
}

static Button makeKcBtn(string label, f32 width, ButtonClickFn cb, any ud)
{
    Button b = Button(label, width, 32.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 13.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static Panel makeSectionBody(f32 width, string line1, string line2)
{
    Panel body = Panel(width, 64.0f);
    if (!body.pointer)
        return Panel_zero();

    Panel_setBackground(body, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Label l1 = Label(line1, ColorRGBA_pack(226u, 236u, 255u, 255u));
    Label l2 = Label(line2, ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (l1.pointer) {
        Label_setFont(l1, "Helvetica Neue", 13.5f, false);
        Label_setOffset(l1, 12.0f, 10.0f);
        Panel_addLabel(body, l1);
    }
    if (l2.pointer) {
        Label_setFont(l2, "Menlo", 12.0f, false);
        Label_setOffset(l2, 12.0f, 34.0f);
        Panel_addLabel(body, l2);
    }
    return body;
}

static fn onChipClick(Chip chip, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    bool next = !Chip_isSelected(chip);
    Chip_setSelected(chip, next);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Chip \"%s\" selected=%s",
             Chip_text(chip), next ? "true" : "false");
    kcSyncStatus(p, msg);
}

static fn onChipRemove(Chip chip, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    Panel_setVisible(Chip_panel(chip), false);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Removed Chip \"%s\" (click Restore Chips to bring back)",
             Chip_text(chip));
    kcSyncStatus(p, msg);
}

static fn onRestoreChips([[maybe_unused]] Button b, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    for (u32 i = 0u; i < 4u; i++) {
        Chip c = kcGetChip(p, i);
        if (c.pointer)
            Panel_setVisible(Chip_panel(c), true);
    }
    kcSyncStatus(p, "Restored all filter Chips");
}

static fn onBreadcrumbClick(Breadcrumb bc, u32 index, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    string name = Breadcrumb_itemAt(bc, index);
    Breadcrumb_popTo(bc, index);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Breadcrumb navigated to [%u] %s",
             index, name ? name : "");
    kcSyncStatus(p, msg);
}

static fn populateBreadcrumb(KitChartsPage *p, Breadcrumb bc)
{
    if (!bc.pointer)
        return;

    Breadcrumb_clear(bc);
    Breadcrumb_pushItem(bc, "Workspace", onBreadcrumbClick, p);
    Breadcrumb_pushItem(bc, "Darling", onBreadcrumbClick, p);
    Breadcrumb_pushItem(bc, "Kit", onBreadcrumbClick, p);
    Breadcrumb_pushItem(bc, "Charts", onBreadcrumbClick, p);
}

static fn onResetBreadcrumb([[maybe_unused]] Button b, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    populateBreadcrumb(p, kcGetBreadcrumb(p));
    kcSyncStatus(p, "Breadcrumb restored to Workspace / Darling / Kit / Charts");
}

static fn onPaginationChange([[maybe_unused]] Pagination pg, u32 pageNum, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Pagination switched to page %u of %u",
             pageNum, Pagination_totalPages(pg));
    kcSyncStatus(p, msg);
}

static fn onAccordionChange([[maybe_unused]] Accordion acc, u32 index, bool expanded, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Accordion section #%u %s",
             index, expanded ? "expanded" : "collapsed");
    kcSyncStatus(p, msg);
}

static fn onSectionToggle([[maybe_unused]] SectionPanel sec, bool expanded, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "SectionPanel \"%s\" %s",
             SectionPanel_title(sec), expanded ? "expanded" : "collapsed");
    kcSyncStatus(p, msg);
}

static fn onRichLinkClick([[maybe_unused]] RichLabel rl, [[maybe_unused]] u32 spanIndex,
                           string text, string url, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "RichLabel clicked link \"%s\" (%s)",
             text ? text : "", url ? url : "");
    kcSyncStatus(p, msg);
}

static fn onRichSpoilerToggle([[maybe_unused]] RichLabel rl, u32 spanIndex,
                               bool revealed, any ud)
{
    KitChartsPage *p = (KitChartsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "RichLabel spoiler span #%u %s",
             spanIndex, revealed ? "REVEALED" : "HIDDEN");
    kcSyncStatus(p, msg);
}

static fn setChartMode(KitChartsPage *p, PlotMode mode, string label)
{
    Plot plot = kcGetPlot(p);
    if (!plot.pointer)
        return;

    Plot_setMode(plot, mode);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Plot mode switched to %s (series=%u, y=[%.1f, %.1f])",
             label ? label : "", Plot_seriesCount(plot),
             (d64) Plot_minY(plot), (d64) Plot_maxY(plot));
    kcSyncStatus(p, msg);
}

static fn onModeLine([[maybe_unused]] Button b, any ud)
{
    setChartMode((KitChartsPage*) ud, PLOT_LINE, "PLOT_LINE");
}

static fn onModeBar([[maybe_unused]] Button b, any ud)
{
    setChartMode((KitChartsPage*) ud, PLOT_BAR, "PLOT_BAR");
}

static fn onModeArea([[maybe_unused]] Button b, any ud)
{
    setChartMode((KitChartsPage*) ud, PLOT_AREA, "PLOT_AREA");
}

static fn onModeSpark([[maybe_unused]] Button b, any ud)
{
    setChartMode((KitChartsPage*) ud, PLOT_SPARKLINE, "PLOT_SPARKLINE");
}

static Panel buildThemeStripCard(ThemeMode mode, string title, f32 width)
{
    Theme t = Theme(mode);
    if (!t.pointer)
        return Panel_zero();

    Panel strip = Panel(width, 94.0f);
    if (!strip.pointer) {
        Theme_destroy(&t);
        return Panel_zero();
    }

    u32 bg = Theme_colorOf(t, THEME_COLOR_SURFACE);
    u32 border = Theme_colorOf(t, THEME_COLOR_BORDER);
    u32 fg = Theme_colorOf(t, THEME_COLOR_TEXT);
    u32 muted = Theme_colorOf(t, THEME_COLOR_TEXT_MUTED);
    u32 accent = Theme_colorOf(t, THEME_COLOR_ACCENT);
    u32 accentFg = Theme_colorOf(t, THEME_COLOR_ACCENT_FG);
    u32 ok = Theme_colorOf(t, THEME_COLOR_SUCCESS);
    u32 warn = Theme_colorOf(t, THEME_COLOR_WARNING);
    u32 err = Theme_colorOf(t, THEME_COLOR_DANGER);
    Theme_destroy(&t);

    Panel_setRadius(strip, 5.0f);
    Panel_setBackground(strip, bg);
    Panel_setBorder(strip, border, 1.5f);

    Label tl = Label(title, fg);
    if (tl.pointer) {
        Label_setFont(tl, "Helvetica Neue", 14.5f, true);
        Label_setOffset(tl, 14.0f, 12.0f);
        Panel_addLabel(strip, tl);
    }

    Label ml = Label("BG / Surface / Accent / Status", muted);
    if (ml.pointer) {
        Label_setFont(ml, "Menlo", 11.5f, false);
        Label_setOffset(ml, 14.0f, 34.0f);
        Panel_addLabel(strip, ml);
    }

    Pill tag = Pill("Active Tokens", accent, accentFg);
    if (tag.pointer) {
        Panel_setLocation(Pill_panel(tag), width - 114.0f, 12.0f);
        Panel_add(strip, tag);
    }

    u32 roles[6];
    roles[0] = bg;
    roles[1] = border;
    roles[2] = accent;
    roles[3] = ok;
    roles[4] = warn;
    roles[5] = err;

    for (u32 i = 0u; i < 6u; i++) {
        Panel sw = Panel(26.0f, 20.0f);
        if (!sw.pointer)
            continue;

        Panel_setLocation(sw, 14.0f + (f32) i * 32.0f, 60.0f);
        Panel_setRadius(sw, 5.0f);
        Panel_setBackground(sw, roles[i]);
        Panel_setBorder(sw, border, 1.0f);
        Panel_add(strip, sw);
    }

    return strip;
}

;;CONSTRUCTOR
KitChartsPage *KitChartsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    KitChartsPage *page = (KitChartsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(KitChartsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(KitChartsPage));

    f32 pageH = height > 1480.0f ? height : 1480.0f;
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
    Panel_setTag(root, "page_kit_charts");
    kcSetRoot(page, root);
    kcSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("UI Kit, Rich Text, Vector Canvas & Charts",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Badge, Pill, Chip, Avatar, Kbd, StatCard, Breadcrumb, Pagination, Accordion, RichLabel, Canvas, Plot & Theme",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel roBar = Panel(innerW, 46.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Click Chips, Breadcrumbs, Pagination, RichLabel links/spoilers, or switch Plot modes below",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 13.0f);
            Panel_addLabel(roBar, ro);
            kcSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Panel kitCard = Panel(innerW, 244.0f);
    if (kitCard.pointer) {
        Panel_setRadius(kitCard, 6.0f);
        Panel_setBackground(kitCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(kitCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addKcLabel(kitCard, "Badges, Pills, Removable Chips, Presence Avatars & Kbd Keycaps", 18.0f, 14.0f);

        static string badgeNames[6] = {
            "Default", "Secondary", "Success", "Warning", "Danger", "Outline"
        };
        static const BadgeVariant badgeVars[6] = {
            BADGE_DEFAULT, BADGE_SECONDARY, BADGE_SUCCESS,
            BADGE_WARNING, BADGE_DANGER, BADGE_OUTLINE
        };
        f32 bx = 18.0f;
        for (u32 i = 0u; i < 6u; i++) {
            Badge b = Badge(badgeNames[i], badgeVars[i]);
            if (b.pointer) {
                Panel_setLocation(Badge_panel(b), bx, 46.0f);
                Panel_add(kitCard, b);
                bx += Panel_width(Badge_panel(b)) + 10.0f;
            }
        }

        Pill p0 = Pill("v2.3 C23", 0x1E3A5FFFu, 0x38BDF8FFu);
        Pill p1 = Pill("Metal GPU", 0x164E3AFFu, 0x34D399FFu);
        Pill p2 = Pill("Zero Leak", 0x3B1D5AFFu, 0xC084FCFFu);
        if (p0.pointer) {
            Panel_setLocation(Pill_panel(p0), bx + 12.0f, 46.0f);
            Panel_add(kitCard, p0);
            bx += Panel_width(Pill_panel(p0)) + 20.0f;
        }
        if (p1.pointer) {
            Panel_setLocation(Pill_panel(p1), bx, 46.0f);
            Panel_add(kitCard, p1);
            bx += Panel_width(Pill_panel(p1)) + 8.0f;
        }
        if (p2.pointer) {
            Panel_setLocation(Pill_panel(p2), bx, 46.0f);
            Panel_add(kitCard, p2);
        }

        static string chipNames[4] = {
            "C23 Strict", "SDFAA", "60 FPS", "Arena Safe"
        };
        static const bool chipRem[4] = { true, true, true, false };
        f32 cx = 18.0f;
        for (u32 i = 0u; i < 4u; i++) {
            Chip c = Chip(chipNames[i], chipRem[i]);
            if (c.pointer) {
                if (i == 0u)
                    Chip_setSelected(c, true);
                Chip_onClick(c, onChipClick, page);
                Chip_onRemove(c, onChipRemove, page);
                Panel_setLocation(Chip_panel(c), cx, 88.0f);
                Panel_add(kitCard, c);
                kcSetChip(page, i, c);
                cx += Panel_width(Chip_panel(c)) + 10.0f;
            }
        }

        Button restoreBtn = makeKcBtn("Restore Chips", 136.0f, onRestoreChips, page);
        if (restoreBtn.pointer) {
            Panel_setLocation(restoreBtn, cx + 6.0f, 86.0f);
            Panel_add(kitCard, restoreBtn);
        }

        Separator hSep = Separator(false, innerW - 36.0f);
        if (hSep.pointer) {
            Panel_setStickiness(Separator_panel(hSep), true, true, false, false);
            Panel_setPaddingEdges(Separator_panel(hSep), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(Separator_panel(hSep), 0.0f, 134.0f);
            Panel_add(kitCard, hSep);
        }

        static string avInit[4] = { "VX", "DL", "CG", "MF" };
        static const AvatarStatus avStat[4] = {
            AVATAR_ONLINE, AVATAR_IDLE, AVATAR_BUSY, AVATAR_OFFLINE
        };
        static const u32 avColors[4] = {
            0x1D4ED8FFu, 0x0F766EFFu, 0x7C3AEDFFu, 0x334155FFu
        };
        for (u32 i = 0u; i < 4u; i++) {
            Avatar av = Avatar(44.0f, avInit[i]);
            if (av.pointer) {
                Avatar_setColors(av, avColors[i], 0xF8FAFCFFu);
                Avatar_setStatus(av, avStat[i]);
                if (i == 0u)
                    Avatar_setImage(av, DemoTheme_foxPortrait(theme));
                Panel_setLocation(Avatar_panel(av), 18.0f + (f32) i * 62.0f, 158.0f);
                Panel_add(kitCard, av);
            }
        }

        Separator vSep = Separator(true, 56.0f);
        if (vSep.pointer) {
            Panel_setLocation(Separator_panel(vSep), 282.0f, 154.0f);
            Panel_add(kitCard, vSep);
        }

        static string keys[6] = { "Cmd", "K", "Shift", "Tab", "Enter", "Esc" };
        f32 kx = 308.0f;
        for (u32 i = 0u; i < 6u; i++) {
            Kbd k = Kbd(keys[i]);
            if (k.pointer) {
                Panel_setLocation(Kbd_panel(k), kx, 168.0f);
                Panel_add(kitCard, k);
                kx += Panel_width(Kbd_panel(k)) + 10.0f;
            }
        }

        FlexPanel_add(flow, kitCard);
    }

    GridPanel statRow = GridPanel(3u, innerW, 124.0f);
    if (statRow.pointer) {
        Panel_setBackground(statRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(statRow, 16.0f, 0.0f);
        GridPanel_setRowHeight(statRow, 118.0f);

        f32 cardW = (innerW - 32.0f) / 3.0f;
        StatCard sc0 = StatCard("Frame Time", "2.4 ms", "-14.2%", true, cardW, 118.0f);
        StatCard sc1 = StatCard("GPU Draw Calls", "42", "+3.1%", true, cardW, 118.0f);
        StatCard sc2 = StatCard("Arena Pressure", "64%", "+8.5%", false, cardW, 118.0f);

        if (sc0.pointer) {
            Plot spark = Plot(108.0f, 52.0f);
            if (spark.pointer) {
                static const f32 sparkPts[8] = { 3.4f, 3.1f, 3.3f, 2.9f, 2.8f, 2.6f, 2.5f, 2.4f };
                Plot_bindGraphics(spark, kcThemeGraphics(theme), kcThemeArena(theme));
                Plot_setMode(spark, PLOT_SPARKLINE);
                Plot_addSeries(spark, "ms", sparkPts, 8u, 0x34D399FFu);
                StatCard_setSparkline(sc0, Plot_panel(spark));
            }
            GridPanel_add(statRow, sc0);
        }
        if (sc1.pointer)
            GridPanel_add(statRow, sc1);
        if (sc2.pointer)
            GridPanel_add(statRow, sc2);

        FlexPanel_add(flow, statRow);
    }

    Panel navCard = Panel(innerW, 330.0f);
    if (navCard.pointer) {
        Panel_setRadius(navCard, 6.0f);
        Panel_setBackground(navCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(navCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addKcLabel(navCard, "Breadcrumb, Pagination, Accordion & Collapsible SectionPanel", 18.0f, 14.0f);

        Breadcrumb bc = Breadcrumb(380.0f, 34.0f);
        if (bc.pointer) {
            Panel_setLocation(Breadcrumb_panel(bc), 18.0f, 44.0f);
            populateBreadcrumb(page, bc);
            Panel_add(navCard, bc);
            kcSetBreadcrumb(page, bc);
        }

        Button bcReset = makeKcBtn("Reset Path", 112.0f, onResetBreadcrumb, page);
        if (bcReset.pointer) {
            Panel_setLocation(bcReset, 408.0f, 44.0f);
            Panel_add(navCard, bcReset);
        }

        Pagination pg = Pagination(12u, 330.0f, 36.0f);
        if (pg.pointer) {
            Panel_setAnchor(Pagination_panel(pg), PART_TOP_RIGHT);
            Panel_setPivot(Pagination_panel(pg), PART_TOP_RIGHT);
            Panel_setLocation(Pagination_panel(pg), -18.0f, 43.0f);
            Pagination_setPage(pg, 4u);
            Pagination_onChange(pg, onPaginationChange, page);
            Panel_add(navCard, pg);
            kcSetPagination(page, pg);
        }

        f32 halfW = (innerW - 54.0f) * 0.5f;
        GridPanel navGrid = GridPanel(2u, innerW - 36.0f, 214.0f);
        if (navGrid.pointer) {
            Panel_setStickiness(navGrid, true, true, false, false);
            Panel_setPaddingEdges(navGrid, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(navGrid, 0.0f, 96.0f);
            Panel_setBackground(navGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(navGrid, 18.0f, 0.0f);

            Accordion acc = Accordion(halfW, 214.0f);
            if (acc.pointer) {
                Accordion_setAllowMultiple(acc, false);
                Accordion_addSection(acc, "1. SDF Geometry Pass",
                                     makeSectionBody(halfW - 12.0f, "Single-quad analytic rounded rectangles",
                                                     "Zero triangle tessellation per corner"),
                                     true);
                Accordion_addSection(acc, "2. TextAtlas Cache",
                                     makeSectionBody(halfW - 12.0f, "Chained CoreText R8 glyph pages",
                                                     "Scale-agnostic sharp atlas lookup"),
                                     false);
                Accordion_addSection(acc, "3. Arena Lifecycle",
                                     makeSectionBody(halfW - 12.0f, "Single Darling_arena() from MemoryPool",
                                                     "32-byte payload alignment floor"),
                                     false);
                Accordion_onChange(acc, onAccordionChange, page);
                GridPanel_add(navGrid, acc);
                kcSetAccordion(page, acc);
            }

            SectionPanel sec = SectionPanel("SectionPanel -- Diagnostics Card", halfW, 214.0f);
            if (sec.pointer) {
                SectionPanel_setContent(sec, makeSectionBody(halfW - 12.0f,
                                                             "Click the header bar to collapse or expand this card.",
                                                             "Supports dynamic height reflow and toggle callbacks."));
                SectionPanel_onToggle(sec, onSectionToggle, page);
                GridPanel_add(navGrid, sec);
                kcSetSection(page, sec);
            }

            Panel_add(navCard, navGrid);
        }

        FlexPanel_add(flow, navCard);
    }

    Panel richCard = Panel(innerW, 140.0f);
    if (richCard.pointer) {
        Panel_setRadius(richCard, 6.0f);
        Panel_setBackground(richCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(richCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addKcLabel(richCard, "RichLabel -- Bold, Inline Code, Strikethrough, Link, Mention & Interactive Spoiler",
                   18.0f, 14.0f);

        RichLabel rl = RichLabel(innerW - 36.0f, 80.0f);
        if (rl.pointer) {
            Panel_setStickiness(RichLabel_panel(rl), true, true, false, false);
            Panel_setPaddingEdges(RichLabel_panel(rl), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(RichLabel_panel(rl), 0.0f, 44.0f);
            RichLabel_setFontSize(rl, 14.5f);
            RichLabel_addSpan(rl, RICH_SPAN_BOLD, "Darling C23 ", nullptr, 0xF8FAFCFFu);
            RichLabel_addSpan(rl, RICH_SPAN_TEXT, "renders inline ", nullptr, 0xCBD5E1FFu);
            RichLabel_addSpan(rl, RICH_SPAN_CODE, "Panel_setCornerRadii()", nullptr, 0x38BDF8FFu);
            RichLabel_addSpan(rl, RICH_SPAN_TEXT, " replacing ", nullptr, 0xCBD5E1FFu);
            RichLabel_addSpan(rl, RICH_SPAN_STRIKE, "legacy tessellation", nullptr, 0x64748BFFu);
            RichLabel_addSpan(rl, RICH_SPAN_TEXT, " -- read ", nullptr, 0xCBD5E1FFu);
            RichLabel_addSpan(rl, RICH_SPAN_LINK, "architecture docs", "https://vexgraph.local/darling", 0x60A5FAFFu);
            RichLabel_addSpan(rl, RICH_SPAN_TEXT, " ping ", nullptr, 0xCBD5E1FFu);
            RichLabel_addSpan(rl, RICH_SPAN_MENTION, "@darling-team", nullptr, 0x38BDF8FFu);
            RichLabel_addSpan(rl, RICH_SPAN_TEXT, " secret: ", nullptr, 0xCBD5E1FFu);
            RichLabel_addSpan(rl, RICH_SPAN_SPOILER, "zero malloc outside mem.c", nullptr, 0xFBBF24FFu);
            RichLabel_onLinkClick(rl, onRichLinkClick, page);
            RichLabel_onSpoilerToggle(rl, onRichSpoilerToggle, page);
            Panel_add(richCard, rl);
            kcSetRichLabel(page, rl);
        }

        FlexPanel_add(flow, richCard);
    }

    Panel gfxCard = Panel(innerW, 316.0f);
    if (gfxCard.pointer) {
        Panel_setRadius(gfxCard, 6.0f);
        Panel_setBackground(gfxCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(gfxCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addKcLabel(gfxCard, "Vector Canvas & Multi-Mode Plot (Line / Bar / Area / Sparkline)", 18.0f, 14.0f);

        Canvas cv = Canvas(310.0f, 232.0f);
        if (cv.pointer) {
            Canvas_bindGraphics(cv, kcThemeGraphics(theme), kcThemeArena(theme));
            Panel_setLocation(Canvas_panel(cv), 18.0f, 54.0f);
            Panel_setRadius(Canvas_panel(cv), 5.0f);
            Panel_setBackground(Canvas_panel(cv), ColorRGBA_pack(12u, 17u, 28u, 255u));
            Panel_setBorder(Canvas_panel(cv), ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Canvas_drawRect(cv, 24.0f, 24.0f, 118.0f, 76.0f, 10.0f, 0x1E3A5F88u, 0x38BDF8FFu, 2.0f);
            Canvas_drawCircle(cv, 224.0f, 72.0f, 44.0f, 0x164E3A88u, 0x34D399FFu, 2.5f);
            static const f32 polyPts[8] = { 34.0f, 186.0f, 92.0f, 126.0f, 146.0f, 194.0f, 70.0f, 204.0f };
            Canvas_drawPolygon(cv, polyPts, 4u, 0x4C1D9588u, 0xA78BFAFFu, 2.0f);
            static const f32 wavePts[10] = { 164.0f, 176.0f, 194.0f, 140.0f, 224.0f, 190.0f, 254.0f, 134.0f, 286.0f, 168.0f };
            Canvas_drawPolyline(cv, wavePts, 5u, 0xFBBF24FFu, 3.0f);
            Canvas_drawLine(cv, 20.0f, 212.0f, 290.0f, 212.0f, 0x475569FFu, 1.5f);

            Panel_add(gfxCard, cv);
            kcSetCanvas(page, cv);
        }

        f32 plotX = 348.0f;
        f32 plotW = innerW - plotX - 18.0f;
        FlexPanel modeRow = FlexPanel(FLEX_ROW, plotW, 34.0f);
        if (modeRow.pointer) {
            Panel_setStickiness(modeRow, true, true, false, false);
            Panel_setPaddingEdges(modeRow, 0.0f, 18.0f, 0.0f, plotX);
            Panel_setLocation(modeRow, 0.0f, 12.0f);
            Panel_setBackground(modeRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(modeRow, 8.0f);
            Button m0 = makeKcBtn("Line", 76.0f, onModeLine, page);
            Button m1 = makeKcBtn("Bar", 72.0f, onModeBar, page);
            Button m2 = makeKcBtn("Area", 76.0f, onModeArea, page);
            Button m3 = makeKcBtn("Sparkline", 98.0f, onModeSpark, page);
            if (m0.pointer)
                FlexPanel_add(modeRow, m0);
            if (m1.pointer)
                FlexPanel_add(modeRow, m1);
            if (m2.pointer)
                FlexPanel_add(modeRow, m2);
            if (m3.pointer)
                FlexPanel_add(modeRow, m3);
            Panel_add(gfxCard, modeRow);
        }

        Plot plot = Plot(plotW, 232.0f);
        if (plot.pointer) {
            Plot_bindGraphics(plot, kcThemeGraphics(theme), kcThemeArena(theme));
            Plot_setTitle(plot, "GPU Render vs Layout Time (ms)");
            static const f32 seriesA[8] = { 2.8f, 3.2f, 2.5f, 3.9f, 3.1f, 2.4f, 2.2f, 2.0f };
            static const f32 seriesB[8] = { 1.1f, 1.4f, 1.2f, 1.7f, 1.3f, 0.9f, 0.8f, 0.7f };
            Plot_addSeries(plot, "Metal", seriesA, 8u, 0x38BDF8FFu);
            Plot_addSeries(plot, "Layout", seriesB, 8u, 0x34D399FFu);
            Panel_setStickiness(Plot_panel(plot), true, true, false, false);
            Panel_setPaddingEdges(Plot_panel(plot), 0.0f, 18.0f, 0.0f, plotX);
            Panel_setLocation(Plot_panel(plot), 0.0f, 54.0f);
            Panel_add(gfxCard, plot);
            kcSetPlot(page, plot);
        }

        FlexPanel_add(flow, gfxCard);
    }

    Panel themeCard = Panel(innerW, 152.0f);
    if (themeCard.pointer) {
        Panel_setRadius(themeCard, 6.0f);
        Panel_setBackground(themeCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(themeCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addKcLabel(themeCard, "Theme Design Tokens -- Dark / Light / High-Contrast Badge Strip", 18.0f, 14.0f);

        GridPanel themeRow = GridPanel(3u, innerW - 36.0f, 96.0f);
        if (themeRow.pointer) {
            Panel_setStickiness(themeRow, true, true, false, false);
            Panel_setPaddingEdges(themeRow, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(themeRow, 0.0f, 44.0f);
            Panel_setBackground(themeRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(themeRow, 14.0f, 0.0f);
            GridPanel_setRowHeight(themeRow, 96.0f);

            f32 stripW = (innerW - 64.0f) / 3.0f;
            Panel t0 = buildThemeStripCard(THEME_DARK, "Dark Theme", stripW);
            Panel t1 = buildThemeStripCard(THEME_LIGHT, "Light Theme", stripW);
            Panel t2 = buildThemeStripCard(THEME_HIGH_CONTRAST, "High-Contrast", stripW);
            if (t0.pointer)
                GridPanel_add(themeRow, t0);
            if (t1.pointer)
                GridPanel_add(themeRow, t1);
            if (t2.pointer)
                GridPanel_add(themeRow, t2);
            Panel_add(themeCard, themeRow);
        }

        FlexPanel_add(flow, themeCard);
    }

    return page;
}

;;DECONSTRUCT
fn KitChartsPage_destroy(KitChartsPage *page)
{
    if (!page)
        return;

    Panel root = kcGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel KitChartsPage_panel(const KitChartsPage *page)
{
    return kcGetRoot(page);
}

Plot KitChartsPage_plot(const KitChartsPage *page)
{
    return kcGetPlot(page);
}

RichLabel KitChartsPage_richLabel(const KitChartsPage *page)
{
    return kcGetRichLabel(page);
}
