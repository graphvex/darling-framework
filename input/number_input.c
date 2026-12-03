/** darling/input/number_input.c -- numeric stepper NumberInput inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "input/number_input_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"
#include "vexspoke/input/key.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define NI_DEFAULT_W      180.0f
#define NI_DEFAULT_H      36.0f
#define NI_MIN_W          84.0f
#define NI_MIN_H          24.0f
#define NI_MAX_DECIMALS   6u
#define NI_DEFAULT_MIN    0.0f
#define NI_DEFAULT_MAX    100.0f
#define NI_DEFAULT_STEP   1.0f

_Static_assert(offsetof(NumberInputData, base) == 0, "NumberInput must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: NumberInput ============================================================================
 * Numeric stepper widget inheriting Panel at offset 0 with decrement ('-')
 * and increment ('+') Buttons, a centered formatted numeric readout Label,
 * keyboard arrow / wheel stepping, and NaN/Inf/min>max poison sanitization.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: NumberInput (input/number_input.c)
 * ============================================================================
 * Bounded numeric stepper control inheriting Panel at offset 0.
 *
 * --CONSTANTS----------------------------
 * private  NI_DEFAULT_W           default widget width (180.0)
 * private  NI_DEFAULT_H           default widget height (36.0)
 * private  NI_MAX_DECIMALS        maximum display decimal places (6)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded host Panel at offset 0
 * private  Button decBtn         owns '-' Button, 1:1
 * private  Button incBtn         owns '+' Button, 1:1
 * private  Label valueLabel      owns centered value Label, 1:1
 * private  f32 minVal             minimum finite bound
 * private  f32 maxVal             maximum finite bound (>= minVal)
 * private  f32 step               positive finite step
 * private  f32 currentVal         clamped finite value
 * private  u32 decimals           display decimals (0..6)
 *
 * --CONSTRUCTORS-------------------------
 * public   NumberInput(...)       0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   NumberInput_destroy    destroys detached NumberInput * --GETTERS------------------------------
 * public   NumberInput_panel      returns base Panel pointer
 * public   NumberInput_value      returns current finite value
 * public   NumberInput_min        returns minimum bound
 * public   NumberInput_max        returns maximum bound
 * public   NumberInput_step       returns step increment
 * public   NumberInput_precision  returns decimal precision
 *
 * --SETTERS------------------------------
 * public   NumberInput_setRange   sets sanitized [minVal, maxVal]
 * public   NumberInput_setStep    sets sanitized positive step
 * public   NumberInput_setPrecision  sets decimal display precision (0..6)
 * public   NumberInput_setValue   clamps/sanitizes value and updates label
 * public   NumberInput_onChange   binds value change callback
 * ============================================================================
 */

;;GETTER
static Panel niBaseMut(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ni.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel niBaseConst(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ni.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Button niDecBtnField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).decBtn;
}

;;GETTER
static Button niIncBtnField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).incBtn;
}

;;SETTER
static fn niSetButtons(NumberInput ni, Button decBtn, Button incBtn)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return;

    (*d).decBtn = decBtn;
    (*d).incBtn = incBtn;
}

;;GETTER
static Label niValueLabelField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).valueLabel;
}

;;SETTER
static fn niSetValueLabelField(NumberInput ni, Label lbl)
{
    NumberInputData *d = ni.pointer;
    if (d && d != FREED)
        (*d).valueLabel = lbl;
}

;;GETTER
static f32 niMinField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return NI_DEFAULT_MIN;

    return (*d).minVal;
}

;;GETTER
static f32 niMaxField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return NI_DEFAULT_MAX;

    return (*d).maxVal;
}

;;SETTER
static fn niSetRangeFields(NumberInput ni, f32 lo, f32 hi)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return;

    (*d).minVal = lo;
    (*d).maxVal = hi;
}

;;GETTER
static f32 niStepField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return NI_DEFAULT_STEP;

    return (*d).step;
}

;;SETTER
static fn niSetStepField(NumberInput ni, f32 st)
{
    NumberInputData *d = ni.pointer;
    if (d && d != FREED)
        (*d).step = st;
}

;;GETTER
static f32 niValueField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).currentVal;
}

;;SETTER
static fn niSetValueField(NumberInput ni, f32 v)
{
    NumberInputData *d = ni.pointer;
    if (d && d != FREED)
        (*d).currentVal = v;
}

;;GETTER
static u32 niDecimalsField(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).decimals;
}

;;SETTER
static fn niSetDecimalsField(NumberInput ni, u32 d)
{
    NumberInputData *_d = ni.pointer;
    if (_d && _d != FREED)
        (*_d).decimals = d;
}

;;GETTER
static utf8 *niDisplayBufMut(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).displayBuf;
}

