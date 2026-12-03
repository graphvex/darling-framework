/** darling/input/range_slider.c -- dual-thumb RangeSlider inheriting ProgressBar. */

#include "vex.h"
#include "re/type/re_type.h"
#include "input/range_slider_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define RANGE_SLIDER_DEFAULT_WIDTH   240.0f
#define RANGE_SLIDER_DEFAULT_HEIGHT  20.0f
#define RANGE_SLIDER_HANDLE_SIZE     18.0f

_Static_assert(offsetof(RangeSliderData, base) == 0, "RangeSlider must inherit ProgressBar at offset 0");

;;INHERITS(ProgressBar)
;;DEFINITION
/**
 * Dual-thumb RangeSlider widget inheriting ProgressBar at offset 0. Owns
 * lowHandle and highHandle child Panels and positions ProgressBar_fill across
 * the active [low, high] interval, enforcing low <= high and guarding NaN,
 * Infinity, and degenerate/inverted range bounds.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: RangeSlider (input/range_slider.c)
 * ============================================================================
 * Two-handle interval selector extending ProgressBar with dual thumb drag.
 *
 * --CONSTANTS----------------------------
 * private  RANGE_SLIDER_DEFAULT_WIDTH   default track width (240.0)
 * private  RANGE_SLIDER_DEFAULT_HEIGHT  default track height (20.0)
 * private  RANGE_SLIDER_HANDLE_SIZE     thumb diameter (18.0)
 *
 * --FIELDS-------------------------------
 * public   ProgressBar base             embedded ProgressBar at offset 0
 * private  Panel lowHandle             owns low thumb Panel, 1:1
 * private  Panel highHandle            owns high thumb Panel, 1:1
 * private  f32 minVal                   sanitized lower bound
 * private  f32 maxVal                   sanitized upper bound
 * private  f32 lowVal                   current low value
 * private  f32 highVal                  current high value
 * private  u32 activeThumb              active drag thumb (0/1/2)
 * private  bool dragging                true while dragging
 * private  f32 dragScreenX              last drag screen X
 * private  f32 dragScreenY              last drag screen Y
 * private  RangeSliderChangeFn onChangeCb  change callback
 * private  any onChangeUd               change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   RangeSlider(...)             0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   RangeSlider_destroy          destroys detached RangeSlider public   RangeSlider_onResolveLayout  repositions range fill and handles
 *
 * --GETTERS------------------------------
 * public   RangeSlider_progressBar      returns base ProgressBar pointer
 * public   RangeSlider_panel            returns base Panel pointer
 * public   RangeSlider_lowHandle        returns low thumb Panel public   RangeSlider_highHandle       returns high thumb Panel public   RangeSlider_lowValue         returns low value
 * public   RangeSlider_highValue        returns high value
 * public   RangeSlider_min              returns minimum range bound
 * public   RangeSlider_max              returns maximum range bound
 *
 * --SETTERS------------------------------
 * public   RangeSlider_setRange         sets sanitized [min, max] bounds
 * public   RangeSlider_setValues        clamps and applies [low, high] values
 * public   RangeSlider_onChange         registers interval change callback
 * ============================================================================
 */

;;GETTER
static ProgressBar RangeSlider_baseMut(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return ProgressBar_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static Panel RangeSlider_lowHandleField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).lowHandle;
}

;;SETTER
static fn RangeSlider_setLowHandleField(RangeSlider rs, Panel h)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).lowHandle = h;
}

;;GETTER
static Panel RangeSlider_highHandleField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).highHandle;
}

;;SETTER
static fn RangeSlider_setHighHandleField(RangeSlider rs, Panel h)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).highHandle = h;
}

;;GETTER
static f32 RangeSlider_minField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).minVal;
}

;;GETTER
static f32 RangeSlider_maxField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 1.0f;

    return (*d).maxVal;
}

;;SETTER
static fn RangeSlider_setRangeFields(RangeSlider rs, f32 minVal, f32 maxVal)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).minVal = minVal;
    (*d).maxVal = maxVal;
}

