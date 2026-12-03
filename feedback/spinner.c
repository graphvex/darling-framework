#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "feedback/spinner_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SPINNER_DEFAULT_COLOR 0x38BDF8FFu
#define SPINNER_TWO_PI        6.28318530718f

_Static_assert(offsetof(SpinnerData, base) == 0, "Spinner must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Spinner ============================================================================
 * Orbital dot-ring loading indicator embedding Panel at offset 0. Owns 8
 * circular dot child Panels positioned radially around center and driven by
 * Panel_onTick without background threads or hot-path allocations.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Spinner (feedback/spinner.c)
 * ============================================================================
 * Animated 8-dot orbital ring Spinner inheriting Panel at offset 0.
 *
 * --CONSTANTS----------------------------
 * public   SPINNER_DEFAULT_SIZE   default square dimension (32.0f)
 * public   SPINNER_DOT_COUNT      orbital dot count (8)
 * public   SPINNER_DEFAULT_SPEED  default cycles per second (1.25f)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded container Panel at offset 0
 * private  Panel dots[]          owns 8 circular dot child Panels
 * private  f32 size               configured dimension
 * private  u32 colorRGBA          packed RGBA8 dot fill color
 * private  f32 speed              rotation speed in cycles/sec
 * private  f32 phase              normalized orbital phase [0.0, 1.0)
 * private  bool spinning          active animation toggle
 *
 * --CONSTRUCTORS-------------------------
 * public   Spinner_0()            default 32x32 Spinner public   Spinner_1(size)        explicit-sized Spinner * --FUNCTIONS----------------------------
 * public   Spinner_destroy        destroys detached Spinner and dot children
 * public   Spinner_step           advances phase and updates dot transforms
 * public   Spinner_onResolveLayout syncs dot orbit to resolved bounds
 * private  spinnerSyncDots        positions and styles all 8 orbital dots
 * private  spinnerTickHook        PanelTickFn forwarding to Spinner_step
 * private  spinnerLayoutHook      PanelLayoutFn forwarding layout sync
 *
 * --GETTERS------------------------------
 * public   Spinner_panel          returns base Panel pointer
 * public   Spinner_color          returns RGBA8 dot color
 * public   Spinner_speed          returns rotation speed in cycles/sec
 * public   Spinner_isSpinning     returns spinning toggle
 * public   Spinner_phase          returns normalized orbital phase
 *
 * --SETTERS------------------------------
 * public   Spinner_setColor       updates dot RGBA8 fill color
 * public   Spinner_setSpeed       updates orbital rotation speed
 * public   Spinner_setSpinning    toggles spinning animation
 * ============================================================================
 */

;;GETTER
Panel Spinner_panel(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Spinner_dotAt(Spinner sp, u32 index)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED || index >= SPINNER_DOT_COUNT)
        return Panel_zero();

    return (*d).dots[index];
}

;;SETTER
static fn Spinner_setDotAt(Spinner sp, u32 index, Panel dot)
{
    SpinnerData *d = sp.pointer;
    if (sp.pointer && index < SPINNER_DOT_COUNT)
        (*d).dots[index] = dot;
}

;;GETTER
static f32 Spinner_sizeField(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return SPINNER_DEFAULT_SIZE;

    return (*d).size;
}

;;SETTER
static fn Spinner_setSizeField(Spinner sp, f32 size)
{
    SpinnerData *d = sp.pointer;
    if (d && d != FREED)
        (*d).size = size;
}

;;GETTER
u32 Spinner_color(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return SPINNER_DEFAULT_COLOR;

    return (*d).colorRGBA;
}

;;SETTER
static fn Spinner_setColorField(Spinner sp, u32 rgba)
{
    SpinnerData *d = sp.pointer;
    if (d && d != FREED)
        (*d).colorRGBA = rgba;
}

;;GETTER
f32 Spinner_speed(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return SPINNER_DEFAULT_SPEED;

    return (*d).speed;
}

;;SETTER
static fn Spinner_setSpeedField(Spinner sp, f32 speed)
{
    SpinnerData *d = sp.pointer;
    if (d && d != FREED)
        (*d).speed = speed;
}

;;GETTER
f32 Spinner_phase(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).phase;
}

;;SETTER
static fn Spinner_setPhaseField(Spinner sp, f32 phase)
{
    SpinnerData *d = sp.pointer;
    if (d && d != FREED)
        (*d).phase = phase;
}

;;GETTER
bool Spinner_isSpinning(Spinner sp)
{
    SpinnerData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).spinning;
}

;;SETTER
static fn Spinner_setSpinningField(Spinner sp, bool spinning)
{
    SpinnerData *d = sp.pointer;
    if (d && d != FREED)
        (*d).spinning = spinning;
}