;;GETTER
static NumberInputChangeFn niOnChangeFn(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any niOnChangeUd(NumberInput ni)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn niSetOnChangeFields(NumberInput ni, NumberInputChangeFn cb, any ud)
{
    NumberInputData *d = ni.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

static f32 niClampValue(NumberInput ni, f32 raw)
{
    f32 lo = niMinField(ni);
    f32 hi = niMaxField(ni);
    f32 v = isfinite(raw) ? raw : lo;
    if (v < lo)
        v = lo;

    if (v > hi)
        v = hi;

    if (v == 0.0f)
        v = 0.0f;

    return v;
}

static fn niSyncLayout(NumberInput ni, f32 width, f32 height)
{
    if (!ni.pointer)
        return;

    f32 w = width > 0.0f ? width : NI_DEFAULT_W;
    f32 h = height > 0.0f ? height : NI_DEFAULT_H;
    f32 btnW = h - 8.0f;
    if (btnW < 22.0f)
        btnW = 22.0f;

    if (btnW > 36.0f)
        btnW = 36.0f;

    if (btnW * 2.0f + 16.0f > w)
        btnW = (w - 16.0f) * 0.5f;

    if (btnW < 14.0f)
        btnW = 14.0f;

    f32 btnH = h - 8.0f;
    if (btnH < 16.0f)
        btnH = 16.0f;

    f32 by = (h - btnH) * 0.5f;
    Button dec = niDecBtnField(ni);
    Button inc = niIncBtnField(ni);
    if (dec.pointer) {
        Button_setSize(dec, btnW, btnH);
        (Panel_setLocation)(Button_panel(dec), 4.0f, by);
    }
    if (inc.pointer) {
        Button_setSize(inc, btnW, btnH);
        (Panel_setLocation)(Button_panel(inc), w - btnW - 4.0f, by);
    }

    Label lbl = niValueLabelField(ni);
    if (lbl.pointer) {
        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        Label_setOffset(lbl, (w - lw) * 0.5f, (h - lh) * 0.5f);
    }
}

static fn niSyncCurrentLayout(NumberInput ni)
{
    Panel p = niBaseMut(ni);
    if (!p.pointer)
        return;

    f32 childUis = (Panel_effectiveUiScale)(p);
    if (childUis < 0.05f)
        childUis = 1.0f;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width / childUis : (Panel_initialWidth)(p);
    f32 h = r.height > 0.0f ? r.height / childUis : (Panel_initialHeight)(p);
    niSyncLayout(ni, w, h);
}

static fn niRefreshDisplay(NumberInput ni)
{
    if (!ni.pointer)
        return;

    utf8 *buf = niDisplayBufMut(ni);
    Label lbl = niValueLabelField(ni);
    if (!buf || !lbl.pointer)
        return;

    u32 dec = niDecimalsField(ni);
    f32 v = niValueField(ni);
    f32 eps = 0.5f;
    for (u32 i = 0u; i < dec; i++)
        eps *= 0.1f;

    if (fabsf(v) < eps)
        v = 0.0f;

    snprintf(buf, NUMBER_INPUT_DISPLAY_CAP, "%.*f", (i32) dec, (d64) v);
    Label_setText(lbl, buf);
    niSyncCurrentLayout(ni);
}

static fn niApplyValue(NumberInput ni, f32 raw, bool fireChange)
{
    if (!ni.pointer)
        return;

    f32 prev = niValueField(ni);
    f32 next = niClampValue(ni, raw);
    niSetValueField(ni, next);
    niRefreshDisplay(ni);

    if (fireChange && fabsf(next - prev) > 1e-6f) {
        NumberInputChangeFn cb = niOnChangeFn(ni);
        if (cb)
            cb(ni, next, niOnChangeUd(ni));
    }
}

static fn niOnDecClick([[maybe_unused]] Button btn, any ud)
{
    NumberInput ni = NumberInput_zero();
    ni.id = TYPE_BYTE_ARRAY;
    ni.pointer = (NumberInputData*) ud;
    if (!ni.pointer)
        return;

    niApplyValue(ni, niValueField(ni) - niStepField(ni), true);
}

static fn niOnIncClick([[maybe_unused]] Button btn, any ud)
{
    NumberInput ni = NumberInput_zero();
    ni.id = TYPE_BYTE_ARRAY;
    ni.pointer = (NumberInputData*) ud;
    if (!ni.pointer)
        return;

    niApplyValue(ni, niValueField(ni) + niStepField(ni), true);
}

static bool niOnKey([[maybe_unused]] Panel panel, i32 keyCode, [[maybe_unused]] u32 modifiers,
                    [[maybe_unused]] bool isRepeat, any ud)
{
    NumberInput ni = NumberInput_zero();
    ni.id = TYPE_BYTE_ARRAY;
    ni.pointer = (NumberInputData*) ud;
    if (!ni.pointer)
        return false;

    if (keyCode == KEY_UP || keyCode == KEY_RIGHT) {
        niApplyValue(ni, niValueField(ni) + niStepField(ni), true);
        return true;
    }
    if (keyCode == KEY_DOWN || keyCode == KEY_LEFT) {
        niApplyValue(ni, niValueField(ni) - niStepField(ni), true);
        return true;
    }
    if (keyCode == KEY_HOME) {
        niApplyValue(ni, niMinField(ni), true);
        return true;
    }
    if (keyCode == KEY_END) {
        niApplyValue(ni, niMaxField(ni), true);
        return true;
    }
    return false;
}

static bool niOnScroll([[maybe_unused]] Panel panel, f32 dx, f32 dy, any ud)
{
    NumberInput ni = NumberInput_zero();
    ni.id = TYPE_BYTE_ARRAY;
    ni.pointer = (NumberInputData*) ud;
    if (!ni.pointer)
        return false;

    f32 delta = dy != 0.0f ? dy : dx;
    if (!isfinite(delta) || delta == 0.0f)
        return false;

    f32 dir = delta > 0.0f ? 1.0f : -1.0f;
    niApplyValue(ni, niValueField(ni) + dir * niStepField(ni), true);
    return true;
}

static fn niOnFocus(Panel panel, bool focused, [[maybe_unused]] any ud)
{
    if (!panel.pointer)
        return;

    u32 border = focused ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER);
    f32 bw = focused ? 1.8f : 1.5f;
    (Panel_setBorder)(panel, border, bw);
}

static fn niLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    f32 childUis = panel.pointer ? (Panel_effectiveUiScale)(panel) : 1.0f;
    if (childUis < 0.05f)
        childUis = 1.0f;

    NumberInput _h = NumberInput_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (NumberInputData*) ud;
    niSyncLayout(_h, resolvedRect.width / childUis, resolvedRect.height / childUis);
}

