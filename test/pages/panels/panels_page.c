#include "vex.h"
#include "pages/panels/panels_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: PanelsPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing pure Panel hierarchy and
 * composition: 6-level deep panel-inside-panel nesting, interactive sibling
 * Z-order (Panel_setZ), padding vs margin insets, and translucent colored
 * panel stacking.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: PanelsPage (test/pages/panels/panels_page.c)
 * ============================================================================
 * Scrollable column hosting a 6-level nested panel hierarchy, an interactive
 * sibling Z-order stack, and a padding/margin/alpha stacking comparison.
 *
 * --CONSTRUCTORS-------------------------
 * public   PanelsPage_3(...)       builds the panel composition exhibit
 *
 * --FUNCTIONS----------------------------
 * public   PanelsPage_destroy(...) frees page wrapper and unmounted root
 * public   PanelsPage_panel(...)   returns root Panel  private  panSyncZ(...)           applies sibling Z indices and readout
 * private  makePanBtn(...)         builds a toolbar button
 *
 * --GETTERS------------------------------
 * private  panGetRoot(...)         returns root Panel  private  panGetCardA(...)        returns Z-order card A
 * private  panGetCardB(...)        returns Z-order card B
 * private  panGetCardC(...)        returns Z-order card C
 * private  panGetZReadout(...)     returns Z-order readout Label  private  panGetZA(...)           returns card A Z-index
 * private  panGetZB(...)           returns card B Z-index
 * private  panGetZC(...)           returns card C Z-index
 * private  panGetBuf(...)          returns readout text buffer
 *
 * --SETTERS------------------------------
 * private  panSetRoot(...)         stores root Panel  private  panSetFlow(...)         stores vertical FlexPanel  private  panSetCards(...)        stores Z-order cards A, B, and C
 * private  panSetZReadout(...)     stores Z-order readout Label  private  panSetZs(...)           stores Z indices for cards A, B, and C
 * ============================================================================
 */

;;GETTER
static Panel panGetRoot(const PanelsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn panSetRoot(PanelsPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn panSetFlow(PanelsPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Panel panGetCardA(const PanelsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).zCardA;
}

;;GETTER
static Panel panGetCardB(const PanelsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).zCardB;
}

;;GETTER
static Panel panGetCardC(const PanelsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).zCardC;
}

;;SETTER
static fn panSetCards(PanelsPage *p, Panel a, Panel b, Panel c)
{
    if (!p)
        return;

    (*p).zCardA = a;
    (*p).zCardB = b;
    (*p).zCardC = c;
}

;;GETTER
static Label panGetZReadout(const PanelsPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).zReadout;
}

;;SETTER
static fn panSetZReadout(PanelsPage *p, Label ro)
{
    if (!p)
        return;

    (*p).zReadout = ro;
}

;;GETTER
static i32 panGetZA(const PanelsPage *p)
{
    if (!p)
        return 1;

    return (*p).zA;
}

;;GETTER
static i32 panGetZB(const PanelsPage *p)
{
    if (!p)
        return 2;

    return (*p).zB;
}

;;GETTER
static i32 panGetZC(const PanelsPage *p)
{
    if (!p)
        return 3;

    return (*p).zC;
}

;;SETTER
static fn panSetZs(PanelsPage *p, i32 a, i32 b, i32 c)
{
    if (!p)
        return;

    (*p).zA = a;
    (*p).zB = b;
    (*p).zC = c;
}

;;GETTER
static utf8 *panGetBuf(PanelsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn panSyncZ(PanelsPage *page)
{
    if (!page)
        return;

    i32 za = panGetZA(page);
    i32 zb = panGetZB(page);
    i32 zc = panGetZC(page);
    Panel a = panGetCardA(page);
    Panel b = panGetCardB(page);
    Panel c = panGetCardC(page);

    if (a.pointer)
        Panel_setZ(a, za);

    if (b.pointer)
        Panel_setZ(b, zb);

    if (c.pointer)
        Panel_setZ(c, zc);

    Label ro = panGetZReadout(page);
    utf8 *buf = panGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 128u, "Z-Order:  A=%d   B=%d   C=%d", za, zb, zc);
        Label_setText(ro, buf);
    }
}

