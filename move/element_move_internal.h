#ifndef DARLING_MOVE_ELEMENT_MOVE_INTERNAL_H
#define DARLING_MOVE_ELEMENT_MOVE_INTERNAL_H

#include "move/element_move.h"

/**
 * Private state of ElementMove binding a Darling Panel to ramon Anim channels
 * and/or a ramon physics Body on a background SimLoop.
 *
 * Panel *panel        - borrowed target Panel
 * SimLoop *loop       - background SimLoop driving all channels
 * Anim *posAnim       - vec2f position animation channel
 * Anim *scaleAnim     - vec2f scale animation channel
 * Anim *rotAnim       - scalar Z rotation animation channel
 * Anim *opacityAnim   - scalar opacity animation channel
 * Anim *colorAnim     - RGBA8 background color animation channel
 * Body *body          - optional borrowed ramon physics Body
 * bool hasPosAnim     - true once posAnim has been commanded
 * bool hasScaleAnim   - true once scaleAnim has been commanded
 * bool hasRotAnim     - true once rotAnim has been commanded
 * bool hasOpacityAnim - true once opacityAnim has been commanded
 * bool hasColorAnim   - true once colorAnim has been commanded
 */
struct ElementMove {
    Panel *panel;
    SimLoop *loop;
    Anim *posAnim;
    Anim *scaleAnim;
    Anim *rotAnim;
    Anim *opacityAnim;
    Anim *colorAnim;
    Body *body;
    bool hasPosAnim;
    bool hasScaleAnim;
    bool hasRotAnim;
    bool hasOpacityAnim;
    bool hasColorAnim;
};

#endif
