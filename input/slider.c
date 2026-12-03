/** darling/input/slider.c -- interactive Slider inheriting ProgressBar. */

#include "vex.h"
#include "re/type/re_type.h"
#include "re/reactive/reactive.h"
#include "input/slider_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SLIDER_DEFAULT_WIDTH   220.0f
#define SLIDER_DEFAULT_HEIGHT  20.0f
#define SLIDER_HANDLE_SIZE     18.0f
#define SLIDER_SCROLL_FRACTION 0.05f

_Static_assert(offsetof(SliderData, base) == 0, "Slider must inherit ProgressBar at offset 0");

;;INHERITS(ProgressBar)
;;DEFINITION
/**
 * Interactive range-selection Slider widget inheriting ProgressBar at offset 0.
 * Supports thumbless iPhone Control Center style by default (handle hidden)
 * or a customizable modular handle Panel, with axis-aware pointer press,
 * unprojected drag, and scroll wheel adjustment.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Slider (input/slider.c)
 * ============================================================================
 * Range-selection widget extending ProgressBar with min/max/step, optional
 * custom handle Panel, and transform-aware pointer/scroll interaction.
 *
 * --CONSTANTS----------------------------
 * private  SLIDER_DEFAULT_WIDTH   default slider width (220.0)
 * private  SLIDER_DEFAULT_HEIGHT  default slider height (20.0)
 * private  SLIDER_HANDLE_SIZE     default square handle dimension (18.0)
 * private  SLIDER_SCROLL_FRACTION default scroll step fraction (0.05)
 *
 * --FIELDS-------------------------------
 * public   ProgressBar base       embedded ProgressBar at offset 0
 * private  Panel handle          owns handle child Panel, 1:1
 * private  f32 minVal             minimum range value
 * private  f32 maxVal             maximum range value
 * private  f32 step               snap step (0.0 = continuous)
 * private  f32 currentVal         current clamped/snapped value
 * private  bool showHandle        handle visibility toggle
 * private  bool dragging          active pointer drag state
 * private  f32 dragScreenX        last pointer screen X during drag
 * private  f32 dragScreenY        last pointer screen Y during drag
 * private  SliderChangeFn onChangeCb  value change callback
 * private  any onChangeUd         callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Slider(...)            0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Slider_destroy         destroys detached Slider public   Slider_onResolveLayout delegates to ProgressBar and positions handle
 *
 * --GETTERS------------------------------
 * public   Slider_progressBar     returns base ProgressBar pointer
 * public   Slider_panel           returns base Panel pointer
 * public   Slider_value           returns current value
 * public   Slider_min             returns minimum range value
 * public   Slider_max             returns maximum range value
 * public   Slider_step            returns step increment
 * public   Slider_showsHandle     returns handle visibility state
 * public   Slider_handle          returns owned handle Panel * --SETTERS------------------------------
 * public   Slider_setRange        sets min/max range with sanitization
 * public   Slider_setStep         sets snap step with sanitization
 * public   Slider_setValue        clamps, snaps, and updates progress fill
 * public   Slider_setOrientation  sets horizontal/vertical orientation
 * public   Slider_setShowHandle   toggles handle visibility and clipping
 * public   Slider_setHandle       swaps in a custom handle Panel public   Slider_onChange        binds value change callback
 * ============================================================================
 */

;;GETTER
static ProgressBar Slider_baseMut(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return ProgressBar_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static Panel Slider_handleField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).handle;
}

;;SETTER
static fn Slider_setHandleField(Slider s, Panel handle)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).handle = handle;
}

;;GETTER
static f32 Slider_minField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).minVal;
}

;;GETTER
static f32 Slider_maxField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 1.0f;

    return (*d).maxVal;
}

;;SETTER
static fn Slider_setRangeFields(Slider s, f32 minVal, f32 maxVal)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).minVal = minVal;
    (*d).maxVal = maxVal;
}

;;GETTER
static f32 Slider_stepField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).step;
}

;;SETTER
static fn Slider_setStepField(Slider s, f32 step)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).step = step;
}

;;GETTER
static f32 Slider_valueField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).currentVal;
}

;;SETTER
static fn Slider_setValueField(Slider s, f32 val)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).currentVal = val;
}

;;GETTER
static bool Slider_showHandleField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).showHandle;
}

;;SETTER
static fn Slider_setShowHandleField(Slider s, bool show)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).showHandle = show;
}

;;GETTER
static bool Slider_draggingField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dragging;
}

