/** darling/picker/color_picker.c -- interactive HSVA ColorPicker inheriting Panel. */

#include "vex.h"
#include "picker/color_picker_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define CPICKER_DEFAULT_WIDTH   312.0f
#define CPICKER_DEFAULT_HEIGHT  280.0f
#define CPICKER_PAD             10.0f
#define CPICKER_BAR_HEIGHT      16.0f
#define CPICKER_GAP             8.0f
#define CPICKER_THUMB_W         8.0f
#define CPICKER_CURSOR_SIZE     12.0f
#define CPICKER_SWATCH_SIZE     24.0f

_Static_assert(offsetof(ColorPicker, base) == 0, "ColorPicker must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Interactive HSVA ColorPicker widget inheriting Panel at offset 0. Combines
 * a 2D gradient-backed Saturation/Value square, a two-segment 360-degree
 * hue spectrum bar, an alpha gradient bar, a live ColorSwatch preview, a
 * #RRGGBBAA hex readout Label, and a row of preset ColorSwatches.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ColorPicker (picker/color_picker.c)
 * ============================================================================
 * Full HSVA color selector over Panel + Gradient layers + ColorSwatch presets.
 *
 * --CONSTANTS----------------------------
 * private  CPICKER_DEFAULT_WIDTH    default picker width (312.0)
 * private  CPICKER_DEFAULT_HEIGHT   default picker height (280.0)
 * private  CPICKER_PAD              outer panel padding (10.0)
 * private  CPICKER_BAR_HEIGHT       hue and alpha bar height (16.0)
 * private  CPICKER_GAP              vertical spacing between sections (8.0)
 * private  CPICKER_THUMB_W          slider bar cursor width (8.0)
 * private  CPICKER_CURSOR_SIZE      2D SV cursor diameter (12.0)
 * private  CPICKER_SWATCH_SIZE      preview and preset swatch size (24.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base               embedded container Panel at offset 0
 * private  Panel *svArea/Hue/Val/Cursor  2D gradient SV square and cursor
 * private  Panel *hueBar/Left/Right/Thumb  hue spectrum bar and cursor
 * private  Panel *alphaBar/Grad/Thumb  alpha gradient bar and cursor
 * private  ColorSwatch *preview     live selected color swatch
 * private  Label *hexLabel          #RRGGBBAA readout Label
 * private  ColorPickerPresetSlot presets[]  preset swatch slots
 * private  f32 hue/sat/val/alpha    current HSVA coordinates
 * private  u32 rgba                 packed RGBA8 output color
 * private  utf8 hexBuf[12]          formatted hex readout string
 * private  f32 dragScreenX/Y        drag coordinate cache
 * private  ColorPickerChangeFn onChangeCb  change callback
 * private  any onChangeUd           change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ColorPicker(...)         0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ColorPicker_destroy      destroys detached ColorPicker
 *
 * --GETTERS------------------------------
 * public   ColorPicker_panel        returns base Panel pointer
 * public   ColorPicker_rgba         returns packed RGBA8 color
 * public   ColorPicker_hue          returns hue in [0, 360)
 * public   ColorPicker_saturation   returns saturation in [0, 1]
 * public   ColorPicker_value        returns value in [0, 1]
 * public   ColorPicker_alpha        returns alpha in [0, 1]
 * public   ColorPicker_hex          returns "#RRGGBBAA" string
 * public   ColorPicker_preview      returns preview ColorSwatch
 * public   ColorPicker_preset       returns preset ColorSwatch by index
 *
 * --SETTERS------------------------------
 * public   ColorPicker_setRGBA      updates color from packed RGBA8
 * public   ColorPicker_setHSVA      updates color from HSVA floats
 * public   ColorPicker_onChange     registers color change callback
 * ============================================================================
 */

;;GETTER
static Panel *ColorPicker_baseMut(ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (Panel*) &(*cp).base;
}

;;GETTER
static Panel *ColorPicker_svAreaField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).svArea;
}

;;GETTER
static Panel *ColorPicker_svHueField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).svHueLayer;
}

;;GETTER
static Panel *ColorPicker_svValField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).svValLayer;
}

;;GETTER
static Panel *ColorPicker_svCursorField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).svCursor;
}

;;SETTER
static fn ColorPicker_setSvFields(ColorPicker *cp, Panel *area, Panel *hueLayer,
                                  Panel *valLayer, Panel *cursor)
{
    if (!cp)
        return;

    (*cp).svArea = area;
    (*cp).svHueLayer = hueLayer;
    (*cp).svValLayer = valLayer;
    (*cp).svCursor = cursor;
}

;;GETTER
static Panel *ColorPicker_hueBarField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).hueBar;
}

;;GETTER
static Panel *ColorPicker_hueLeftField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).hueLeft;
}

