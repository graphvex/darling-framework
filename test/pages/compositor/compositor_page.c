#include "vex.h"
#include "pages/compositor/compositor_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CompositorPage
 * ============================================================================
 * Live GPU compositor showcase featuring draggable frosted-glass backdropFilter
 * panels over real fox photography and typography, Z-order collision push-down
 * via Panel_setZ, and an interactive 17-mode W3C PanelBlendMode switcher.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CompositorPage (test/pages/compositor/compositor_page.c)
 * ============================================================================
 * Scrollable column hosting three live compositor labs: Backdrop Glass Stage,
 * Z-Order Stacking Stage, and 17-Mode W3C Blend Mode Stage.
 *
 * --CONSTRUCTORS-------------------------
 * public   CompositorPage_3(...)       builds the live compositor exhibit
 *
 * --FUNCTIONS----------------------------
 * public   CompositorPage_destroy(...) frees ElementFilters, page, unmounted root
 * public   CompositorPage_panel(...)   returns root Panel  public   CompositorPage_glassCard    returns draggable frosted-glass Panel  public   CompositorPage_blendLayer   returns draggable blend-mode Panel  ============================================================================
 */

static string kBlendModeNames[17] = {
    "NORMAL", "MULTIPLY", "SCREEN", "OVERLAY",
    "DARKEN", "LIGHTEN", "COLOR_DODGE", "COLOR_BURN",
    "HARD_LIGHT", "SOFT_LIGHT", "DIFFERENCE", "EXCLUSION",
    "HUE", "SATURATION", "COLOR", "LUMINOSITY", "ADD"
};

;;GETTER
static Panel cmpGetRoot(const CompositorPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn cmpSetRoot(CompositorPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn cmpSetFlow(CompositorPage *p, FlexPanel f)
{
    if (p)
        (*p).flow = f;
}
;;GETTER
static ElementFilter cmpGetGlassFilter(const CompositorPage *p)
{
    return p ? (*p).glassBlur : ElementFilter_zero();
}
;;SETTER
static fn cmpSetGlassFilter(CompositorPage *p, ElementFilter f)
{
    if (p)
        (*p).glassBlur = f;
}
;;GETTER
static ElementFilter cmpGetPrismFilter(const CompositorPage *p)
{
    return p ? (*p).prismBlur : ElementFilter_zero();
}
;;SETTER
static fn cmpSetPrismFilter(CompositorPage *p, ElementFilter f)
{
    if (p)
        (*p).prismBlur = f;
}
;;GETTER
static Panel cmpGetGlassCard(const CompositorPage *p)
{
    return p ? (*p).glassCard : Panel_zero();
}
;;SETTER
static fn cmpSetGlassCard(CompositorPage *p, Panel c)
{
    if (p)
        (*p).glassCard = c;
}
;;SETTER
static fn cmpSetPrismCard(CompositorPage *p, Panel c)
{
    if (p)
        (*p).prismCard = c;
}
;;GETTER
static Panel cmpGetStackCard(const CompositorPage *p, u32 idx)
{
    return (p && idx < 3u) ? (*p).stackCards[idx] : Panel_zero();
}
;;SETTER
static fn cmpSetStackCard(CompositorPage *p, u32 idx, Panel c)
{
    if (p && idx < 3u)
        (*p).stackCards[idx] = c;
}
;;GETTER
static Label cmpGetZReadout(const CompositorPage *p)
{
    return p ? (*p).zReadout : Label_zero();
}
;;SETTER
static fn cmpSetZReadout(CompositorPage *p, Label l)
{
    if (p)
        (*p).zReadout = l;
}
;;GETTER
static Panel cmpGetBlendLayer(const CompositorPage *p)
{
    return p ? (*p).blendLayer : Panel_zero();
}
;;SETTER
static fn cmpSetBlendLayer(CompositorPage *p, Panel c)
{
    if (p)
        (*p).blendLayer = c;
}
;;GETTER
static Label cmpGetBlendReadout(const CompositorPage *p)
{
    return p ? (*p).blendReadout : Label_zero();
}
;;SETTER
static fn cmpSetBlendReadout(CompositorPage *p, Label l)
{
    if (p)
        (*p).blendReadout = l;
}
;;GETTER
static PanelBlendMode cmpGetBlendMode(const CompositorPage *p)
{
    return p ? (*p).blendMode : BLEND_NORMAL;
}
;;SETTER
static fn cmpSetBlendMode(CompositorPage *p, PanelBlendMode m)
{
    if (p)
        (*p).blendMode = m;
}
;;GETTER
static i32 cmpGetTopZ(const CompositorPage *p)
{
    return p ? (*p).topZ : 10;
}
;;SETTER
static fn cmpSetTopZ(CompositorPage *p, i32 z)
{
    if (p)
        (*p).topZ = z;
}
;;GETTER
static utf8 *cmpGetZBuf(CompositorPage *p)
{
    return p ? (*p).zBuf : nullptr;
}
;;GETTER
static utf8 *cmpGetBlendBuf(CompositorPage *p)
{
    return p ? (*p).blendBuf : nullptr;
}

static fn cmpSyncZ(CompositorPage *page)
{
    if (!page)
        return;

    Label ro = cmpGetZReadout(page);
    utf8 *buf = cmpGetZBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 128u, "Z-Order: Card A=%d | Card B=%d | Card C=%d (Panel_setZ collision push-down)",
                 Panel_z(cmpGetStackCard(page, 0u)),
                 Panel_z(cmpGetStackCard(page, 1u)),
                 Panel_z(cmpGetStackCard(page, 2u)));
        Label_setText(ro, buf);
    }
}

