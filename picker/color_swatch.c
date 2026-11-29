/** darling/picker/color_swatch.c -- clickable ColorSwatch inheriting Panel. */

#include "vex.h"
#include "picker/color_swatch_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

#define COLOR_SWATCH_DEFAULT_SIZE 26.0f
#define COLOR_SWATCH_MIN_SIZE     12.0f

_Static_assert(offsetof(ColorSwatch, base) == 0, "ColorSwatch must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Clickable ColorSwatch chip inheriting Panel at offset 0. Renders a subtle
 * 2x2 alpha checkerboard backdrop under an RGBA8 color chip Panel with hover
 * and selected border highlights.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ColorSwatch (picker/color_swatch.c)
 * ============================================================================
 * Alpha-aware clickable color chip over Panel + 2x2 checkerboard + color chip.
 *
 * --CONSTANTS----------------------------
 * private  COLOR_SWATCH_DEFAULT_SIZE  default square swatch size (26.0)
 * private  COLOR_SWATCH_MIN_SIZE      minimum swatch size (12.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base                 embedded backdrop Panel at offset 0
 * private  Panel *checkerTL/TR/BL/BR  owns 2x2 checkerboard tiles
 * private  Panel *chip                owns RGBA overlay chip Panel, 1:1
 * private  u32 rgba                   packed RGBA8 color
 * private  bool selected              selected highlight state
 * private  ColorSwatchClickFn onClickCb  click callback
 * private  any onClickUd              click callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ColorSwatch(...)           0/1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ColorSwatch_destroy        destroys detached ColorSwatch
 *
 * --GETTERS------------------------------
 * public   ColorSwatch_panel          returns base Panel pointer
 * public   ColorSwatch_color          returns RGBA8 color
 * public   ColorSwatch_isSelected     returns selection state
 *
 * --SETTERS------------------------------
 * public   ColorSwatch_setColor       sets RGBA8 color and updates chip
 * public   ColorSwatch_setSelected    toggles selection ring highlight
 * public   ColorSwatch_onClick        registers click callback
 * ============================================================================
 */

;;GETTER
static Panel *ColorSwatch_baseMut(ColorSwatch *cs)
{
    if (!cs)
        return nullptr;

    return (Panel*) &(*cs).base;
}

;;GETTER
static Panel *ColorSwatch_checkerField(const ColorSwatch *cs, u32 idx)
{
    if (!cs)
        return nullptr;

    if (idx == 0u)
        return (*cs).checkerTL;

    if (idx == 1u)
        return (*cs).checkerTR;

    if (idx == 2u)
        return (*cs).checkerBL;

    if (idx == 3u)
        return (*cs).checkerBR;

    return nullptr;
}

;;SETTER
static fn ColorSwatch_setCheckerFields(ColorSwatch *cs, Panel *tl, Panel *tr,
                                       Panel *bl, Panel *br)
{
    if (!cs)
        return;

    (*cs).checkerTL = tl;
    (*cs).checkerTR = tr;
    (*cs).checkerBL = bl;
    (*cs).checkerBR = br;
}

;;GETTER
static Panel *ColorSwatch_chipField(const ColorSwatch *cs)
{
    if (!cs)
        return nullptr;

    return (*cs).chip;
}

;;SETTER
static fn ColorSwatch_setChipField(ColorSwatch *cs, Panel *chip)
{
    if (!cs)
        return;

    (*cs).chip = chip;
}

;;GETTER
static u32 ColorSwatch_rgbaField(const ColorSwatch *cs)
{
    if (!cs)
        return 0u;

    return (*cs).rgba;
}

;;SETTER
static fn ColorSwatch_setRgbaField(ColorSwatch *cs, u32 rgba)
{
    if (!cs)
        return;

    (*cs).rgba = rgba;
}

;;GETTER
static bool ColorSwatch_selectedField(const ColorSwatch *cs)
{
    if (!cs)
        return false;

    return (*cs).selected;
}

;;SETTER
static fn ColorSwatch_setSelectedField(ColorSwatch *cs, bool selected)
{
    if (!cs)
        return;

    (*cs).selected = selected;
}

;;GETTER
static ColorSwatchClickFn ColorSwatch_onClickFnField(const ColorSwatch *cs)
{
    if (!cs)
        return nullptr;

    return (*cs).onClickCb;
}

;;GETTER
static any ColorSwatch_onClickUdField(const ColorSwatch *cs)
{
    if (!cs)
        return nullptr;

    return (*cs).onClickUd;
}

;;SETTER
static fn ColorSwatch_setOnClickFields(ColorSwatch *cs, ColorSwatchClickFn cb, any userdata)
{
    if (!cs)
        return;

    (*cs).onClickCb = cb;
    (*cs).onClickUd = userdata;
}

static fn swatchSyncLayout(ColorSwatch *cs, f32 width, f32 height)
{
    f32 w = width > COLOR_SWATCH_MIN_SIZE ? width : COLOR_SWATCH_MIN_SIZE;
    f32 h = height > COLOR_SWATCH_MIN_SIZE ? height : COLOR_SWATCH_MIN_SIZE;
    f32 halfW = w * 0.5f;
    f32 halfH = h * 0.5f;

    Panel *tl = ColorSwatch_checkerField(cs, 0u);
    Panel *tr = ColorSwatch_checkerField(cs, 1u);
    Panel *bl = ColorSwatch_checkerField(cs, 2u);
    Panel *br = ColorSwatch_checkerField(cs, 3u);
    if (tl) {
        Panel_setLocation(tl, 0.0f, 0.0f);
        Panel_setSize(tl, halfW, halfH);
    }
    if (tr) {
        Panel_setLocation(tr, halfW, 0.0f);
        Panel_setSize(tr, halfW, halfH);
    }
    if (bl) {
        Panel_setLocation(bl, 0.0f, halfH);
        Panel_setSize(bl, halfW, halfH);
    }
    if (br) {
        Panel_setLocation(br, halfW, halfH);
        Panel_setSize(br, halfW, halfH);
    }

    Panel *chip = ColorSwatch_chipField(cs);
    if (chip) {
        Panel_setLocation(chip, 0.0f, 0.0f);
        Panel_setSize(chip, w, h);
    }
}

static fn swatchSyncVisual(ColorSwatch *cs)
{
    Panel *p = ColorSwatch_baseMut(cs);
    Panel *chip = ColorSwatch_chipField(cs);
    if (!p || !chip)
        return;

    u32 rgba = ColorSwatch_rgbaField(cs);
    bool sel = ColorSwatch_selectedField(cs);
    bool hov = Panel_isHovered(p);

    Panel_setBackground(chip, rgba);
    if (sel) {
        Panel_setBorder(chip, ColorRGBA_pack(248u, 250u, 252u, 255u), 2.5f);
        Panel_setBorder(p, ColorRGBA_pack(59u, 130u, 246u, 255u), 1.5f);
    } else if (hov) {
        Panel_setBorder(chip, ColorRGBA_pack(148u, 197u, 255u, 255u), 1.5f);
        Panel_setBorder(p, ColorRGBA_pack(120u, 178u, 255u, 255u), 1.5f);
    } else {
        Panel_setBorder(chip, ColorRGBA_pack(72u, 92u, 130u, 255u), 1.0f);
        Panel_setBorder(p, ColorRGBA_pack(72u, 92u, 130u, 255u), 1.0f);
    }
}

static fn swatchOnHover([[maybe_unused]] Panel *panel, [[maybe_unused]] bool hovered, any ud)
{
    swatchSyncVisual((ColorSwatch*) ud);
}

static fn swatchOnRelease(Panel *panel, f32 lx, f32 ly, any ud)
{
    ColorSwatch *cs = (ColorSwatch*) ud;
    if (!cs || !panel)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Panel_isEnabled(panel)) {
        ColorSwatchClickFn cb = ColorSwatch_onClickFnField(cs);
        if (cb)
            cb(cs, ColorSwatch_rgbaField(cs), ColorSwatch_onClickUdField(cs));
    }
}

static fn swatchOnLayout([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    ColorSwatch *cs = (ColorSwatch*) ud;
    if (!cs || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    swatchSyncLayout(cs, resolvedRect.width, resolvedRect.height);
}

static ColorSwatch *ColorSwatch_init(u32 rgba, f32 size)
{
    ColorSwatch *cs = (ColorSwatch*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ColorSwatch));
    if (!cs)
        return nullptr;

    memset(cs, 0, sizeof(ColorSwatch));
    f32 s = size >= COLOR_SWATCH_MIN_SIZE ? size : COLOR_SWATCH_DEFAULT_SIZE;
    Panel *p = ColorSwatch_baseMut(cs);
    if (!ContentPanel_initBase((ContentPanel*) p, s, s, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), cs);
        return nullptr;
    }

    Panel *tl = Panel(s * 0.5f, s * 0.5f);
    Panel *tr = Panel(s * 0.5f, s * 0.5f);
    Panel *bl = Panel(s * 0.5f, s * 0.5f);
    Panel *br = Panel(s * 0.5f, s * 0.5f);
    Panel *chip = Panel(s, s);
    if (!tl || !tr || !bl || !br || !chip) {
        Panel_destroy(chip);
        Panel_destroy(br);
        Panel_destroy(bl);
        Panel_destroy(tr);
        Panel_destroy(tl);
        Panel_destroy(p);
        return nullptr;
    }

    u32 lightSq = ColorRGBA_pack(168u, 178u, 196u, 255u);
    u32 darkSq = ColorRGBA_pack(94u, 106u, 128u, 255u);
    Panel_setBackground(tl, lightSq);
    Panel_setBackground(tr, darkSq);
    Panel_setBackground(bl, darkSq);
    Panel_setBackground(br, lightSq);
    Panel_setPointerEvents(tl, PANEL_POINTER_NONE);
    Panel_setPointerEvents(tr, PANEL_POINTER_NONE);
    Panel_setPointerEvents(bl, PANEL_POINTER_NONE);
    Panel_setPointerEvents(br, PANEL_POINTER_NONE);

    Panel_setRadius(chip, 5.0f);
    Panel_setPointerEvents(chip, PANEL_POINTER_NONE);

    if (!Panel_add(p, tl) || !Panel_add(p, tr) || !Panel_add(p, bl) ||
        !Panel_add(p, br) || !Panel_add(p, chip)) {
        if (!Panel_parent(chip))
            Panel_destroy(chip);
        if (!Panel_parent(br))
            Panel_destroy(br);
        if (!Panel_parent(bl))
            Panel_destroy(bl);
        if (!Panel_parent(tr))
            Panel_destroy(tr);
        if (!Panel_parent(tl))
            Panel_destroy(tl);
        Panel_destroy(p);
        return nullptr;
    }

    Panel_setRadius(p, 5.0f);
    Panel_setClipsChildren(p, true);

    ColorSwatch_setCheckerFields(cs, tl, tr, bl, br);
    ColorSwatch_setChipField(cs, chip);
    ColorSwatch_setRgbaField(cs, rgba);
    ColorSwatch_setSelectedField(cs, false);

    Panel_onHover(p, swatchOnHover, cs);
    Panel_onRelease(p, swatchOnRelease, cs);
    Panel_setOnLayout(p, swatchOnLayout, cs);

    swatchSyncLayout(cs, s, s);
    swatchSyncVisual(cs);
    return cs;
}

;;CONSTRUCTOR
ColorSwatch *ColorSwatch_0()
{
    return ColorSwatch_init(0x3B82F6FFu, COLOR_SWATCH_DEFAULT_SIZE);
}

;;CONSTRUCTOR
ColorSwatch *ColorSwatch_1(u32 rgba)
{
    return ColorSwatch_init(rgba, COLOR_SWATCH_DEFAULT_SIZE);
}

;;CONSTRUCTOR
ColorSwatch *ColorSwatch_2(u32 rgba, f32 size)
{
    return ColorSwatch_init(rgba, size);
}

;;DECONSTRUCT
fn ColorSwatch_destroy(ColorSwatch *cs)
{
    if (!cs)
        return;

    Panel *p = ColorSwatch_panel(cs);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

;;GETTER
Panel *ColorSwatch_panel(const ColorSwatch *cs)
{
    if (!cs)
        return nullptr;

    return (Panel*) &(*cs).base;
}

fn ColorSwatch_setColor(ColorSwatch *cs, u32 rgba)
{
    if (!cs)
        return;

    ColorSwatch_setRgbaField(cs, rgba);
    swatchSyncVisual(cs);
}

u32 ColorSwatch_color(const ColorSwatch *cs)
{
    return ColorSwatch_rgbaField(cs);
}

fn ColorSwatch_setSelected(ColorSwatch *cs, bool selected)
{
    if (!cs)
        return;

    ColorSwatch_setSelectedField(cs, selected);
    swatchSyncVisual(cs);
}

bool ColorSwatch_isSelected(const ColorSwatch *cs)
{
    return ColorSwatch_selectedField(cs);
}

fn ColorSwatch_onClick(ColorSwatch *cs, ColorSwatchClickFn callback, any userdata)
{
    ColorSwatch_setOnClickFields(cs, callback, userdata);
}