;;GETTER
static f32 RangeSlider_lowField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lowVal;
}

;;GETTER
static f32 RangeSlider_highField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).highVal;
}

;;SETTER
static fn RangeSlider_setValueFields(RangeSlider rs, f32 lowVal, f32 highVal)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).lowVal = lowVal;
    (*d).highVal = highVal;
}

;;GETTER
static u32 RangeSlider_activeThumbField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).activeThumb;
}

;;SETTER
static fn RangeSlider_setActiveThumbField(RangeSlider rs, u32 thumb)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).activeThumb = thumb;
}

;;GETTER
static bool RangeSlider_draggingField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dragging;
}

;;SETTER
static fn RangeSlider_setDraggingField(RangeSlider rs, bool dragging)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragging = dragging;
}

;;GETTER
static f32 RangeSlider_dragScreenXField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenX;
}

;;GETTER
static f32 RangeSlider_dragScreenYField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenY;
}

;;SETTER
static fn RangeSlider_setDragScreenPos(RangeSlider rs, f32 sx, f32 sy)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragScreenX = sx;
    (*d).dragScreenY = sy;
}

;;GETTER
static RangeSliderChangeFn RangeSlider_onChangeFnField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any RangeSlider_onChangeUdField(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn RangeSlider_setOnChangeFields(RangeSlider rs, RangeSliderChangeFn cb, any userdata)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = userdata;
}

static fn rangeSliderNorms(RangeSlider rs, f32 *outLowNorm, f32 *outHighNorm)
{
    f32 minV = RangeSlider_minField(rs);
    f32 maxV = RangeSlider_maxField(rs);
    f32 span = maxV - minV;
    if (!isfinite(span) || span <= 0.0f) {
        *outLowNorm = 0.0f;
        *outHighNorm = 0.0f;
        return;
    }

    f32 loN = (RangeSlider_lowField(rs) - minV) / span;
    f32 hiN = (RangeSlider_highField(rs) - minV) / span;
    if (!isfinite(loN) || loN < 0.0f)
        loN = 0.0f;

    if (loN > 1.0f)
        loN = 1.0f;

    if (!isfinite(hiN) || hiN < loN)
        hiN = loN;

    if (hiN > 1.0f)
        hiN = 1.0f;

    *outLowNorm = loN;
    *outHighNorm = hiN;
}

static fn rangeSliderSyncGeometry(RangeSlider rs, f32 width, f32 height)
{
    if (!rs.pointer)
        return;

    f32 w = width > 0.0f ? width : 0.0f;
    f32 h = height > 0.0f ? height : 0.0f;
    f32 loN = 0.0f;
    f32 hiN = 0.0f;
    rangeSliderNorms(rs, &loN, &hiN);

    Panel fill = ProgressBar_fill(RangeSlider_progressBar(rs));
    if (fill.pointer) {
        f32 fx = loN * w;
        f32 fw = (hiN - loN) * w;
        if (fw < 0.0f)
            fw = 0.0f;

        (Panel_setLocation)(fill, fx, 0.0f);
        (Panel_setSize)(fill, fw, h);
    }

    Panel loH = RangeSlider_lowHandleField(rs);
    if (loH.pointer) {
        f32 hw = (Panel_width)(loH);
        f32 hh = (Panel_height)(loH);
        f32 travel = w - hw;
        if (travel < 0.0f)
            travel = 0.0f;

        (Panel_setLocation)(loH, loN * travel, (h - hh) * 0.5f);
    }

    Panel hiH = RangeSlider_highHandleField(rs);
    if (hiH.pointer) {
        f32 hw = (Panel_width)(hiH);
        f32 hh = (Panel_height)(hiH);
        f32 travel = w - hw;
        if (travel < 0.0f)
            travel = 0.0f;

        (Panel_setLocation)(hiH, hiN * travel, (h - hh) * 0.5f);
    }
}

static fn rangeSliderSyncCurrent(RangeSlider rs)
{
    Panel p = RangeSlider_panel(rs);
    if (!p.pointer)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    rangeSliderSyncGeometry(rs, w, h);
}

