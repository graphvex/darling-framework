#include "vex.h"
#include "move/element_move_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ElementMove (graphvex/darling/move/element_move.c)
 * ============================================================================
 * Darling-native motion controller wrapping graphvex/ramon. Exposes direct
 * UI element verbs (move, moveSpring, scale, rotate, fade, color, attachBody)
 * while delegating all curve evaluation, spring integration, and 2D/3D body
 * physics to ramon's background SimLoop thread.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ElementMove (darling/move/element_move.c)
 * ============================================================================
 * Bridges a Darling Panel with ramon Anim channels and/or a ramon Body.
 *
 * --CONSTRUCTORS-------------------------
 * public   ElementMove_1(...)        binds Panel to SimLoop_default()
 * public   ElementMove_2(...)        binds Panel to explicit SimLoop
 *
 * --FUNCTIONS----------------------------
 * public   ElementMove_destroy(...)  frees owned Anim channels and wrapper
 * public   ElementMove_move(...)     curve-eased XY move on background thread
 * public   ElementMove_moveSpring(...) spring-driven XY move
 * public   ElementMove_scale(...)    curve-eased XY scale
 * public   ElementMove_rotate(...)   curve-eased Z rotation
 * public   ElementMove_fade(...)     curve-eased opacity fade
 * public   ElementMove_color(...)    curve-eased RGBA8 background transition
 * public   ElementMove_attachBody(...) plugs Panel into a ramon Body
 * public   ElementMove_sync(...)     copies latest ramon snapshots to Panel
 * ============================================================================
 */

;;GETTER
static Panel *emPanel(const ElementMove *e)
{
    return e ? (*e).panel : nullptr;
}

;;GETTER
static SimLoop *emLoop(const ElementMove *e)
{
    return e ? (*e).loop : nullptr;
}

;;SETTER
static fn emSetTarget(ElementMove *e, Panel *panel, SimLoop *loop)
{
    if (!e)
        return;

    (*e).panel = panel;
    (*e).loop = loop;
}

;;GETTER
static Anim *emPosAnim(const ElementMove *e)
{
    return e ? (*e).posAnim : nullptr;
}

;;SETTER
static fn emSetPosAnim(ElementMove *e, Anim *a, bool active)
{
    if (!e)
        return;

    (*e).posAnim = a;
    (*e).hasPosAnim = active;
}

;;GETTER
static bool emHasPos(const ElementMove *e)
{
    return e ? (*e).hasPosAnim : false;
}

;;GETTER
static Anim *emScaleAnim(const ElementMove *e)
{
    return e ? (*e).scaleAnim : nullptr;
}

;;SETTER
static fn emSetScaleAnim(ElementMove *e, Anim *a, bool active)
{
    if (!e)
        return;

    (*e).scaleAnim = a;
    (*e).hasScaleAnim = active;
}

;;GETTER
static bool emHasScale(const ElementMove *e)
{
    return e ? (*e).hasScaleAnim : false;
}

;;GETTER
static Anim *emRotAnim(const ElementMove *e)
{
    return e ? (*e).rotAnim : nullptr;
}

;;SETTER
static fn emSetRotAnim(ElementMove *e, Anim *a, bool active)
{
    if (!e)
        return;

    (*e).rotAnim = a;
    (*e).hasRotAnim = active;
}

;;GETTER
static bool emHasRot(const ElementMove *e)
{
    return e ? (*e).hasRotAnim : false;
}

;;GETTER
static Anim *emOpacityAnim(const ElementMove *e)
{
    return e ? (*e).opacityAnim : nullptr;
}

;;SETTER
static fn emSetOpacityAnim(ElementMove *e, Anim *a, bool active)
{
    if (!e)
        return;

    (*e).opacityAnim = a;
    (*e).hasOpacityAnim = active;
}

;;GETTER
static bool emHasOpacity(const ElementMove *e)
{
    return e ? (*e).hasOpacityAnim : false;
}

;;GETTER
static Anim *emColorAnim(const ElementMove *e)
{
    return e ? (*e).colorAnim : nullptr;
}

;;SETTER
static fn emSetColorAnim(ElementMove *e, Anim *a, bool active)
{
    if (!e)
        return;

    (*e).colorAnim = a;
    (*e).hasColorAnim = active;
}

;;GETTER
static bool emHasColor(const ElementMove *e)
{
    return e ? (*e).hasColorAnim : false;
}

;;GETTER
static Body *emBody(const ElementMove *e)
{
    return e ? (*e).body : nullptr;
}

;;SETTER
static fn emSetBody(ElementMove *e, Body *b)
{
    if (e)
        (*e).body = b;
}

;;CONSTRUCTOR
ElementMove *ElementMove_2(Panel *panel, SimLoop *loop)
{
    if (!panel)
        return nullptr;

    SimLoop *targetLoop = loop ? loop : SimLoop_default();
    if (!targetLoop)
        return nullptr;

    ElementMove *em = (ElementMove*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ElementMove));
    if (!em)
        return nullptr;

    memset(em, 0, sizeof(ElementMove));
    emSetTarget(em, panel, targetLoop);
    return em;
}

;;CONSTRUCTOR
ElementMove *ElementMove_1(Panel *panel)
{
    return ElementMove_2(panel, nullptr);
}

;;DECONSTRUCT
fn ElementMove_destroy(ElementMove *em)
{
    if (!em)
        return;

    Anim_destroy(emPosAnim(em));
    Anim_destroy(emScaleAnim(em));
    Anim_destroy(emRotAnim(em));
    Anim_destroy(emOpacityAnim(em));
    Anim_destroy(emColorAnim(em));
    MemoryArena_free(Darling_arena(), em);
}