static fn spinnerSyncDots(Spinner sp, f32 boxW, f32 boxH)
{
    if (!sp.pointer)
        return;

    f32 w = boxW > 0.0f ? boxW : Spinner_sizeField(sp);
    f32 h = boxH > 0.0f ? boxH : Spinner_sizeField(sp);
    f32 dim = w < h ? w : h;
    if (dim < 8.0f)
        dim = 8.0f;

    f32 maxDot = dim * 0.22f;
    if (maxDot < 3.0f)
        maxDot = 3.0f;

    f32 orbitR = (dim - maxDot) * 0.42f;
    f32 cx = w * 0.5f;
    f32 cy = h * 0.5f;
    f32 phase = Spinner_phase(sp);
    u32 rgba = Spinner_color(sp);

    for (u32 i = 0u; i < SPINNER_DOT_COUNT; i++) {
        Panel dot = Spinner_dotAt(sp, i);
        if (!dot.pointer)
            continue;

        f32 t = (f32) i / (f32) SPINNER_DOT_COUNT;
        f32 angle = (phase + t) * SPINNER_TWO_PI;
        f32 scale = 0.55f + 0.45f * t;
        f32 dSize = maxDot * scale;
        f32 alpha = 0.20f + 0.80f * t;

        f32 dx = cx + cosf(angle) * orbitR - dSize * 0.5f;
        f32 dy = cy + sinf(angle) * orbitR - dSize * 0.5f;

        (Panel_setLocation)(dot, dx, dy);
        (Panel_setSize)(dot, dSize, dSize);
        (Panel_setRadius)(dot, dSize * 0.5f);
        (Panel_setBackground)(dot, rgba);
        (Panel_setOpacity)(dot, alpha);
    }
}

static bool spinnerTickHook(Panel panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    Spinner sp = Spinner_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (SpinnerData*) userdata;
    return Spinner_step(sp, dtSeconds);
}

static fn spinnerLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    Spinner _h = Spinner_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (SpinnerData*) userdata;
    Spinner_onResolveLayout(_h, resolvedRect);
}

;;CONSTRUCTOR
Spinner Spinner_1(f32 size)
{
    f32 dim = (isfinite(size) && size > 0.0f) ? size : SPINNER_DEFAULT_SIZE;

    SpinnerData *d = (SpinnerData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SpinnerData));
    if (!d)
        return Spinner_zero();

    memset(d, 0, sizeof(SpinnerData));
    Spinner sp = Spinner_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = d;
    Spinner_setSizeField(sp, dim);
    Spinner_setColorField(sp, SPINNER_DEFAULT_COLOR);
    Spinner_setSpeedField(sp, SPINNER_DEFAULT_SPEED);
    Spinner_setPhaseField(sp, 0.0f);
    Spinner_setSpinningField(sp, true);

    Panel base = Spinner_panel(sp);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = sp.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), dim, dim, handler)) {
        MemoryArena_free(Darling_arena(), sp.pointer);
        return Spinner_zero();
    }

    (Panel_setBackground)(base, 0u);
    (Panel_setClipsChildren)(base, false);

    for (u32 i = 0u; i < SPINNER_DOT_COUNT; i++) {
        Panel dot = Panel(4.0f, 4.0f);
        if (!dot.pointer || !(Panel_add)(base, dot)) {
            Panel_destroy(&dot);
            Panel_destroy(&base);
            return Spinner_zero();
        }
        (Panel_setPointerEvents)(dot, PANEL_POINTER_NONE);
        Spinner_setDotAt(sp, i, dot);
    }

    Panel_setOnLayout(base, spinnerLayoutHook, sp.pointer);
    Panel_onTick(base, spinnerTickHook, sp.pointer);
    spinnerSyncDots(sp, dim, dim);
    return sp;
}

;;CONSTRUCTOR
Spinner Spinner_0()
{
    return Spinner_1(SPINNER_DEFAULT_SIZE);
}

;;DECONSTRUCT
fn Spinner_destroy(Spinner *sp)
{
    if (!sp)
        return;

    Panel base = Spinner_panel(*sp);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

fn Spinner_setColor(Spinner sp, u32 rgba)
{
    if (!sp.pointer)
        return;

    Spinner_setColorField(sp, rgba);
    Panel base = Spinner_panel(sp);
    Rect r = (Panel_resolvedRect)(base);
    spinnerSyncDots(sp, r.width > 0.0f ? r.width : (Panel_width)(base),
                    r.height > 0.0f ? r.height : (Panel_height)(base));
}

fn Spinner_setSpeed(Spinner sp, f32 cyclesPerSec)
{
    if (!sp.pointer)
        return;

    f32 s = (isfinite(cyclesPerSec) && cyclesPerSec >= 0.0f) ? cyclesPerSec : 0.0f;
    Spinner_setSpeedField(sp, s);
}

fn Spinner_setSpinning(Spinner sp, bool spinning)
{
    if (!sp.pointer)
        return;

    Spinner_setSpinningField(sp, spinning);
}

bool Spinner_step(Spinner sp, f32 dtSeconds)
{
    if (!sp.pointer || !Spinner_isSpinning(sp))
        return false;

    if (isfinite(dtSeconds) && dtSeconds > 0.0f) {
        f32 speed = Spinner_speed(sp);
        f32 phase = Spinner_phase(sp) + dtSeconds * speed;
        if (phase >= 1.0f)
            phase -= floorf(phase);
        if (phase < 0.0f)
            phase = 0.0f;

        Spinner_setPhaseField(sp, phase);
        Panel base = Spinner_panel(sp);
        Rect r = (Panel_resolvedRect)(base);
        spinnerSyncDots(sp, r.width > 0.0f ? r.width : (Panel_width)(base),
                        r.height > 0.0f ? r.height : (Panel_height)(base));
    }

    return true;
}

fn Spinner_onResolveLayout(Spinner sp, Rect resolvedRect)
{
    if (!sp.pointer)
        return;

    spinnerSyncDots(sp, resolvedRect.width, resolvedRect.height);
}