;;SETTER
static fn Slider_setDraggingField(Slider s, bool dragging)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragging = dragging;
}

;;GETTER
static f32 Slider_dragScreenXField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenX;
}

;;GETTER
static f32 Slider_dragScreenYField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenY;
}

;;SETTER
static fn Slider_setDragScreenPos(Slider s, f32 sx, f32 sy)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragScreenX = sx;
    (*d).dragScreenY = sy;
}

;;GETTER
static SliderChangeFn Slider_onChangeFnField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any Slider_onChangeUdField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn Slider_setOnChangeFields(Slider s, SliderChangeFn cb, any ud)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

;;GETTER
static rf32 *Slider_boundField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).boundValue;
}

;;GETTER
static u64 Slider_boundVerField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).boundVersion;
}

;;GETTER
static bool Slider_ownsBoundField(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).ownsBound;
}

;;SETTER
static fn Slider_setBoundFields(Slider s, rf32 *target, u64 ver, bool owns)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).boundValue = target;
    (*d).boundVersion = ver;
    (*d).ownsBound = owns;
}

;;SETTER
static fn Slider_setBoundVerField(Slider s, u64 ver)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).boundVersion = ver;
}

static bool sliderBoundAlive(const rf32 *r)
{
    if (!r || Memory_isFreed((any) r))
        return false;

    const RCell *cell = (const RCell*) r;
    return (RCell_flags(cell) & REACTIVE_FLAG_FREED) == 0u;
}

static fn sliderReleaseBound(Slider s)
{
    if (!s.pointer)
        return;

    rf32 *prev = Slider_boundField(s);
    bool owns = Slider_ownsBoundField(s);
    Slider_setBoundFields(s, nullptr, 0u, false);
    if (owns && prev && sliderBoundAlive(prev))
        rfree(prev);
}

/**
 * Positions the handle Panel along the active track axis from normalized value.
 * @param s      target Slider @param width  track width in Frame units
 * @param height track height in Frame units
 */
static fn sliderSyncHandle(Slider s, f32 width, f32 height)
{
    Panel handle = Slider_handleField(s);
    if (!handle.pointer)
        return;

    f32 w = width > 0.0f ? width : 0.0f;
    f32 h = height > 0.0f ? height : 0.0f;
    f32 hw = (Panel_width)(handle);
    f32 hh = (Panel_height)(handle);
    f32 norm = ProgressBar_value(Slider_progressBar(s));
    ProgressOrientation orient = ProgressBar_orientation(Slider_progressBar(s));

    if (orient == PROGRESS_VERTICAL) {
        f32 travel = h - hh;
        if (travel < 0.0f)
            travel = 0.0f;

        f32 hx = (w - hw) * 0.5f;
        f32 hy = (1.0f - norm) * travel;
        (Panel_setLocation)(handle, hx, hy);
        return;
    }

    f32 travel = w - hw;
    if (travel < 0.0f)
        travel = 0.0f;

    f32 hx = norm * travel;
    f32 hy = (h - hh) * 0.5f;
    (Panel_setLocation)(handle, hx, hy);
}

/**
 * Syncs handle position using current Panel resolved or logical dimensions.
 * @param s target Slider
 */
static fn sliderSyncHandleCurrent(Slider s)
{
    Panel p = Slider_panel(s);
    if (!p.pointer)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    sliderSyncHandle(s, w, h);
}

/**
 * Sanitizes, clamps, and snaps a raw value to [minVal, maxVal] and step.
 * @param s   target Slider @param val raw candidate value
 * @return clamped and stepped value
 */
static f32 sliderClampAndSnap(Slider s, f32 val)
{
    f32 minV = Slider_minField(s);
    f32 maxV = Slider_maxField(s);
    f32 step = Slider_stepField(s);

    f32 v = isfinite(val) ? val : minV;
    if (v < minV)
        v = minV;

    if (v > maxV)
        v = maxV;

    if (step > 0.0f) {
        f32 steps = roundf((v - minV) / step);
        v = minV + steps * step;
        if (v < minV)
            v = minV;

        if (v > maxV)
            v = maxV;
    }

    return v;
}

/**
 * Applies a new value and fires onChange if the snapped value changed.
 * @param s          target Slider @param val        candidate value
 * @param fireChange true to invoke onChange callback when value changes
 */
