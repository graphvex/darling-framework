#include "vex.h"
#include "pages/radius/radius_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: RadiusPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing analytic SDF per-corner radii
 * (CornerRadius_4 / Panel_setCornerRadii) with a curated shape gallery and a
 * live interactive TL/TR/BR/BL tuner.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: RadiusPage (test/pages/radius/radius_page.c)
 * ============================================================================
 * Scrollable column hosting a live per-corner radius editor and a 4x2 grid of
 * variadic corner-radius shapes.
 *
 * --CONSTRUCTORS-------------------------
 * public   RadiusPage_3(...)       builds the corner radius exhibit
 *
 * --FUNCTIONS----------------------------
 * public   RadiusPage_destroy(...) frees page wrapper and unmounted root
 * public   RadiusPage_panel(...)   returns root Panel  ============================================================================
 */

;;GETTER
static Panel radGetRoot(const RadiusPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn radSetRoot(RadiusPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn radSetFlow(RadiusPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}
;;GETTER
static Panel radGetLive(const RadiusPage *p)
{
    return p ? (*p).liveCard : Panel_zero();
}
;;SETTER
static fn radSetLive(RadiusPage *p, Panel c)
{
    if (p)
        (*p).liveCard = c;
}
;;GETTER
static Label radGetReadout(const RadiusPage *p)
{
    return p ? (*p).readout : Label_zero();
}
;;SETTER
static fn radSetReadout(RadiusPage *p, Label l)
{
    if (p)
        (*p).readout = l;
}
;;GETTER
static f32 radGetTL(const RadiusPage *p)
{
    return p ? (*p).tl : 0.0f;
}
;;GETTER
static f32 radGetTR(const RadiusPage *p)
{
    return p ? (*p).tr : 0.0f;
}
;;GETTER
static f32 radGetBR(const RadiusPage *p)
{
    return p ? (*p).br : 0.0f;
}
;;GETTER
static f32 radGetBL(const RadiusPage *p)
{
    return p ? (*p).bl : 0.0f;
}
;;SETTER
static fn radSetCorners(RadiusPage *p, f32 tl, f32 tr, f32 br, f32 bl)
{
    if (!p)
        return;
    (*p).tl = tl;
    (*p).tr = tr;
    (*p).br = br;
    (*p).bl = bl;
}
;;GETTER
static utf8 *radGetBuf(RadiusPage *p)
{
    return p ? (*p).readoutBuf : nullptr;
}

static f32 clampRad(f32 v)
{
    if (v < 0.0f)
        return 0.0f;
    if (v > 90.0f)
        return 90.0f;
    return v;
}

static fn radSync(RadiusPage *page)
{
    if (!page)
        return;

    f32 tl = radGetTL(page);
    f32 tr = radGetTR(page);
    f32 br = radGetBR(page);
    f32 bl = radGetBL(page);
    Panel card = radGetLive(page);
    if (card.pointer)
        Panel_setCornerRadii(card, tl, tr, br, bl);

    Label ro = radGetReadout(page);
    utf8 *buf = radGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 128u, "CornerRadius(TL=%.0f, TR=%.0f, BR=%.0f, BL=%.0f)",
                 (d64) tl, (d64) tr, (d64) br, (d64) bl);
        Label_setText(ro, buf);
    }
}

static fn onTlDown([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, clampRad(radGetTL(p) - 8.0f), radGetTR(p), radGetBR(p), radGetBL(p));
    radSync(p);
}
static fn onTlUp([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, clampRad(radGetTL(p) + 8.0f), radGetTR(p), radGetBR(p), radGetBL(p));
    radSync(p);
}
static fn onTrDown([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), clampRad(radGetTR(p) - 8.0f), radGetBR(p), radGetBL(p));
    radSync(p);
}
static fn onTrUp([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), clampRad(radGetTR(p) + 8.0f), radGetBR(p), radGetBL(p));
    radSync(p);
}
static fn onBrDown([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), radGetTR(p), clampRad(radGetBR(p) - 8.0f), radGetBL(p));
    radSync(p);
}
static fn onBrUp([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), radGetTR(p), clampRad(radGetBR(p) + 8.0f), radGetBL(p));
    radSync(p);
}
static fn onBlDown([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), radGetTR(p), radGetBR(p), clampRad(radGetBL(p) - 8.0f));
    radSync(p);
}
static fn onBlUp([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, radGetTL(p), radGetTR(p), radGetBR(p), clampRad(radGetBL(p) + 8.0f));
    radSync(p);
}
static fn onRadReset([[maybe_unused]] Button b, any ud)
{
    RadiusPage *p = (RadiusPage*) ud;
    radSetCorners(p, 48.0f, 8.0f, 48.0f, 8.0f);
    radSync(p);
}

