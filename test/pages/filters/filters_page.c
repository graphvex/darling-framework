#include "vex.h"
#include "pages/filters/filters_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: FiltersPage
 * ============================================================================
 * Live GPU ElementFilter showcase demonstrating all 8 CSS filter operators
 * (blur, brightness, contrast, saturation, grayscale, hueRotate, invert, sepia)
 * over real fox photography plus an interactive parameter & scope lab.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: FiltersPage (test/pages/filters/filters_page.c)
 * ============================================================================
 * Scrollable column hosting an interactive Element/Backdrop/Child Filter Lab
 * and an 8-card gallery comparing every live GPU filter operator side-by-side.
 *
 * --CONSTRUCTORS-------------------------
 * public   FiltersPage_3(...)       builds the live GPU filters exhibit
 *
 * --FUNCTIONS----------------------------
 * public   FiltersPage_destroy(...) frees ElementFilters, page, unmounted root
 * public   FiltersPage_panel(...)   returns root Panel  public   FiltersPage_labTarget    returns interactive target Panel  ============================================================================
 */

;;GETTER
static Panel fltGetRoot(const FiltersPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn fltSetRoot(FiltersPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn fltSetFlow(FiltersPage *p, FlexPanel f)
{
    if (p)
        (*p).flow = f;
}
;;GETTER
static ElementFilter fltGetGallery(const FiltersPage *p, u32 i)
{
    return (p && i < 8u) ? (*p).gallery[i] : ElementFilter_zero();
}
;;SETTER
static fn fltSetGallery(FiltersPage *p, u32 i, ElementFilter f)
{
    if (p && i < 8u)
        (*p).gallery[i] = f;
}
;;GETTER
static ElementFilter fltGetLab(const FiltersPage *p)
{
    return p ? (*p).labFilter : ElementFilter_zero();
}
;;SETTER
static fn fltSetLab(FiltersPage *p, ElementFilter f)
{
    if (p)
        (*p).labFilter = f;
}
;;GETTER
static Panel fltGetTarget(const FiltersPage *p)
{
    return p ? (*p).labTarget : Panel_zero();
}
;;SETTER
static fn fltSetTarget(FiltersPage *p, Panel t)
{
    if (p)
        (*p).labTarget = t;
}
;;GETTER
static Label fltGetReadout(const FiltersPage *p)
{
    return p ? (*p).labReadout : Label_zero();
}
;;SETTER
static fn fltSetReadout(FiltersPage *p, Label l)
{
    if (p)
        (*p).labReadout = l;
}
;;GETTER
static Button fltGetScopeBtn(const FiltersPage *p, u32 i)
{
    return (p && i < 3u) ? (*p).scopeBtns[i] : Button_zero();
}
;;SETTER
static fn fltSetScopeBtn(FiltersPage *p, u32 i, Button b)
{
    if (p && i < 3u)
        (*p).scopeBtns[i] = b;
}
;;GETTER
static u32 fltGetScope(const FiltersPage *p)
{
    return p ? (*p).scopeIndex : 0u;
}
;;SETTER
static fn fltSetScope(FiltersPage *p, u32 s)
{
    if (p)
        (*p).scopeIndex = s % 3u;
}
;;GETTER
static Button fltGetBlurBtn(const FiltersPage *p, u32 i)
{
    if (!p || i >= 4u)
        return Button_zero();

    return (*p).blurModeBtns[i];
}
;;SETTER
static fn fltSetBlurBtn(FiltersPage *p, u32 i, Button b)
{
    if (!p || i >= 4u)
        return;

    (*p).blurModeBtns[i] = b;
}
;;GETTER
static PanelBlurMode fltGetBlurMode(const FiltersPage *p)
{
    if (!p)
        return BLUR_DUAL_KAWASE;

    return (*p).blurMode;
}
;;SETTER
static fn fltSetBlurMode(FiltersPage *p, PanelBlurMode mode)
{
    if (!p)
        return;

    (*p).blurMode = mode;
}
;;GETTER
static f32 fltGetBlur(const FiltersPage *p)
{
    return p ? (*p).blur : 0.0f;
}
;;GETTER
static f32 fltGetBright(const FiltersPage *p)
{
    return p ? (*p).bright : 1.0f;
}
;;GETTER
static f32 fltGetContrast(const FiltersPage *p)
{
    return p ? (*p).contrast : 1.0f;
}
;;GETTER
static f32 fltGetSat(const FiltersPage *p)
{
    return p ? (*p).sat : 1.0f;
}
;;GETTER
static f32 fltGetGray(const FiltersPage *p)
{
    return p ? (*p).gray : 0.0f;
}
;;GETTER
static f32 fltGetHue(const FiltersPage *p)
{
    return p ? (*p).hue : 0.0f;
}
;;GETTER
static f32 fltGetInv(const FiltersPage *p)
{
    return p ? (*p).inv : 0.0f;
}
;;GETTER
static f32 fltGetSep(const FiltersPage *p)
{
    return p ? (*p).sep : 0.0f;
}
;;SETTER
static fn fltSetParams(FiltersPage *p, f32 blur, f32 bright, f32 contrast,
                       f32 sat, f32 gray, f32 hue, f32 inv, f32 sep)
{
    if (!p)
        return;
    (*p).blur = blur;
    (*p).bright = bright;
    (*p).contrast = contrast;
    (*p).sat = sat;
    (*p).gray = gray;
    (*p).hue = hue;
    (*p).inv = inv;
    (*p).sep = sep;
}
;;GETTER
static utf8 *fltGetBuf(FiltersPage *p)
{
    return p ? (*p).readoutBuf : nullptr;
}

static fn fltSyncLab(FiltersPage *page)
{
    if (!page)
        return;

    ElementFilter ef = fltGetLab(page);
    if (ef.pointer) {
        ElementFilter_setBlurMode(ef, fltGetBlurMode(page));
        ElementFilter_setBlur(ef, fltGetBlur(page));
        ElementFilter_setBrightness(ef, fltGetBright(page));
        ElementFilter_setContrast(ef, fltGetContrast(page));
        ElementFilter_setSaturation(ef, fltGetSat(page));
        ElementFilter_setGrayscale(ef, fltGetGray(page));
        ElementFilter_setHueRotate(ef, fltGetHue(page));
        ElementFilter_setInvert(ef, fltGetInv(page));
        ElementFilter_setSepia(ef, fltGetSep(page));
    }

    u32 sc = fltGetScope(page);
    Panel target = fltGetTarget(page);
    if (target.pointer) {
        Panel_clearFilters(target);
        if (sc == 0u) {
            Panel_setBackgroundColor(target, 28u, 42u, 70u, 255u);
            Panel_setElementFilter(target, ef);
        } else if (sc == 1u) {
            Panel_setBackgroundColor(target, 230u, 240u, 255u, 48u);
            Panel_setBackdropFilter(target, ef);
        } else {
            Panel_setBackgroundColor(target, 28u, 42u, 70u, 255u);
            Panel_setChildFilter(target, ef);
        }
    }
    for (u32 i = 0u; i < 3u; i++)
        Button_setActive(fltGetScopeBtn(page, i), i == sc);

    PanelBlurMode bm = fltGetBlurMode(page);
    for (u32 i = 0u; i < 4u; i++)
        Button_setActive(fltGetBlurBtn(page, i), i == (u32) bm);

    static string scopeNames[3] = { "ElementFilter", "BackdropFilter", "ChildFilter" };
    static string blurNames[4] = { "DualKawase", "Gaussian", "Kawase", "Box" };
    u32 bmIdx = (u32) bm < 4u ? (u32) bm : 0u;
    Label ro = fltGetReadout(page);
    utf8 *buf = fltGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 200u,
                 "Scope=%s | Mode=%s | blur=%.0f bright=%.2f contrast=%.2f sat=%.2f gray=%.1f hue=%.0f inv=%.1f sepia=%.1f",
                 scopeNames[sc], blurNames[bmIdx],
                 (d64) fltGetBlur(page), (d64) fltGetBright(page), (d64) fltGetContrast(page),
                 (d64) fltGetSat(page), (d64) fltGetGray(page), (d64) fltGetHue(page),
                 (d64) fltGetInv(page), (d64) fltGetSep(page));
        Label_setText(ro, buf);
    }
}