;;GETTER
static Panel *ColorPicker_hueRightField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).hueRight;
}

;;GETTER
static Panel *ColorPicker_hueThumbField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).hueThumb;
}

;;SETTER
static fn ColorPicker_setHueFields(ColorPicker *cp, Panel *bar, Panel *left,
                                   Panel *right, Panel *thumb)
{
    if (!cp)
        return;

    (*cp).hueBar = bar;
    (*cp).hueLeft = left;
    (*cp).hueRight = right;
    (*cp).hueThumb = thumb;
}

;;GETTER
static Panel *ColorPicker_alphaBarField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).alphaBar;
}

;;GETTER
static Panel *ColorPicker_alphaGradField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).alphaGrad;
}

;;GETTER
static Panel *ColorPicker_alphaThumbField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).alphaThumb;
}

;;SETTER
static fn ColorPicker_setAlphaFields(ColorPicker *cp, Panel *bar, Panel *grad, Panel *thumb)
{
    if (!cp)
        return;

    (*cp).alphaBar = bar;
    (*cp).alphaGrad = grad;
    (*cp).alphaThumb = thumb;
}

;;GETTER
static ColorSwatch *ColorPicker_previewField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).preview;
}

;;GETTER
static Label *ColorPicker_hexLabelField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).hexLabel;
}

;;SETTER
static fn ColorPicker_setReadoutFields(ColorPicker *cp, ColorSwatch *preview, Label *hexLbl)
{
    if (!cp)
        return;

    (*cp).preview = preview;
    (*cp).hexLabel = hexLbl;
}

;;GETTER
static ColorPickerPresetSlot *ColorPicker_presetSlotMut(ColorPicker *cp, u32 idx)
{
    if (!cp || idx >= COLOR_PICKER_PRESET_COUNT)
        return nullptr;

    return &(*cp).presets[idx];
}

;;GETTER
static const ColorPickerPresetSlot *ColorPicker_presetSlotConst(const ColorPicker *cp, u32 idx)
{
    if (!cp || idx >= COLOR_PICKER_PRESET_COUNT)
        return nullptr;

    return &(*cp).presets[idx];
}

;;GETTER
static ColorPicker *PresetSlot_owner(const ColorPickerPresetSlot *slot)
{
    if (!slot)
        return nullptr;

    return (*slot).owner;
}

;;GETTER
static ColorSwatch *PresetSlot_swatch(const ColorPickerPresetSlot *slot)
{
    if (!slot)
        return nullptr;

    return (*slot).swatch;
}

;;GETTER
static u32 PresetSlot_rgba(const ColorPickerPresetSlot *slot)
{
    if (!slot)
        return 0u;

    return (*slot).rgba;
}

;;SETTER
static fn PresetSlot_initFields(ColorPickerPresetSlot *slot, ColorPicker *owner,
                                 ColorSwatch *swatch, u32 rgba)
{
    if (!slot)
        return;

    (*slot).owner = owner;
    (*slot).swatch = swatch;
    (*slot).rgba = rgba;
}

;;GETTER
static f32 ColorPicker_hueField(const ColorPicker *cp)
{
    if (!cp)
        return 0.0f;

    return (*cp).hue;
}

;;GETTER
static f32 ColorPicker_satField(const ColorPicker *cp)
{
    if (!cp)
        return 0.0f;

    return (*cp).sat;
}

;;GETTER
static f32 ColorPicker_valField(const ColorPicker *cp)
{
    if (!cp)
        return 0.0f;

    return (*cp).val;
}

;;GETTER
static f32 ColorPicker_alphaField(const ColorPicker *cp)
{
    if (!cp)
        return 1.0f;

    return (*cp).alpha;
}

;;GETTER
static u32 ColorPicker_rgbaField(const ColorPicker *cp)
{
    if (!cp)
        return 0u;

    return (*cp).rgba;
}

;;GETTER
static string ColorPicker_hexBufField(const ColorPicker *cp)
{
    if (!cp)
        return "#00000000";

    return (*cp).hexBuf;
}

;;SETTER
static fn ColorPicker_setColorFields(ColorPicker *cp, f32 h, f32 s, f32 v, f32 a, u32 rgba)
{
    if (!cp)
        return;

    (*cp).hue = h;
    (*cp).sat = s;
    (*cp).val = v;
    (*cp).alpha = a;
    (*cp).rgba = rgba;
    u32 r = (rgba >> 24u) & 0xFFu;
    u32 g = (rgba >> 16u) & 0xFFu;
    u32 b = (rgba >> 8u) & 0xFFu;
    u32 al = rgba & 0xFFu;
    utf8 tmp[12];
    memset(tmp, 0, sizeof(tmp));
    snprintf(tmp, sizeof(tmp), "#%02X%02X%02X%02X", r, g, b, al);
    for (u32 i = 0u; i < 12u; i++)
        (*cp).hexBuf[i] = tmp[i];
}

