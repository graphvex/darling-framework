#define DARLING_PANEL_IMPL
#include "vex.h"
#include "feedback/skeleton_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SKELETON_DEFAULT_BASE_RGBA      0x1E293BFFu
#define SKELETON_DEFAULT_HIGHLIGHT_RGBA 0x334155CCu
#define SKELETON_DEFAULT_RADIUS         6.0f
#define SKELETON_SHIMMER_FRACTION       0.45f

_Static_assert(offsetof(Skeleton, base) == 0, "Skeleton must embed Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Skeleton
 * ============================================================================
 * Loading placeholder widget embedding Panel at offset 0. Renders a rounded or
 * circular clipped base Panel with an owned child shimmer bar styled via
 * Panel_setBackgroundGradient and swept left-to-right through Panel_onTick.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Skeleton (feedback/skeleton.c)
 * ============================================================================
 * Animated gradient-shimmer loading placeholder inheriting Panel at offset 0.
 *
 * --CONSTANTS----------------------------
 * public   SKELETON_DEFAULT_WIDTH  default width (220.0f)
 * public   SKELETON_DEFAULT_HEIGHT default height (18.0f)
 * public   SKELETON_SHIMMER_SPEED  default shimmer speed in Hz (0.75f)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded clipped track Panel at offset 0
 * private  Panel *shimmer          owns gradient shimmer bar Panel, 1:1
 * private  u32 baseRGBA            track background RGBA8 color
 * private  u32 highlightRGBA       shimmer peak RGBA8 color
 * private  f32 phase               normalized sweep phase [0.0, 1.0)
 * private  f32 speed               shimmer speed in cycles/sec
 * private  bool circle             circular/pill corner radius mode
 * private  bool animated           active shimmer toggle
 *
 * --CONSTRUCTORS-------------------------
 * public   Skeleton_0()            default 220x18 Skeleton
 * public   Skeleton_1(size)        square Skeleton
 * public   Skeleton_2(w, h)        explicit-sized Skeleton
 *
 * --FUNCTIONS----------------------------
 * public   Skeleton_destroy        destroys detached Skeleton and shimmer
 * public   Skeleton_step           advances shimmer sweep phase
 * public   Skeleton_onResolveLayout updates radius and shimmer bar bounds
 * private  skeletonApplyGradient   configures 3-stop linear shimmer gradient
 * private  skeletonSyncShimmer     syncs shimmer bar frame and corner radius
 * private  skeletonTickHook        PanelTickFn forwarding to Skeleton_step
 * private  skeletonLayoutHook      PanelLayoutFn forwarding layout sync
 *
 * --GETTERS------------------------------
 * public   Skeleton_panel          returns base Panel pointer
 * public   Skeleton_isCircle       returns circular radius mode flag
 * public   Skeleton_isAnimated     returns animation active flag
 * public   Skeleton_phase          returns normalized sweep phase
 *
 * --SETTERS------------------------------
 * public   Skeleton_setCircle      toggles circle/pill radius mode
 * public   Skeleton_setAnimated    toggles shimmer animation
 * public   Skeleton_setColors      updates track and shimmer RGBA8 colors
 * public   Skeleton_setSpeed       updates shimmer speed in cycles/sec
 * ============================================================================
 */

;;GETTER
Panel *Skeleton_panel(const Skeleton *sk)
{
    if (!sk)
        return nullptr;

    return (Panel*) &(*sk).base;
}

;;GETTER
static Panel *Skeleton_shimmerField(const Skeleton *sk)
{
    if (!sk)
        return nullptr;

    return (*sk).shimmer;
}

;;SETTER
static fn Skeleton_setShimmerField(Skeleton *sk, Panel *shimmer)
{
    if (sk)
        (*sk).shimmer = shimmer;
}

;;GETTER
static u32 Skeleton_highlightRGBAField(const Skeleton *sk)
{
    if (!sk)
        return SKELETON_DEFAULT_HIGHLIGHT_RGBA;

    return (*sk).highlightRGBA;
}

;;SETTER
static fn Skeleton_setColorFields(Skeleton *sk, u32 baseRGBA, u32 highlightRGBA)
{
    if (!sk)
        return;

    (*sk).baseRGBA = baseRGBA;
    (*sk).highlightRGBA = highlightRGBA;
}

;;GETTER
f32 Skeleton_phase(const Skeleton *sk)
{
    if (!sk)
        return 0.0f;

    return (*sk).phase;
}

;;SETTER
static fn Skeleton_setPhaseField(Skeleton *sk, f32 phase)
{
    if (sk)
        (*sk).phase = phase;
}

;;GETTER
static f32 Skeleton_speedField(const Skeleton *sk)
{
    if (!sk)
        return SKELETON_SHIMMER_SPEED;

    return (*sk).speed;
}

;;SETTER
static fn Skeleton_setSpeedField(Skeleton *sk, f32 speed)
{
    if (sk)
        (*sk).speed = speed;
}

;;GETTER
bool Skeleton_isCircle(const Skeleton *sk)
{
    if (!sk)
        return false;

    return (*sk).circle;
}

;;SETTER
static fn Skeleton_setCircleField(Skeleton *sk, bool circle)
{
    if (sk)
        (*sk).circle = circle;
}

;;GETTER
bool Skeleton_isAnimated(const Skeleton *sk)
{
    if (!sk)
        return false;

    return (*sk).animated;
}

;;SETTER
static fn Skeleton_setAnimatedField(Skeleton *sk, bool animated)
{
    if (sk)
        (*sk).animated = animated;
}

static fn skeletonApplyGradient(Skeleton *sk)
{
    Panel *shimmer = Skeleton_shimmerField(sk);
    if (!shimmer)
        return;

    u32 hi = Skeleton_highlightRGBAField(sk);
    u32 edge = hi & 0xFFFFFF00u;
    Gradient g = Gradient_linear(0.0f, edge, edge);
    g = Gradient_addStop(g, 0.5f, hi);
    (Panel_setBackgroundGradient)(shimmer, g);
}

static fn skeletonSyncShimmer(Skeleton *sk, f32 w, f32 h)
{
    if (!sk)
        return;

    Panel *base = Skeleton_panel(sk);
    Panel *shimmer = Skeleton_shimmerField(sk);
    f32 bw = w > 0.0f ? w : (Panel_width)(base);
    f32 bh = h > 0.0f ? h : (Panel_height)(base);
    if (bw < 1.0f)
        bw = 1.0f;

    if (bh < 1.0f)
        bh = 1.0f;

    if (Skeleton_isCircle(sk)) {
        f32 minDim = bw < bh ? bw : bh;
        (Panel_setRadius)(base, minDim * 0.5f);
    } else {
        (Panel_setRadius)(base, SKELETON_DEFAULT_RADIUS);
    }

    if (!shimmer)
        return;

    bool anim = Skeleton_isAnimated(sk);
    (Panel_setVisible)(shimmer, anim);
    if (!anim)
        return;

    f32 shimmerW = bw * SKELETON_SHIMMER_FRACTION;
    if (shimmerW < 24.0f)
        shimmerW = 24.0f;

    f32 phase = Skeleton_phase(sk);
    f32 travel = bw + shimmerW;
    f32 x = -shimmerW + phase * travel;

    (Panel_setLocation)(shimmer, x, 0.0f);
    (Panel_setSize)(shimmer, shimmerW, bh);
}

static bool skeletonTickHook(Panel *panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    return Skeleton_step((Skeleton*) userdata, dtSeconds);
}

static fn skeletonLayoutHook(Panel *panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    Skeleton_onResolveLayout((Skeleton*) userdata, resolvedRect);
}

;;CONSTRUCTOR
Skeleton *Skeleton_2(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : SKELETON_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : SKELETON_DEFAULT_HEIGHT;

    Skeleton *sk = (Skeleton*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Skeleton));
    if (!sk)
        return nullptr;

    memset(sk, 0, sizeof(Skeleton));
    Skeleton_setColorFields(sk, SKELETON_DEFAULT_BASE_RGBA, SKELETON_DEFAULT_HIGHLIGHT_RGBA);
    Skeleton_setSpeedField(sk, SKELETON_SHIMMER_SPEED);
    Skeleton_setPhaseField(sk, 0.0f);
    Skeleton_setCircleField(sk, false);
    Skeleton_setAnimatedField(sk, true);

    Panel *base = Skeleton_panel(sk);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = sk;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) base, w, h, handler)) {
        MemoryArena_free(Darling_arena(), sk);
        return nullptr;
    }

    Panel *shimmer = Panel(w * SKELETON_SHIMMER_FRACTION, h);
    if (!shimmer || !(Panel_add)(base, shimmer)) {
        Panel_destroy(shimmer);
        Panel_destroy(base);
        return nullptr;
    }

    (Panel_setClipsChildren)(base, true);
    (Panel_setBackground)(base, SKELETON_DEFAULT_BASE_RGBA);
    (Panel_setRadius)(base, SKELETON_DEFAULT_RADIUS);
    (Panel_setPointerEvents)(shimmer, PANEL_POINTER_NONE);

    Skeleton_setShimmerField(sk, shimmer);
    skeletonApplyGradient(sk);
    Panel_setOnLayout(base, skeletonLayoutHook, sk);
    Panel_onTick(base, skeletonTickHook, sk);
    skeletonSyncShimmer(sk, w, h);
    return sk;
}

