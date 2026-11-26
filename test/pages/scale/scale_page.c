#include "vex.h"
#include "pages/scale/scale_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ScalePage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing uniform and anisotropic
 * Panel_setScale, crisp glyph and border Panel_setUiScale, and a combined
 * Rotation + Scale + UI Scale nested-child interactive exhibit.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScalePage (test/pages/scale/scale_page.c)
 * ============================================================================
 * Scrollable column hosting an interactive combined transform lab, an
 * anisotropic scale grid, and a UI scale crispness grid.
 *
 * --CONSTRUCTORS-------------------------
 * public   ScalePage_3(...)        builds the scale and UI scale exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ScalePage_destroy(...)  frees page wrapper and unmounted root
 * public   ScalePage_panel(...)    returns root Panel
 * private  sclSync(...)            applies scale/uiScale/rotZ and readout
 * private  makeSclBtn(...)         builds a toolbar button
 *
 * --GETTERS------------------------------
 * private  sclGetRoot(...)         returns root Panel
 * private  sclGetCombo(...)        returns interactive parent Panel
 * private  sclGetReadout(...)      returns live readout Label
 * private  sclGetSX(...)           returns scaleX
 * private  sclGetSY(...)           returns scaleY
 * private  sclGetUi(...)           returns uiScale
 * private  sclGetRot(...)          returns Z rotation in degrees
 * private  sclGetBuf(...)          returns readout text buffer
 *
 * --SETTERS------------------------------
 * private  sclSetRoot(...)         stores root Panel
 * private  sclSetFlow(...)         stores vertical FlexPanel
 * private  sclSetCombo(...)        stores interactive parent Panel
 * private  sclSetReadout(...)      stores readout Label
 * private  sclSetVals(...)         stores scaleX, scaleY, uiScale, and rotZ
 * ============================================================================
 */

;;GETTER
static Panel *sclGetRoot(const ScalePage *p)
{
    if (!p)
        return nullptr;

    return (*p).root;
}