;;GETTER
static f32 ColorPicker_dragSXField(const ColorPicker *cp)
{
    if (!cp)
        return 0.0f;

    return (*cp).dragScreenX;
}

;;GETTER
static f32 ColorPicker_dragSYField(const ColorPicker *cp)
{
    if (!cp)
        return 0.0f;

    return (*cp).dragScreenY;
}

;;SETTER
static fn ColorPicker_setDragScreenPos(ColorPicker *cp, f32 sx, f32 sy)
{
    if (!cp)
        return;

    (*cp).dragScreenX = sx;
    (*cp).dragScreenY = sy;
}

;;GETTER
static ColorPickerChangeFn ColorPicker_onChangeFnField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).onChangeCb;
}

;;GETTER
static any ColorPicker_onChangeUdField(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).onChangeUd;
}

;;SETTER
static fn ColorPicker_setOnChangeFields(ColorPicker *cp, ColorPickerChangeFn cb, any userdata)
{
    if (!cp)
        return;

    (*cp).onChangeCb = cb;
    (*cp).onChangeUd = userdata;
}

static f32 cpClamp01(f32 x)
{
    if (!isfinite(x) || x < 0.0f)
        return 0.0f;

    if (x > 1.0f)
        return 1.0f;

    return x;
}

static f32 cpWrapHue(f32 h)
{
    if (!isfinite(h))
        return 0.0f;

    f32 wrapped = fmodf(h, 360.0f);
    if (wrapped < 0.0f)
        wrapped += 360.0f;

    if (wrapped >= 360.0f)
        wrapped = 0.0f;

    return wrapped;
}

static u32 cpHsvaToRgba(f32 hue, f32 sat, f32 val, f32 alpha)
{
    f32 h = cpWrapHue(hue);
    f32 s = cpClamp01(sat);
    f32 v = cpClamp01(val);
    f32 a = cpClamp01(alpha);

    f32 c = v * s;
    f32 sector = h / 60.0f;
    f32 x = c * (1.0f - fabsf(fmodf(sector, 2.0f) - 1.0f));
    f32 m = v - c;

    f32 rf = 0.0f;
    f32 gf = 0.0f;
    f32 bf = 0.0f;
    if (sector < 1.0f) {
        rf = c;
        gf = x;
    } else if (sector < 2.0f) {
        rf = x;
        gf = c;
    } else if (sector < 3.0f) {
        gf = c;
        bf = x;
    } else if (sector < 4.0f) {
        gf = x;
        bf = c;
    } else if (sector < 5.0f) {
        rf = x;
        bf = c;
    } else {
        rf = c;
        bf = x;
    }

    u8 r = (u8) ((rf + m) * 255.0f + 0.5f);
    u8 g = (u8) ((gf + m) * 255.0f + 0.5f);
    u8 b = (u8) ((bf + m) * 255.0f + 0.5f);
    u8 al = (u8) (a * 255.0f + 0.5f);
    return ColorRGBA_pack(r, g, b, al);
}

static fn cpRgbaToHsva(u32 rgba, f32 *outH, f32 *outS, f32 *outV, f32 *outA)
{
    f32 r = (f32) ((rgba >> 24u) & 0xFFu) / 255.0f;
    f32 g = (f32) ((rgba >> 16u) & 0xFFu) / 255.0f;
    f32 b = (f32) ((rgba >> 8u) & 0xFFu) / 255.0f;
    f32 a = (f32) (rgba & 0xFFu) / 255.0f;

    f32 maxC = r > g ? r : g;
    if (b > maxC)
        maxC = b;

    f32 minC = r < g ? r : g;
    if (b < minC)
        minC = b;

    f32 delta = maxC - minC;
    f32 h = 0.0f;
    if (delta > 1e-6f) {
        if (maxC == r)
            h = 60.0f * fmodf((g - b) / delta, 6.0f);
        else if (maxC == g)
            h = 60.0f * (((b - r) / delta) + 2.0f);
        else
            h = 60.0f * (((r - g) / delta) + 4.0f);
    }

    *outH = cpWrapHue(h);
    *outS = maxC > 1e-6f ? (delta / maxC) : 0.0f;
    *outV = maxC;
    *outA = a;
}

