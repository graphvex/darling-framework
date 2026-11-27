#ifndef DARLING_FEEDBACK_SKELETON_H
#define DARLING_FEEDBACK_SKELETON_H

/**
 * darling/feedback/skeleton.h -- animated shimmer Skeleton placeholder widget.
 *
 * Embeds Panel at offset 0 with a clipped child gradient shimmer bar animated
 * left-to-right via Panel_onTick and Panel_setBackgroundGradient.
 */

#include "vex.h"
#include "panel/panel.h"

#define SKELETON_DEFAULT_WIDTH  220.0f
#define SKELETON_DEFAULT_HEIGHT 18.0f
#define SKELETON_SHIMMER_SPEED  0.75f

;;CLASSNAME("Skeleton")

typedef struct Skeleton Skeleton;

/**
 * Allocates a Skeleton placeholder with default dimensions (220.0f x 18.0f).
 * @return newly allocated Skeleton, or nullptr on allocation failure
 */
Skeleton *Skeleton_0();

/**
 * Allocates a square Skeleton placeholder with side length size.
 * @param size width and height in Frame units
 * @return newly allocated Skeleton, or nullptr on allocation failure
 */
Skeleton *Skeleton_1(f32 size);

/**
 * Allocates a Skeleton placeholder with explicit width and height.
 * @param width  placeholder width in Frame units
 * @param height placeholder height in Frame units
 * @return newly allocated Skeleton, or nullptr on allocation failure
 */
Skeleton *Skeleton_2(f32 width, f32 height);

#define Skeleton(...) CONSTRUCTOR_DISPATCH(Skeleton, __VA_ARGS__)

/**
 * Destroys a detached Skeleton and its shimmer child Panel.
 * @param sk skeleton instance to destroy
 */
fn Skeleton_destroy(Skeleton *sk);

/**
 * Returns the embedded base Panel pointer for this Skeleton.
 * @param sk skeleton instance
 * @return base Panel pointer, or nullptr if sk is nullptr
 */
;;GETTER
Panel *Skeleton_panel(const Skeleton *sk);

/**
 * Configures whether the Skeleton renders as a circle/pill (radius = min(w,h)/2).
 * @param sk     skeleton instance
 * @param circle true for circular/pill shape, false for standard rounded rect
 */
fn Skeleton_setCircle(Skeleton *sk, bool circle);

/**
 * Queries whether circular/pill corner radius mode is enabled.
 * @param sk skeleton instance
 * @return true if circle mode is active
 */
bool Skeleton_isCircle(const Skeleton *sk);

/**
 * Enables or pauses the left-to-right shimmer animation.
 * @param sk       skeleton instance
 * @param animated true to animate shimmer, false to pause
 */
fn Skeleton_setAnimated(Skeleton *sk, bool animated);

/**
 * Queries whether the shimmer animation is active.
 * @param sk skeleton instance
 * @return true if animated
 */
bool Skeleton_isAnimated(const Skeleton *sk);

/**
 * Customizes the base track and shimmer highlight RGBA8 colors.
 * @param sk            skeleton instance
 * @param baseRGBA      track background RGBA8 color
 * @param highlightRGBA shimmer peak RGBA8 color
 */
fn Skeleton_setColors(Skeleton *sk, u32 baseRGBA, u32 highlightRGBA);

/**
 * Configures shimmer sweep frequency in cycles per second.
 * @param sk           skeleton instance
 * @param cyclesPerSec shimmer speed (>= 0.0f)
 */
fn Skeleton_setSpeed(Skeleton *sk, f32 cyclesPerSec);

/**
 * Returns normalized shimmer sweep phase in [0.0, 1.0).
 * @param sk skeleton instance
 * @return normalized phase
 */
f32 Skeleton_phase(const Skeleton *sk);

/**
 * Advances the shimmer sweep animation by dtSeconds.
 * @param sk        skeleton instance
 * @param dtSeconds elapsed seconds (> 0)
 * @return true while animated, false if paused
 */
bool Skeleton_step(Skeleton *sk, f32 dtSeconds);

/**
 * Synchronizes shimmer geometry and circular radius with resolvedRect.
 * @param sk           skeleton instance
 * @param resolvedRect resolved Panel rectangle
 */
fn Skeleton_onResolveLayout(Skeleton *sk, Rect resolvedRect);

#endif