static fn niCleanupHook([[maybe_unused]] Panel panel, [[maybe_unused]] any ud)
{
}

static NumberInput NumberInput_init(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : NI_DEFAULT_W;
    f32 h = (isfinite(height) && height > 0.0f) ? height : NI_DEFAULT_H;
    if (w < NI_MIN_W)
        w = NI_MIN_W;

    if (h < NI_MIN_H)
        h = NI_MIN_H;

    NumberInputData *d = (NumberInputData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(NumberInputData));
    if (!d)
        return NumberInput_zero();

    memset(d, 0, sizeof(NumberInputData));
    NumberInput ni = NumberInput_zero();
    ni.id = TYPE_BYTE_ARRAY;
    ni.pointer = d;
    Panel p = niBaseMut(ni);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = ni.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, handler)) {
        MemoryArena_free(Darling_arena(), ni.pointer);
        return NumberInput_zero();
    }

    (Panel_setOnCleanup)(p, niCleanupHook, ni.pointer);

    Button dec = Button("-", 28.0f, 28.0f);
    Button inc = Button("+", 28.0f, 28.0f);
    Label valLbl = Label("0", Theme_color(THEME_COLOR_TEXT));
    if (!dec.pointer || !inc.pointer || !valLbl.pointer) {
        Button_destroy(&dec);
        Button_destroy(&inc);
        Label_destroy(&valLbl);
        Panel_destroy(&p);
        return NumberInput_zero();
    }
    if (!(Panel_addLabel)(p, valLbl)) {
        Button_destroy(&dec);
        Button_destroy(&inc);
        Label_destroy(&valLbl);
        Panel_destroy(&p);
        return NumberInput_zero();
    }
    if (!(Panel_add)(p, Button_panel(dec))) {
        Button_destroy(&dec);
        Button_destroy(&inc);
        Panel_destroy(&p);
        return NumberInput_zero();
    }
    if (!(Panel_add)(p, Button_panel(inc))) {
        Button_destroy(&inc);
        Panel_destroy(&p);
        return NumberInput_zero();
    }

    Button_setFont(dec, "Menlo", 15.0f, true);
    Button_setFont(inc, "Menlo", 15.0f, true);
    Button_setColors(dec,
                     Theme_color(THEME_COLOR_SURFACE_ALT),
                     Theme_color(THEME_COLOR_BORDER),
                     Theme_color(THEME_COLOR_ACCENT));
    Button_setColors(inc,
                     Theme_color(THEME_COLOR_SURFACE_ALT),
                     Theme_color(THEME_COLOR_BORDER),
                     Theme_color(THEME_COLOR_ACCENT));
    Button_setBorderColors(dec, Theme_color(THEME_COLOR_BORDER), Theme_color(THEME_COLOR_ACCENT), 1.0f);
    Button_setBorderColors(inc, Theme_color(THEME_COLOR_BORDER), Theme_color(THEME_COLOR_ACCENT), 1.0f);
    Button_setTextColor(dec, Theme_color(THEME_COLOR_TEXT));
    Button_setTextColor(inc, Theme_color(THEME_COLOR_TEXT));
    (Panel_setRadius)(Button_panel(dec), 6.0f);
    (Panel_setRadius)(Button_panel(inc), 6.0f);
    Button_onClick(dec, niOnDecClick, ni.pointer);
    Button_onClick(inc, niOnIncClick, ni.pointer);

    Label_setFont(valLbl, "Menlo", 14.0f, true);
    niSetButtons(ni, dec, inc);
    niSetValueLabelField(ni, valLbl);
    niSetRangeFields(ni, NI_DEFAULT_MIN, NI_DEFAULT_MAX);
    niSetStepField(ni, NI_DEFAULT_STEP);
    niSetDecimalsField(ni, 0u);
    niSetValueField(ni, 0.0f);

    (Panel_setBackground)(p, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.5f);
    (Panel_setRadius)(p, Theme_radius(Theme_zero(), 1u));
    (Panel_setHoverStyle)(p, Theme_color(THEME_COLOR_ACCENT), 1.5f, 0.0f);
    (Panel_setFocusable)(p, true);
    (Panel_setOnKey)(p, niOnKey, ni.pointer);
    (Panel_onScroll)(p, niOnScroll, ni.pointer);
    (Panel_setOnFocus)(p, niOnFocus, ni.pointer);
    (Panel_setOnLayout)(p, niLayoutHook, ni.pointer);

    niRefreshDisplay(ni);
    return ni;
}

