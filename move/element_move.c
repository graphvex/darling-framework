#include "vex.h"
#include "re/type/re_type.h"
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
 * public   ElementMove_2(...)        binds Panel to explicit SimLoop * --FUNCTIONS----------------------------
 * public   ElementMove_destroy(...)  frees owned Anim channels and wrapper
 * public   ElementMove_move(...)     curve-eased XY move on background thread
 * public   ElementMove_moveSpring(...) spring-driven XY move
 * public   ElementMove_scale(...)    curve-eased XY scale
 * public   ElementMove_rotate(...)   curve-eased Z rotation
 * public   ElementMove_fade(...)     curve-eased opacity fade
 * public   ElementMove_color(...)    curve-eased RGBA8 background transition
 * public   ElementMove_attachBody(...) plugs Panel into a ramon Body public   ElementMove_sync(...)     copies latest ramon snapshots to Panel ============================================================================
 */

;;GETTER
static Panel emPanel(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).panel;
}

;;GETTER
static SimLoop emLoop(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return SimLoop_zero();

    return (*d).loop;
}

;;SETTER
static fn emSetTarget(ElementMove e, Panel panel, SimLoop loop)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).panel = panel;
    (*d).loop = loop;
}

;;GETTER
static Anim emPosAnim(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Anim_zero();

    return (*d).posAnim;
}

;;SETTER
static fn emSetPosAnim(ElementMove e, Anim a, bool active)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).posAnim = a;
    (*d).hasPosAnim = active;
}

;;GETTER
static bool emHasPos(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasPosAnim;
}

;;GETTER
static Anim emScaleAnim(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Anim_zero();

    return (*d).scaleAnim;
}

;;SETTER
static fn emSetScaleAnim(ElementMove e, Anim a, bool active)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).scaleAnim = a;
    (*d).hasScaleAnim = active;
}

;;GETTER
static bool emHasScale(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasScaleAnim;
}

;;GETTER
static Anim emRotAnim(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Anim_zero();

    return (*d).rotAnim;
}

;;SETTER
static fn emSetRotAnim(ElementMove e, Anim a, bool active)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).rotAnim = a;
    (*d).hasRotAnim = active;
}

;;GETTER
static bool emHasRot(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasRotAnim;
}

;;GETTER
static Anim emOpacityAnim(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Anim_zero();

    return (*d).opacityAnim;
}

;;SETTER
static fn emSetOpacityAnim(ElementMove e, Anim a, bool active)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).opacityAnim = a;
    (*d).hasOpacityAnim = active;
}

;;GETTER
static bool emHasOpacity(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasOpacityAnim;
}

;;GETTER
static Anim emColorAnim(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Anim_zero();

    return (*d).colorAnim;
}

;;SETTER
static fn emSetColorAnim(ElementMove e, Anim a, bool active)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return;

    (*d).colorAnim = a;
    (*d).hasColorAnim = active;
}

;;GETTER
static bool emHasColor(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasColorAnim;
}

;;GETTER
static Body emBody(ElementMove e)
{
    ElementMoveData *d = e.pointer;
    if (!d || d == FREED)
        return Body_zero();

    return (*d).body;
}

;;SETTER
static fn emSetBody(ElementMove e, Body b)
{
    ElementMoveData *d = e.pointer;
    if (d && d != FREED)
        (*d).body = b;
}

;;CONSTRUCTOR
ElementMove ElementMove_2(Panel panel, SimLoop loop)
{
    if (!panel.pointer)
        return ElementMove_zero();

    SimLoop targetLoop = loop.pointer ? loop : SimLoop_default();
    if (!targetLoop.pointer)
        return ElementMove_zero();

    ElementMoveData *d = (ElementMoveData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ElementMoveData));
    if (!d)
        return ElementMove_zero();

    memset(d, 0, sizeof(ElementMoveData));
    ElementMove em = ElementMove_zero();
    em.id = TYPE_BYTE_ARRAY;
    em.pointer = d;
    emSetTarget(em, panel, targetLoop);
    return em;
}

;;CONSTRUCTOR
ElementMove ElementMove_1(Panel panel)
{
    SimLoop emptyLoop;
    emptyLoop.id = 0;
    emptyLoop.pointer = nullptr;
    return ElementMove_2(panel, emptyLoop);
}

;;DECONSTRUCT
fn ElementMove_destroy(ElementMove *em)
{
    if (!em)
        return;
    ElementMove _h = *em;
    if (!_h.pointer)
        return;

    Anim aPos = emPosAnim(*em);
    Anim_destroy(&aPos);
    Anim aScale = emScaleAnim(*em);
    Anim_destroy(&aScale);
    Anim aRot = emRotAnim(*em);
    Anim_destroy(&aRot);
    Anim aOp = emOpacityAnim(*em);
    Anim_destroy(&aOp);
    Anim aCol = emColorAnim(*em);
    Anim_destroy(&aCol);
    (discard) Object_free(*em);
}

