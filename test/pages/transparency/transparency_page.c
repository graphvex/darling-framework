/**
 * darling/test/pages/transparency/transparency_page.c -- Transparency &
 * recursive Panel_setOpacity() propagation exhibit.
 */

#include "vex.h"
#include "pages/transparency/transparency_page.h"
#include "nio/darling_memory.h"
#include "panel/grid_panel.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TransparencyPage
 * ============================================================================
 * Interactive showcase verifying Panel_setOpacity() across fills, borders,
 * shadows, badges, labels, images, and nested child Panels via recursive
 * opacity multiplication.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TransparencyPage (test/pages/transparency/transparency_page.c)
 * ============================================================================
 *
 * --CONSTRUCTORS-------------------------
 * public   TransparencyPage(...)          builds the 3-section exhibit
 * public   TransparencyPage_destroy(...)  releases the page state
 *
 * --FUNCTIONS----------------------------
 * public   TransparencyPage_panel(...)    returns root Panel 
 * public   TransparencyPage_subtreeBox()  returns live inherited-opacity box
 * private  transUpdateMeta(...)           formats current subtree opacity
 * private  onOpacityMinus(...)            decreases subtree opacity by 0.15
 * private  onOpacityPlus(...)             increases subtree opacity by 0.15
 * private  onOpacityReset(...)            resets subtree opacity to 0.55
 * ============================================================================
 */

;;GETTER
static Panel TransparencyPage_rootField(const TransparencyPage *p)
{
    return p ? (*p).root : Panel_zero();
}

;;SETTER
static fn TransparencyPage_setRootField(TransparencyPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}

;;SETTER
static fn TransparencyPage_setFlowField(TransparencyPage *p, FlexPanel f)
{
    if (p)
        (*p).flow = f;
}

;;GETTER
static Panel TransparencyPage_subtreeField(const TransparencyPage *p)
{
    return p ? (*p).subtreeBox : Panel_zero();
}

;;SETTER
static fn TransparencyPage_setSubtreeField(TransparencyPage *p, Panel b)
{
    if (p)
        (*p).subtreeBox = b;
}

;;GETTER
static Label TransparencyPage_metaField(const TransparencyPage *p)
{
    return p ? (*p).subtreeMeta : Label_zero();
}

;;SETTER
static fn TransparencyPage_setMetaField(TransparencyPage *p, Label l)
{
    if (p)
        (*p).subtreeMeta = l;
}

;;GETTER
static f32 TransparencyPage_opacityField(const TransparencyPage *p)
{
    return p ? (*p).subtreeOpacity : 0.55f;
}

;;SETTER
static fn TransparencyPage_setOpacityField(TransparencyPage *p, f32 v)
{
    if (!p)
        return;

    if (v < 0.05f)
        v = 0.05f;

    if (v > 1.0f)
        v = 1.0f;

    (*p).subtreeOpacity = v;
}

;;GETTER
static utf8 *TransparencyPage_metaBufField(TransparencyPage *p)
{
    return p ? (*p).metaBuf : nullptr;
}

;;GETTER
static TextAtlas transThemeTitle(const DemoTheme *t)
{
    if (t)
        return (*t).titleAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}

;;GETTER
static TextAtlas transThemeBody(const DemoTheme *t)
{
    if (t)
        return (*t).bodyAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}

;;GETTER
static TextAtlas transThemeSmall(const DemoTheme *t)
{
    if (t)
        return (*t).smallAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}

static fn transUpdateMeta(TransparencyPage *page)
{
    Label meta = TransparencyPage_metaField(page);
    utf8 *buf = TransparencyPage_metaBufField(page);
    if (!meta.pointer || !buf)
        return;

    f32 op = TransparencyPage_opacityField(page);
    snprintf(buf, 96u,
             "Parent Opacity: %.2f (propagates to fill, border, badge, image & child cards)",
             (d64) op);
    Label_setText(meta, (string) buf);
    Panel_setOpacity(TransparencyPage_subtreeField(page), op);
}

static fn onOpacityMinus([[maybe_unused]] Button btn, any ud)
{
    TransparencyPage *page = (TransparencyPage*) ud;
    if (!page)
        return;

    TransparencyPage_setOpacityField(page, TransparencyPage_opacityField(page) - 0.15f);
    transUpdateMeta(page);
}

static fn onOpacityPlus([[maybe_unused]] Button btn, any ud)
{
    TransparencyPage *page = (TransparencyPage*) ud;
    if (!page)
        return;

    TransparencyPage_setOpacityField(page, TransparencyPage_opacityField(page) + 0.15f);
    transUpdateMeta(page);
}

static fn onOpacityReset([[maybe_unused]] Button btn, any ud)
{
    TransparencyPage *page = (TransparencyPage*) ud;
    if (!page)
        return;

    TransparencyPage_setOpacityField(page, 0.55f);
    transUpdateMeta(page);
}

