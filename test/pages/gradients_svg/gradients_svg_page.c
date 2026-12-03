#include "vex.h"
#include "pages/gradients_svg/gradients_svg_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: GradientsSvgPage
 * ============================================================================
 * DarlingDemo exhibit showcasing GPU-accelerated multi-stop gradients
 * (Gradient_linear, Gradient_radial, Gradient_conic), Shape vector primitives
 * (circles, cubic Beziers, polygons with gradient fills/strokes), and live
 * parsed SVG documents rendered through SvgPanel.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: GradientsSvgPage (test/pages/gradients_svg/gradients_svg_page.c)
 * ============================================================================
 * Scrollable column hosting three galleries: GPU Panel background gradients,
 * Shape vector primitives, and live parsed SVG documents.
 *
 * --CONSTRUCTORS-------------------------
 * public   GradientsSvgPage_3(...)      builds the gradients and SVG exhibit
 *
 * --FUNCTIONS----------------------------
 * public   GradientsSvgPage_destroy(...) frees page wrapper and unmounted root
 * public   GradientsSvgPage_panel(...)   returns root Panel  private  addSectionTitle(...)          adds a section heading label
 *
 * --GETTERS------------------------------
 * private  gsvgGetRoot(...)              returns root Panel 
 * --SETTERS------------------------------
 * private  gsvgSetRoot(...)              stores root Panel  private  gsvgSetFlow(...)              stores vertical FlexPanel  ============================================================================
 */