;;CONSTRUCTOR
Skeleton *Skeleton_1(f32 size)
{
    return Skeleton_2(size, size);
}

;;CONSTRUCTOR
Skeleton *Skeleton_0()
{
    return Skeleton_2(SKELETON_DEFAULT_WIDTH, SKELETON_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Skeleton_destroy(Skeleton *sk)
{
    if (!sk)
        return;

    Panel *base = Skeleton_panel(sk);
    if (base && !(Panel_parent)(base) && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(base);
}

fn Skeleton_setCircle(Skeleton *sk, bool circle)
{
    if (!sk)
        return;

    Skeleton_setCircleField(sk, circle);
    Panel *base = Skeleton_panel(sk);
    Rect r = (Panel_resolvedRect)(base);
    skeletonSyncShimmer(sk, r.width > 0.0f ? r.width : (Panel_width)(base),
                        r.height > 0.0f ? r.height : (Panel_height)(base));
}

fn Skeleton_setAnimated(Skeleton *sk, bool animated)
{
    if (!sk)
        return;

    Skeleton_setAnimatedField(sk, animated);
    Panel *base = Skeleton_panel(sk);
    Rect r = (Panel_resolvedRect)(base);
    skeletonSyncShimmer(sk, r.width > 0.0f ? r.width : (Panel_width)(base),
                        r.height > 0.0f ? r.height : (Panel_height)(base));
}

fn Skeleton_setColors(Skeleton *sk, u32 baseRGBA, u32 highlightRGBA)
{
    if (!sk)
        return;

    Skeleton_setColorFields(sk, baseRGBA, highlightRGBA);
    (Panel_setBackground)(Skeleton_panel(sk), baseRGBA);
    skeletonApplyGradient(sk);
}

fn Skeleton_setSpeed(Skeleton *sk, f32 cyclesPerSec)
{
    if (!sk)
        return;

    f32 s = (isfinite(cyclesPerSec) && cyclesPerSec >= 0.0f) ? cyclesPerSec : 0.0f;
    Skeleton_setSpeedField(sk, s);
}

bool Skeleton_step(Skeleton *sk, f32 dtSeconds)
{
    if (!sk || !Skeleton_isAnimated(sk))
        return false;

    if (isfinite(dtSeconds) && dtSeconds > 0.0f) {
        f32 phase = Skeleton_phase(sk) + dtSeconds * Skeleton_speedField(sk);
        if (phase >= 1.0f)
            phase -= floorf(phase);
        if (phase < 0.0f)
            phase = 0.0f;

        Skeleton_setPhaseField(sk, phase);
        Panel *base = Skeleton_panel(sk);
        Rect r = (Panel_resolvedRect)(base);
        skeletonSyncShimmer(sk, r.width > 0.0f ? r.width : (Panel_width)(base),
                            r.height > 0.0f ? r.height : (Panel_height)(base));
    }

    return true;
}

fn Skeleton_onResolveLayout(Skeleton *sk, Rect resolvedRect)
{
    if (!sk)
        return;

    skeletonSyncShimmer(sk, resolvedRect.width, resolvedRect.height);
}