fn ElementMove_move(ElementMove *em, f32 toX, f32 toY, f32 durationSec,
                    CurveKind kind, CurveDir dir)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    vec2f from = vec2f(Panel_locationX(p), Panel_locationY(p));
    vec2f to = vec2f(toX, toY);
    Anim *a = emPosAnim(em);
    if (!a) {
        a = Anim_vec2(from, to, durationSec, kind, dir);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setVec2Range(a, from, to);
        Anim_setDuration(a, durationSec);
        Anim_setCurve(a, kind, dir);
    }
    emSetPosAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_moveSpring(ElementMove *em, f32 toX, f32 toY,
                          f32 stiffness, f32 damping)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    vec2f from = vec2f(Panel_locationX(p), Panel_locationY(p));
    vec2f to = vec2f(toX, toY);
    Anim *a = emPosAnim(em);
    if (!a) {
        a = Anim_vec2(from, to, 0.8f, CURVE_EASE, CURVE_OUT);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setVec2Range(a, from, to);
    }
    Anim_setSpring(a, stiffness, damping);
    emSetPosAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_scale(ElementMove *em, f32 toScaleX, f32 toScaleY,
                     f32 durationSec, CurveKind kind, CurveDir dir)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    vec2f from = vec2f(Panel_scaleX(p), Panel_scaleY(p));
    vec2f to = vec2f(toScaleX, toScaleY);
    Anim *a = emScaleAnim(em);
    if (!a) {
        a = Anim_vec2(from, to, durationSec, kind, dir);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setVec2Range(a, from, to);
        Anim_setDuration(a, durationSec);
        Anim_setCurve(a, kind, dir);
    }
    emSetScaleAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_rotate(ElementMove *em, f32 toDegZ, f32 durationSec,
                      CurveKind kind, CurveDir dir)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    f32 from = Panel_rotation(p);
    Anim *a = emRotAnim(em);
    if (!a) {
        a = Anim(from, toDegZ, durationSec, kind, dir);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setRange(a, from, toDegZ);
        Anim_setDuration(a, durationSec);
        Anim_setCurve(a, kind, dir);
    }
    emSetRotAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_fade(ElementMove *em, f32 toOpacity, f32 durationSec,
                    CurveKind kind, CurveDir dir)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    f32 from = Panel_opacity(p);
    Anim *a = emOpacityAnim(em);
    if (!a) {
        a = Anim(from, toOpacity, durationSec, kind, dir);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setRange(a, from, toOpacity);
        Anim_setDuration(a, durationSec);
        Anim_setCurve(a, kind, dir);
    }
    emSetOpacityAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_color(ElementMove *em, u32 toRGBA, f32 durationSec,
                     CurveKind kind, CurveDir dir)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return;

    u32 from = Panel_backgroundColor(p);
    Anim *a = emColorAnim(em);
    if (!a) {
        a = Anim_color(from, toRGBA, durationSec, kind, dir);
        if (!a)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setColorRange(a, from, toRGBA);
        Anim_setDuration(a, durationSec);
        Anim_setCurve(a, kind, dir);
    }
    emSetColorAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_attachBody(ElementMove *em, Body *body)
{
    if (!em)
        return;

    emSetBody(em, body);
}

fn ElementMove_detachBody(ElementMove *em)
{
    if (!em)
        return;

    emSetBody(em, nullptr);
}

bool ElementMove_sync(ElementMove *em)
{
    Panel *p = emPanel(em);
    if (!em || !p)
        return false;

    bool active = false;

    Body *b = emBody(em);
    if (b) {
        vec3f pos = Body_position(b);
        f32 halfW = Panel_width(p) * 0.5f;
        f32 halfH = Panel_height(p) * 0.5f;
        Panel_setLocation(p, vec3f_x(pos) - halfW, vec3f_y(pos) - halfH);
        if (Body_kind(b) != BODY_STATIC && !Body_isSleeping(b))
            active = true;
    } else if (emHasPos(em) && emPosAnim(em)) {
        Anim *a = emPosAnim(em);
        vec2f pos = Anim_vec2Value(a);
        Panel_setLocation(p, vec2f_x(pos), vec2f_y(pos));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasScale(em) && emScaleAnim(em)) {
        Anim *a = emScaleAnim(em);
        vec2f sc = Anim_vec2Value(a);
        Panel_setScale(p, vec2f_x(sc), vec2f_y(sc));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasRot(em) && emRotAnim(em)) {
        Anim *a = emRotAnim(em);
        Panel_setRotation(p, Anim_value(a));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasOpacity(em) && emOpacityAnim(em)) {
        Anim *a = emOpacityAnim(em);
        Panel_setOpacity(p, Anim_value(a));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasColor(em) && emColorAnim(em)) {
        Anim *a = emColorAnim(em);
        Panel_setBackground(p, Anim_colorValue(a));
        if (Anim_isRunning(a))
            active = true;
    }

    return active;
}

bool ElementMove_isActive(const ElementMove *em)
{
    if (!em)
        return false;

    Body *b = emBody(em);
    if (b && Body_kind(b) != BODY_STATIC && !Body_isSleeping(b))
        return true;
    if (emHasPos(em) && Anim_isRunning(emPosAnim(em)))
        return true;
    if (emHasScale(em) && Anim_isRunning(emScaleAnim(em)))
        return true;
    if (emHasRot(em) && Anim_isRunning(emRotAnim(em)))
        return true;
    if (emHasOpacity(em) && Anim_isRunning(emOpacityAnim(em)))
        return true;
    if (emHasColor(em) && Anim_isRunning(emColorAnim(em)))
        return true;

    return false;
}

Panel *ElementMove_panel(const ElementMove *em)
{
    return emPanel(em);
}

Body *ElementMove_body(const ElementMove *em)
{
    return emBody(em);
}