;;SETTER
static fn sclSetRoot(ScalePage *p, Panel *root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn sclSetFlow(ScalePage *p, FlexPanel *flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Panel *sclGetCombo(const ScalePage *p)
{
    if (!p)
        return nullptr;

    return (*p).comboCard;
}

;;SETTER
static fn sclSetCombo(ScalePage *p, Panel *card)
{
    if (!p)
        return;

    (*p).comboCard = card;
}

;;GETTER
static Label *sclGetReadout(const ScalePage *p)
{
    if (!p)
        return nullptr;

    return (*p).readout;
}

;;SETTER
static fn sclSetReadout(ScalePage *p, Label *ro)
{
    if (!p)
        return;

    (*p).readout = ro;
}

;;GETTER
static f32 sclGetSX(const ScalePage *p)
{
    if (!p)
        return 1.0f;

    return (*p).scaleX;
}

;;GETTER
static f32 sclGetSY(const ScalePage *p)
{
    if (!p)
        return 1.0f;

    return (*p).scaleY;
}

;;GETTER
static f32 sclGetUi(const ScalePage *p)
{
    if (!p)
        return 1.0f;

    return (*p).uiScale;
}

;;GETTER
static f32 sclGetRot(const ScalePage *p)
{
    if (!p)
        return 0.0f;

    return (*p).rotZ;
}

;;SETTER
static fn sclSetVals(ScalePage *p, f32 sx, f32 sy, f32 uis, f32 rz)
{
    if (!p)
        return;

    (*p).scaleX = sx;
    (*p).scaleY = sy;
    (*p).uiScale = uis;
    (*p).rotZ = rz;
}

;;GETTER
static utf8 *sclGetBuf(ScalePage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static f32 clampScale(f32 v)
{
    if (v < 0.50f)
        return 0.50f;

    if (v > 1.75f)
        return 1.75f;

    return v;
}

static fn sclSync(ScalePage *page)
{
    if (!page)
        return;

    f32 sx = sclGetSX(page);
    f32 sy = sclGetSY(page);
    f32 uis = sclGetUi(page);
    f32 rz = sclGetRot(page);
    Panel *combo = sclGetCombo(page);
    if (combo) {
        Panel_setScale(combo, sx, sy);
        Panel_setUiScale(combo, uis);
        Panel_setRotation(combo, rz);
    }

    Label *ro = sclGetReadout(page);
    utf8 *buf = sclGetBuf(page);
    if (ro && buf) {
        snprintf(buf, 160u,
                 "scale=(%.2f, %.2f)  uiScale=%.2f  rotZ=%.0f deg",
                 (d64) sx, (d64) sy, (d64) uis, (d64) rz);
        Label_setText(ro, buf);
    }
}

static fn onScaleDown([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, clampScale(sclGetSX(p) - 0.15f), clampScale(sclGetSY(p) - 0.15f), sclGetUi(p), sclGetRot(p));
    sclSync(p);
}

static fn onScaleUp([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, clampScale(sclGetSX(p) + 0.15f), clampScale(sclGetSY(p) + 0.15f), sclGetUi(p), sclGetRot(p));
    sclSync(p);
}

static fn onStretchX([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, 1.35f, 0.78f, sclGetUi(p), sclGetRot(p));
    sclSync(p);
}

static fn onStretchY([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, 0.78f, 1.35f, sclGetUi(p), sclGetRot(p));
    sclSync(p);
}

static fn onUiDown([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, sclGetSX(p), sclGetSY(p), clampScale(sclGetUi(p) - 0.15f), sclGetRot(p));
    sclSync(p);
}

static fn onUiUp([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, sclGetSX(p), sclGetSY(p), clampScale(sclGetUi(p) + 0.15f), sclGetRot(p));
    sclSync(p);
}

static fn onSclRotDown([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, sclGetSX(p), sclGetSY(p), sclGetUi(p), sclGetRot(p) - 15.0f);
    sclSync(p);
}

static fn onSclRotUp([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, sclGetSX(p), sclGetSY(p), sclGetUi(p), sclGetRot(p) + 15.0f);
    sclSync(p);
}

static fn onSclReset([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, 1.05f, 1.05f, 1.15f, -8.0f);
    sclSync(p);
}

static fn onChildScaleClick([[maybe_unused]] Button *b, any ud)
{
    ScalePage *p = (ScalePage*) ud;
    sclSetVals(p, sclGetSX(p), sclGetSY(p), sclGetUi(p), sclGetRot(p) + 15.0f);
    sclSync(p);
}

static Button *makeSclBtn(string label, ButtonClickFn cb, any ud)
{
    Button *b = Button(label, SIZE_AUTO, 34.0f);
    if (!b)
        return nullptr;

    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
ScalePage *ScalePage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ScalePage *page = (ScalePage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ScalePage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ScalePage));
    sclSetVals(page, 1.05f, 1.05f, 1.15f, -8.0f);

    f32 pageH = height > 1060.0f ? height : 1060.0f;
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
    Panel_setTag(root, "page_scale");
    sclSetRoot(page, root);
    sclSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel *hdr = Panel(innerW, 70.0f);
    if (hdr) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label *t = Label("Scale, UI Scale & Combined Child Transform", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label *s = Label("Uniform & anisotropic scaling, crisp glyph/border uiScale, and nested Rotation + Scale inheritance",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel *lab = Panel(innerW, 340.0f);
    if (lab) {
        Panel_setRadius(lab, 14.0f);
        Panel_setBackground(lab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(lab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel *row = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (row) {
            Panel_setOffset(row, 16.0f, 14.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 6.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);

            Button *btns[9];
            btns[0] = makeSclBtn("S -", onScaleDown, page);
            btns[1] = makeSclBtn("S +", onScaleUp, page);
            btns[2] = makeSclBtn("Wide", onStretchX, page);
            btns[3] = makeSclBtn("Tall", onStretchY, page);
            btns[4] = makeSclBtn("UI -", onUiDown, page);
            btns[5] = makeSclBtn("UI +", onUiUp, page);
            btns[6] = makeSclBtn("R -", onSclRotDown, page);
            btns[7] = makeSclBtn("R +", onSclRotUp, page);
            btns[8] = makeSclBtn("Reset", onSclReset, page);
            for (u32 i = 0u; i < 9u; i++) {
                if (btns[i])
                    FlexPanel_add(row, btns[i]);
            }
            Panel_add(lab, row);
        }

        Label *ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 62.0f);
            Panel_addLabel(lab, ro);
            sclSetReadout(page, ro);
        }

        Panel *combo = Panel(320.0f, 152.0f);
        if (combo) {
            Panel_setAnchor(combo, PART_CENTER);
            Panel_setPivot(combo, PART_CENTER);
            Panel_setOffset(combo, 0.0f, 38.0f);
            Panel_setRadius(combo, 12.0f);
            Panel_setBackground(combo, ColorRGBA_pack(30u, 58u, 96u, 255u));
            Panel_setBorder(combo, ColorRGBA_pack(56u, 189u, 248u, 255u), 2.0f);
            Panel_setShadow(combo, 0.0f, 12.0f, 24.0f, ColorRGBA_pack(0u, 0u, 0u, 150u));

            Label *ct = Label("Combined Parent", ColorRGBA_pack(240u, 246u, 255u, 255u));
            if (ct) {
                Label_setFont(ct, "Helvetica Neue", 18.0f, true);
                Label_setOffset(ct, 18.0f, 18.0f);
                Panel_addLabel(combo, ct);
            }

            Label *cs = Label("Scales, stretches & rotates children", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (cs) {
                Label_setFont(cs, "Helvetica Neue", 13.0f, false);
                Label_setOffset(cs, 18.0f, 46.0f);
                Panel_addLabel(combo, cs);
            }

            Panel *badge = Panel(64.0f, 24.0f);
            if (badge) {
                Panel_setAnchor(badge, PART_TOP_RIGHT);
                Panel_setPivot(badge, PART_TOP_RIGHT);
                Panel_setOffset(badge, -14.0f, 14.0f);
                Panel_setRadius(badge, 99.0f);
                Panel_setBackground(badge, ColorRGBA_pack(245u, 158u, 11u, 235u));
                Label *bl = Label("SYNC", ColorRGBA_pack(20u, 14u, 6u, 255u));
                if (bl) {
                    Label_setFont(bl, "Menlo", 11.0f, true);
                    Label_setOffset(bl, 16.0f, 5.0f);
                    Panel_addLabel(badge, bl);
                }
                Panel_add(combo, badge);
            }

            Button *cb = Button("Child Button", 150.0f, 34.0f);
            if (cb) {
                Panel_setOffset(cb, 18.0f, 94.0f);
                Button_setFont(cb, "Menlo", 13.0f, true);
                Button_onClick(cb, onChildScaleClick, page);
                Panel_add(combo, cb);
            }

            Panel_add(lab, combo);
            sclSetCombo(page, combo);
        }

        FlexPanel_add(flow, lab);
    }

    GridPanel *gridAniso = GridPanel(4u, innerW, 210.0f);
    if (gridAniso) {
        Panel_setBackground(gridAniso, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(gridAniso, 16.0f, 16.0f);

        static const f32 sxArr[4] = { 0.72f, 1.22f, 1.44f, 0.72f };
        static const f32 syArr[4] = { 0.72f, 1.22f, 0.72f, 1.38f };
        static string names[4] = { "Uniform 0.72x", "Uniform 1.22x", "Wide 1.44 x 0.72", "Tall 0.72 x 1.38" };

        for (u32 i = 0u; i < 4u; i++) {
            Panel *cell = Panel(220.0f, 190.0f);
            if (!cell)
                continue;
            Panel_setRadius(cell, 12.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel *card = Panel(106.0f, 68.0f);
            if (card) {
                Panel_setAnchor(card, PART_CENTER);
                Panel_setPivot(card, PART_CENTER);
                Panel_setOffset(card, 0.0f, -14.0f);
                Panel_setRadius(card, 8.0f);
                Panel_setBackground(card, ColorRGBA_pack(15u, 118u, 110u, 255u));
                Panel_setBorder(card, ColorRGBA_pack(94u, 234u, 212u, 255u), 2.0f);
                Panel_setScale(card, sxArr[i], syArr[i]);
                Label *cl = Label("Scale", ColorRGBA_pack(240u, 253u, 250u, 255u));
                if (cl) {
                    Label_setFont(cl, "Menlo", 13.0f, true);
                    Label_setOffset(cl, 32.0f, 25.0f);
                    Panel_addLabel(card, cl);
                }
                Panel_add(cell, card);
            }

            Label *lt = Label(names[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (lt) {
                Label_setFont(lt, "Menlo", 14.0f, false);
                Label_setOffset(lt, 16.0f, 152.0f);
                Panel_addLabel(cell, lt);
            }
            GridPanel_add(gridAniso, cell);
        }
        FlexPanel_add(flow, gridAniso);
    }

    GridPanel *gridUi = GridPanel(4u, innerW, 220.0f);
    if (gridUi) {
        Panel_setBackground(gridUi, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(gridUi, 16.0f, 16.0f);

        static const f32 uVals[4] = { 0.60f, 0.85f, 1.20f, 1.60f };
        static string uNames[4] = { "uiScale 0.60x", "uiScale 0.85x", "uiScale 1.20x", "uiScale 1.60x" };

        for (u32 i = 0u; i < 4u; i++) {
            Panel *cell = Panel(220.0f, 200.0f);
            if (!cell)
                continue;
            Panel_setRadius(cell, 12.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel *card = Panel(116.0f, 68.0f);
            if (card) {
                Panel_setAnchor(card, PART_CENTER);
                Panel_setPivot(card, PART_CENTER);
                Panel_setOffset(card, 0.0f, -14.0f);
                Panel_setRadius(card, 10.0f);
                Panel_setBackground(card, ColorRGBA_pack(109u, 40u, 217u, 235u));
                Panel_setBorder(card, ColorRGBA_pack(216u, 180u, 254u, 255u), 2.0f);
                Panel_setUiScale(card, uVals[i]);
                Label *cl = Label("Crisp UI", ColorRGBA_pack(250u, 245u, 255u, 255u));
                if (cl) {
                    Label_setFont(cl, "Helvetica Neue", 14.0f, true);
                    Label_setOffset(cl, 28.0f, 24.0f);
                    Panel_addLabel(card, cl);
                }
                Panel_add(cell, card);
            }

            Label *lt = Label(uNames[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (lt) {
                Label_setFont(lt, "Menlo", 14.0f, false);
                Label_setOffset(lt, 16.0f, 160.0f);
                Panel_addLabel(cell, lt);
            }
            GridPanel_add(gridUi, cell);
        }
        FlexPanel_add(flow, gridUi);
    }

    sclSync(page);
    return page;
}

;;DECONSTRUCT
fn ScalePage_destroy(ScalePage *page)
{
    if (!page)
        return;

    Panel *root = sclGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);

    MemoryArena_free(Darling_arena(), page);
}

Panel *ScalePage_panel(const ScalePage *page)
{
    return sclGetRoot(page);
}