;;GETTER
static Graphics themeGraphics(const DemoTheme *t)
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
static ImageArena themeArena(const DemoTheme *t)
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
static Panel gsvgGetRoot(const GradientsSvgPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn gsvgSetRoot(GradientsSvgPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn gsvgSetFlow(GradientsSvgPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

static fn addSectionTitle(FlexPanel flow, f32 width, string text)
{
    Panel wrap = Panel(width, 28.0f);
    if (!wrap.pointer)
        return;

    Panel_setBackground(wrap, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Label l = Label(text, ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (l.pointer) {
        Label_setFont(l, "Helvetica Neue", 16.0f, true);
        Label_setOffset(l, 0.0f, 2.0f);
        Panel_addLabel(wrap, l);
    }
    FlexPanel_add(flow, wrap);
}

;;CONSTRUCTOR
GradientsSvgPage *GradientsSvgPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    GradientsSvgPage *page = (GradientsSvgPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(GradientsSvgPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(GradientsSvgPage));

    f32 pageH = height > 980.0f ? height : 980.0f;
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
    Panel_setTag(root, "page_gradients_svg");
    gsvgSetRoot(page, root);
    gsvgSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 14.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("GPU Gradients, Shapes & Live SVG", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Multi-stop linear/radial/conic gradients, Shape vector paths, and parsed SvgPanel rendering",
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

    addSectionTitle(flow, innerW, "1. GPU Multi-Stop Panel Gradients (Linear / Radial / Conic)");

    GridPanel gradGrid = GridPanel(4u, innerW, 200.0f);
    if (gradGrid.pointer) {
        Panel_setBackground(gradGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(gradGrid, 16.0f, 16.0f);

        Gradient g0 = Gradient_linear(35.0f, 0x2563EBFFu, 0x06B6D4FFu);
        Gradient g1 = Gradient_linear(135.0f, 0x7C3AEDFFu, 0xF43F5EFFu);
        g1 = Gradient_addStop(g1, 0.50f, 0xEC4899FFu);
        g1 = Gradient_addStop(g1, 0.85f, 0xF59E0BFFu);

        Gradient g2 = Gradient_radial(0.35f, 0.35f, 0.72f, 0x34D399FFu, 0x0F172AFFu);
        g2 = Gradient_addStop(g2, 0.45f, 0x0D9488FFu);

        Gradient g3 = Gradient_conic(0.50f, 0.50f, 0.0f, 0x38BDF8FFu, 0xA855F7FFu);
        g3 = Gradient_addStop(g3, 0.33f, 0x34D399FFu);
        g3 = Gradient_addStop(g3, 0.66f, 0xFBBF24FFu);

        Gradient grads[4];
        grads[0] = g0;
        grads[1] = g1;
        grads[2] = g2;
        grads[3] = g3;
        static string gNames[4] = {
            "Linear 2-Stop", "Linear 4-Stop", "Radial 3-Stop", "Conic 4-Stop"
        };

        for (u32 i = 0u; i < 4u; i++) {
            Panel cell = Panel(220.0f, 190.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 6.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel swatch = Panel(176.0f, 112.0f);
            if (swatch.pointer) {
                Panel_setLocation(swatch, 22.0f, 18.0f);
                Panel_setRadius(swatch, 5.0f);
                Panel_setBackgroundGradient(swatch, grads[i]);
                Panel_setBorder(swatch, ColorRGBA_pack(255u, 255u, 255u, 55u), 1.0f);
                Panel_add(cell, swatch);
            }

            Label gl = Label(gNames[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (gl.pointer) {
                Label_setFont(gl, "Menlo", 14.0f, false);
                Label_setOffset(gl, 22.0f, 148.0f);
                Panel_addLabel(cell, gl);
            }
            GridPanel_add(gradGrid, cell);
        }
        FlexPanel_add(flow, gradGrid);
    }

    addSectionTitle(flow, innerW, "2. Shape Vector Primitives (Circle, Cubic Bezier, Polygon)");

    GridPanel shapeGrid = GridPanel(3u, innerW, 220.0f);
    if (shapeGrid.pointer) {
        Panel_setBackground(shapeGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(shapeGrid, 16.0f, 16.0f);

        for (u32 i = 0u; i < 3u; i++) {
            Panel cell = Panel(290.0f, 206.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 6.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            SvgPanel sp = SvgPanel(240.0f, 140.0f);
            if (sp.pointer) {
                SvgPanel_bindGraphics(sp, themeGraphics(theme), themeArena(theme));
                Panel spp = SvgPanel_panel(sp);
                Panel_setLocation(spp, 24.0f, 14.0f);
                Panel_setBackground(spp, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setRadius(spp, 8.0f);

                Shape sh = Shape();
                if (sh.pointer) {
                    if (i == 0u) {
                        Shape_addCircle(sh, 120.0f, 70.0f, 48.0f);
                        Gradient sg = Gradient_radial(0.38f, 0.35f, 0.65f, 0x67E8F9FFu, 0x1D4ED8FFu);
                        Shape_setFillGradient(sh, sg);
                        Shape_setStrokeColor(sh, 0xE0F2FEFFu);
                        Shape_setStrokeWidth(sh, 3.0f);
                    } else if (i == 1u) {
                        Shape_moveTo(sh, 26.0f, 108.0f);
                        Shape_cubicTo(sh, 74.0f, 14.0f, 166.0f, 126.0f, 214.0f, 32.0f);
                        Shape_lineTo(sh, 214.0f, 114.0f);
                        Shape_lineTo(sh, 26.0f, 114.0f);
                        Shape_close(sh);
                        Gradient bg = Gradient_linear(25.0f, 0xA855F7FFu, 0xEC4899FFu);
                        Shape_setFillGradient(sh, bg);
                        Shape_setStrokeColor(sh, 0xFBCFE8FFu);
                        Shape_setStrokeWidth(sh, 2.5f);
                    } else {
                        static const f32 pts[16] = {
                            120.0f, 16.0f, 138.0f, 52.0f, 178.0f, 58.0f, 148.0f, 84.0f,
                            156.0f, 122.0f, 120.0f, 104.0f, 84.0f, 122.0f, 92.0f, 84.0f
                        };
                        Shape_addPolygon(sh, pts, 8u, true);
                        Gradient pg = Gradient_conic(0.50f, 0.50f, 0.0f, 0xFBBF24FFu, 0xF97316FFu);
                        pg = Gradient_addStop(pg, 0.50f, 0x34D399FFu);
                        Shape_setFillGradient(sh, pg);
                        Shape_setStrokeColor(sh, 0xFEF3C7FFu);
                        Shape_setStrokeWidth(sh, 2.0f);
                    }
                    SvgPanel_addShape(sp, sh);
                }
                Panel_add(cell, spp);
            }

            static string sNames[3] = {
                "Shape_addCircle + Radial", "Shape_cubicTo + Linear", "Shape_addPolygon + Conic"
            };
            Label sl = Label(sNames[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (sl.pointer) {
                Label_setFont(sl, "Menlo", 13.0f, false);
                Label_setOffset(sl, 24.0f, 168.0f);
                Panel_addLabel(cell, sl);
            }
            GridPanel_add(shapeGrid, cell);
        }
        FlexPanel_add(flow, shapeGrid);
    }

    addSectionTitle(flow, innerW, "3. Live Parsed <svg> Gallery via SvgPanel_setSvg");

    GridPanel svgGrid = GridPanel(3u, innerW, 220.0f);
    if (svgGrid.pointer) {
        Panel_setBackground(svgGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(svgGrid, 16.0f, 16.0f);

        static string svgs[3] = {
            "<svg viewBox='0 0 240 140'>"
            "<defs><linearGradient id='gA' x1='0%' y1='0%' x2='100%' y2='100%'>"
            "<stop offset='0%' stop-color='#38bdf8'/><stop offset='100%' stop-color='#6366f1'/>"
            "</linearGradient></defs>"
            "<rect x='24' y='20' width='192' height='100' rx='18' fill='url(#gA)'/>"
            "<circle cx='80' cy='70' r='26' fill='#ffffff' fill-opacity='0.85'/>"
            "<rect x='122' y='52' width='70' height='14' rx='7' fill='#e0f2fe'/>"
            "<rect x='122' y='74' width='50' height='12' rx='6' fill='#bae6fd'/>"
            "</svg>",

            "<svg viewBox='0 0 240 140'>"
            "<defs><radialGradient id='gB' cx='40%' cy='35%' r='60%'>"
            "<stop offset='0%' stop-color='#6ee7b7'/><stop offset='100%' stop-color='#0f766e'/>"
            "</radialGradient></defs>"
            "<circle cx='120' cy='70' r='52' fill='url(#gB)' stroke='#a7f3d0' stroke-width='3'/>"
            "<path d='M92 72 L112 92 L152 50' fill='none' stroke='#ffffff' stroke-width='8'/>"
            "</svg>",

            "<svg viewBox='0 0 240 140'>"
            "<defs><linearGradient id='gC' x1='0%' y1='0%' x2='100%' y2='0%'>"
            "<stop offset='0%' stop-color='#f472b6'/><stop offset='100%' stop-color='#fb923c'/>"
            "</linearGradient></defs>"
            "<path d='M20 105 C70 20, 170 20, 220 105 Z' fill='url(#gC)' stroke='#fde68a' stroke-width='3'/>"
            "<circle cx='120' cy='46' r='16' fill='#fef08a'/>"
            "</svg>"
        };
        static string svgLabels[3] = {
            "<linearGradient> + <rect> + <circle>",
            "<radialGradient> + <circle> + <path>",
            "<linearGradient> + cubic <path>"
        };

        for (u32 i = 0u; i < 3u; i++) {
            Panel cell = Panel(290.0f, 206.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 6.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            SvgPanel sp = SvgPanel(240.0f, 140.0f);
            if (sp.pointer) {
                SvgPanel_bindGraphics(sp, themeGraphics(theme), themeArena(theme));
                SvgPanel_setSvg(sp, svgs[i]);
                Panel spp = SvgPanel_panel(sp);
                Panel_setLocation(spp, 24.0f, 14.0f);
                Panel_setBackground(spp, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setRadius(spp, 8.0f);
                Panel_add(cell, spp);
            }

            Label sl = Label(svgLabels[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (sl.pointer) {
                Label_setFont(sl, "Menlo", 12.0f, false);
                Label_setOffset(sl, 18.0f, 168.0f);
                Panel_addLabel(cell, sl);
            }
            GridPanel_add(svgGrid, cell);
        }
        FlexPanel_add(flow, svgGrid);
    }

    return page;
}

;;DECONSTRUCT
fn GradientsSvgPage_destroy(GradientsSvgPage *page)
{
    if (!page)
        return;

    Panel root = gsvgGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel GradientsSvgPage_panel(const GradientsSvgPage *page)
{
    return gsvgGetRoot(page);
}