static fn cpSyncVisuals(ColorPicker *cp)
{
    if (!cp)
        return;

    f32 h = ColorPicker_hueField(cp);
    f32 s = ColorPicker_satField(cp);
    f32 v = ColorPicker_valField(cp);
    f32 a = ColorPicker_alphaField(cp);
    u32 rgba = ColorPicker_rgbaField(cp);
    u32 pureHue = cpHsvaToRgba(h, 1.0f, 1.0f, 1.0f);

    Panel *svHue = ColorPicker_svHueField(cp);
    if (svHue)
        Panel_setBackgroundGradient(svHue, Gradient_linear(0.0f, 0xFFFFFFFFu, pureHue));

    Panel *svArea = ColorPicker_svAreaField(cp);
    Panel *svCursor = ColorPicker_svCursorField(cp);
    if (svArea && svCursor) {
        f32 svW = Panel_width(svArea);
        f32 svH = Panel_height(svArea);
        f32 cx = s * svW - CPICKER_CURSOR_SIZE * 0.5f;
        f32 cy = (1.0f - v) * svH - CPICKER_CURSOR_SIZE * 0.5f;
        Panel_setLocation(svCursor, cx, cy);
        Panel_setBackground(svCursor, rgba | 0x000000FFu);
    }

    Panel *hueBar = ColorPicker_hueBarField(cp);
    Panel *hueThumb = ColorPicker_hueThumbField(cp);
    if (hueBar && hueThumb) {
        f32 barW = Panel_width(hueBar);
        f32 travel = barW - CPICKER_THUMB_W;
        if (travel < 0.0f)
            travel = 0.0f;

        Panel_setLocation(hueThumb, (h / 360.0f) * travel, 0.0f);
    }

    Panel *alphaGrad = ColorPicker_alphaGradField(cp);
    if (alphaGrad) {
        u32 rgb0 = rgba & 0xFFFFFF00u;
        u32 rgb1 = rgba | 0x000000FFu;
        Panel_setBackgroundGradient(alphaGrad, Gradient_linear(0.0f, rgb0, rgb1));
    }

    Panel *alphaBar = ColorPicker_alphaBarField(cp);
    Panel *alphaThumb = ColorPicker_alphaThumbField(cp);
    if (alphaBar && alphaThumb) {
        f32 barW = Panel_width(alphaBar);
        f32 travel = barW - CPICKER_THUMB_W;
        if (travel < 0.0f)
            travel = 0.0f;

        Panel_setLocation(alphaThumb, a * travel, 0.0f);
    }

    ColorSwatch *prev = ColorPicker_previewField(cp);
    if (prev)
        ColorSwatch_setColor(prev, rgba);

    Label *hexLbl = ColorPicker_hexLabelField(cp);
    if (hexLbl)
        Label_setText(hexLbl, ColorPicker_hexBufField(cp));

    for (u32 i = 0u; i < COLOR_PICKER_PRESET_COUNT; i++) {
        const ColorPickerPresetSlot *slot = ColorPicker_presetSlotConst(cp, i);
        ColorSwatch *sw = PresetSlot_swatch(slot);
        if (sw)
            ColorSwatch_setSelected(sw, ColorSwatch_color(sw) == rgba);
    }
}

static fn cpSyncLayout(ColorPicker *cp, f32 width, f32 height)
{
    if (!cp)
        return;

    f32 innerW = width - CPICKER_PAD * 2.0f;
    if (innerW < 80.0f)
        innerW = 80.0f;

    f32 fixedH = CPICKER_PAD * 2.0f +
                 CPICKER_BAR_HEIGHT * 2.0f +
                 CPICKER_SWATCH_SIZE * 2.0f +
                 CPICKER_GAP * 4.0f;
    f32 svH = height - fixedH;
    if (svH < 48.0f)
        svH = 48.0f;

    f32 y = CPICKER_PAD;
    Panel *svArea = ColorPicker_svAreaField(cp);
    Panel *svHue = ColorPicker_svHueField(cp);
    Panel *svVal = ColorPicker_svValField(cp);
    if (svArea) {
        Panel_setLocation(svArea, CPICKER_PAD, y);
        Panel_setSize(svArea, innerW, svH);
    }
    if (svHue)
        Panel_setSize(svHue, innerW, svH);

    if (svVal)
        Panel_setSize(svVal, innerW, svH);

    y += svH + CPICKER_GAP;
    Panel *hueBar = ColorPicker_hueBarField(cp);
    Panel *hueLeft = ColorPicker_hueLeftField(cp);
    Panel *hueRight = ColorPicker_hueRightField(cp);
    if (hueBar) {
        Panel_setLocation(hueBar, CPICKER_PAD, y);
        Panel_setSize(hueBar, innerW, CPICKER_BAR_HEIGHT);
    }
    if (hueLeft) {
        Panel_setLocation(hueLeft, 0.0f, 0.0f);
        Panel_setSize(hueLeft, innerW * 0.5f, CPICKER_BAR_HEIGHT);
    }
    if (hueRight) {
        Panel_setLocation(hueRight, innerW * 0.5f, 0.0f);
        Panel_setSize(hueRight, innerW * 0.5f, CPICKER_BAR_HEIGHT);
    }

    y += CPICKER_BAR_HEIGHT + CPICKER_GAP;
    Panel *alphaBar = ColorPicker_alphaBarField(cp);
    Panel *alphaGrad = ColorPicker_alphaGradField(cp);
    if (alphaBar) {
        Panel_setLocation(alphaBar, CPICKER_PAD, y);
        Panel_setSize(alphaBar, innerW, CPICKER_BAR_HEIGHT);
    }
    if (alphaGrad)
        Panel_setSize(alphaGrad, innerW, CPICKER_BAR_HEIGHT);

    y += CPICKER_BAR_HEIGHT + CPICKER_GAP;
    ColorSwatch *prev = ColorPicker_previewField(cp);
    Label *hexLbl = ColorPicker_hexLabelField(cp);
    if (prev)
        Panel_setLocation(ColorSwatch_panel(prev), CPICKER_PAD, y);

    if (hexLbl) {
        f32 lh = Label_height(hexLbl);
        Label_setOffset(hexLbl, CPICKER_PAD + CPICKER_SWATCH_SIZE + 10.0f,
                        y + (CPICKER_SWATCH_SIZE - lh) * 0.5f);
    }

    y += CPICKER_SWATCH_SIZE + CPICKER_GAP;
    f32 stepX = (innerW - CPICKER_SWATCH_SIZE) / (f32) (COLOR_PICKER_PRESET_COUNT - 1u);
    if (stepX < CPICKER_SWATCH_SIZE + 2.0f)
        stepX = CPICKER_SWATCH_SIZE + 2.0f;

    for (u32 i = 0u; i < COLOR_PICKER_PRESET_COUNT; i++) {
        ColorSwatch *sw = PresetSlot_swatch(ColorPicker_presetSlotConst(cp, i));
        if (sw)
            Panel_setLocation(ColorSwatch_panel(sw), CPICKER_PAD + (f32) i * stepX, y);
    }

    cpSyncVisuals(cp);
}