static fn rangeSliderApplyValues(RangeSlider rs, f32 lowVal, f32 highVal, bool fireChange)
{
    if (!rs.pointer)
        return;

    f32 minV = RangeSlider_minField(rs);
    f32 maxV = RangeSlider_maxField(rs);
    f32 lo = isfinite(lowVal) ? lowVal : minV;
    f32 hi = isfinite(highVal) ? highVal : maxV;

    if (lo < minV)
        lo = minV;

    if (lo > maxV)
        lo = maxV;

    if (hi < minV)
        hi = minV;

    if (hi > maxV)
        hi = maxV;

    if (lo > hi)
        hi = lo;

    f32 prevLo = RangeSlider_lowField(rs);
    f32 prevHi = RangeSlider_highField(rs);
    RangeSlider_setValueFields(rs, lo, hi);
    rangeSliderSyncCurrent(rs);

    if (fireChange && (fabsf(lo - prevLo) > 1e-6f || fabsf(hi - prevHi) > 1e-6f)) {
        RangeSliderChangeFn cb = RangeSlider_onChangeFnField(rs);
        if (cb)
            cb(rs, lo, hi, RangeSlider_onChangeUdField(rs));
    }
}

static f32 rangeSliderNormFromLocalX(RangeSlider rs, f32 localX)
{
    Panel p = RangeSlider_panel(rs);
    if (!p.pointer)
        return 0.0f;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 t = w > 0.0f ? (localX / w) : 0.0f;
    if (!isfinite(t) || t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    return t;
}

static fn rangeSliderApplyNormToActiveThumb(RangeSlider rs, f32 t)
{
    f32 minV = RangeSlider_minField(rs);
    f32 maxV = RangeSlider_maxField(rs);
    f32 val = minV + t * (maxV - minV);
    u32 thumb = RangeSlider_activeThumbField(rs);
    f32 lo = RangeSlider_lowField(rs);
    f32 hi = RangeSlider_highField(rs);

    if (thumb == 1u) {
        if (val > hi)
            val = hi;

        rangeSliderApplyValues(rs, val, hi, true);
    } else if (thumb == 2u) {
        if (val < lo)
            val = lo;

        rangeSliderApplyValues(rs, lo, val, true);
    }
}

static fn rangeSliderOnPress(Panel panel, f32 localX, f32 localY, any userdata)
{
    RangeSlider rs = RangeSlider_zero();
    rs.id = TYPE_BYTE_ARRAY;
    rs.pointer = (RangeSliderData*) userdata;
    if (!rs.pointer || !panel.pointer)
        return;

    f32 sx = 0.0f;
    f32 sy = 0.0f;
    if (Panel_projectPoint(panel, localX, localY, &sx, &sy)) {
        RangeSlider_setDragScreenPos(rs, sx, sy);
    } else {
        Rect r = (Panel_resolvedRect)(panel);
        RangeSlider_setDragScreenPos(rs, r.x + localX, r.y + localY);
    }

    f32 t = rangeSliderNormFromLocalX(rs, localX);
    f32 loN = 0.0f;
    f32 hiN = 0.0f;
    rangeSliderNorms(rs, &loN, &hiN);

    f32 dLo = fabsf(t - loN);
    f32 dHi = fabsf(t - hiN);
    u32 chosen = 1u;
    if (fabsf(dLo - dHi) <= 1e-4f)
        chosen = (t > hiN) ? 2u : 1u;
    else
        chosen = (dLo <= dHi) ? 1u : 2u;

    RangeSlider_setActiveThumbField(rs, chosen);
    RangeSlider_setDraggingField(rs, true);
    rangeSliderApplyNormToActiveThumb(rs, t);
}

static fn rangeSliderOnDrag(Panel panel, f32 dx, f32 dy, any userdata)
{
    RangeSlider rs = RangeSlider_zero();
    rs.id = TYPE_BYTE_ARRAY;
    rs.pointer = (RangeSliderData*) userdata;
    if (!rs.pointer || !panel.pointer)
        return;

    (Panel_moveBy)(panel, -dx, -dy);

    if (!RangeSlider_draggingField(rs)) {
        RangeSlider_setActiveThumbField(rs, 2u);
        RangeSlider_setDraggingField(rs, true);
        f32 lx = 0.0f;
        f32 ly = 0.0f;
        f32 loN = 0.0f;
        f32 hiN = 0.0f;
        rangeSliderNorms(rs, &loN, &hiN);
        lx = hiN * (Panel_width)(panel);
        ly = (Panel_height)(panel) * 0.5f;
        f32 sx = 0.0f;
        f32 sy = 0.0f;
        if (Panel_projectPoint(panel, lx, ly, &sx, &sy))
            RangeSlider_setDragScreenPos(rs, sx, sy);
        else
            RangeSlider_setDragScreenPos(rs, lx, ly);
    }

    f32 nextSX = RangeSlider_dragScreenXField(rs) + dx;
    f32 nextSY = RangeSlider_dragScreenYField(rs) + dy;
    RangeSlider_setDragScreenPos(rs, nextSX, nextSY);

    f32 localX = 0.0f;
    f32 localY = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &localX, &localY))
        rangeSliderApplyNormToActiveThumb(rs, rangeSliderNormFromLocalX(rs, localX));
}