static fn sliderApplyValue(Slider s, f32 val, bool fireChange)
{
    if (!s.pointer)
        return;

    f32 prev = Slider_valueField(s);
    f32 next = sliderClampAndSnap(s, val);
    f32 minV = Slider_minField(s);
    f32 maxV = Slider_maxField(s);
    f32 span = maxV - minV;
    f32 norm = span > 0.0f ? (next - minV) / span : 0.0f;

    Slider_setValueField(s, next);
    ProgressBar_setValue(Slider_baseMut(s), norm);
    sliderSyncHandleCurrent(s);

    rf32 *bound = Slider_boundField(s);
    if (bound) {
        if (!sliderBoundAlive(bound)) {
            Slider_setBoundFields(s, nullptr, 0u, false);
        } else {
            rset(bound, next);
            Slider_setBoundVerField(s, RCell_version((const RCell*) bound));
        }
    }

    if (fireChange && fabsf(next - prev) > 1e-6f) {
        SliderChangeFn cb = Slider_onChangeFnField(s);
        if (cb)
            cb(s, next, Slider_onChangeUdField(s));
    }
}

/**
 * Converts a local-space coordinate into a slider value along the active axis.
 * @param s      target Slider @param localX local X coordinate inside track
 * @param localY local Y coordinate inside track
 */
static fn sliderSetFromLocalPoint(Slider s, f32 localX, f32 localY)
{
    Panel p = Slider_panel(s);
    if (!p.pointer)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    ProgressOrientation orient = ProgressBar_orientation(Slider_progressBar(s));

    f32 t = 0.0f;
    if (orient == PROGRESS_VERTICAL) {
        if (h > 0.0f)
            t = 1.0f - (localY / h);
    } else {
        if (w > 0.0f)
            t = localX / w;
    }

    if (!isfinite(t))
        t = 0.0f;

    if (t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    f32 minV = Slider_minField(s);
    f32 maxV = Slider_maxField(s);
    sliderApplyValue(s, minV + t * (maxV - minV), true);
}

static fn sliderOnPress(Panel panel, f32 localX, f32 localY, any userdata)
{
    Slider s = Slider_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SliderData*) userdata;
    if (!s.pointer)
        return;

    f32 sx = 0.0f;
    f32 sy = 0.0f;
    if (Panel_projectPoint(panel, localX, localY, &sx, &sy)) {
        Slider_setDragScreenPos(s, sx, sy);
    } else {
        Rect r = (Panel_resolvedRect)(panel);
        Slider_setDragScreenPos(s, r.x + localX, r.y + localY);
    }

    Slider_setDraggingField(s, true);
    sliderSetFromLocalPoint(s, localX, localY);
}

static fn sliderOnDrag(Panel panel, f32 dx, f32 dy, any userdata)
{
    Slider s = Slider_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SliderData*) userdata;
    if (!s.pointer)
        return;

    (Panel_moveBy)(panel, -dx, -dy);

    if (!Slider_draggingField(s)) {
        f32 norm = ProgressBar_value(Slider_progressBar(s));
        f32 w = (Panel_width)(panel);
        f32 h = (Panel_height)(panel);
        f32 lx = ProgressBar_orientation(Slider_progressBar(s)) == PROGRESS_VERTICAL
            ? (w * 0.5f) : (norm * w);
        f32 ly = ProgressBar_orientation(Slider_progressBar(s)) == PROGRESS_VERTICAL
            ? ((1.0f - norm) * h) : (h * 0.5f);
        f32 sx = 0.0f;
        f32 sy = 0.0f;
        if (Panel_projectPoint(panel, lx, ly, &sx, &sy))
            Slider_setDragScreenPos(s, sx, sy);
        else
            Slider_setDragScreenPos(s, lx, ly);

        Slider_setDraggingField(s, true);
    }

    f32 nextSX = Slider_dragScreenXField(s) + dx;
    f32 nextSY = Slider_dragScreenYField(s) + dy;
    Slider_setDragScreenPos(s, nextSX, nextSY);

    f32 localX = 0.0f;
    f32 localY = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &localX, &localY))
        sliderSetFromLocalPoint(s, localX, localY);
}

static fn sliderOnRelease([[maybe_unused]] Panel panel,
                          [[maybe_unused]] f32 localX,
                          [[maybe_unused]] f32 localY,
                          any userdata)
{
    Slider s = Slider_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SliderData*) userdata;
    if (!s.pointer)
        return;

    Slider_setDraggingField(s, false);
}