static fn onScopeElem([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetScope(p, 0u);
    fltSyncLab(p);
}
static fn onScopeBackdrop([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetScope(p, 1u);
    fltSyncLab(p);
}
static fn onScopeChild([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetScope(p, 2u);
    fltSyncLab(p);
}
static fn onBlurModeDualKawase([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetBlurMode(p, BLUR_DUAL_KAWASE);
    fltSyncLab(p);
}
static fn onBlurModeGaussian([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetBlurMode(p, BLUR_GAUSSIAN);
    fltSyncLab(p);
}
static fn onBlurModeKawase([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetBlurMode(p, BLUR_KAWASE);
    fltSyncLab(p);
}
static fn onBlurModeBox([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetBlurMode(p, BLUR_BOX);
    fltSyncLab(p);
}
static fn onBlurStep([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetBlur(p) + 4.0f;
    if (v > 16.0f)
        v = 0.0f;
    fltSetParams(p, v, fltGetBright(p), fltGetContrast(p), fltGetSat(p),
                 fltGetGray(p), fltGetHue(p), fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onBrightStep([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetBright(p) + 0.25f;
    if (v > 1.75f)
        v = 0.50f;
    fltSetParams(p, fltGetBlur(p), v, fltGetContrast(p), fltGetSat(p),
                 fltGetGray(p), fltGetHue(p), fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onContrastStep([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetContrast(p) + 0.35f;
    if (v > 2.05f)
        v = 0.65f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), v, fltGetSat(p),
                 fltGetGray(p), fltGetHue(p), fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onSatStep([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetSat(p) + 0.50f;
    if (v > 2.50f)
        v = 0.0f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), fltGetContrast(p), v,
                 fltGetGray(p), fltGetHue(p), fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onHueStep([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetHue(p) + 45.0f;
    if (v >= 360.0f)
        v = 0.0f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), fltGetContrast(p), fltGetSat(p),
                 fltGetGray(p), v, fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onGrayToggle([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetGray(p) > 0.5f ? 0.0f : 1.0f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), fltGetContrast(p), fltGetSat(p),
                 v, fltGetHue(p), fltGetInv(p), fltGetSep(p));
    fltSyncLab(p);
}
static fn onInvertToggle([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetInv(p) > 0.5f ? 0.0f : 1.0f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), fltGetContrast(p), fltGetSat(p),
                 fltGetGray(p), fltGetHue(p), v, fltGetSep(p));
    fltSyncLab(p);
}
static fn onSepiaToggle([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    f32 v = fltGetSep(p) > 0.5f ? 0.0f : 1.0f;
    fltSetParams(p, fltGetBlur(p), fltGetBright(p), fltGetContrast(p), fltGetSat(p),
                 fltGetGray(p), fltGetHue(p), fltGetInv(p), v);
    fltSyncLab(p);
}
static fn onFltReset([[maybe_unused]] Button b, any ud)
{
    FiltersPage *p = (FiltersPage*) ud;
    fltSetParams(p, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    fltSyncLab(p);
}

static Button makeFltBtn(string text, ButtonClickFn cb, any ud)
{
    Button b = Button(text, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Helvetica Neue", 16.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
FiltersPage *FiltersPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    FiltersPage *page = (FiltersPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(FiltersPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(FiltersPage));
    fltSetParams(page, 8.0f, 1.10f, 1.35f, 1.40f, 0.0f, 0.0f, 0.0f, 0.0f);
    fltSetScope(page, 1u);
    fltSetBlurMode(page, BLUR_DUAL_KAWASE);

    ElementFilter labF = ElementFilter();
    fltSetLab(page, labF);
    for (u32 i = 0u; i < 8u; i++) {
        ElementFilter ef = ElementFilter();
        if (ef.pointer) {
            if (i == 0u)
                ElementFilter_setBlur(ef, 6.0f);
            else if (i == 1u)
                ElementFilter_setBrightness(ef, 1.45f);
            else if (i == 2u)
                ElementFilter_setContrast(ef, 1.85f);
            else if (i == 3u)
                ElementFilter_setSaturation(ef, 2.30f);
            else if (i == 4u)
                ElementFilter_setGrayscale(ef, 1.0f);
            else if (i == 5u)
                ElementFilter_setHueRotate(ef, 145.0f);
            else if (i == 6u)
                ElementFilter_setInvert(ef, 1.0f);
            else if (i == 7u)
                ElementFilter_setSepia(ef, 1.0f);
        }
        fltSetGallery(page, i, ef);
    }

    f32 pageH = height > 1100.0f ? height : 1100.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        FiltersPage_destroy(page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_filters");
    fltSetRoot(page, root);
    fltSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;
    GraphicsImage fox = DemoTheme_foxPortrait(theme);
    GraphicsImage forest = DemoTheme_foxForest(theme);

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Filters -- Live GPU ElementFilter (8 CSS Operators)",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Real Metal compute shader passes for Blur, Brightness, Contrast, Saturation, Grayscale, Hue, Invert, and Sepia",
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

    Panel lab = Panel(innerW, 398.0f);
    if (lab.pointer) {
        Panel_setRadius(lab, 6.0f);
        Panel_setBackground(lab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(lab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel row1 = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (row1.pointer) {
            Panel_setLocation(row1, 16.0f, 12.0f);
            Panel_setBackground(row1, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row1, 8.0f);
            FlexPanel_setAlign(row1, FLEX_CENTER);
            Button s0 = makeFltBtn("Element Scope", onScopeElem, page);
            Button s1 = makeFltBtn("Backdrop Scope", onScopeBackdrop, page);
            Button s2 = makeFltBtn("Child Scope", onScopeChild, page);
            fltSetScopeBtn(page, 0u, s0);
            fltSetScopeBtn(page, 1u, s1);
            fltSetScopeBtn(page, 2u, s2);
            Button bBlur = makeFltBtn("Blur +", onBlurStep, page);
            Button bBri = makeFltBtn("Bright +", onBrightStep, page);
            Button bCon = makeFltBtn("Contrast +", onContrastStep, page);
            Button bSat = makeFltBtn("Sat +", onSatStep, page);
            Button bHue = makeFltBtn("Hue +45", onHueStep, page);
            Button bGray = makeFltBtn("Gray", onGrayToggle, page);
            Button bInv = makeFltBtn("Invert", onInvertToggle, page);
            Button bSep = makeFltBtn("Sepia", onSepiaToggle, page);
            Button bRst = makeFltBtn("Reset", onFltReset, page);
            Button allB[12] = { s0, s1, s2, bBlur, bBri, bCon, bSat, bHue, bGray, bInv, bSep, bRst };
            for (u32 i = 0u; i < 12u; i++) {
                if (allB[i].pointer)
                    FlexPanel_add(row1, allB[i]);
            }
            Panel_add(lab, row1);
        }

        FlexPanel row2 = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (row2.pointer) {
            Panel_setLocation(row2, 16.0f, 56.0f);
            Panel_setBackground(row2, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row2, 8.0f);
            FlexPanel_setAlign(row2, FLEX_CENTER);
            Button m0 = makeFltBtn("Dual Kawase", onBlurModeDualKawase, page);
            Button m1 = makeFltBtn("Gaussian", onBlurModeGaussian, page);
            Button m2 = makeFltBtn("Kawase", onBlurModeKawase, page);
            Button m3 = makeFltBtn("Box", onBlurModeBox, page);
            fltSetBlurBtn(page, 0u, m0);
            fltSetBlurBtn(page, 1u, m1);
            fltSetBlurBtn(page, 2u, m2);
            fltSetBlurBtn(page, 3u, m3);
            Button blurBtns[4] = { m0, m1, m2, m3 };
            for (u32 i = 0u; i < 4u; i++) {
                if (blurBtns[i].pointer)
                    FlexPanel_add(row2, blurBtns[i]);
            }
            Panel_add(lab, row2);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 102.0f);
            Panel_addLabel(lab, ro);
            fltSetReadout(page, ro);
        }

        Panel backdropBox = Panel(innerW - 36.0f, 248.0f);
        if (backdropBox.pointer) {
            Panel_setStickiness(backdropBox, true, true, false, false);
            Panel_setPaddingEdges(backdropBox, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(backdropBox, 0.0f, 130.0f);
            Panel_setRadius(backdropBox, 6.0f);
            Panel_setBackground(backdropBox, ColorRGBA_pack(12u, 16u, 28u, 255u));
            if (GraphicsImage_isValid(&forest)) {
                Panel_addImageFitted(backdropBox, forest, 0.0f, 0.0f, 0.0f, 0.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }

            Panel target = Panel(380.0f, 178.0f);
            if (target.pointer) {
                Panel_setAnchor(target, PART_CENTER);
                Panel_setPivot(target, PART_CENTER);
                Panel_setRadius(target, 6.0f);
                Panel_setBackgroundColor(target, 28u, 42u, 70u, 255u);
                Panel_setBorderColor(target, 255u, 255u, 255u, 200u);
                Panel_setBorderWidth(target, 2.0f);
                Panel_setDraggable(target, true);

                Panel innerChild = Panel(132.0f, 132.0f);
                if (innerChild.pointer) {
                    Panel_setLocation(innerChild, 18.0f, 22.0f);
                    Panel_setRadius(innerChild, 6.0f);
                    Panel_setBackground(innerChild, ColorRGBA_pack(16u, 22u, 36u, 255u));
                    if (GraphicsImage_isValid(&fox)) {
                        Panel_addImageFitted(innerChild, fox, 0.0f, 0.0f, 132.0f, 132.0f,
                                             IMAGE_FIT_COVER, 1.0f, true);
                    }
                    Panel_add(target, innerChild);
                }

                Label tl = Label("Live Filter Target", ColorRGBA_pack(255u, 255u, 255u, 255u));
                Label ts = Label("Toggle Element / Backdrop / Child\nand drag over the forest!",
                                  ColorRGBA_pack(226u, 238u, 255u, 240u));
                if (tl.pointer) {
                    Label_setFont(tl, "Helvetica Neue", 18.0f, true);
                    Label_setOffset(tl, 166.0f, 44.0f);
                    Panel_addLabel(target, tl);
                }
                if (ts.pointer) {
                    Label_setFont(ts, "Helvetica Neue", 16.0f, false);
                    Label_setOffset(ts, 166.0f, 78.0f);
                    Panel_addLabel(target, ts);
                }
                Panel_add(backdropBox, target);
                fltSetTarget(page, target);
            }
            Panel_add(lab, backdropBox);
        }
        FlexPanel_add(flow, lab);
    }

    GridPanel grid = GridPanel(4u, innerW, 540.0f);
    if (grid.pointer) {
        Panel_setBackground(grid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid, 16.0f, 16.0f);

        static string gNames[8] = {
            "Blur (6px)", "Brightness (1.45x)", "Contrast (1.85x)", "Saturation (2.3x)",
            "Grayscale (100%)", "Hue Rotate (+145)", "Invert (100%)", "Sepia (100%)"
        };
        static const u32 gCols[8] = {
            0x60A5FAFFu, 0xFBBF24FFu, 0xF472B6FFu, 0x34D399FFu,
            0x94A3B8FFu, 0xA78BFAFFu, 0x38BDF8FFu, 0xFB923CFFu
        };

        for (u32 i = 0u; i < 8u; i++) {
            Panel frame = Panel(226.0f, 256.0f);
            if (!frame.pointer)
                continue;
            Panel_setRadius(frame, 6.0f);
            Panel_setBackground(frame, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(frame, gCols[i], 1.5f);

            Panel photoCard = Panel(194.0f, 186.0f);
            if (photoCard.pointer) {
                Panel_setStickiness(photoCard, true, true, false, false);
                Panel_setPaddingEdges(photoCard, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(photoCard, 0.0f, 14.0f);
                Panel_setRadius(photoCard, 6.0f);
                Panel_setBackground(photoCard, ColorRGBA_pack(14u, 20u, 32u, 255u));
                if (GraphicsImage_isValid(&fox)) {
                    Panel_addImageFitted(photoCard, fox, 0.0f, 0.0f, 0.0f, 0.0f,
                                         IMAGE_FIT_COVER, 1.0f, true);
                }
                Panel_setElementFilter(photoCard, fltGetGallery(page, i));
                Panel_add(frame, photoCard);
            }

            Label gl = Label(gNames[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
            if (gl.pointer) {
                Label_setFont(gl, "Helvetica Neue", 17.0f, true);
                Label_setOffset(gl, 16.0f, 214.0f);
                Panel_addLabel(frame, gl);
            }
            GridPanel_add(grid, frame);
        }
        FlexPanel_add(flow, grid);
    }

    fltSyncLab(page);
    return page;
}

;;DECONSTRUCT
fn FiltersPage_destroy(FiltersPage *page)
{
    if (!page)
        return;

    Panel root = fltGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    for (u32 i = 0u; i < 8u; i++)
    {
        ElementFilter _gf = fltGetGallery(page, i);
        ElementFilter_destroy(&_gf);
    }
    ElementFilter _lf = fltGetLab(page);
    ElementFilter_destroy(&_lf);
    MemoryArena_free(Darling_arena(), page);
}

Panel FiltersPage_panel(const FiltersPage *page)
{
    return fltGetRoot(page);
}

Panel FiltersPage_labTarget(const FiltersPage *page)
{
    return fltGetTarget(page);
}