static fn cpApplyHSVA(ColorPicker *cp, f32 hue, f32 sat, f32 val, f32 alpha, bool fireChange)
{
    if (!cp)
        return;

    f32 h = cpWrapHue(hue);
    f32 s = cpClamp01(sat);
    f32 v = cpClamp01(val);
    f32 a = cpClamp01(alpha);
    u32 nextRgba = cpHsvaToRgba(h, s, v, a);
    u32 prevRgba = ColorPicker_rgbaField(cp);

    ColorPicker_setColorFields(cp, h, s, v, a, nextRgba);
    cpSyncVisuals(cp);

    if (fireChange && nextRgba != prevRgba) {
        ColorPickerChangeFn cb = ColorPicker_onChangeFnField(cp);
        if (cb)
            cb(cp, nextRgba, ColorPicker_onChangeUdField(cp));
    }
}

static fn cpApplySVLocal(ColorPicker *cp, f32 lx, f32 ly)
{
    Panel *svArea = ColorPicker_svAreaField(cp);
    if (!svArea)
        return;

    f32 w = Panel_width(svArea);
    f32 h = Panel_height(svArea);
    f32 s = w > 0.0f ? cpClamp01(lx / w) : 0.0f;
    f32 v = h > 0.0f ? cpClamp01(1.0f - (ly / h)) : 0.0f;
    cpApplyHSVA(cp, ColorPicker_hueField(cp), s, v, ColorPicker_alphaField(cp), true);
}

static fn cpApplyHueLocal(ColorPicker *cp, f32 lx)
{
    Panel *hueBar = ColorPicker_hueBarField(cp);
    if (!hueBar)
        return;

    f32 w = Panel_width(hueBar);
    f32 t = w > 0.0f ? cpClamp01(lx / w) : 0.0f;
    f32 h = t * 359.9f;
    cpApplyHSVA(cp, h, ColorPicker_satField(cp), ColorPicker_valField(cp),
                ColorPicker_alphaField(cp), true);
}

static fn cpApplyAlphaLocal(ColorPicker *cp, f32 lx)
{
    Panel *alphaBar = ColorPicker_alphaBarField(cp);
    if (!alphaBar)
        return;

    f32 w = Panel_width(alphaBar);
    f32 a = w > 0.0f ? cpClamp01(lx / w) : 1.0f;
    cpApplyHSVA(cp, ColorPicker_hueField(cp), ColorPicker_satField(cp),
                ColorPicker_valField(cp), a, true);
}

static fn cpRecordScreenPress(ColorPicker *cp, Panel *panel, f32 localX, f32 localY)
{
    f32 sx = 0.0f;
    f32 sy = 0.0f;
    if (Panel_projectPoint(panel, localX, localY, &sx, &sy)) {
        ColorPicker_setDragScreenPos(cp, sx, sy);
    } else {
        Rect r = Panel_resolvedRect(panel);
        ColorPicker_setDragScreenPos(cp, r.x + localX, r.y + localY);
    }
}

