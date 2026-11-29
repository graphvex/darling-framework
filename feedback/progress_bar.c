/** darling/feedback/progress_bar.c -- modular ProgressBar inheriting Panel. */

#include "vex.h"
#include "re/reactive/reactive.h"
#include "feedback/progress_bar_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define PROGRESS_DEFAULT_WIDTH   220.0f
#define PROGRESS_DEFAULT_HEIGHT  12.0f
#define PROGRESS_INDET_RATIO     0.35f
#define PROGRESS_INDET_SPEED     0.85f

_Static_assert(offsetof(ProgressBar, base) == 0, "ProgressBar must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Modular determinate and indeterminate ProgressBar widget inheriting Panel
 * at offset 0. Owns a clipped track base Panel and a styled fill child Panel
 * so callers can customize colors, gradients, radii, or clipped images.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ProgressBar (feedback/progress_bar.c)
 * ============================================================================
 * Clipped track Panel with an owned fill child Panel supporting horizontal and
 * vertical progress plus indeterminate sweep animation.
 *
 * --CONSTANTS----------------------------
 * private  PROGRESS_DEFAULT_WIDTH   default track width (220.0)
 * private  PROGRESS_DEFAULT_HEIGHT  default track height (12.0)
 * private  PROGRESS_INDET_RATIO     indeterminate slug length fraction (0.35)
 * private  PROGRESS_INDET_SPEED     indeterminate cycle speed in Hz (0.85)
 *
 * --FIELDS-------------------------------
 * public   Panel base               embedded clipped track Panel at offset 0
 * private  Panel *fill              owns fill child Panel, 1:1
 * private  f32 value                normalized progress in [0.0, 1.0]
 * private  ProgressOrientation orientation  horizontal or vertical axis
 * private  bool indeterminate       indeterminate sweep mode toggle
 * private  f32 indetPhase           animation phase in [0.0, 1.0)
 *
 * --CONSTRUCTORS-------------------------
 * public   ProgressBar(...)         0/2-arity constructors
 * public   ProgressBar_initInPlace  shared in-place initializer for subclasses
 *
 * --FUNCTIONS----------------------------
 * public   ProgressBar_destroy      destroys detached ProgressBar
 * public   ProgressBar_onResolveLayout  updates fill child geometry from rect
 * public   ProgressBar_onTickStep   advances indeterminate sweep animation
 *
 * --GETTERS------------------------------
 * public   ProgressBar_panel        returns base Panel pointer
 * public   ProgressBar_fill         returns owned fill child Panel
 * public   ProgressBar_value        returns normalized progress value
 * public   ProgressBar_orientation  returns current orientation
 * public   ProgressBar_isIndeterminate  returns indeterminate mode state
 *
 * --SETTERS------------------------------
 * public   ProgressBar_setValue     clamps/sanitizes value and syncs fill
 * public   ProgressBar_setOrientation  sets axis and syncs fill
 * public   ProgressBar_setIndeterminate  toggles indeterminate mode
 * public   ProgressBar_setFillColor sets solid fill RGBA color
 * public   ProgressBar_setFillGradient  sets multi-stop fill gradient
 * public   ProgressBar_setFillImage sets clipped fill GraphicsImage
 * ============================================================================
 */

;;GETTER
static Panel *ProgressBar_baseMut(ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (Panel*) &(*bar).base;
}

;;GETTER
static Panel *ProgressBar_trackClipField(const ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (*bar).trackClip;
}

;;SETTER
static fn ProgressBar_setTrackClipField(ProgressBar *bar, Panel *clip)
{
    if (!bar)
        return;

    (*bar).trackClip = clip;
}

;;GETTER
static Panel *ProgressBar_fillField(const ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (*bar).fill;
}

;;SETTER
static fn ProgressBar_setFillField(ProgressBar *bar, Panel *fill)
{
    if (!bar)
        return;

    (*bar).fill = fill;
}

;;GETTER
static f32 ProgressBar_valueField(const ProgressBar *bar)
{
    if (!bar)
        return 0.0f;

    return (*bar).value;
}

;;SETTER
static fn ProgressBar_setValueField(ProgressBar *bar, f32 value)
{
    if (!bar)
        return;

    (*bar).value = value;
}

;;GETTER
static ProgressOrientation ProgressBar_orientField(const ProgressBar *bar)
{
    if (!bar)
        return PROGRESS_HORIZONTAL;

    return (*bar).orientation;
}

;;SETTER
static fn ProgressBar_setOrientField(ProgressBar *bar, ProgressOrientation orient)
{
    if (!bar)
        return;

    (*bar).orientation = orient;
}

;;GETTER
static bool ProgressBar_indetField(const ProgressBar *bar)
{
    if (!bar)
        return false;

    return (*bar).indeterminate;
}

;;SETTER
static fn ProgressBar_setIndetField(ProgressBar *bar, bool indet)
{
    if (!bar)
        return;

    (*bar).indeterminate = indet;
}

;;GETTER
static f32 ProgressBar_phaseField(const ProgressBar *bar)
{
    if (!bar)
        return 0.0f;

    return (*bar).indetPhase;
}

;;SETTER
static fn ProgressBar_setPhaseField(ProgressBar *bar, f32 phase)
{
    if (!bar)
        return;

    (*bar).indetPhase = phase;
}

;;GETTER
static rf32 *ProgressBar_boundField(const ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (*bar).boundValue;
}

;;GETTER
static u64 ProgressBar_boundVerField(const ProgressBar *bar)
{
    if (!bar)
        return 0u;

    return (*bar).boundVersion;
}

;;GETTER
static bool ProgressBar_ownsBoundField(const ProgressBar *bar)
{
    if (!bar)
        return false;

    return (*bar).ownsBound;
}

;;SETTER
static fn ProgressBar_setBoundFields(ProgressBar *bar, rf32 *target, u64 ver, bool owns)
{
    if (!bar)
        return;

    (*bar).boundValue = target;
    (*bar).boundVersion = ver;
    (*bar).ownsBound = owns;
}

;;SETTER
static fn ProgressBar_setBoundVerField(ProgressBar *bar, u64 ver)
{
    if (!bar)
        return;

    (*bar).boundVersion = ver;
}

/**
 * Computes and applies the fill child Panel position and size inside the track.
 * @param bar   target ProgressBar
 * @param width resolved track width in Frame units
 * @param height resolved track height in Frame units
 */
static fn progressBarSyncFillRect(ProgressBar *bar, f32 width, f32 height)
{
    Panel *base = ProgressBar_baseMut(bar);
    Panel *clip = ProgressBar_trackClipField(bar);
    Panel *fill = ProgressBar_fillField(bar);
    if (!fill)
        return;

    f32 w = width > 0.0f ? width : 0.0f;
    f32 h = height > 0.0f ? height : 0.0f;
    if (clip && base) {
        (Panel_setLocation)(clip, 0.0f, 0.0f);
        (Panel_setSize)(clip, w, h);
        (Panel_setCornerRadius)(clip, Panel_cornerRadius(base));
        (Panel_setClipsChildren)(clip, true);
    }
    ProgressOrientation orient = ProgressBar_orientField(bar);
    bool indet = ProgressBar_indetField(bar);

    if (indet) {
        f32 phase = ProgressBar_phaseField(bar);
        if (orient == PROGRESS_VERTICAL) {
            f32 slugH = h * PROGRESS_INDET_RATIO;
            f32 travel = h + slugH;
            f32 y = h - phase * travel;
            (Panel_setLocation)(fill, 0.0f, y);
            (Panel_setSize)(fill, w, slugH);
            return;
        }

        f32 slugW = w * PROGRESS_INDET_RATIO;
        f32 travel = w + slugW;
        f32 x = -slugW + phase * travel;
        (Panel_setLocation)(fill, x, 0.0f);
        (Panel_setSize)(fill, slugW, h);
        return;
    }

    f32 val = ProgressBar_valueField(bar);
    if (orient == PROGRESS_VERTICAL) {
        f32 fillH = h * val;
        (Panel_setLocation)(fill, 0.0f, h - fillH);
        (Panel_setSize)(fill, w, fillH);
        return;
    }

    f32 fillW = w * val;
    (Panel_setLocation)(fill, 0.0f, 0.0f);
    (Panel_setSize)(fill, fillW, h);
}

/**
 * Syncs fill child Panel using the track Panel's current logical or resolved size.
 * @param bar target ProgressBar
 */
static fn progressBarSyncCurrentSize(ProgressBar *bar)
{
    Panel *p = ProgressBar_baseMut(bar);
    if (!p)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    progressBarSyncFillRect(bar, w, h);
}

static fn progressBarLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any userdata)
{
    ProgressBar_onResolveLayout((ProgressBar*) userdata, resolvedRect);
}

