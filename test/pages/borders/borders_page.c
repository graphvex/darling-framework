#include "vex.h"
#include "pages/borders/borders_page.h"
#include "panel/grid_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: BordersPage
 * ============================================================================
 * DarlingDemo exhibit showcasing analytic SDF border thickness ramps (0.5px to
 * 12px), alpha/translucent strokes, interactive hover borders, and CSS-style
 * per-edge border widths (Panel_setBorderWidths).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: BordersPage (test/pages/borders/borders_page.c)
 * ============================================================================
 * Scrollable column hosting a uniform border thickness ramp, per-edge CSS
 * border gallery, and alpha + hover border showcase.
 *
 * --CONSTRUCTORS-------------------------
 * public   BordersPage_3(...)       builds the borders exhibit
 *
 * --FUNCTIONS----------------------------
 * public   BordersPage_destroy(...) frees page wrapper and unmounted root
 * public   BordersPage_panel(...)   returns root Panel  ============================================================================
 */

;;GETTER
static Panel brdGetRoot(const BordersPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn brdSetRoot(BordersPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn brdSetFlow(BordersPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

static Panel makeSectionCard(f32 w, f32 h, string title, u32 titleColor)
{
    Panel sec = Panel(w, h);
    if (!sec.pointer)
        return Panel_zero();

    Panel_setRadius(sec, 6.0f);
    Panel_setBackground(sec, ColorRGBA_pack(19u, 26u, 42u, 255u));
    Panel_setBorder(sec, ColorRGBA_pack(48u, 66u, 102u, 255u), 1.0f);

    Label lbl = Label(title, titleColor);
    if (lbl.pointer) {
        Label_setFont(lbl, "Menlo", 16.0f, true);
        Label_setOffset(lbl, 18.0f, 14.0f);
        Panel_addLabel(sec, lbl);
    }
    return sec;
}

;;CONSTRUCTOR
BordersPage *BordersPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    BordersPage *page = (BordersPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(BordersPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(BordersPage));

    f32 pageH = height > 920.0f ? height : 920.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_borders");
    brdSetRoot(page, root);
    brdSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Borders -- Hairline, Chunky, Translucent & Per-Edge CSS", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Uniform thickness ramp plus independent top / right / bottom / left GPU SDF borders",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel rampSec = makeSectionCard(innerW, 210.0f, "Uniform Thickness Ramp (0.5px to 12px)", 0x60A5FAFFu);
    if (rampSec.pointer) {
        GridPanel g = GridPanel(6u, innerW - 36.0f, 140.0f);
        if (g.pointer) {
            Panel_setStickiness(g, true, true, false, false);
            Panel_setPaddingEdges(g, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(g, 0.0f, 48.0f);
            Panel_setBackground(g, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(g, 12.0f, 12.0f);

            static const f32 widths[6] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 12.0f };
            static string labels[6] = { "0.5 px", "1.0 px", "2.0 px", "4.0 px", "8.0 px", "12.0 px" };
            static const u32 cols[6] = {
                0x94A3B8FFu, 0x38BDF8FFu, 0x60A5FAFFu, 0x34D399FFu, 0xFBBF24FFu, 0xF472B6FFu
            };
            for (u32 i = 0u; i < 6u; i++) {
                Panel c = Panel(120.0f, 128.0f);
                if (!c.pointer)
                    continue;
                Panel_setRadius(c, 6.0f);
                Panel_setBackground(c, ColorRGBA_pack(24u, 34u, 56u, 255u));
                Panel_setBorder(c, cols[i], widths[i]);
                Panel_setHoverStyle(c, ColorRGBA_pack(255u, 255u, 255u, 235u), widths[i] + 2.0f, -3.0f);
                Label l = Label(labels[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
                if (l.pointer) {
                    Label_setFont(l, "Menlo", 16.0f, true);
                    Label_setOffset(l, 22.0f, 52.0f);
                    Panel_addLabel(c, l);
                }
                GridPanel_add(g, c);
            }
            Panel_add(rampSec, g);
        }
        FlexPanel_add(flow, rampSec);
    }

    Panel cssSec = makeSectionCard(innerW, 270.0f, "Per-Edge CSS Borders (Panel_setBorderWidths(top, right, bottom, left))", 0x34D399FFu);
    if (cssSec.pointer) {
        GridPanel g = GridPanel(4u, innerW - 36.0f, 198.0f);
        if (g.pointer) {
            Panel_setStickiness(g, true, true, false, false);
            Panel_setPaddingEdges(g, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(g, 0.0f, 48.0f);
            Panel_setBackground(g, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(g, 14.0f, 14.0f);

            static string titles[4] = { "Left Callout", "Bottom Tab Bar", "Top Header Rule", "Asymmetric Frame" };
            static string specs[4] = { "(0, 0, 0, 6)", "(0, 0, 5, 0)", "(6, 0, 0, 0)", "(2, 8, 12, 4)" };
            static const f32 bT[4] = { 0.0f, 0.0f, 6.0f, 2.0f };
            static const f32 bR[4] = { 0.0f, 0.0f, 0.0f, 8.0f };
            static const f32 bB[4] = { 0.0f, 5.0f, 0.0f, 12.0f };
            static const f32 bL[4] = { 6.0f, 0.0f, 0.0f, 4.0f };
            static const u32 cols[4] = { 0x34D399FFu, 0x38BDF8FFu, 0xF472B6FFu, 0xFBBF24FFu };

            for (u32 i = 0u; i < 4u; i++) {
                Panel c = Panel(200.0f, 178.0f);
                if (!c.pointer)
                    continue;
                Panel_setRadius(c, i == 3u ? 18.0f : 10.0f);
                Panel_setBackground(c, ColorRGBA_pack(24u, 34u, 56u, 255u));
                Panel_setBorderColor(c, ColorRGBA_red(cols[i]), ColorRGBA_green(cols[i]),
                                     ColorRGBA_blue(cols[i]), 255u);
                Panel_setBorderWidths(c, bT[i], bR[i], bB[i], bL[i]);

                Label lt = Label(titles[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
                Label ls = Label(specs[i], ColorRGBA_pack(162u, 192u, 232u, 255u));
                if (lt.pointer) {
                    Label_setFont(lt, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(lt, 22.0f, 62.0f);
                    Panel_addLabel(c, lt);
                }
                if (ls.pointer) {
                    Label_setFont(ls, "Menlo", 16.0f, false);
                    Label_setOffset(ls, 22.0f, 92.0f);
                    Panel_addLabel(c, ls);
                }
                GridPanel_add(g, c);
            }
            Panel_add(cssSec, g);
        }
        FlexPanel_add(flow, cssSec);
    }

    Panel alphaSec = makeSectionCard(innerW, 240.0f, "Translucent / Alpha Borders & Hover-Lift Ring Highlight", 0xF472B6FFu);
    if (alphaSec.pointer) {
        GridPanel g = GridPanel(4u, innerW - 36.0f, 164.0f);
        if (g.pointer) {
            Panel_setStickiness(g, true, true, false, false);
            Panel_setPaddingEdges(g, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(g, 0.0f, 48.0f);
            Panel_setBackground(g, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(g, 14.0f, 14.0f);

            static string aNames[4] = { "Alpha 25%", "Alpha 55%", "Alpha 85%", "Hover to White 4px" };
            static const u8 aVals[4] = { 64u, 140u, 218u, 180u };
            for (u32 i = 0u; i < 4u; i++) {
                Panel c = Panel(200.0f, 150.0f);
                if (!c.pointer)
                    continue;
                Panel_setRadius(c, 6.0f);
                Panel_setBackground(c, ColorRGBA_pack(30u, 44u, 74u, 255u));
                Panel_setBorderColor(c, 129u, 140u, 248u, aVals[i]);
                Panel_setBorderWidth(c, 6.0f);
                Panel_setHoverStyle(c, ColorRGBA_pack(255u, 255u, 255u, 240u), 4.0f, -4.0f);
                Label lt = Label(aNames[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
                Label ls = Label("Hover to animate", ColorRGBA_pack(146u, 174u, 214u, 255u));
                if (lt.pointer) {
                    Label_setFont(lt, "Helvetica Neue", 17.0f, true);
                    Label_setOffset(lt, 20.0f, 52.0f);
                    Panel_addLabel(c, lt);
                }
                if (ls.pointer) {
                    Label_setFont(ls, "Helvetica Neue", 16.0f, false);
                    Label_setOffset(ls, 20.0f, 80.0f);
                    Panel_addLabel(c, ls);
                }
                GridPanel_add(g, c);
            }
            Panel_add(alphaSec, g);
        }
        FlexPanel_add(flow, alphaSec);
    }

    return page;
}

;;DECONSTRUCT
fn BordersPage_destroy(BordersPage *page)
{
    if (!page)
        return;

    Panel root = brdGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel BordersPage_panel(const BordersPage *page)
{
    return brdGetRoot(page);
}