static Button transMakeBtn(const DemoTheme *theme, string text, f32 w,
                            ButtonClickFn cb, any ud)
{
    TextAtlas sa = transThemeSmall(theme);
    Button b = sa.pointer ? Button(sa, text, w, 34.0f) : Button(text, w, 34.0f);
    if (!b.pointer)
        return Button_zero();

    if (!sa.pointer)
        Button_setFont(b, "Helvetica Neue", 13.0f, false);

    Button_setColors(b,
                     ColorRGBA_pack(26u, 36u, 56u, 255u),
                     ColorRGBA_pack(42u, 62u, 98u, 255u),
                     ColorRGBA_pack(56u, 82u, 128u, 255u));
    Button_setBorderColors(b,
                           ColorRGBA_pack(76u, 108u, 168u, 255u),
                           ColorRGBA_pack(125u, 165u, 235u, 255u),
                           1.5f);
    Panel_setRadius(b, 8.0f);
    Button_onClick(b, cb, ud);
    return b;
}

static Panel transMakeSection(const DemoTheme *theme, string heading, f32 w, f32 h)
{
    Panel sec = Panel(w, h);
    if (!sec.pointer)
        return Panel_zero();

    Panel_setBackgroundColor(sec, 13u, 19u, 31u, 255u);
    Panel_setBorderColor(sec, 34u, 48u, 74u, 255u);
    Panel_setBorderWidth(sec, 1.5f);
    Panel_setRadius(sec, 6.0f);
    Panel_setStickiness(sec, true, true, false, false);

    TextAtlas ba = transThemeBody(theme);
    Label hl = ba.pointer
        ? Label(ba, heading, ColorRGBA_pack(147u, 197u, 253u, 255u))
        : Label(heading, ColorRGBA_pack(147u, 197u, 253u, 255u));
    if (hl.pointer) {
        Label_setOffset(hl, 18.0f, 14.0f);
        Panel_addLabel(sec, hl);
    }
    return sec;
}