static bool progressBarTickHook([[maybe_unused]] Panel *panel, f32 dtSeconds, any userdata)
{
    return ProgressBar_onTickStep((ProgressBar*) userdata, dtSeconds);
}

/**
 * Initializes a ProgressBar in-place with an explicit PanelHandler for subclassing.
 * @param bar     target ProgressBar storage
 * @param width   initial track width
 * @param height  initial track height
 * @param handler PanelHandler binding concrete type and kind
 * @return true on success
 */
bool ProgressBar_initInPlace(ProgressBar *bar, f32 width, f32 height, PanelHandler handler)
{
    if (!bar)
        return false;

    memset(bar, 0, sizeof(ProgressBar));
    Panel *p = ProgressBar_baseMut(bar);
    if (!ContentPanel_initBase((ContentPanel*) p, width, height, handler))
        return false;

    Panel *trackClip = Panel(width, height);
    Panel *fill = Panel(0.0f, height);
    if (!trackClip || !fill) {
        Panel_destroy(fill);
        Panel_destroy(trackClip);
        Panel_destroy(p);
        return false;
    }

    (Panel_setClipsChildren)(p, true);
    (Panel_setRadius)(p, 4.0f);
    (Panel_setBackground)(p, ColorRGBA_pack(30u, 38u, 54u, 255u));
    (Panel_setBorder)(p, ColorRGBA_pack(68u, 84u, 114u, 255u), 1.0f);

    (Panel_setClipsChildren)(trackClip, true);
    (Panel_setRadius)(trackClip, 4.0f);
    (Panel_setBackground)(trackClip, ColorRGBA_pack(0u, 0u, 0u, 0u));
    (Panel_setPointerEvents)(trackClip, PANEL_POINTER_NONE);

    (Panel_setRadius)(fill, 0.0f);
    (Panel_setBackground)(fill, ColorRGBA_pack(76u, 154u, 255u, 255u));
    (Panel_setPointerEvents)(fill, PANEL_POINTER_NONE);

    if (!(Panel_add)(trackClip, fill) || !(Panel_add)(p, trackClip)) {
        Panel_destroy(fill);
        Panel_destroy(trackClip);
        Panel_destroy(p);
        return false;
    }

    ProgressBar_setTrackClipField(bar, trackClip);
    ProgressBar_setFillField(bar, fill);
    ProgressBar_setValueField(bar, 0.0f);
    ProgressBar_setOrientField(bar, PROGRESS_HORIZONTAL);
    ProgressBar_setIndetField(bar, false);
    ProgressBar_setPhaseField(bar, 0.0f);

    (Panel_setOnLayout)(p, progressBarLayoutHook, bar);
    (Panel_onTick)(p, progressBarTickHook, bar);
    progressBarSyncFillRect(bar, width, height);
    return true;
}