fn ElementMove_move(ElementMove em, f32 toX, f32 toY, f32 durationSec,
                    CurveKind kind, CurveDir dir)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    vec2f from = vec2f(Panel_locationX(p), Panel_locationY(p));
    vec2f to = vec2f(toX, toY);
    Anim a = emPosAnim(em);
    if (!a.pointer) {
        a = Anim_vec2(from, to, durationSec, kind, dir);
        if (!a.pointer)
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

fn ElementMove_moveSpring(ElementMove em, f32 toX, f32 toY,
                          f32 stiffness, f32 damping)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    vec2f from = vec2f(Panel_locationX(p), Panel_locationY(p));
    vec2f to = vec2f(toX, toY);
    Anim a = emPosAnim(em);
    if (!a.pointer) {
        a = Anim_vec2(from, to, 0.8f, CURVE_EASE, CURVE_OUT);
        if (!a.pointer)
            return;
        (discard) Anim_attach(a, emLoop(em));
    } else {
        Anim_setVec2Range(a, from, to);
    }
    Anim_setSpring(a, stiffness, damping);
    emSetPosAnim(em, a, true);
    Anim_restart(a);
}

fn ElementMove_scale(ElementMove em, f32 toScaleX, f32 toScaleY,
                     f32 durationSec, CurveKind kind, CurveDir dir)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    vec2f from = vec2f(Panel_scaleX(p), Panel_scaleY(p));
    vec2f to = vec2f(toScaleX, toScaleY);
    Anim a = emScaleAnim(em);
    if (!a.pointer) {
        a = Anim_vec2(from, to, durationSec, kind, dir);
        if (!a.pointer)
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

fn ElementMove_rotate(ElementMove em, f32 toDegZ, f32 durationSec,
                      CurveKind kind, CurveDir dir)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    f32 from = Panel_rotation(p);
    Anim a = emRotAnim(em);
    if (!a.pointer) {
        a = Anim(from, toDegZ, durationSec, kind, dir);
        if (!a.pointer)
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

fn ElementMove_fade(ElementMove em, f32 toOpacity, f32 durationSec,
                    CurveKind kind, CurveDir dir)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    f32 from = Panel_opacity(p);
    Anim a = emOpacityAnim(em);
    if (!a.pointer) {
        a = Anim(from, toOpacity, durationSec, kind, dir);
        if (!a.pointer)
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

fn ElementMove_color(ElementMove em, u32 toRGBA, f32 durationSec,
                     CurveKind kind, CurveDir dir)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return;

    u32 from = Panel_backgroundColor(p);
    Anim a = emColorAnim(em);
    if (!a.pointer) {
        a = Anim_color(from, toRGBA, durationSec, kind, dir);
        if (!a.pointer)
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

fn ElementMove_attachBody(ElementMove em, Body body)
{
    if (!em.pointer)
        return;

    emSetBody(em, body);
}

fn ElementMove_detachBody(ElementMove em)
{
    if (!em.pointer)
        return;

    Body emptyBody;
    emptyBody.id = 0;
    emptyBody.pointer = nullptr;
    emSetBody(em, emptyBody);
}

bool ElementMove_sync(ElementMove em)
{
    Panel p = emPanel(em);
    if (!em.pointer || !p.pointer)
        return false;

    bool active = false;

    Body b = emBody(em);
    if (b.pointer) {
        vec3f pos = Body_position(b);
        f32 halfW = Panel_width(p) * 0.5f;
        f32 halfH = Panel_height(p) * 0.5f;
        Panel_setLocation(p, vec3f_x(pos) - halfW, vec3f_y(pos) - halfH);
        if (Body_kind(b) != BODY_STATIC && !Body_isSleeping(b))
            active = true;
    } else if (emHasPos(em) && emPosAnim(em).pointer) {
        Anim a = emPosAnim(em);
        vec2f pos = Anim_vec2Value(a);
        Panel_setLocation(p, vec2f_x(pos), vec2f_y(pos));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasScale(em) && emScaleAnim(em).pointer) {
        Anim a = emScaleAnim(em);
        vec2f sc = Anim_vec2Value(a);
        Panel_setScale(p, vec2f_x(sc), vec2f_y(sc));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasRot(em) && emRotAnim(em).pointer) {
        Anim a = emRotAnim(em);
        Panel_setRotation(p, Anim_value(a));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasOpacity(em) && emOpacityAnim(em).pointer) {
        Anim a = emOpacityAnim(em);
        Panel_setOpacity(p, Anim_value(a));
        if (Anim_isRunning(a))
            active = true;
    }

    if (emHasColor(em) && emColorAnim(em).pointer) {
        Anim a = emColorAnim(em);
        Panel_setBackground(p, Anim_colorValue(a));
        if (Anim_isRunning(a))
            active = true;
    }

    return active;
}

bool ElementMove_isActive(ElementMove em)
{
    if (!em.pointer)
        return false;

    Body b = emBody(em);
    if (b.pointer && Body_kind(b) != BODY_STATIC && !Body_isSleeping(b))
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

Panel ElementMove_panel(ElementMove em)
{
    return emPanel(em);
}

Body ElementMove_body(ElementMove em)
{
    return emBody(em);
}
