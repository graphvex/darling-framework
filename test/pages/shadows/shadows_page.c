#include "vex.h"
#include "pages/shadows/shadows_page.h"
#include "panel/grid_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ShadowsPage
 * ============================================================================
 * DarlingDemo exhibit showcasing analytic SDF drop shadows across an elevation
 * ladder, directional light offsets, colored ambient glows, rotated cards,
 * asymmetric corner radii, and interactive hover-lift shadow expansion.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ShadowsPage (test/pages/shadows/shadows_page.c)
 * ============================================================================
 * Scrollable column hosting four shadow study galleries.
 *
 * --CONSTRUCTORS-------------------------
 * public   ShadowsPage_3(...)       builds the shadows exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ShadowsPage_destroy(...) frees page wrapper and unmounted root
 * public   ShadowsPage_panel(...)   returns root Panel  ============================================================================
 */

;;GETTER
static Panel shdGetRoot(const ShadowsPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn shdSetRoot(ShadowsPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn shdSetFlow(ShadowsPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

static Panel makeShadowBand(f32 w, f32 h, string title, u32 titleCol, u32 bgCol)
{
    Panel sec = Panel(w, h);
    if (!sec.pointer)
        return Panel_zero();

    Panel_setRadius(sec, 6.0f);
    Panel_setBackground(sec, bgCol);
    Panel_setBorder(sec, ColorRGBA_pack(52u, 72u, 108u, 255u), 1.0f);

    Label l = Label(title, titleCol);
    if (l.pointer) {
        Label_setFont(l, "Menlo", 16.0f, true);
        Label_setOffset(l, 18.0f, 14.0f);
        Panel_addLabel(sec, l);
    }
    return sec;
}

;;CONSTRUCTOR
ShadowsPage *ShadowsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ShadowsPage *page = (ShadowsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ShadowsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ShadowsPage));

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
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_shadows");
    shdSetRoot(page, root);
    shdSetFlow(page, flow);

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
        Label t = Label("Shadows -- Elevation, Directional, Colored Glow & Rotated", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Single-pass analytic GPU SDF soft shadows -- hover any card to watch elevation and blur lift",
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

    Panel elevSec = makeShadowBand(innerW, 250.0f,
                                    "Elevation Ladder (light surface so soft shadow falloff pops cleanly)",
                                    ColorRGBA_pack(24u, 36u, 58u, 255u),
                                    ColorRGBA_pack(226u, 234u, 246u, 255u));
    if (elevSec.pointer) {
        static string eNames[5] = { "Level 1", "Level 2", "Level 3", "Level 4", "Level 5" };
        static string eSpecs[5] = { "y=2 b=6", "y=6 b=14", "y=12 b=24", "y=18 b=36", "y=24 b=48" };
        static const f32 eOffY[5] = { 2.0f, 6.0f, 12.0f, 18.0f, 24.0f };
        static const f32 eBlur[5] = { 6.0f, 14.0f, 24.0f, 36.0f, 48.0f };
        static const u8 eAlpha[5] = { 70u, 95u, 118u, 142u, 168u };
        for (u32 i = 0u; i < 5u; i++) {
            Panel c = Panel(156.0f, 126.0f);
            if (!c.pointer)
                continue;
            Panel_setLocation(c, 26.0f + (f32) i * 184.0f, 62.0f);
            Panel_setRadius(c, 6.0f);
            Panel_setBackground(c, ColorRGBA_pack(255u, 255u, 255u, 255u));
            Panel_setBorder(c, ColorRGBA_pack(203u, 213u, 225u, 255u), 1.0f);
            Panel_setShadow(c, 0.0f, eOffY[i], eBlur[i], ColorRGBA_pack(15u, 23u, 42u, eAlpha[i]));
            Panel_setHoverStyle(c, ColorRGBA_pack(59u, 130u, 246u, 255u), 2.0f, -6.0f);
            Label lt = Label(eNames[i], ColorRGBA_pack(15u, 23u, 42u, 255u));
            Label ls = Label(eSpecs[i], ColorRGBA_pack(71u, 85u, 105u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 16.0f, true);
                Label_setOffset(lt, 20.0f, 36.0f);
                Panel_addLabel(c, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Menlo", 15.0f, false);
                Label_setOffset(ls, 20.0f, 66.0f);
                Panel_addLabel(c, ls);
            }
            Panel_add(elevSec, c);
        }
        FlexPanel_add(flow, elevSec);
    }

    Panel glowSec = makeShadowBand(innerW, 240.0f,
                                    "Colored Ambient Neon Glows (hover to intensify)",
                                    0x38BDF8FFu, ColorRGBA_pack(11u, 15u, 24u, 255u));
    if (glowSec.pointer) {
        static string gNames[4] = { "Cyan Glow", "Magenta Glow", "Emerald Glow", "Amber Glow" };
        static const u32 gCols[4] = {
            0x38BDF8FFu, 0xF472B6FFu, 0x34D399FFu, 0xFBBF24FFu
        };
        for (u32 i = 0u; i < 4u; i++) {
            Panel c = Panel(190.0f, 124.0f);
            if (!c.pointer)
                continue;
            Panel_setLocation(c, 34.0f + (f32) i * 228.0f, 64.0f);
            Panel_setRadius(c, 18.0f);
            Panel_setBackground(c, ColorRGBA_pack(20u, 28u, 46u, 255u));
            Panel_setBorder(c, gCols[i], 2.0f);
            Panel_setShadow(c, 0.0f, 6.0f, 32.0f,
                            ColorRGBA_pack(ColorRGBA_red(gCols[i]), ColorRGBA_green(gCols[i]),
                                           ColorRGBA_blue(gCols[i]), 185u));
            Panel_setHoverStyle(c, ColorRGBA_pack(255u, 255u, 255u, 230u), 2.5f, -5.0f);
            Label lt = Label(gNames[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label ls = Label("blur=32px ambient", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 16.0f, true);
                Label_setOffset(lt, 20.0f, 38.0f);
                Panel_addLabel(c, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Menlo", 15.0f, false);
                Label_setOffset(ls, 20.0f, 68.0f);
                Panel_addLabel(c, ls);
            }
            Panel_add(glowSec, c);
        }
        FlexPanel_add(flow, glowSec);
    }

    Panel dirSec = makeShadowBand(innerW, 256.0f,
                                   "Directional Offsets, Rotated Card Shadow & Asymmetric Corner Shadow",
                                   0xFBBF24FFu, ColorRGBA_pack(22u, 30u, 48u, 255u));
    if (dirSec.pointer) {
        static string dNames[4] = { "Top-Left Light", "Bottom-Right Cast", "Rotated -10 deg", "Leaf Shadow" };
        static const f32 dOx[4] = { -14.0f, 16.0f, 10.0f, 0.0f };
        static const f32 dOy[4] = { -12.0f, 16.0f, 14.0f, 14.0f };
        static const f32 dRot[4] = { 0.0f, 0.0f, -10.0f, 0.0f };
        for (u32 i = 0u; i < 4u; i++) {
            Panel c = Panel(184.0f, 122.0f);
            if (!c.pointer)
                continue;
            Panel_setLocation(c, 42.0f + (f32) i * 226.0f, 70.0f);
            Panel_setPivot(c, PART_CENTER);
            Panel_setRotation(c, dRot[i]);
            if (i == 3u)
                Panel_setCornerRadii(c, 48.0f, 6.0f, 48.0f, 6.0f);
            else
                Panel_setRadius(c, 6.0f);
            Panel_setBackground(c, ColorRGBA_pack(36u, 50u, 80u, 255u));
            Panel_setBorder(c, ColorRGBA_pack(120u, 152u, 210u, 200u), 1.5f);
            Panel_setShadow(c, dOx[i], dOy[i], 24.0f, ColorRGBA_pack(0u, 0u, 0u, 210u));
            Panel_setDraggable(c, true);
            Label lt = Label(dNames[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label ls = Label("Drag to inspect", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 17.0f, true);
                Label_setOffset(lt, 22.0f, 38.0f);
                Panel_addLabel(c, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Menlo", 14.0f, false);
                Label_setOffset(ls, 22.0f, 68.0f);
                Panel_addLabel(c, ls);
            }
            Panel_add(dirSec, c);
        }
        FlexPanel_add(flow, dirSec);
    }

    return page;
}

;;DECONSTRUCT
fn ShadowsPage_destroy(ShadowsPage *page)
{
    if (!page)
        return;

    Panel root = shdGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel ShadowsPage_panel(const ShadowsPage *page)
{
    return shdGetRoot(page);
}