static Panel transBuildBackdrop(f32 w, f32 h)
{
    Panel bg = Panel(w, h);
    if (!bg.pointer)
        return Panel_zero();

    Panel_setRadius(bg, 5.0f);
    Panel_setBackgroundColor(bg, 18u, 25u, 40u, 255u);
    Panel_setBorderColor(bg, 45u, 64u, 96u, 255u);
    Panel_setBorderWidth(bg, 1.0f);
    Panel_setClipsChildren(bg, true);

    u32 stripeColors[6] = {
        ColorRGBA_pack(37u, 99u, 235u, 95u),
        ColorRGBA_pack(16u, 185u, 129u, 95u),
        ColorRGBA_pack(245u, 158u, 11u, 95u),
        ColorRGBA_pack(236u, 72u, 153u, 95u),
        ColorRGBA_pack(139u, 92u, 246u, 95u),
        ColorRGBA_pack(6u, 182u, 212u, 95u)
    };
    GridPanel stripeGrid = GridPanel(6u, w, h);
    if (stripeGrid.pointer) {
        Panel_setFillParent(stripeGrid, true);
        Panel_setBackground(stripeGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(stripeGrid, 0.0f, 0.0f);
        GridPanel_setRowHeight(stripeGrid, h);
        for (u32 i = 0u; i < 6u; i++) {
            Panel stripe = Panel(w / 6.0f, h);
            if (stripe.pointer) {
                Panel_setBackground(stripe, stripeColors[i]);
                GridPanel_add(stripeGrid, stripe);
            }
        }
        Panel_add(bg, stripeGrid);
    }
    return bg;
}

;;CONSTRUCTOR
TransparencyPage *TransparencyPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    TransparencyPage *page = (TransparencyPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TransparencyPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TransparencyPage));
    TransparencyPage_setOpacityField(page, 0.55f);

    f32 w = width > 320.0f ? width : 860.0f;
    f32 pageH = height > 860.0f ? height : 860.0f;
    Panel root = Panel(w, pageH);
    if (!root.pointer) {
        TransparencyPage_destroy(page);
        return nullptr;
    }
    TransparencyPage_setRootField(page, root);

    FlexPanel flow = FlexPanel(FLEX_COLUMN, w, pageH);
    if (!flow.pointer) {
        TransparencyPage_destroy(page);
        return nullptr;
    }
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    Panel_setFillParent(flow, true);
    Panel_add(root, flow);
    TransparencyPage_setFlowField(page, flow);

    TextAtlas ta = transThemeTitle(theme);
    TextAtlas ba = transThemeBody(theme);
    TextAtlas sa = transThemeSmall(theme);

    Panel hdr = Panel(w - 48.0f, 64.0f);
    if (hdr.pointer) {
        Label title = ta.pointer
            ? Label(ta, "Transparency & Recursive Opacity", ColorRGBA_pack(241u, 245u, 249u, 255u))
            : Label("Transparency & Recursive Opacity", ColorRGBA_pack(241u, 245u, 249u, 255u));
        Label sub = sa.pointer
            ? Label(sa,
                    "Panel_setOpacity() scales fill, border, shadow, badges, images, labels, and child subtrees.",
                    ColorRGBA_pack(148u, 163u, 184u, 255u))
            : Label("Panel_setOpacity() scales fill, border, shadow, badges, images, labels, and child subtrees.",
                    ColorRGBA_pack(148u, 163u, 184u, 255u));
        if (title.pointer) {
            Label_setOffset(title, 0.0f, 0.0f);
            Panel_addLabel(hdr, title);
        }
        if (sub.pointer) {
            Label_setOffset(sub, 0.0f, 36.0f);
            Panel_addLabel(hdr, sub);
        }
        FlexPanel_add(flow, hdr);
    }

    f32 secW = w - 48.0f;
    Panel sec1 = transMakeSection(theme, "1. Opacity Ladder (Panel_setOpacity 1.0 to 0.10 over color stripes)",
                                   secW, 185.0f);
    if (sec1.pointer) {
        Panel stripBg = transBuildBackdrop(secW - 36.0f, 120.0f);
        if (stripBg.pointer) {
            Panel_setStickiness(stripBg, true, true, false, false);
            Panel_setPaddingEdges(stripBg, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(stripBg, 0.0f, 46.0f);
            Panel_add(sec1, stripBg);

            GridPanel grid = GridPanel(6u, secW - 36.0f, 120.0f);
            if (grid.pointer) {
                GridPanel_setGap(grid, 12.0f, 12.0f);
                GridPanel_setPadding(grid, 12.0f, 12.0f);
                Panel_setFillParent(grid, true);
                Panel_add(stripBg, grid);

                f32 levels[6] = { 1.0f, 0.85f, 0.65f, 0.45f, 0.25f, 0.10f };
                string tags[6] = { "1.00", "0.85", "0.65", "0.45", "0.25", "0.10" };
                for (u32 i = 0u; i < 6u; i++) {
                    Panel tile = Panel(130.0f, 94.0f);
                    if (tile.pointer) {
                        Panel_setBackgroundColor(tile, 15u, 23u, 42u, 255u);
                        Panel_setBorderColor(tile, 96u, 165u, 250u, 255u);
                        Panel_setBorderWidth(tile, 2.0f);
                        Panel_setRadius(tile, 5.0f);
                        Panel_setOpacity(tile, levels[i]);
                        Label lbl = ba.pointer
                            ? Label(ba, tags[i], ColorRGBA_pack(248u, 250u, 252u, 255u))
                            : Label(tags[i], ColorRGBA_pack(248u, 250u, 252u, 255u));
                        if (lbl.pointer) {
                            Label_setOffset(lbl, 16.0f, 34.0f);
                            Panel_addLabel(tile, lbl);
                        }
                        GridPanel_add(grid, tile);
                    }
                }
            }
        }
        FlexPanel_add(flow, sec1);
    }

    Panel sec2 = transMakeSection(theme, "2. Recursive Subtree Opacity Inheritance (Parent * Child)",
                                   secW, 275.0f);
    if (sec2.pointer) {
        FlexPanel ctrl = FlexPanel(FLEX_ROW, secW - 36.0f, 38.0f);
        if (ctrl.pointer) {
            Panel_setLocation(ctrl, 18.0f, 44.0f);
            FlexPanel_setAlign(ctrl, FLEX_CENTER);
            FlexPanel_setGap(ctrl, 10.0f);
            FlexPanel_add(ctrl, transMakeBtn(theme, "-15%", 84.0f, onOpacityMinus, page));
            FlexPanel_add(ctrl, transMakeBtn(theme, "+15%", 84.0f, onOpacityPlus, page));
            FlexPanel_add(ctrl, transMakeBtn(theme, "Reset 0.55", 110.0f, onOpacityReset, page));

            Label meta = sa.pointer
                ? Label(sa, "", ColorRGBA_pack(186u, 230u, 253u, 255u))
                : Label("", ColorRGBA_pack(186u, 230u, 253u, 255u));
            if (meta.pointer) {
                Panel metaWrap = Panel(540.0f, 32.0f);
                if (metaWrap.pointer) {
                    Label_setOffset(meta, 6.0f, 7.0f);
                    Panel_addLabel(metaWrap, meta);
                    FlexPanel_add(ctrl, metaWrap);
                }
                TransparencyPage_setMetaField(page, meta);
            }
            Panel_add(sec2, ctrl);
        }

        Panel backdrop = transBuildBackdrop(secW - 36.0f, 165.0f);
        if (backdrop.pointer) {
            Panel_setStickiness(backdrop, true, true, false, false);
            Panel_setPaddingEdges(backdrop, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(backdrop, 0.0f, 92.0f);
            Panel_add(sec2, backdrop);

            Panel subBox = Panel(secW - 76.0f, 134.0f);
            if (subBox.pointer) {
                Panel_setStickiness(subBox, true, true, false, false);
                Panel_setPaddingEdges(subBox, 0.0f, 20.0f, 0.0f, 20.0f);
                Panel_setLocation(subBox, 0.0f, 16.0f);
                Panel_setBackgroundColor(subBox, 17u, 24u, 39u, 255u);
                Panel_setBorderColor(subBox, 56u, 189u, 248u, 255u);
                Panel_setBorderWidth(subBox, 2.0f);
                Panel_setRadius(subBox, 6.0f);
                Panel_setBadge(subBox, secW - 102.0f, 20.0f, 7.0f,
                               ColorRGBA_pack(56u, 189u, 248u, 255u),
                               ColorRGBA_pack(255u, 255u, 255u, 180u));
                TransparencyPage_setSubtreeField(page, subBox);

                CardPanel childCard = CardPanel(
                    ba,
                    sa,
                    "Inherited Child Card",
                    "CardPanel + badge + label fade with parent opacity",
                    420.0f, 92.0f);
                if (childCard.pointer) {
                    Panel_setLocation(childCard, 18.0f, 20.0f);
                    CardPanel_setAccent(childCard, ColorRGBA_pack(52u, 211u, 153u, 255u));
                    Panel_add(subBox, childCard);
                }

                GraphicsImage fox = DemoTheme_foxPortrait(theme);
                if (GraphicsImage_isValid(&fox)) {
                    Panel imgBox = Panel(110.0f, 92.0f);
                    if (imgBox.pointer) {
                        Panel_setLocation(imgBox, 460.0f, 20.0f);
                        Panel_setRadius(imgBox, 5.0f);
                        Panel_addImageFitted(imgBox, fox, 0, 0,
                                             110.0f, 92.0f, IMAGE_FIT_COVER, 1.0f, true);
                        Panel_add(subBox, imgBox);
                    }
                }
                Panel_add(backdrop, subBox);
            }
        }
        transUpdateMeta(page);
        FlexPanel_add(flow, sec2);
    }

    Panel sec3 = transMakeSection(theme, "3. Layered Translucent Glass & Alpha Stack",
                                   secW, 215.0f);
    if (sec3.pointer) {
        Panel stackStage = transBuildBackdrop(secW - 36.0f, 148.0f);
        if (stackStage.pointer) {
            Panel_setStickiness(stackStage, true, true, false, false);
            Panel_setPaddingEdges(stackStage, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(stackStage, 0.0f, 48.0f);
            Panel_add(sec3, stackStage);

            f32 alphas[4] = { 0.90f, 0.72f, 0.50f, 0.30f };
            string titles[4] = { "Layer A (0.90)", "Layer B (0.72)", "Layer C (0.50)", "Layer D (0.30)" };
            for (u32 i = 0u; i < 4u; i++) {
                Panel layer = Panel(260.0f, 96.0f);
                if (layer.pointer) {
                    Panel_setLocation(layer, 20.0f + (f32) i * 195.0f, 24.0f);
                    Panel_setBackgroundColor(layer, 15u, 23u, 42u, 230u);
                    Panel_setBorderColor(layer, 148u, 163u, 184u, 255u);
                    Panel_setBorderWidth(layer, 1.5f);
                    Panel_setRadius(layer, 6.0f);
                    Panel_setOpacity(layer, alphas[i]);
                    Panel_setZ(layer, (i32) i + 1);
                    Label tl = ba.pointer
                        ? Label(ba, titles[i], ColorRGBA_pack(248u, 250u, 252u, 255u))
                        : Label(titles[i], ColorRGBA_pack(248u, 250u, 252u, 255u));
                    if (tl.pointer) {
                        Label_setOffset(tl, 16.0f, 34.0f);
                        Panel_addLabel(layer, tl);
                    }
                    Panel_add(stackStage, layer);
                }
            }
        }
        FlexPanel_add(flow, sec3);
    }

    return page;
}

;;DECONSTRUCT
fn TransparencyPage_destroy(TransparencyPage *page)
{
    if (page)
        MemoryArena_free(Darling_arena(), page);
}

Panel TransparencyPage_panel(const TransparencyPage *page)
{
    return TransparencyPage_rootField(page);
}

Panel TransparencyPage_subtreeBox(const TransparencyPage *page)
{
    return TransparencyPage_subtreeField(page);
}
