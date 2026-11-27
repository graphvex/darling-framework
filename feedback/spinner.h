#ifndef DARLING_FEEDBACK_SPINNER_H
#define DARLING_FEEDBACK_SPINNER_H

/**
 * darling/feedback/spinner.h -- orbiting dot ring Spinner loading indicator.
 *
 * Embeds Panel at offset 0 with child orbital dot Panels animated via
 * Panel_onTick.
 */

#include "vex.h"
#include "panel/panel.h"

#define SPINNER_DEFAULT_SIZE  32.0f
#define SPINNER_DOT_COUNT     8u
#define SPINNER_DEFAULT_SPEED 1.25f

;;CLASSNAME("Spinner")

typedef struct Spinner Spinner;

/**
 * Allocates a Spinner with default size (32.0f).
 * @return newly allocated Spinner, or nullptr on allocation failure
 */
Spinner *Spinner_0();

/**
 * Allocates a Spinner with explicit square size.
 * @param size spinner width and height in Frame units
 * @return newly allocated Spinner, or nullptr on allocation failure
 */
Spinner *Spinner_1(f32 size);

#define Spinner(...) CONSTRUCTOR_DISPATCH(Spinner, __VA_ARGS__)

/**
 * Destroys a detached Spinner and its orbiting dot Panels.
 * @param sp spinner instance to destroy
 */
fn Spinner_destroy(Spinner *sp);

/**
 * Returns the embedded base Panel pointer for this Spinner.
 * @param sp spinner instance
 * @return base Panel pointer, or nullptr if sp is nullptr
 */
;;GETTER
Panel *Spinner_panel(const Spinner *sp);

/**
 * Sets the RGBA8 dot color of the Spinner.
 * @param sp   spinner instance
 * @param rgba packed RGBA8 color
 */
fn Spinner_setColor(Spinner *sp, u32 rgba);

/**
 * Returns the active RGBA8 dot color.
 * @param sp spinner instance
 * @return packed RGBA8 color
 */
u32 Spinner_color(const Spinner *sp);

/**
 * Sets the orbital rotation speed in cycles per second.
 * @param sp           spinner instance
 * @param cyclesPerSec rotation speed (>= 0.0f)
 */
fn Spinner_setSpeed(Spinner *sp, f32 cyclesPerSec);

/**
 * Returns the orbital speed in cycles per second.
 * @param sp spinner instance
 * @return rotation speed in cycles/sec
 */
f32 Spinner_speed(const Spinner *sp);

/**
 * Enables or pauses the Spinner's orbital animation.
 * @param sp       spinner instance
 * @param spinning true to animate, false to pause
 */
fn Spinner_setSpinning(Spinner *sp, bool spinning);

/**
 * Queries whether the Spinner is currently animating.
 * @param sp spinner instance
 * @return true if spinning, false if paused
 */
bool Spinner_isSpinning(const Spinner *sp);

/**
 * Returns the normalized orbital phase in [0.0, 1.0).
 * @param sp spinner instance
 * @return normalized phase
 */
f32 Spinner_phase(const Spinner *sp);

/**
 * Advances the Spinner orbital phase by dtSeconds and repositions dots.
 * @param sp        spinner instance
 * @param dtSeconds elapsed seconds (> 0)
 * @return true while spinning, false if paused
 */
bool Spinner_step(Spinner *sp, f32 dtSeconds);

/**
 * Repositions orbiting dots for the resolved square/rect bounds.
 * @param sp           spinner instance
 * @param resolvedRect resolved Panel rectangle
 */
fn Spinner_onResolveLayout(Spinner *sp, Rect resolvedRect);

#endif