static fn rangeSliderOnRelease([[maybe_unused]] Panel panel,
                               [[maybe_unused]] f32 localX,
                               [[maybe_unused]] f32 localY,
                               any userdata)
{
    RangeSlider rs = RangeSlider_zero();
    rs.id = TYPE_BYTE_ARRAY;
    rs.pointer = (RangeSliderData*) userdata;
    if (!rs.pointer)
        return;

    RangeSlider_setDraggingField(rs, false);
    RangeSlider_setActiveThumbField(rs, 0u);
}

static fn rangeSliderLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any userdata)
{
    RangeSlider _h = RangeSlider_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (RangeSliderData*) userdata;
    RangeSlider_onResolveLayout(_h, resolvedRect);
}

static RangeSlider RangeSlider_init(f32 width, f32 height)
{
    RangeSliderData *d = (RangeSliderData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(RangeSliderData));
    if (!d)
        return RangeSlider_zero();

    memset(d, 0, sizeof(RangeSliderData));
    RangeSlider rs = RangeSlider_zero();
    rs.id = TYPE_BYTE_ARRAY;
    rs.pointer = d;
    f32 w = width > 0.0f ? width : RANGE_SLIDER_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : RANGE_SLIDER_DEFAULT_HEIGHT;
    ProgressBar pb = RangeSlider_baseMut(rs);
    Panel p = ProgressBar_panel(pb);

    if (!ProgressBar_initInPlace(pb, w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), rs.pointer);
        return RangeSlider_zero();
    }

    Panel loH = Panel(RANGE_SLIDER_HANDLE_SIZE, RANGE_SLIDER_HANDLE_SIZE);
    Panel hiH = Panel(RANGE_SLIDER_HANDLE_SIZE, RANGE_SLIDER_HANDLE_SIZE);
    if (!loH.pointer || !hiH.pointer) {
        Panel_destroy(&hiH);
        Panel_destroy(&loH);
        Panel_destroy(&p);
        return RangeSlider_zero();
    }

    (Panel_setBackground)(loH, ColorRGBA_pack(245u, 248u, 255u, 255u));
    (Panel_setBorder)(loH, ColorRGBA_pack(90u, 118u, 168u, 255u), 1.5f);
    (Panel_setRadius)(loH, RANGE_SLIDER_HANDLE_SIZE * 0.5f);
    (Panel_setPointerEvents)(loH, PANEL_POINTER_NONE);

    (Panel_setBackground)(hiH, ColorRGBA_pack(245u, 248u, 255u, 255u));
    (Panel_setBorder)(hiH, ColorRGBA_pack(90u, 118u, 168u, 255u), 1.5f);
    (Panel_setRadius)(hiH, RANGE_SLIDER_HANDLE_SIZE * 0.5f);
    (Panel_setPointerEvents)(hiH, PANEL_POINTER_NONE);

    if (!(Panel_add)(p, loH) || !(Panel_add)(p, hiH)) {
        if (!Panel_parent(hiH).pointer)
            Panel_destroy(&hiH);
        if (!Panel_parent(loH).pointer)
            Panel_destroy(&loH);
        Panel_destroy(&p);
        return RangeSlider_zero();
    }

    (Panel_setClipsChildren)(p, false);
    (Panel_setDraggable)(p, true);
    (Panel_onTick)(p, nullptr, nullptr);
    (Panel_onPress)(p, rangeSliderOnPress, rs.pointer);
    (Panel_onDrag)(p, rangeSliderOnDrag, rs.pointer);
    (Panel_onRelease)(p, rangeSliderOnRelease, rs.pointer);
    (Panel_setOnLayout)(p, rangeSliderLayoutHook, rs.pointer);

    RangeSlider_setLowHandleField(rs, loH);
    RangeSlider_setHighHandleField(rs, hiH);
    RangeSlider_setRangeFields(rs, 0.0f, 1.0f);
    RangeSlider_setValueFields(rs, 0.0f, 1.0f);
    rangeSliderSyncGeometry(rs, w, h);
    return rs;
}