static ProgressBar *ProgressBar_init(f32 width, f32 height)
{
    ProgressBar *bar = (ProgressBar*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ProgressBar));
    if (!bar)
        return nullptr;

    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = ProgressBar_baseMut(bar);
    handler.instance = bar;
    handler.kind = PANEL_KIND_PROGRESS_BAR;

    if (!ProgressBar_initInPlace(bar, width, height, handler)) {
        MemoryArena_free(Darling_arena(), bar);
        return nullptr;
    }

    return bar;
}

;;CONSTRUCTOR
ProgressBar *ProgressBar_0()
{
    return ProgressBar_init(PROGRESS_DEFAULT_WIDTH, PROGRESS_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
ProgressBar *ProgressBar_2(f32 width, f32 height)
{
    return ProgressBar_init(width, height);
}

static bool progressBarBoundAlive(const rf32 *r)
{
    if (!r || Memory_isFreed((any) r))
        return false;

    const RCell *cell = (const RCell*) r;
    return (RCell_flags(cell) & REACTIVE_FLAG_FREED) == 0u;
}

static fn progressBarReleaseBound(ProgressBar *bar)
{
    if (!bar)
        return;

    rf32 *prev = ProgressBar_boundField(bar);
    bool owns = ProgressBar_ownsBoundField(bar);
    ProgressBar_setBoundFields(bar, nullptr, 0u, false);
    if (owns && prev && progressBarBoundAlive(prev))
        rfree(prev);
}

;;DECONSTRUCT
fn ProgressBar_destroy(ProgressBar *bar)
{
    if (!bar)
        return;

    progressBarReleaseBound(bar);
    Panel *p = ProgressBar_baseMut(bar);
    if (!(Panel_parent)(p) && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(p);
}

;;GETTER
Panel *ProgressBar_panel(const ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (Panel*) &(*bar).base;
}

;;GETTER
Panel *ProgressBar_fill(const ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    return (*bar).fill;
}

fn ProgressBar_setValue(ProgressBar *bar, f32 value)
{
    if (!bar)
        return;

    f32 v = isfinite(value) ? value : 0.0f;
    if (v < 0.0f)
        v = 0.0f;

    if (v > 1.0f)
        v = 1.0f;

    ProgressBar_setValueField(bar, v);
    progressBarSyncCurrentSize(bar);

    rf32 *bound = ProgressBar_boundField(bar);
    if (bound) {
        if (!progressBarBoundAlive(bound)) {
            ProgressBar_setBoundFields(bar, nullptr, 0u, false);
            return;
        }
        rset(bound, v);
        ProgressBar_setBoundVerField(bar, RCell_version((const RCell*) bound));
    }
}

f32 ProgressBar_value(const ProgressBar *bar)
{
    return ProgressBar_valueField(bar);
}

rf32 *ProgressBar_reactive(ProgressBar *bar)
{
    if (!bar)
        return nullptr;

    rf32 *bound = ProgressBar_boundField(bar);
    if (bound && progressBarBoundAlive(bound))
        return bound;

    rf32 *created = rf32_in(Darling_arena(), ProgressBar_valueField(bar));
    if (!created)
        return nullptr;

    ProgressBar_setBoundFields(bar, created, RCell_version((const RCell*) created), true);
    return created;
}

fn ProgressBar_bind(ProgressBar *bar, rf32 *target)
{
    if (!bar)
        return;

    if (ProgressBar_boundField(bar) == target)
        return;

    progressBarReleaseBound(bar);
    if (!target || !progressBarBoundAlive(target))
        return;

    ProgressBar_setBoundFields(bar, target, RCell_version((const RCell*) target), false);
    f32 v = rget(target);
    f32 clamped = isfinite(v) ? v : 0.0f;
    if (clamped < 0.0f)
        clamped = 0.0f;
    if (clamped > 1.0f)
        clamped = 1.0f;
    ProgressBar_setValueField(bar, clamped);
    progressBarSyncCurrentSize(bar);
}

bool ProgressBar_syncReactive(ProgressBar *bar)
{
    if (!bar)
        return false;

    rf32 *bound = ProgressBar_boundField(bar);
    if (!bound)
        return false;

    if (!progressBarBoundAlive(bound)) {
        ProgressBar_setBoundFields(bar, nullptr, 0u, false);
        return false;
    }

    u64 ver = RCell_version((const RCell*) bound);
    if (ver == ProgressBar_boundVerField(bar))
        return false;

    ProgressBar_setBoundVerField(bar, ver);
    f32 v = rget(bound);
    f32 clamped = isfinite(v) ? v : 0.0f;
    if (clamped < 0.0f)
        clamped = 0.0f;
    if (clamped > 1.0f)
        clamped = 1.0f;
    ProgressBar_setValueField(bar, clamped);
    progressBarSyncCurrentSize(bar);
    return true;
}

fn ProgressBar_setOrientation(ProgressBar *bar, ProgressOrientation orient)
{
    if (!bar)
        return;

    ProgressOrientation o = (orient == PROGRESS_VERTICAL) ? PROGRESS_VERTICAL : PROGRESS_HORIZONTAL;
    ProgressBar_setOrientField(bar, o);
    progressBarSyncCurrentSize(bar);
}

ProgressOrientation ProgressBar_orientation(const ProgressBar *bar)
{
    return ProgressBar_orientField(bar);
}

fn ProgressBar_setIndeterminate(ProgressBar *bar, bool indet)
{
    if (!bar)
        return;

    ProgressBar_setIndetField(bar, indet);
    if (indet)
        ProgressBar_setPhaseField(bar, 0.0f);

    progressBarSyncCurrentSize(bar);
}

bool ProgressBar_isIndeterminate(const ProgressBar *bar)
{
    return ProgressBar_indetField(bar);
}

fn ProgressBar_setFillColor(ProgressBar *bar, u32 rgba)
{
    Panel *fill = ProgressBar_fillField(bar);
    if (!fill)
        return;

    (Panel_clearBackgroundGradient)(fill);
    (Panel_setBackground)(fill, rgba);
}

fn ProgressBar_setFillGradient(ProgressBar *bar, Gradient grad)
{
    Panel *fill = ProgressBar_fillField(bar);
    if (!fill)
        return;

    (Panel_setBackgroundGradient)(fill, grad);
}

fn ProgressBar_setFillImage(ProgressBar *bar, GraphicsImage img, ImageFitMode fit)
{
    Panel *fill = ProgressBar_fillField(bar);
    if (!fill)
        return;

    (Panel_clearImages)(fill);
    (Panel_addImageFitted)(fill, img, 0.0f, 0.0f, 0.0f, 0.0f, fit, 1.0f, false);
}

fn ProgressBar_onResolveLayout(ProgressBar *bar, Rect resolvedRect)
{
    if (!bar)
        return;

    progressBarSyncFillRect(bar, resolvedRect.width, resolvedRect.height);
}

bool ProgressBar_onTickStep(ProgressBar *bar, f32 dtSeconds)
{
    if (!bar || !ProgressBar_indetField(bar))
        return false;

    if (dtSeconds > 0.0f && isfinite(dtSeconds)) {
        f32 phase = ProgressBar_phaseField(bar) + dtSeconds * PROGRESS_INDET_SPEED;
        if (phase >= 1.0f)
            phase -= floorf(phase);

        ProgressBar_setPhaseField(bar, phase);
        progressBarSyncCurrentSize(bar);
    }

    return true;
}
