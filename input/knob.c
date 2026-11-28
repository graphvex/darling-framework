/** darling/input/knob.c -- rotary dial Knob inheriting Panel. */

#include "vex.h"
#include "input/knob_internal.h"
#include "nio/darling_memory.h"
#include "input/key.h"

#include <math.h>
#include <string.h>

#define KNOB_DEFAULT_SIZE     72.0f
#define KNOB_MIN_SIZE         32.0f
#define KNOB_DRAG_RANGE_PX    140.0f
#define KNOB_START_ANGLE_DEG  135.0f
#define KNOB_SWEEP_ANGLE_DEG  270.0f
#define KNOB_PI               3.1415926535f

_Static_assert(offsetof(Knob, base) == 0, "Knob must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * Rotary dial Knob widget inheriting Panel at offset 0. Renders a circular
 * ring body, a cosf/sinf positioned indicator pip sweeping 270 degrees from
 * bottom-left to bottom-right, and an inner numeric readout Label. Supports
 * vertical pointer drag, scroll wheel, and keyboard arrow adjustments.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Knob (input/knob.c)
 * ============================================================================
 * Rotary value dial over circular Panel + orbiting pip + readout Label.
 *
 * --CONSTANTS----------------------------
 * private  KNOB_DEFAULT_SIZE       default dial diameter (72.0)
 * private  KNOB_MIN_SIZE           minimum dial diameter (32.0)
 * private  KNOB_DRAG_RANGE_PX      vertical drag distance for full sweep (140.0)
 * private  KNOB_START_ANGLE_DEG    minimum value angle in degrees (135.0)
 * private  KNOB_SWEEP_ANGLE_DEG    total angular sweep in degrees (270.0)
 * private  KNOB_PI                 pi constant
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded circular ring Panel at offset 0
 * private  Panel *pip              owns orbiting indicator pip Panel, 1:1
 * private  Label *valueLabel       owns numeric readout Label, 1:1
 * private  f32 minVal              minimum range bound
 * private  f32 maxVal              maximum range bound
 * private  f32 currentVal          current clamped value
 * private  KnobChangeFn onChangeCb change callback
 * private  any onChangeUd          change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Knob(...)               0/1-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Knob_destroy            destroys detached Knob
 *
 * --GETTERS------------------------------
 * public   Knob_panel              returns base Panel pointer
 * public   Knob_pip                returns indicator pip Panel
 * public   Knob_valueLabel         returns centered readout Label
 * public   Knob_value              returns current value
 * public   Knob_min                returns minimum range bound
 * public   Knob_max                returns maximum range bound
 *
 * --SETTERS------------------------------
 * public   Knob_setRange           sets sanitized [min, max] bounds
 * public   Knob_setValue           clamps value and updates pip + readout
 * public   Knob_onChange           registers value change callback
 * ============================================================================
 */

;;GETTER
static Panel *Knob_baseMut(Knob *k)
{
    if (!k)
        return nullptr;

    return (Panel*) &(*k).base;
}

;;GETTER
static Panel *Knob_pipField(const Knob *k)
{
    if (!k)
        return nullptr;

    return (*k).pip;
}

;;SETTER
static fn Knob_setPipField(Knob *k, Panel *pip)
{
    if (!k)
        return;

    (*k).pip = pip;
}

;;GETTER
static Label *Knob_valueLabelField(const Knob *k)
{
    if (!k)
        return nullptr;

    return (*k).valueLabel;
}

;;SETTER
static fn Knob_setValueLabelField(Knob *k, Label *lbl)
{
    if (!k)
        return;

    (*k).valueLabel = lbl;
}

;;GETTER
static f32 Knob_minField(const Knob *k)
{
    if (!k)
        return 0.0f;

    return (*k).minVal;
}

;;GETTER
static f32 Knob_maxField(const Knob *k)
{
    if (!k)
        return 1.0f;

    return (*k).maxVal;
}

;;SETTER
static fn Knob_setRangeFields(Knob *k, f32 minVal, f32 maxVal)
{
    if (!k)
        return;

    (*k).minVal = minVal;
    (*k).maxVal = maxVal;
}

;;GETTER
static f32 Knob_valueField(const Knob *k)
{
    if (!k)
        return 0.0f;

    return (*k).currentVal;
}

;;SETTER
static fn Knob_setValueField(Knob *k, f32 val)
{
    if (!k)
        return;

    (*k).currentVal = val;
}

;;GETTER
static KnobChangeFn Knob_onChangeFnField(const Knob *k)
{
    if (!k)
        return nullptr;

    return (*k).onChangeCb;
}

;;GETTER
static any Knob_onChangeUdField(const Knob *k)
{
    if (!k)
        return nullptr;

    return (*k).onChangeUd;
}

;;SETTER
static fn Knob_setOnChangeFields(Knob *k, KnobChangeFn cb, any userdata)
{
    if (!k)
        return;

    (*k).onChangeCb = cb;
    (*k).onChangeUd = userdata;
}

static fn knobSyncVisuals(Knob *k, f32 width, f32 height)
{
    Panel *p = Knob_baseMut(k);
    Panel *pip = Knob_pipField(k);
    Label *lbl = Knob_valueLabelField(k);
    if (!p)
        return;

    f32 w = width > KNOB_MIN_SIZE ? width : KNOB_MIN_SIZE;
    f32 h = height > KNOB_MIN_SIZE ? height : KNOB_MIN_SIZE;
    f32 dia = w < h ? w : h;
    Panel_setRadius(p, dia * 0.5f);

    f32 minV = Knob_minField(k);
    f32 maxV = Knob_maxField(k);
    f32 val = Knob_valueField(k);
    f32 span = maxV - minV;
    f32 norm = (isfinite(span) && span > 0.0f) ? ((val - minV) / span) : 0.0f;
    if (norm < 0.0f)
        norm = 0.0f;

    if (norm > 1.0f)
        norm = 1.0f;

    if (pip) {
        f32 pipSize = dia * 0.14f;
        if (pipSize < 6.0f)
            pipSize = 6.0f;

        if (pipSize > 14.0f)
            pipSize = 14.0f;

        f32 angleDeg = KNOB_START_ANGLE_DEG + norm * KNOB_SWEEP_ANGLE_DEG;
        f32 angleRad = angleDeg * (KNOB_PI / 180.0f);
        f32 orbitR = dia * 0.34f;
        f32 px = w * 0.5f + orbitR * cosf(angleRad) - pipSize * 0.5f;
        f32 py = h * 0.5f + orbitR * sinf(angleRad) - pipSize * 0.5f;

        Panel_setSize(pip, pipSize, pipSize);
        Panel_setRadius(pip, pipSize * 0.5f);
        Panel_setOffset(pip, px, py);
    }

    if (lbl) {
        utf8 buf[32];
        memset(buf, 0, sizeof(buf));
        if (span >= 10.0f)
            snprintf(buf, sizeof(buf), "%.0f", val);
        else
            snprintf(buf, sizeof(buf), "%.2f", val);

        Label_setText(lbl, buf);
        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        Label_setOffset(lbl, (w - lw) * 0.5f, (h - lh) * 0.5f);
    }
}

static fn knobSyncCurrent(Knob *k)
{
    Panel *p = Knob_panel(k);
    if (!p)
        return;

    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    knobSyncVisuals(k, w, h);
}

static fn knobApplyValue(Knob *k, f32 val, bool fireChange)
{
    if (!k)
        return;

    f32 minV = Knob_minField(k);
    f32 maxV = Knob_maxField(k);
    f32 next = isfinite(val) ? val : minV;
    if (next < minV)
        next = minV;

    if (next > maxV)
        next = maxV;

    f32 prev = Knob_valueField(k);
    Knob_setValueField(k, next);
    knobSyncCurrent(k);

    if (fireChange && fabsf(next - prev) > 1e-6f) {
        KnobChangeFn cb = Knob_onChangeFnField(k);
        if (cb)
            cb(k, next, Knob_onChangeUdField(k));
    }
}

static fn knobOnHover(Panel *panel, bool hovered, any ud)
{
    Knob *k = (Knob*) ud;
    if (!k || !panel)
        return;

    u32 border = hovered
        ? ColorRGBA_pack(120u, 178u, 255u, 255u)
        : ColorRGBA_pack(72u, 92u, 130u, 255u);
    Panel_setBorder(panel, border, 2.0f);
}

static fn knobOnDrag(Panel *panel, f32 dx, f32 dy, any ud)
{
    Knob *k = (Knob*) ud;
    if (!k || !panel)
        return;

    (Panel_moveBy)(panel, -dx, -dy);

    if (!isfinite(dy) || dy == 0.0f)
        return;

    f32 span = Knob_maxField(k) - Knob_minField(k);
    if (span <= 0.0f)
        return;

    f32 deltaVal = (-dy / KNOB_DRAG_RANGE_PX) * span;
    knobApplyValue(k, Knob_valueField(k) + deltaVal, true);
}

static bool knobOnScroll([[maybe_unused]] Panel *panel, f32 dx, f32 dy, any ud)
{
    Knob *k = (Knob*) ud;
    if (!k)
        return false;

    f32 delta = dy != 0.0f ? -dy : dx;
    if (!isfinite(delta) || delta == 0.0f)
        return false;

    f32 span = Knob_maxField(k) - Knob_minField(k);
    if (span <= 0.0f)
        return false;

    f32 step = (delta > 0.0f ? 1.0f : -1.0f) * span * 0.05f;
    knobApplyValue(k, Knob_valueField(k) + step, true);
    return true;
}

static bool knobOnKey(Panel *panel, i32 keyCode, [[maybe_unused]] u32 modifiers,
                      [[maybe_unused]] bool isRepeat, any ud)
{
    Knob *k = (Knob*) ud;
    if (!k || !panel || !Panel_isEnabled(panel))
        return false;

    f32 span = Knob_maxField(k) - Knob_minField(k);
    if (span <= 0.0f)
        return false;

    f32 step = span * 0.05f;
    if (keyCode == KEY_UP || keyCode == KEY_RIGHT) {
        knobApplyValue(k, Knob_valueField(k) + step, true);
        return true;
    }

    if (keyCode == KEY_DOWN || keyCode == KEY_LEFT) {
        knobApplyValue(k, Knob_valueField(k) - step, true);
        return true;
    }

    return false;
}

static fn knobOnLayout([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    Knob *k = (Knob*) ud;
    if (!k || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    knobSyncVisuals(k, resolvedRect.width, resolvedRect.height);
}

static Knob *Knob_init(f32 size)
{
    Knob *k = (Knob*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Knob));
    if (!k)
        return nullptr;

    memset(k, 0, sizeof(Knob));
    f32 s = (isfinite(size) && size >= KNOB_MIN_SIZE) ? size : KNOB_DEFAULT_SIZE;
    Panel *p = Knob_baseMut(k);
    if (!ContentPanel_initBase((ContentPanel*) p, s, s, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), k);
        return nullptr;
    }

    Panel *pip = Panel(8.0f, 8.0f);
    Label *lbl = Label("0.00", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!pip || !lbl) {
        Label_destroy(lbl);
        Panel_destroy(pip);
        Panel_destroy(p);
        return nullptr;
    }

    Panel_setBackground(pip, ColorRGBA_pack(96u, 165u, 250u, 255u));
    Panel_setRadius(pip, 4.0f);
    Panel_setPointerEvents(pip, PANEL_POINTER_NONE);
    Label_setFontSize(lbl, 11.0f);

    if (!Panel_add(p, pip) || !Panel_addLabel(p, lbl)) {
        if (!Panel_parent(pip))
            Panel_destroy(pip);
        if (Panel_labelCount(p) == 0u)
            Label_destroy(lbl);
        Panel_destroy(p);
        return nullptr;
    }

    Panel_setBackground(p, ColorRGBA_pack(24u, 31u, 46u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(72u, 92u, 130u, 255u), 2.0f);
    Panel_setRadius(p, s * 0.5f);
    Panel_setFocusable(p, true);
    Panel_setDraggable(p, true);

    Knob_setPipField(k, pip);
    Knob_setValueLabelField(k, lbl);
    Knob_setRangeFields(k, 0.0f, 1.0f);
    Knob_setValueField(k, 0.0f);

    Panel_onHover(p, knobOnHover, k);
    Panel_onDrag(p, knobOnDrag, k);
    Panel_onScroll(p, knobOnScroll, k);
    Panel_setOnKey(p, knobOnKey, k);
    Panel_setOnLayout(p, knobOnLayout, k);

    knobSyncVisuals(k, s, s);
    return k;
}

;;CONSTRUCTOR
Knob *Knob_0()
{
    return Knob_init(KNOB_DEFAULT_SIZE);
}

;;CONSTRUCTOR
Knob *Knob_1(f32 size)
{
    return Knob_init(size);
}

;;DECONSTRUCT
fn Knob_destroy(Knob *knob)
{
    if (!knob)
        return;

    Panel *p = Knob_panel(knob);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

;;GETTER
Panel *Knob_panel(const Knob *knob)
{
    if (!knob)
        return nullptr;

    return (Panel*) &(*knob).base;
}

Panel *Knob_pip(const Knob *knob)
{
    return Knob_pipField(knob);
}

Label *Knob_valueLabel(const Knob *knob)
{
    return Knob_valueLabelField(knob);
}

fn Knob_setRange(Knob *knob, f32 minVal, f32 maxVal)
{
    if (!knob)
        return;

    f32 lo = isfinite(minVal) ? minVal : 0.0f;
    f32 hi = isfinite(maxVal) ? maxVal : lo;
    if (lo > hi) {
        f32 tmp = lo;
        lo = hi;
        hi = tmp;
    }

    Knob_setRangeFields(knob, lo, hi);
    knobApplyValue(knob, Knob_valueField(knob), false);
}

fn Knob_setValue(Knob *knob, f32 val)
{
    knobApplyValue(knob, val, false);
}

f32 Knob_value(const Knob *knob)
{
    return Knob_valueField(knob);
}

f32 Knob_min(const Knob *knob)
{
    return Knob_minField(knob);
}

f32 Knob_max(const Knob *knob)
{
    return Knob_maxField(knob);
}

fn Knob_onChange(Knob *knob, KnobChangeFn callback, any userdata)
{
    Knob_setOnChangeFields(knob, callback, userdata);
}