;;CONSTRUCTOR
RangeSlider RangeSlider_0()
{
    return RangeSlider_init(RANGE_SLIDER_DEFAULT_WIDTH, RANGE_SLIDER_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
RangeSlider RangeSlider_2(f32 width, f32 height)
{
    return RangeSlider_init(width, height);
}

;;DECONSTRUCT
fn RangeSlider_destroy(RangeSlider *rs)
{
    if (!rs)
        return;

    Panel p = RangeSlider_panel(*rs);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
ProgressBar RangeSlider_progressBar(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return ProgressBar_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
Panel RangeSlider_panel(RangeSlider rs)
{
    RangeSliderData *d = rs.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    ProgressBar out = ProgressBar_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return ProgressBar_panel(out);
}

Panel RangeSlider_lowHandle(RangeSlider rs)
{
    return RangeSlider_lowHandleField(rs);
}

Panel RangeSlider_highHandle(RangeSlider rs)
{
    return RangeSlider_highHandleField(rs);
}

fn RangeSlider_setRange(RangeSlider rs, f32 minVal, f32 maxVal)
{
    if (!rs.pointer)
        return;

    f32 lo = isfinite(minVal) ? minVal : 0.0f;
    f32 hi = isfinite(maxVal) ? maxVal : lo;
    if (lo > hi) {
        f32 tmp = lo;
        lo = hi;
        hi = tmp;
    }

    RangeSlider_setRangeFields(rs, lo, hi);
    rangeSliderApplyValues(rs, RangeSlider_lowField(rs), RangeSlider_highField(rs), false);
}

fn RangeSlider_setValues(RangeSlider rs, f32 lowVal, f32 highVal)
{
    rangeSliderApplyValues(rs, lowVal, highVal, false);
}

f32 RangeSlider_lowValue(RangeSlider rs)
{
    return RangeSlider_lowField(rs);
}

f32 RangeSlider_highValue(RangeSlider rs)
{
    return RangeSlider_highField(rs);
}

f32 RangeSlider_min(RangeSlider rs)
{
    return RangeSlider_minField(rs);
}

f32 RangeSlider_max(RangeSlider rs)
{
    return RangeSlider_maxField(rs);
}

fn RangeSlider_onChange(RangeSlider rs, RangeSliderChangeFn callback, any userdata)
{
    RangeSlider_setOnChangeFields(rs, callback, userdata);
}

fn RangeSlider_onResolveLayout(RangeSlider rs, Rect resolvedRect)
{
    if (!rs.pointer)
        return;

    rangeSliderSyncGeometry(rs, resolvedRect.width, resolvedRect.height);
}
