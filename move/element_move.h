#ifndef DARLING_MOVE_ELEMENT_MOVE_H
#define DARLING_MOVE_ELEMENT_MOVE_H

/**
 * darling/move/element_move.h -- Darling element motion controller built on
 * graphvex/ramon. Translates Panel movement, scale, rotation, opacity, color,
 * and 2D/3D Body physics into background SimLoop execution so the main thread
 * only reads published snapshots on paint.
 */

#include "vex.h"
#include "panel/panel.h"
#include "ramon.h"

;;CLASSNAME("ElementMove")

CLASS(ElementMove);
static inline ElementMove ElementMove_zero()
{
    ElementMove out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


ElementMove ElementMove_1(Panel panel);
ElementMove ElementMove_2(Panel panel, SimLoop loop);
#define ElementMove(...) CONSTRUCTOR_DISPATCH(ElementMove, __VA_ARGS__)
fn ElementMove_destroy(ElementMove *em);

/** High-level Darling motion verbs backed by ramon's SimLoop */
fn ElementMove_move(ElementMove em, f32 toX, f32 toY, f32 durationSec,
                    CurveKind kind, CurveDir dir);
fn ElementMove_moveSpring(ElementMove em, f32 toX, f32 toY,
                          f32 stiffness, f32 damping);
fn ElementMove_scale(ElementMove em, f32 toScaleX, f32 toScaleY,
                     f32 durationSec, CurveKind kind, CurveDir dir);
fn ElementMove_rotate(ElementMove em, f32 toDegZ, f32 durationSec,
                      CurveKind kind, CurveDir dir);
fn ElementMove_fade(ElementMove em, f32 toOpacity, f32 durationSec,
                    CurveKind kind, CurveDir dir);
fn ElementMove_color(ElementMove em, u32 toRGBA, f32 durationSec,
                     CurveKind kind, CurveDir dir);

/** Plug a Panel directly into a ramon 2D/3D physics Body */
fn ElementMove_attachBody(ElementMove em, Body body);
fn ElementMove_detachBody(ElementMove em);

/** Main-thread paint sync (reads snapshots only; returns true while active) */
bool ElementMove_sync(ElementMove em);
bool ElementMove_isActive(ElementMove em);
Panel ElementMove_panel(ElementMove em);
Body ElementMove_body(ElementMove em);

#endif