static fn cmpSyncBlend(CompositorPage *page)
{
    if (!page)
        return;

    PanelBlendMode m = cmpGetBlendMode(page);
    Panel layer = cmpGetBlendLayer(page);
    if (layer.pointer)
        Panel_setBlendMode(layer, m);

    Label ro = cmpGetBlendReadout(page);
    utf8 *buf = cmpGetBlendBuf(page);
    if (ro.pointer && buf) {
        u32 idx = (u32) m < 17u ? (u32) m : 0u;
        snprintf(buf, 128u, "Active PanelBlendMode [%u/16]: BLEND_%s (drag the overlay across photo + colors)",
                 idx, kBlendModeNames[idx]);
        Label_setText(ro, buf);
    }
}

static fn onBringA([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    Panel_setZ(cmpGetStackCard(p, 0u), cmpGetTopZ(p));
    cmpSyncZ(p);
}

static fn onBringB([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    Panel_setZ(cmpGetStackCard(p, 1u), cmpGetTopZ(p));
    cmpSyncZ(p);
}

static fn onBringC([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    Panel_setZ(cmpGetStackCard(p, 2u), cmpGetTopZ(p));
    cmpSyncZ(p);
}

static fn onPrevBlend([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    u32 cur = (u32) cmpGetBlendMode(p);
    u32 next = cur == 0u ? 16u : cur - 1u;
    cmpSetBlendMode(p, (PanelBlendMode) next);
    cmpSyncBlend(p);
}

static fn onNextBlend([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    u32 next = ((u32) cmpGetBlendMode(p) + 1u) % 17u;
    cmpSetBlendMode(p, (PanelBlendMode) next);
    cmpSyncBlend(p);
}

static fn onBlendDifference([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    cmpSetBlendMode(p, BLEND_DIFFERENCE);
    cmpSyncBlend(p);
}

static fn onBlendMultiply([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    cmpSetBlendMode(p, BLEND_MULTIPLY);
    cmpSyncBlend(p);
}

static fn onBlendScreen([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    cmpSetBlendMode(p, BLEND_SCREEN);
    cmpSyncBlend(p);
}

static fn onBlendOverlay([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    cmpSetBlendMode(p, BLEND_OVERLAY);
    cmpSyncBlend(p);
}

static fn onBlendAdd([[maybe_unused]] Button b, any ud)
{
    CompositorPage *p = (CompositorPage*) ud;
    cmpSetBlendMode(p, BLEND_ADD);
    cmpSyncBlend(p);
}

static Button makeCmpBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Helvetica Neue", 16.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
CompositorPage *CompositorPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    CompositorPage *page = (CompositorPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(CompositorPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(CompositorPage));
    cmpSetTopZ(page, 10);
    cmpSetBlendMode(page, BLEND_DIFFERENCE);

    ElementFilter glassBlur = ElementFilter();
    ElementFilter prismBlur = ElementFilter();
    if (glassBlur.pointer) {
        ElementFilter_setBlur(glassBlur, 12.0f);
        ElementFilter_setBrightness(glassBlur, 1.08f);
        ElementFilter_setSaturation(glassBlur, 1.25f);
    }
    if (prismBlur.pointer) {
        ElementFilter_setBlur(prismBlur, 6.0f);
        ElementFilter_setSaturation(prismBlur, 1.75f);
        ElementFilter_setHueRotate(prismBlur, 48.0f);
    }
    cmpSetGlassFilter(page, glassBlur);
    cmpSetPrismFilter(page, prismBlur);

    f32 pageH = height > 1280.0f ? height : 1280.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        ElementFilter_destroy(&glassBlur);
        ElementFilter_destroy(&prismBlur);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_compositor");
    cmpSetRoot(page, root);
    cmpSetFlow(page, flow);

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
        Label t = Label("Compositor -- Live Backdrop Glass, Z-Stacking & 17 W3C Blend Modes",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Drag the frosted glass cards over live photography + text, reorder Z layers, and cycle all 17 blend modes",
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

    Panel glassStage = Panel(innerW, 380.0f);
    if (glassStage.pointer) {
        Panel_setRadius(glassStage, 6.0f);
        Panel_setBackground(glassStage, ColorRGBA_pack(16u, 24u, 40u, 255u));
        Panel_setBorder(glassStage, ColorRGBA_pack(62u, 88u, 134u, 255u), 1.5f);
        Panel_setClipChildren(glassStage, true, true, true, true);

        GraphicsImage forest = DemoTheme_foxForest(theme);
        if (GraphicsImage_isValid(&forest)) {
            Panel_addImageFitted(glassStage, forest, 0.0f, 0.0f, 0.0f, 0.0f,
                                 IMAGE_FIT_COVER, 1.0f, true);
        }

        static const u32 stripeCols[5] = {
            0x38BDF8C0u, 0xF472B6C0u, 0xFBBF24C0u, 0x34D399C0u, 0xA78BFAC0u
        };
        for (u32 i = 0u; i < 5u; i++) {
            Panel bar = Panel(56.0f, 18.0f);
            if (!bar.pointer)
                continue;
            Panel_setLocation(bar, 24.0f + (f32) i * 68.0f, 338.0f);
            Panel_setRadius(bar, 9.0f);
            Panel_setBackground(bar, stripeCols[i]);
            Panel_add(glassStage, bar);
        }

        Label bgHead = Label("LIVE BACKDROP-FILTER STAGE", ColorRGBA_pack(255u, 255u, 255u, 240u));
        Label bgSub = Label("Real-time Metal compute blur + saturation behind draggable glass surfaces",
                             ColorRGBA_pack(236u, 243u, 255u, 230u));
        if (bgHead.pointer) {
            Label_setFont(bgHead, "Helvetica Neue", 34.0f, true);
            Label_setOffset(bgHead, 26.0f, 22.0f);
            Panel_addLabel(glassStage, bgHead);
        }
        if (bgSub.pointer) {
            Label_setFont(bgSub, "Helvetica Neue", 16.0f, false);
            Label_setOffset(bgSub, 26.0f, 68.0f);
            Panel_addLabel(glassStage, bgSub);
        }

        Panel glass = Panel(310.0f, 176.0f);
        if (glass.pointer) {
            Panel_setLocation(glass, 52.0f, 118.0f);
            Panel_setRadius(glass, 20.0f);
            Panel_setBackgroundColor(glass, 230u, 242u, 255u, 48u);
            Panel_setBorderColor(glass, 255u, 255u, 255u, 150u);
            Panel_setBorderWidth(glass, 1.5f);
            Panel_setShadow(glass, 0.0f, 12.0f, 28.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
            Panel_setBackdropFilter(glass, glassBlur);
            Panel_setDraggable(glass, true);
            Label gl = Label("Frosted Glass (Drag Me)", ColorRGBA_pack(255u, 255u, 255u, 255u));
            Label gs = Label("backdropFilter: blur(12) sat(1.25)", ColorRGBA_pack(226u, 238u, 255u, 235u));
            if (gl.pointer) {
                Label_setFont(gl, "Helvetica Neue", 18.0f, true);
                Label_setOffset(gl, 20.0f, 24.0f);
                Panel_addLabel(glass, gl);
            }
            if (gs.pointer) {
                Label_setFont(gs, "Menlo", 15.0f, false);
                Label_setOffset(gs, 20.0f, 56.0f);
                Panel_addLabel(glass, gs);
            }
            Panel_add(glassStage, glass);
            cmpSetGlassCard(page, glass);
        }

        Panel prism = Panel(300.0f, 176.0f);
        if (prism.pointer) {
            Panel_setLocation(prism, 430.0f, 134.0f);
            Panel_setRadius(prism, 24.0f);
            Panel_setBackgroundColor(prism, 140u, 80u, 255u, 44u);
            Panel_setBorderColor(prism, 244u, 114u, 182u, 180u);
            Panel_setBorderWidth(prism, 2.0f);
            Panel_setShadow(prism, 0.0f, 12.0f, 28.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
            Panel_setBackdropFilter(prism, prismBlur);
            Panel_setDraggable(prism, true);
            Label pl = Label("Prismatic Lens (Drag Me)", ColorRGBA_pack(255u, 255u, 255u, 255u));
            Label ps = Label("backdropFilter: blur(6) hue(+48) sat(1.75)", ColorRGBA_pack(250u, 224u, 255u, 240u));
            if (pl.pointer) {
                Label_setFont(pl, "Helvetica Neue", 18.0f, true);
                Label_setOffset(pl, 20.0f, 24.0f);
                Panel_addLabel(prism, pl);
            }
            if (ps.pointer) {
                Label_setFont(ps, "Menlo", 14.0f, false);
                Label_setOffset(ps, 20.0f, 56.0f);
                Panel_addLabel(prism, ps);
            }
            Panel_add(glassStage, prism);
            cmpSetPrismCard(page, prism);
        }
        FlexPanel_add(flow, glassStage);
    }

    Panel blendSec = Panel(innerW, 380.0f);
    if (blendSec.pointer) {
        Panel_setRadius(blendSec, 6.0f);
        Panel_setBackground(blendSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(blendSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel brow = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (brow.pointer) {
            Panel_setStickiness(brow, true, true, false, false);
            Panel_setPaddingEdges(brow, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(brow, 0.0f, 14.0f);
            Panel_setBackground(brow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(brow, 8.0f);
            FlexPanel_setAlign(brow, FLEX_CENTER);
            Button bPrev = makeCmpBtn("< Prev Mode", onPrevBlend, page);
            Button bNext = makeCmpBtn("Next Mode >", onNextBlend, page);
            Button bDiff = makeCmpBtn("DIFFERENCE", onBlendDifference, page);
            Button bMul = makeCmpBtn("MULTIPLY", onBlendMultiply, page);
            Button bScr = makeCmpBtn("SCREEN", onBlendScreen, page);
            Button bOvl = makeCmpBtn("OVERLAY", onBlendOverlay, page);
            Button bAdd = makeCmpBtn("ADD", onBlendAdd, page);
            if (bPrev.pointer)
                FlexPanel_add(brow, bPrev);
            if (bNext.pointer)
                FlexPanel_add(brow, bNext);
            if (bDiff.pointer)
                FlexPanel_add(brow, bDiff);
            if (bMul.pointer)
                FlexPanel_add(brow, bMul);
            if (bScr.pointer)
                FlexPanel_add(brow, bScr);
            if (bOvl.pointer)
                FlexPanel_add(brow, bOvl);
            if (bAdd.pointer)
                FlexPanel_add(brow, bAdd);
            Panel_add(blendSec, brow);
        }

        Label bro = Label("", ColorRGBA_pack(250u, 204u, 21u, 255u));
        if (bro.pointer) {
            Label_setFont(bro, "Menlo", 16.0f, false);
            Label_setOffset(bro, 18.0f, 62.0f);
            Panel_addLabel(blendSec, bro);
            cmpSetBlendReadout(page, bro);
        }

        Panel bStage = Panel(innerW - 36.0f, 276.0f);
        if (bStage.pointer) {
            Panel_setStickiness(bStage, true, true, false, false);
            Panel_setPaddingEdges(bStage, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(bStage, 0.0f, 88.0f);
            Panel_setRadius(bStage, 6.0f);
            Panel_setBackground(bStage, ColorRGBA_pack(14u, 20u, 34u, 255u));
            Panel_setBorder(bStage, ColorRGBA_pack(48u, 66u, 102u, 255u), 1.0f);

            GraphicsImage sun = DemoTheme_sunflower(theme);
            if (GraphicsImage_isValid(&sun)) {
                Panel_addImageFitted(bStage, sun, 18.0f, 18.0f, 380.0f, 240.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }

            static const u32 swatches[4] = {
                0xEF4444FFu, 0x22C55EFFu, 0x3B82F6FFu, 0xFACC15FFu
            };
            for (u32 i = 0u; i < 4u; i++) {
                Panel sw = Panel(110.0f, 220.0f);
                if (!sw.pointer)
                    continue;
                Panel_setLocation(sw, 420.0f + (f32) i * 116.0f, 28.0f);
                Panel_setRadius(sw, 5.0f);
                Panel_setBackground(sw, swatches[i]);
                Panel_add(bStage, sw);
            }

            Panel overlay = Panel(320.0f, 160.0f);
            if (overlay.pointer) {
                Panel_setLocation(overlay, 220.0f, 58.0f);
                Panel_setRadius(overlay, 22.0f);
                Panel_setBackgroundColor(overlay, 56u, 189u, 248u, 235u);
                Panel_setBorderColor(overlay, 255u, 255u, 255u, 230u);
                Panel_setBorderWidth(overlay, 2.5f);
                Panel_setBlendMode(overlay, BLEND_DIFFERENCE);
                Panel_setDraggable(overlay, true);

                GraphicsImage foxP = DemoTheme_foxPortrait(theme);
                if (GraphicsImage_isValid(&foxP)) {
                    Panel_addImageFitted(overlay, foxP, 14.0f, 18.0f, 120.0f, 120.0f,
                                         IMAGE_FIT_COVER, 1.0f, true);
                }
                Label ol = Label("Blend Layer", ColorRGBA_pack(255u, 255u, 255u, 255u));
                Label os = Label("Drag across photo\n& RGB bars!", ColorRGBA_pack(255u, 255u, 255u, 235u));
                if (ol.pointer) {
                    Label_setFont(ol, "Helvetica Neue", 20.0f, true);
                    Label_setOffset(ol, 148.0f, 44.0f);
                    Panel_addLabel(overlay, ol);
                }
                if (os.pointer) {
                    Label_setFont(os, "Helvetica Neue", 16.0f, false);
                    Label_setOffset(os, 148.0f, 78.0f);
                    Panel_addLabel(overlay, os);
                }
                Panel_add(bStage, overlay);
                cmpSetBlendLayer(page, overlay);
            }
            Panel_add(blendSec, bStage);
        }
        FlexPanel_add(flow, blendSec);
    }

    Panel zSec = Panel(innerW, 320.0f);
    if (zSec.pointer) {
        Panel_setRadius(zSec, 6.0f);
        Panel_setBackground(zSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(zSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel zrow = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (zrow.pointer) {
            Panel_setStickiness(zrow, true, true, false, false);
            Panel_setPaddingEdges(zrow, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(zrow, 0.0f, 14.0f);
            Panel_setBackground(zrow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(zrow, 8.0f);
            FlexPanel_setAlign(zrow, FLEX_CENTER);
            Button ba = makeCmpBtn("Bring Card A Front", onBringA, page);
            Button bb = makeCmpBtn("Bring Card B Front", onBringB, page);
            Button bc = makeCmpBtn("Bring Card C Front", onBringC, page);
            if (ba.pointer)
                FlexPanel_add(zrow, ba);
            if (bb.pointer)
                FlexPanel_add(zrow, bb);
            if (bc.pointer)
                FlexPanel_add(zrow, bc);
            Panel_add(zSec, zrow);
        }

        Label zro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (zro.pointer) {
            Label_setFont(zro, "Menlo", 16.0f, false);
            Label_setOffset(zro, 18.0f, 62.0f);
            Panel_addLabel(zSec, zro);
            cmpSetZReadout(page, zro);
        }

        Panel zStage = Panel(innerW - 36.0f, 214.0f);
        if (zStage.pointer) {
            Panel_setStickiness(zStage, true, true, false, false);
            Panel_setPaddingEdges(zStage, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(zStage, 0.0f, 88.0f);
            Panel_setRadius(zStage, 6.0f);
            Panel_setBackground(zStage, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(zStage, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            static string zNames[3] = { "Layer A (Sky)", "Layer B (Emerald)", "Layer C (Rose)" };
            static const u32 zFills[3] = { 0x1D4ED8E8u, 0x047857E8u, 0xBE185DE8u };
            static const u32 zBorders[3] = { 0x93C5FDFFu, 0x6EE7B7FFu, 0xF9A8D4FFu };
            for (u32 i = 0u; i < 3u; i++) {
                Panel sc = Panel(260.0f, 132.0f);
                if (!sc.pointer)
                    continue;
                Panel_setLocation(sc, 44.0f + (f32) i * 116.0f, 20.0f + (f32) i * 24.0f);
                Panel_setRadius(sc, 6.0f);
                Panel_setBackground(sc, zFills[i]);
                Panel_setBorder(sc, zBorders[i], 2.0f);
                Panel_setShadow(sc, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 160u));
                Panel_setDraggable(sc, true);
                Label sl = Label(zNames[i], ColorRGBA_pack(255u, 255u, 255u, 255u));
                Label ss = Label("Draggable -- painter + hit Z-sorted", ColorRGBA_pack(226u, 238u, 255u, 230u));
                if (sl.pointer) {
                    Label_setFont(sl, "Helvetica Neue", 17.0f, true);
                    Label_setOffset(sl, 18.0f, 20.0f);
                    Panel_addLabel(sc, sl);
                }
                if (ss.pointer) {
                    Label_setFont(ss, "Helvetica Neue", 16.0f, false);
                    Label_setOffset(ss, 18.0f, 52.0f);
                    Panel_addLabel(sc, ss);
                }
                Panel_add(zStage, sc);
                Panel_setZ(sc, 8 + (i32) i);
                cmpSetStackCard(page, i, sc);
            }
            Panel_add(zSec, zStage);
        }
        FlexPanel_add(flow, zSec);
    }

    cmpSyncZ(page);
    cmpSyncBlend(page);
    return page;
}

;;DECONSTRUCT
fn CompositorPage_destroy(CompositorPage *page)
{
    if (!page)
        return;

    Panel root = cmpGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    ElementFilter _gf = cmpGetGlassFilter(page);
    ElementFilter_destroy(&_gf);
    ElementFilter _pf = cmpGetPrismFilter(page);
    ElementFilter_destroy(&_pf);
    MemoryArena_free(Darling_arena(), page);
}

Panel CompositorPage_panel(const CompositorPage *page)
{
    return cmpGetRoot(page);
}

Panel CompositorPage_glassCard(const CompositorPage *page)
{
    return cmpGetGlassCard(page);
}

Panel CompositorPage_blendLayer(const CompositorPage *page)
{
    return cmpGetBlendLayer(page);
}