static fn onBringA([[maybe_unused]] Button b, any ud)
{
    PanelsPage *p = (PanelsPage*) ud;
    panSetZs(p, 10, 2, 3);
    panSyncZ(p);
}

static fn onPushA([[maybe_unused]] Button b, any ud)
{
    PanelsPage *p = (PanelsPage*) ud;
    panSetZs(p, -5, 2, 3);
    panSyncZ(p);
}

static fn onBringB([[maybe_unused]] Button b, any ud)
{
    PanelsPage *p = (PanelsPage*) ud;
    panSetZs(p, 1, 10, 3);
    panSyncZ(p);
}

static fn onBringC([[maybe_unused]] Button b, any ud)
{
    PanelsPage *p = (PanelsPage*) ud;
    panSetZs(p, 1, 2, 10);
    panSyncZ(p);
}

static fn onResetZ([[maybe_unused]] Button b, any ud)
{
    PanelsPage *p = (PanelsPage*) ud;
    panSetZs(p, 1, 2, 3);
    panSyncZ(p);
}

static Button makePanBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 32.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
PanelsPage *PanelsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    PanelsPage *page = (PanelsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(PanelsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(PanelsPage));
    panSetZs(page, 1, 2, 3);

    f32 pageH = height > 1060.0f ? height : 1060.0f;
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
    Panel_setTag(root, "page_panels");
    panSetRoot(page, root);
    panSetFlow(page, flow);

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
        Label t = Label("Panel Hierarchy, Z-Order & Insets", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("6-level deep Panel nesting, sibling Panel_setZ sorting, padding vs margin, and alpha stacking",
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

    Panel nestCard = Panel(innerW, 330.0f);
    if (nestCard.pointer) {
        Panel_setRadius(nestCard, 6.0f);
        Panel_setBackground(nestCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(nestCard, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        Label nt = Label("Deep 6-Level Panel Nesting (L1 -> L6)", ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (nt.pointer) {
            Label_setFont(nt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(nt, 18.0f, 14.0f);
            Panel_addLabel(nestCard, nt);
        }

        static string levelNames[6] = {
            "L1 Shell", "L2 Frame", "L3 Deck", "L4 Card", "L5 Well", "L6 Core"
        };
        static const u32 levelBgs[6] = {
            0x1E293BFFu, 0x1E3A5FFFu, 0x1D4ED8FFu, 0x0F766EFFu, 0x6D28D9FFu, 0xBE185DFFu
        };
        static const u32 levelBds[6] = {
            0x64748BFFu, 0x60A5FAFFu, 0x93C5FDFFu, 0x5EEAD4FFu, 0xC4B5FDFFu, 0xF9A8D4FFu
        };

        Panel parent = nestCard;
        f32 curW = innerW - 36.0f;
        f32 curH = 270.0f;
        for (u32 i = 0u; i < 6u; i++) {
            Panel lvl = Panel(curW, curH);
            if (!lvl.pointer)
                break;
            if (i == 0u)
                Panel_setLocation(lvl, 18.0f, 44.0f);
            else
                Panel_setLocation(lvl, 22.0f, 34.0f);

            Panel_setRadius(lvl, 5.0f);
            Panel_setBackground(lvl, levelBgs[i]);
            Panel_setBorder(lvl, levelBds[i], 1.5f);

            Label ll = Label(levelNames[i], ColorRGBA_pack(248u, 250u, 252u, 255u));
            if (ll.pointer) {
                Label_setFont(ll, "Menlo", 13.0f, true);
                Label_setOffset(ll, 12.0f, 8.0f);
                Panel_addLabel(lvl, ll);
            }

            Panel_add(parent, lvl);
            parent = lvl;
            curW -= 44.0f;
            curH -= 42.0f;
        }

        FlexPanel_add(flow, nestCard);
    }

    Panel zLab = Panel(innerW, 270.0f);
    if (zLab.pointer) {
        Panel_setRadius(zLab, 6.0f);
        Panel_setBackground(zLab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(zLab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (row.pointer) {
            Panel_setLocation(row, 16.0f, 14.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 8.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);

            Button btns[5];
            btns[0] = makePanBtn("Bring A Front", onBringA, page);
            btns[1] = makePanBtn("Push A Back", onPushA, page);
            btns[2] = makePanBtn("Bring B Front", onBringB, page);
            btns[3] = makePanBtn("Bring C Front", onBringC, page);
            btns[4] = makePanBtn("Reset Z", onResetZ, page);
            for (u32 i = 0u; i < 5u; i++) {
                if (btns[i].pointer)
                    FlexPanel_add(row, btns[i]);
            }
            Panel_add(zLab, row);
        }

        Label zro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (zro.pointer) {
            Label_setFont(zro, "Menlo", 14.0f, false);
            Label_setOffset(zro, 18.0f, 60.0f);
            Panel_addLabel(zLab, zro);
            panSetZReadout(page, zro);
        }

        Panel stage = Panel(innerW - 32.0f, 164.0f);
        if (stage.pointer) {
            Panel_setStickiness(stage, true, true, false, false);
            Panel_setPaddingEdges(stage, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(stage, 0.0f, 88.0f);
            Panel_setRadius(stage, 5.0f);
            Panel_setBackground(stage, ColorRGBA_pack(12u, 18u, 30u, 255u));
            Panel_setBorder(stage, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel ca = Panel(200.0f, 96.0f);
            Panel cb = Panel(200.0f, 96.0f);
            Panel cc = Panel(200.0f, 96.0f);
            if (ca.pointer && cb.pointer && cc.pointer) {
                Panel_setLocation(ca, 80.0f, 18.0f);
                Panel_setRadius(ca, 5.0f);
                Panel_setBackground(ca, ColorRGBA_pack(37u, 99u, 235u, 240u));
                Panel_setBorder(ca, ColorRGBA_pack(147u, 197u, 253u, 255u), 2.0f);
                Label la = Label("Sibling A", ColorRGBA_pack(248u, 250u, 252u, 255u));
                if (la.pointer) {
                    Label_setFont(la, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(la, 14.0f, 12.0f);
                    Panel_addLabel(ca, la);
                }

                Panel_setLocation(cb, 190.0f, 36.0f);
                Panel_setRadius(cb, 5.0f);
                Panel_setBackground(cb, ColorRGBA_pack(16u, 185u, 129u, 240u));
                Panel_setBorder(cb, ColorRGBA_pack(167u, 243u, 208u, 255u), 2.0f);
                Label lb = Label("Sibling B", ColorRGBA_pack(248u, 250u, 252u, 255u));
                if (lb.pointer) {
                    Label_setFont(lb, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(lb, 14.0f, 12.0f);
                    Panel_addLabel(cb, lb);
                }

                Panel_setLocation(cc, 300.0f, 54.0f);
                Panel_setRadius(cc, 5.0f);
                Panel_setBackground(cc, ColorRGBA_pack(217u, 70u, 239u, 240u));
                Panel_setBorder(cc, ColorRGBA_pack(245u, 208u, 254u, 255u), 2.0f);
                Label lc = Label("Sibling C", ColorRGBA_pack(248u, 250u, 252u, 255u));
                if (lc.pointer) {
                    Label_setFont(lc, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(lc, 14.0f, 12.0f);
                    Panel_addLabel(cc, lc);
                }

                Panel_add(stage, ca);
                Panel_add(stage, cb);
                Panel_add(stage, cc);
                panSetCards(page, ca, cb, cc);
            }

            Panel_add(zLab, stage);
        }

        FlexPanel_add(flow, zLab);
    }

    GridPanel grid = GridPanel(2u, innerW, 240.0f);
    if (grid.pointer) {
        Panel_setBackground(grid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid, 16.0f, 16.0f);

        Panel padCard = Panel(440.0f, 220.0f);
        if (padCard.pointer) {
            Panel_setRadius(padCard, 6.0f);
            Panel_setBackground(padCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(padCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Label pt = Label("Padding (self) vs Margin (child)", ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (pt.pointer) {
                Label_setFont(pt, "Helvetica Neue", 16.0f, true);
                Label_setOffset(pt, 16.0f, 14.0f);
                Panel_addLabel(padCard, pt);
            }

            Panel outer = Panel(400.0f, 152.0f);
            if (outer.pointer) {
                Panel_setStickiness(outer, true, true, false, false);
                Panel_setLocation(outer, 0.0f, 30.0f);
                Panel_setRadius(outer, 8.0f);
                Panel_setBackground(outer, ColorRGBA_pack(30u, 41u, 59u, 255u));
                Panel_setBorder(outer, ColorRGBA_pack(96u, 165u, 250u, 200u), 1.5f);
                Panel_setPaddingEdges(outer, 18.0f, 18.0f, 18.0f, 18.0f);

                Panel inner = Panel(100.0f, 60.0f);
                if (inner.pointer) {
                    Panel_setFillParent(inner, true);
                    Panel_setMarginEdges(inner, 10.0f, 14.0f, 10.0f, 14.0f);
                    Panel_setRadius(inner, 6.0f);
                    Panel_setBackground(inner, ColorRGBA_pack(15u, 118u, 110u, 230u));
                    Panel_setBorder(inner, ColorRGBA_pack(94u, 234u, 212u, 255u), 1.5f);
                    Label il = Label("pad=18 + margin=(10,14)", ColorRGBA_pack(240u, 253u, 250u, 255u));
                    if (il.pointer) {
                        Label_setFont(il, "Menlo", 13.0f, false);
                        Label_setOffset(il, 16.0f, 36.0f);
                        Panel_addLabel(inner, il);
                    }
                    Panel_add(outer, inner);
                }
                Panel_add(padCard, outer);
            }
            GridPanel_add(grid, padCard);
        }

        Panel alphaCard = Panel(440.0f, 220.0f);
        if (alphaCard.pointer) {
            Panel_setRadius(alphaCard, 6.0f);
            Panel_setBackground(alphaCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(alphaCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Label at = Label("Translucent & Colored Panel Stacking", ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (at.pointer) {
                Label_setFont(at, "Helvetica Neue", 16.0f, true);
                Label_setOffset(at, 16.0f, 14.0f);
                Panel_addLabel(alphaCard, at);
            }

            Panel base = Panel(400.0f, 152.0f);
            if (base.pointer) {
                Panel_setStickiness(base, true, true, false, false);
                Panel_setPaddingEdges(base, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(base, 0.0f, 48.0f);
                Panel_setRadius(base, 8.0f);
                Panel_setBackground(base, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setBorder(base, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.0f);

                Panel s1 = Panel(170.0f, 96.0f);
                Panel s2 = Panel(170.0f, 96.0f);
                Panel s3 = Panel(170.0f, 96.0f);
                if (s1.pointer && s2.pointer && s3.pointer) {
                    Panel_setLocation(s1, 18.0f, 16.0f);
                    Panel_setRadius(s1, 8.0f);
                    Panel_setBackground(s1, ColorRGBA_pack(56u, 189u, 248u, 110u));
                    Panel_setBorder(s1, ColorRGBA_pack(125u, 211u, 252u, 220u), 1.5f);

                    Panel_setLocation(s2, 110.0f, 28.0f);
                    Panel_setRadius(s2, 8.0f);
                    Panel_setBackground(s2, ColorRGBA_pack(168u, 85u, 247u, 125u));
                    Panel_setBorder(s2, ColorRGBA_pack(216u, 180u, 254u, 220u), 1.5f);

                    Panel_setLocation(s3, 202.0f, 40.0f);
                    Panel_setRadius(s3, 8.0f);
                    Panel_setBackground(s3, ColorRGBA_pack(244u, 63u, 94u, 140u));
                    Panel_setBorder(s3, ColorRGBA_pack(253u, 164u, 175u, 220u), 1.5f);

                    Panel_add(base, s1);
                    Panel_add(base, s2);
                    Panel_add(base, s3);
                }
                Panel_add(alphaCard, base);
            }
            GridPanel_add(grid, alphaCard);
        }

        FlexPanel_add(flow, grid);
    }

    panSyncZ(page);
    return page;
}

;;DECONSTRUCT
fn PanelsPage_destroy(PanelsPage *page)
{
    if (!page)
        return;

    Panel root = panGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel PanelsPage_panel(const PanelsPage *page)
{
    return panGetRoot(page);
}