static bool sliderOnScroll([[maybe_unused]] Panel panel, f32 dx, f32 dy, any userdata)
{
    Slider s = Slider_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SliderData*) userdata;
    if (!s.pointer)
        return false;

    ProgressOrientation orient = ProgressBar_orientation(Slider_progressBar(s));
    f32 delta = orient == PROGRESS_VERTICAL ? -dy : (dx != 0.0f ? dx : -dy);
    if (delta == 0.0f || !isfinite(delta))
        return false;

    f32 span = Slider_maxField(s) - Slider_minField(s);
    f32 step = Slider_stepField(s);
    f32 unit = step > 0.0f ? step : (span * SLIDER_SCROLL_FRACTION);
    f32 dir = delta > 0.0f ? 1.0f : -1.0f;
    sliderApplyValue(s, Slider_valueField(s) + dir * unit, true);
    return true;
}

static fn sliderLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any userdata)
{
    Slider _h = Slider_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (SliderData*) userdata;
    Slider_onResolveLayout(_h, resolvedRect);
}

static Slider Slider_init(f32 width, f32 height)
{
    SliderData *d = (SliderData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SliderData));
    if (!d)
        return Slider_zero();

    memset(d, 0, sizeof(SliderData));
    Slider s = Slider_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = d;
    Panel p = Slider_panel(s);

    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = s.pointer;
    handler.kind = PANEL_KIND_SLIDER;

    if (!ProgressBar_initInPlace(Slider_baseMut(s), width, height, handler)) {
        MemoryArena_free(Darling_arena(), s.pointer);
        return Slider_zero();
    }

    Panel handle = Panel(SLIDER_HANDLE_SIZE, SLIDER_HANDLE_SIZE);
    if (!handle.pointer) {
        Panel_destroy(&p);
        return Slider_zero();
    }

    (Panel_setBackground)(handle, ColorRGBA_pack(245u, 248u, 255u, 255u));
    (Panel_setBorder)(handle, ColorRGBA_pack(90u, 118u, 168u, 255u), 1.5f);
    (Panel_setRadius)(handle, 4.0f);
    (Panel_setPointerEvents)(handle, PANEL_POINTER_NONE);
    (Panel_setVisible)(handle, false);

    if (!(Panel_add)(p, handle)) {
        Panel_destroy(&handle);
        Panel_destroy(&p);
        return Slider_zero();
    }

    Slider_setHandleField(s, handle);
    Slider_setRangeFields(s, 0.0f, 1.0f);
    Slider_setStepField(s, 0.0f);
    Slider_setValueField(s, 0.0f);
    Slider_setShowHandleField(s, false);

    (Panel_setDraggable)(p, true);
    (Panel_onPress)(p, sliderOnPress, s.pointer);
    (Panel_onDrag)(p, sliderOnDrag, s.pointer);
    (Panel_onRelease)(p, sliderOnRelease, s.pointer);
    (Panel_onScroll)(p, sliderOnScroll, s.pointer);
    (Panel_setOnLayout)(p, sliderLayoutHook, s.pointer);

    sliderSyncHandle(s, width, height);
    return s;
}