;;CONSTRUCTOR
NumberInput NumberInput_0()
{
    return NumberInput_init(NI_DEFAULT_W, NI_DEFAULT_H);
}

;;CONSTRUCTOR
NumberInput NumberInput_2(f32 width, f32 height)
{
    return NumberInput_init(width, height);
}

;;DECONSTRUCT
fn NumberInput_destroy(NumberInput *ni)
{
    if (!ni)
        return;

    Panel p = NumberInput_panel(*ni);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel NumberInput_panel(NumberInput ni)
{
    return (Panel ) niBaseConst(ni);
}

fn NumberInput_setRange(NumberInput ni, f32 minVal, f32 maxVal)
{
    if (!ni.pointer)
        return;

    bool minOk = isfinite(minVal);
    bool maxOk = isfinite(maxVal);
    f32 lo = 0.0f;
    f32 hi = 100.0f;
    if (minOk && maxOk) {
        lo = minVal;
        hi = maxVal;
    } else if (minOk) {
        lo = minVal;
        hi = minVal > 100.0f ? minVal : 100.0f;
    } else if (maxOk) {
        hi = maxVal;
        lo = maxVal < 0.0f ? maxVal - 100.0f : 0.0f;
    }

    if (lo > hi) {
        f32 tmp = lo;
        lo = hi;
        hi = tmp;
    }

    niSetRangeFields(ni, lo, hi);
    niApplyValue(ni, niValueField(ni), false);
}

fn NumberInput_setStep(NumberInput ni, f32 step)
{
    if (!ni.pointer)
        return;

    f32 st = (isfinite(step) && step > 0.0f) ? step : NI_DEFAULT_STEP;
    niSetStepField(ni, st);
}

fn NumberInput_setPrecision(NumberInput ni, u32 decimals)
{
    if (!ni.pointer)
        return;

    u32 d = decimals > NI_MAX_DECIMALS ? NI_MAX_DECIMALS : decimals;
    niSetDecimalsField(ni, d);
    niRefreshDisplay(ni);
}

fn NumberInput_setValue(NumberInput ni, f32 val)
{
    niApplyValue(ni, val, false);
}

f32 NumberInput_value(NumberInput ni)
{
    return niValueField(ni);
}

f32 NumberInput_min(NumberInput ni)
{
    return niMinField(ni);
}

f32 NumberInput_max(NumberInput ni)
{
    return niMaxField(ni);
}

f32 NumberInput_step(NumberInput ni)
{
    return niStepField(ni);
}

u32 NumberInput_precision(NumberInput ni)
{
    return niDecimalsField(ni);
}

fn NumberInput_onChange(NumberInput ni, NumberInputChangeFn cb, any userdata)
{
    niSetOnChangeFields(ni, cb, userdata);
}