static fn cpOnSvPress(Panel *panel, f32 lx, f32 ly, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    cpRecordScreenPress(cp, panel, lx, ly);
    cpApplySVLocal(cp, lx, ly);
}

static fn cpOnSvDrag(Panel *panel, f32 dx, f32 dy, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    (Panel_moveBy)(panel, -dx, -dy);
    f32 nextSX = ColorPicker_dragSXField(cp) + dx;
    f32 nextSY = ColorPicker_dragSYField(cp) + dy;
    ColorPicker_setDragScreenPos(cp, nextSX, nextSY);

    f32 lx = 0.0f;
    f32 ly = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &lx, &ly))
        cpApplySVLocal(cp, lx, ly);
}

static fn cpOnHuePress(Panel *panel, f32 lx, f32 ly, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    cpRecordScreenPress(cp, panel, lx, ly);
    cpApplyHueLocal(cp, lx);
}

static fn cpOnHueDrag(Panel *panel, f32 dx, f32 dy, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    (Panel_moveBy)(panel, -dx, -dy);
    f32 nextSX = ColorPicker_dragSXField(cp) + dx;
    f32 nextSY = ColorPicker_dragSYField(cp) + dy;
    ColorPicker_setDragScreenPos(cp, nextSX, nextSY);

    f32 lx = 0.0f;
    f32 ly = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &lx, &ly))
        cpApplyHueLocal(cp, lx);
}

static fn cpOnAlphaPress(Panel *panel, f32 lx, f32 ly, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    cpRecordScreenPress(cp, panel, lx, ly);
    cpApplyAlphaLocal(cp, lx);
}

static fn cpOnAlphaDrag(Panel *panel, f32 dx, f32 dy, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || !panel)
        return;

    (Panel_moveBy)(panel, -dx, -dy);
    f32 nextSX = ColorPicker_dragSXField(cp) + dx;
    f32 nextSY = ColorPicker_dragSYField(cp) + dy;
    ColorPicker_setDragScreenPos(cp, nextSX, nextSY);

    f32 lx = 0.0f;
    f32 ly = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &lx, &ly))
        cpApplyAlphaLocal(cp, lx);
}

static fn cpOnPresetClick([[maybe_unused]] ColorSwatch *swatch, [[maybe_unused]] u32 rgba, any ud)
{
    ColorPickerPresetSlot *slot = (ColorPickerPresetSlot*) ud;
    ColorPicker *cp = PresetSlot_owner(slot);
    if (!cp)
        return;

    f32 h = 0.0f;
    f32 s = 0.0f;
    f32 v = 0.0f;
    f32 a = 1.0f;
    cpRgbaToHsva(PresetSlot_rgba(slot), &h, &s, &v, &a);
    cpApplyHSVA(cp, h, s, v, a, true);
}