;;CONSTRUCTOR
Slider Slider_0()
{
    return Slider_init(SLIDER_DEFAULT_WIDTH, SLIDER_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
Slider Slider_2(f32 width, f32 height)
{
    return Slider_init(width, height);
}

;;DECONSTRUCT
fn Slider_destroy(Slider *s)
{
    if (!s)
        return;

    sliderReleaseBound(*s);
    Panel p = Slider_panel(*s);
    if (!(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
ProgressBar Slider_progressBar(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return ProgressBar_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
Panel Slider_panel(Slider s)
{
    SliderData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return ProgressBar_panel(out);
}

fn Slider_setRange(Slider s, f32 minVal, f32 maxVal)
{
    if (!s.pointer)
        return;

    f32 lo = isfinite(minVal) ? minVal : 0.0f;
    f32 hi = isfinite(maxVal) ? maxVal : (lo + 1.0f);
    if (lo >= hi)
        hi = lo + 1.0f;

    Slider_setRangeFields(s, lo, hi);
    sliderApplyValue(s, Slider_valueField(s), false);
}

fn Slider_setStep(Slider s, f32 step)
{
    if (!s.pointer)
        return;

    f32 st = (isfinite(step) && step > 0.0f) ? step : 0.0f;
    Slider_setStepField(s, st);
    sliderApplyValue(s, Slider_valueField(s), false);
}

fn Slider_setValue(Slider s, f32 val)
{
    sliderApplyValue(s, val, false);
}

f32 Slider_value(Slider s)
{
    return Slider_valueField(s);
}

rf32 *Slider_reactive(Slider s)
{
    if (!s.pointer)
        return nullptr;

    rf32 *bound = Slider_boundField(s);
    if (bound && sliderBoundAlive(bound))
        return bound;

    rf32 *created = rf32_in(Darling_arena(), Slider_valueField(s));
    if (!created)
        return nullptr;

    Slider_setBoundFields(s, created, RCell_version((const RCell*) created), true);
    return created;
}

fn Slider_bind(Slider s, rf32 *target)
{
    if (!s.pointer)
        return;

    if (Slider_boundField(s) == target)
        return;

    sliderReleaseBound(s);
    if (!target || !sliderBoundAlive(target))
        return;

    Slider_setBoundFields(s, target, RCell_version((const RCell*) target), false);
    f32 v = rget(target);
    f32 next = sliderClampAndSnap(s, v);
    f32 minV = Slider_minField(s);
    f32 maxV = Slider_maxField(s);
    f32 span = maxV - minV;
    f32 norm = span > 0.0f ? (next - minV) / span : 0.0f;
    Slider_setValueField(s, next);
    ProgressBar_setValue(Slider_baseMut(s), norm);
    sliderSyncHandleCurrent(s);
}

bool Slider_syncReactive(Slider s)
{
    if (!s.pointer)
        return false;

    rf32 *bound = Slider_boundField(s);
    if (!bound)
        return false;

    if (!sliderBoundAlive(bound)) {
        Slider_setBoundFields(s, nullptr, 0u, false);
        return false;
    }

    u64 ver = RCell_version((const RCell*) bound);
    if (ver == Slider_boundVerField(s))
        return false;

    Slider_setBoundVerField(s, ver);
    f32 v = rget(bound);
    f32 next = sliderClampAndSnap(s, v);
    f32 minV = Slider_minField(s);
    f32 maxV = Slider_maxField(s);
    f32 span = maxV - minV;
    f32 norm = span > 0.0f ? (next - minV) / span : 0.0f;
    Slider_setValueField(s, next);
    ProgressBar_setValue(Slider_baseMut(s), norm);
    sliderSyncHandleCurrent(s);
    return true;
}

f32 Slider_min(Slider s)
{
    return Slider_minField(s);
}

f32 Slider_max(Slider s)
{
    return Slider_maxField(s);
}

f32 Slider_step(Slider s)
{
    return Slider_stepField(s);
}

fn Slider_setOrientation(Slider s, ProgressOrientation orient)
{
    if (!s.pointer)
        return;

    ProgressBar_setOrientation(Slider_baseMut(s), orient);
    sliderSyncHandleCurrent(s);
}

fn Slider_setShowHandle(Slider s, bool show)
{
    if (!s.pointer)
        return;

    Slider_setShowHandleField(s, show);
    Panel handle = Slider_handleField(s);
    if (handle.pointer)
        (Panel_setVisible)(handle, show);

    (Panel_setClipsChildren)(Slider_panel(s), !show);
    sliderSyncHandleCurrent(s);
}

bool Slider_showsHandle(Slider s)
{
    return Slider_showHandleField(s);
}

Panel Slider_handle(Slider s)
{
    return Slider_handleField(s);
}

fn Slider_setHandle(Slider s, Panel customHandle)
{
    if (!s.pointer || !customHandle.pointer)
        return;

    Panel oldHandle = Slider_handleField(s);
    if (oldHandle.pointer == customHandle.pointer)
        return;

    Panel p = Slider_panel(s);
    if (oldHandle.pointer) {
        (Panel_remove)(p, oldHandle);
        Panel_destroy(&oldHandle);
    }

    (Panel_setPointerEvents)(customHandle, PANEL_POINTER_NONE);
    (Panel_setVisible)(customHandle, Slider_showHandleField(s));
    if (!(Panel_add)(p, customHandle)) {
        Slider_setHandleField(s, Panel_zero());
        return;
    }

    Slider_setHandleField(s, customHandle);
    sliderSyncHandleCurrent(s);
}

fn Slider_onChange(Slider s, SliderChangeFn cb, any userdata)
{
    Slider_setOnChangeFields(s, cb, userdata);
}

fn Slider_onResolveLayout(Slider s, Rect resolvedRect)
{
    if (!s.pointer)
        return;

    ProgressBar_onResolveLayout(Slider_baseMut(s), resolvedRect);
    sliderSyncHandle(s, resolvedRect.width, resolvedRect.height);
}