static Button makeRadBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 16.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
RadiusPage *RadiusPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    RadiusPage *page = (RadiusPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(RadiusPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(RadiusPage));
    radSetCorners(page, 48.0f, 8.0f, 48.0f, 8.0f);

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
    Panel_setTag(root, "page_radius");
    radSetRoot(page, root);
    radSetFlow(page, flow);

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
        Label t = Label("Corner Radius -- Analytic Per-Corner Variadic SDF", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Independent TL / TR / BR / BL radii with zero triangle tessellation and automatic over-radius clamping",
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

    Panel lab = Panel(innerW, 274.0f);
    if (lab.pointer) {
        Panel_setRadius(lab, 14.0f);
        Panel_setBackground(lab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(lab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 42.0f);
        if (row.pointer) {
            Panel_setLocation(row, 16.0f, 14.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 8.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);
            Button btns[9];
            btns[0] = makeRadBtn("TL -", onTlDown, page);
            btns[1] = makeRadBtn("TL +", onTlUp, page);
            btns[2] = makeRadBtn("TR -", onTrDown, page);
            btns[3] = makeRadBtn("TR +", onTrUp, page);
            btns[4] = makeRadBtn("BR -", onBrDown, page);
            btns[5] = makeRadBtn("BR +", onBrUp, page);
            btns[6] = makeRadBtn("BL -", onBlDown, page);
            btns[7] = makeRadBtn("BL +", onBlUp, page);
            btns[8] = makeRadBtn("Leaf Preset", onRadReset, page);
            for (u32 i = 0u; i < 9u; i++) {
                if (btns[i].pointer)
                    FlexPanel_add(row, btns[i]);
            }
            Panel_add(lab, row);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 16.0f, false);
            Label_setOffset(ro, 18.0f, 64.0f);
            Panel_addLabel(lab, ro);
            radSetReadout(page, ro);
        }

        Panel live = Panel(340.0f, 152.0f);
        if (live.pointer) {
            Panel_setAnchor(live, PART_CENTER);
            Panel_setPivot(live, PART_CENTER);
            Panel_setLocation(live, 0.0f, 36.0f);
            Panel_setBackground(live, ColorRGBA_pack(34u, 52u, 88u, 255u));
            Panel_setBorder(live, ColorRGBA_pack(56u, 189u, 248u, 255u), 3.0f);
            Panel_setShadow(live, 0.0f, 12.0f, 26.0f, ColorRGBA_pack(0u, 0u, 0u, 145u));
            Label lt = Label("Interactive Variadic Card", ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label ls = Label("Tap TL / TR / BR / BL buttons above", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 18.0f, true);
                Label_setOffset(lt, 48.0f, 48.0f);
                Panel_addLabel(live, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Helvetica Neue", 16.0f, false);
                Label_setOffset(ls, 52.0f, 82.0f);
                Panel_addLabel(live, ls);
            }
            Panel_add(lab, live);
            radSetLive(page, live);
        }
        FlexPanel_add(flow, lab);
    }

    GridPanel grid = GridPanel(4u, innerW, 430.0f);
    if (grid.pointer) {
        Panel_setBackground(grid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid, 16.0f, 16.0f);

        static string names[8] = {
            "Full Pill", "Botanical Leaf", "Speech Bubble", "Browser Tab",
            "Over-Clamped Circle", "Diagonal Cut", "Asymmetric Card", "Sharp Blueprint"
        };
        static string specs[8] = {
            "(99, 99, 99, 99)", "(56, 4, 56, 4)", "(28, 28, 28, 2)", "(26, 26, 0, 0)",
            "(999) on 110x110", "(0, 44, 0, 44)", "(46, 12, 28, 4)", "(0, 0, 0, 0)"
        };
        static const f32 rTL[8] = { 99.0f, 56.0f, 28.0f, 26.0f, 999.0f, 0.0f, 46.0f, 0.0f };
        static const f32 rTR[8] = { 99.0f, 4.0f, 28.0f, 26.0f, 999.0f, 44.0f, 12.0f, 0.0f };
        static const f32 rBR[8] = { 99.0f, 56.0f, 28.0f, 0.0f, 999.0f, 0.0f, 28.0f, 0.0f };
        static const f32 rBL[8] = { 99.0f, 4.0f, 2.0f, 0.0f, 999.0f, 44.0f, 4.0f, 0.0f };
        static const u32 cols[8] = {
            0x60A5FAFFu, 0x34D399FFu, 0xFBBF24FFu, 0xA78BFAFFu,
            0xF472B6FFu, 0x38BDF8FFu, 0xFB923CFFu, 0x94A3B8FFu
        };

        for (u32 i = 0u; i < 8u; i++) {
            Panel cell = Panel(220.0f, 200.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 12.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            f32 sw = (i == 4u) ? 104.0f : 152.0f;
            f32 sh = (i == 0u) ? 62.0f : (i == 4u ? 104.0f : 96.0f);
            Panel shape = Panel(sw, sh);
            if (shape.pointer) {
                Panel_setAnchor(shape, PART_CENTER);
                Panel_setPivot(shape, PART_CENTER);
                Panel_setLocation(shape, 0.0f, -18.0f);
                Panel_setCornerRadii(shape, rTL[i], rTR[i], rBR[i], rBL[i]);
                Panel_setBackground(shape, ColorRGBA_pack(30u, 44u, 72u, 255u));
                Panel_setBorder(shape, cols[i], 2.5f);
                Panel_setHoverStyle(shape, ColorRGBA_pack(255u, 255u, 255u, 230u), 3.0f, -3.0f);
                Panel_add(cell, shape);
            }

            Label nt = Label(names[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            Label ns = Label(specs[i], ColorRGBA_pack(146u, 174u, 214u, 255u));
            if (nt.pointer) {
                Label_setFont(nt, "Helvetica Neue", 17.0f, true);
                Label_setOffset(nt, 16.0f, 148.0f);
                Panel_addLabel(cell, nt);
            }
            if (ns.pointer) {
                Label_setFont(ns, "Menlo", 14.0f, false);
                Label_setOffset(ns, 16.0f, 172.0f);
                Panel_addLabel(cell, ns);
            }
            GridPanel_add(grid, cell);
        }
        FlexPanel_add(flow, grid);
    }

    radSync(page);
    return page;
}

;;DECONSTRUCT
fn RadiusPage_destroy(RadiusPage *page)
{
    if (!page)
        return;

    Panel root = radGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel RadiusPage_panel(const RadiusPage *page)
{
    return radGetRoot(page);
}