static fn cpOnLayout([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    ColorPicker *cp = (ColorPicker*) ud;
    if (!cp || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    cpSyncLayout(cp, resolvedRect.width, resolvedRect.height);
}

static ColorPicker *ColorPicker_init(f32 width, f32 height)
{
    ColorPicker *cp = (ColorPicker*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ColorPicker));
    if (!cp)
        return nullptr;

    memset(cp, 0, sizeof(ColorPicker));
    f32 w = width > 0.0f ? width : CPICKER_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : CPICKER_DEFAULT_HEIGHT;
    Panel *p = ColorPicker_baseMut(cp);
    if (!ContentPanel_initBase((ContentPanel*) p, w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), cp);
        return nullptr;
    }

    Panel *svArea = Panel(100.0f, 100.0f);
    Panel *svHue = Panel(100.0f, 100.0f);
    Panel *svVal = Panel(100.0f, 100.0f);
    Panel *svCursor = Panel(CPICKER_CURSOR_SIZE, CPICKER_CURSOR_SIZE);

    Panel *hueBar = Panel(100.0f, CPICKER_BAR_HEIGHT);
    Panel *hueLeft = Panel(50.0f, CPICKER_BAR_HEIGHT);
    Panel *hueRight = Panel(50.0f, CPICKER_BAR_HEIGHT);
    Panel *hueThumb = Panel(CPICKER_THUMB_W, CPICKER_BAR_HEIGHT);

    Panel *alphaBar = Panel(100.0f, CPICKER_BAR_HEIGHT);
    Panel *alphaGrad = Panel(100.0f, CPICKER_BAR_HEIGHT);
    Panel *alphaThumb = Panel(CPICKER_THUMB_W, CPICKER_BAR_HEIGHT);

    ColorSwatch *preview = ColorSwatch(0x3B82F6FFu, CPICKER_SWATCH_SIZE);
    Label *hexLbl = Label("#3B82F6FF", ColorRGBA_pack(226u, 236u, 255u, 255u));

    if (!svArea || !svHue || !svVal || !svCursor ||
        !hueBar || !hueLeft || !hueRight || !hueThumb ||
        !alphaBar || !alphaGrad || !alphaThumb || !preview || !hexLbl) {
        Label_destroy(hexLbl);
        ColorSwatch_destroy(preview);
        Panel_destroy(alphaThumb);
        Panel_destroy(alphaGrad);
        Panel_destroy(alphaBar);
        Panel_destroy(hueThumb);
        Panel_destroy(hueRight);
        Panel_destroy(hueLeft);
        Panel_destroy(hueBar);
        Panel_destroy(svCursor);
        Panel_destroy(svVal);
        Panel_destroy(svHue);
        Panel_destroy(svArea);
        Panel_destroy(p);
        return nullptr;
    }

    Panel_setRadius(svArea, 6.0f);
    Panel_setClipsChildren(svArea, true);
    Panel_setDraggable(svArea, true);
    Panel_setBorder(svArea, ColorRGBA_pack(68u, 84u, 114u, 255u), 1.0f);
    Panel_setPointerEvents(svHue, PANEL_POINTER_NONE);
    Panel_setPointerEvents(svVal, PANEL_POINTER_NONE);
    Panel_setBackgroundGradient(svVal, Gradient_linear(90.0f, 0x00000000u, 0x000000FFu));
    Panel_setRadius(svCursor, CPICKER_CURSOR_SIZE * 0.5f);
    Panel_setBorder(svCursor, ColorRGBA_pack(255u, 255u, 255u, 255u), 2.0f);
    Panel_setPointerEvents(svCursor, PANEL_POINTER_NONE);

    Gradient hl = Gradient_linear(0.0f, 0xFF0000FFu, 0x00FFFFFFu);
    hl = Gradient_addStop(hl, 0.333f, 0xFFFF00FFu);
    hl = Gradient_addStop(hl, 0.667f, 0x00FF00FFu);
    Panel_setBackgroundGradient(hueLeft, hl);

    Gradient hr = Gradient_linear(0.0f, 0x00FFFFFFu, 0xFF0000FFu);
    hr = Gradient_addStop(hr, 0.333f, 0x0000FFFFu);
    hr = Gradient_addStop(hr, 0.667f, 0xFF00FFFFu);
    Panel_setBackgroundGradient(hueRight, hr);

    Panel_setRadius(hueBar, 6.0f);
    Panel_setClipsChildren(hueBar, true);
    Panel_setDraggable(hueBar, true);
    Panel_setBorder(hueBar, ColorRGBA_pack(68u, 84u, 114u, 255u), 1.0f);
    Panel_setPointerEvents(hueLeft, PANEL_POINTER_NONE);
    Panel_setPointerEvents(hueRight, PANEL_POINTER_NONE);
    Panel_setRadius(hueThumb, 3.0f);
    Panel_setBackground(hueThumb, ColorRGBA_pack(248u, 250u, 252u, 255u));
    Panel_setBorder(hueThumb, ColorRGBA_pack(15u, 23u, 42u, 255u), 1.0f);
    Panel_setPointerEvents(hueThumb, PANEL_POINTER_NONE);

    Panel_setRadius(alphaBar, 6.0f);
    Panel_setBackground(alphaBar, ColorRGBA_pack(72u, 82u, 102u, 255u));
    Panel_setClipsChildren(alphaBar, true);
    Panel_setDraggable(alphaBar, true);
    Panel_setBorder(alphaBar, ColorRGBA_pack(68u, 84u, 114u, 255u), 1.0f);
    Panel_setPointerEvents(alphaGrad, PANEL_POINTER_NONE);
    Panel_setRadius(alphaThumb, 3.0f);
    Panel_setBackground(alphaThumb, ColorRGBA_pack(248u, 250u, 252u, 255u));
    Panel_setBorder(alphaThumb, ColorRGBA_pack(15u, 23u, 42u, 255u), 1.0f);
    Panel_setPointerEvents(alphaThumb, PANEL_POINTER_NONE);

    Label_setFontSize(hexLbl, 13.0f);

    Panel_add(svArea, svHue);
    Panel_add(svArea, svVal);
    Panel_add(svArea, svCursor);
    Panel_add(hueBar, hueLeft);
    Panel_add(hueBar, hueRight);
    Panel_add(hueBar, hueThumb);
    Panel_add(alphaBar, alphaGrad);
    Panel_add(alphaBar, alphaThumb);

    Panel_add(p, svArea);
    Panel_add(p, hueBar);
    Panel_add(p, alphaBar);
    Panel_add(p, ColorSwatch_panel(preview));
    Panel_addLabel(p, hexLbl);

    u32 palette[COLOR_PICKER_PRESET_COUNT];
    palette[0] = 0xEF4444FFu;
    palette[1] = 0xF97316FFu;
    palette[2] = 0xEAB308FFu;
    palette[3] = 0x22C55EFFu;
    palette[4] = 0x06B6D4FFu;
    palette[5] = 0x3B82F6FFu;
    palette[6] = 0xA855F7FFu;
    palette[7] = 0xF8FAFCFFu;

    for (u32 i = 0u; i < COLOR_PICKER_PRESET_COUNT; i++) {
        ColorSwatch *sw = ColorSwatch(palette[i], CPICKER_SWATCH_SIZE);
        ColorPickerPresetSlot *slot = ColorPicker_presetSlotMut(cp, i);
        PresetSlot_initFields(slot, cp, sw, palette[i]);
        if (sw) {
            ColorSwatch_onClick(sw, cpOnPresetClick, slot);
            Panel_add(p, ColorSwatch_panel(sw));
        }
    }

    Panel_setBackground(p, ColorRGBA_pack(19u, 25u, 38u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.0f);
    Panel_setRadius(p, 10.0f);
    Panel_setClipsChildren(p, true);

    ColorPicker_setSvFields(cp, svArea, svHue, svVal, svCursor);
    ColorPicker_setHueFields(cp, hueBar, hueLeft, hueRight, hueThumb);
    ColorPicker_setAlphaFields(cp, alphaBar, alphaGrad, alphaThumb);
    ColorPicker_setReadoutFields(cp, preview, hexLbl);

    Panel_onPress(svArea, cpOnSvPress, cp);
    Panel_onDrag(svArea, cpOnSvDrag, cp);
    Panel_onPress(hueBar, cpOnHuePress, cp);
    Panel_onDrag(hueBar, cpOnHueDrag, cp);
    Panel_onPress(alphaBar, cpOnAlphaPress, cp);
    Panel_onDrag(alphaBar, cpOnAlphaDrag, cp);
    Panel_setOnLayout(p, cpOnLayout, cp);

    ColorPicker_setRGBA(cp, 0x3B82F6FFu);
    cpSyncLayout(cp, w, h);
    return cp;
}

;;CONSTRUCTOR
ColorPicker *ColorPicker_0()
{
    return ColorPicker_init(CPICKER_DEFAULT_WIDTH, CPICKER_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
ColorPicker *ColorPicker_2(f32 width, f32 height)
{
    return ColorPicker_init(width, height);
}

;;DECONSTRUCT
fn ColorPicker_destroy(ColorPicker *cp)
{
    if (!cp)
        return;

    Panel *p = ColorPicker_panel(cp);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

;;GETTER
Panel *ColorPicker_panel(const ColorPicker *cp)
{
    if (!cp)
        return nullptr;

    return (Panel*) &(*cp).base;
}

fn ColorPicker_setRGBA(ColorPicker *cp, u32 rgba)
{
    if (!cp)
        return;

    f32 h = 0.0f;
    f32 s = 0.0f;
    f32 v = 0.0f;
    f32 a = 1.0f;
    cpRgbaToHsva(rgba, &h, &s, &v, &a);
    ColorPicker_setColorFields(cp, h, s, v, a, rgba);
    cpSyncVisuals(cp);
}

u32 ColorPicker_rgba(const ColorPicker *cp)
{
    return ColorPicker_rgbaField(cp);
}

fn ColorPicker_setHSVA(ColorPicker *cp, f32 hue, f32 sat, f32 val, f32 alpha)
{
    cpApplyHSVA(cp, hue, sat, val, alpha, false);
}

f32 ColorPicker_hue(const ColorPicker *cp)
{
    return ColorPicker_hueField(cp);
}

f32 ColorPicker_saturation(const ColorPicker *cp)
{
    return ColorPicker_satField(cp);
}

f32 ColorPicker_value(const ColorPicker *cp)
{
    return ColorPicker_valField(cp);
}

f32 ColorPicker_alpha(const ColorPicker *cp)
{
    return ColorPicker_alphaField(cp);
}

string ColorPicker_hex(const ColorPicker *cp)
{
    return ColorPicker_hexBufField(cp);
}

ColorSwatch *ColorPicker_preview(const ColorPicker *cp)
{
    return ColorPicker_previewField(cp);
}

ColorSwatch *ColorPicker_preset(const ColorPicker *cp, u32 index)
{
    if (!cp || index >= COLOR_PICKER_PRESET_COUNT)
        return nullptr;

    return PresetSlot_swatch(ColorPicker_presetSlotConst(cp, index));
}

fn ColorPicker_onChange(ColorPicker *cp, ColorPickerChangeFn callback, any userdata)
{
    ColorPicker_setOnChangeFields(cp, callback, userdata);
}
