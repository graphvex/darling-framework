#ifndef DARLING_OVERLAY_POPOVER_H
#define DARLING_OVERLAY_POPOVER_H

/**
 * darling/overlay/popover.h -- click-anchored Popover overlay widget.
 *
 * Embeds Panel at offset 0 and mounts onto Frame_overlay(frame) with
 * outside-click light dismissal and automatic viewport clamping within
 * Frame_root(frame).
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"

#define POPOVER_DEFAULT_WIDTH  280.0f
#define POPOVER_DEFAULT_HEIGHT 180.0f
#define POPOVER_DEFAULT_GAP    6.0f

;;CLASSNAME("Popover")

typedef struct Popover Popover;

typedef fn (*PopoverCloseFn)(Popover *popover, any userdata);

/**
 * Allocates a Popover with default dimensions (280.0f x 180.0f).
 * @return newly allocated Popover, or nullptr on allocation failure
 */
Popover *Popover_0();

/**
 * Allocates a Popover with explicit width and height.
 * @param width  popover width in Frame units
 * @param height popover height in Frame units
 * @return newly allocated Popover, or nullptr on allocation failure
 */
Popover *Popover_2(f32 width, f32 height);

#define Popover(...) CONSTRUCTOR_DISPATCH(Popover, __VA_ARGS__)

/**
 * Closes the Popover if open and destroys the underlying Panel tree.
 * @param pop popover instance to destroy
 */
fn Popover_destroy(Popover *pop);

/**
 * Returns the embedded base Panel pointer for this Popover.
 * @param pop popover instance
 * @return base Panel pointer, or nullptr if pop is nullptr
 */
;;GETTER
Panel *Popover_panel(const Popover *pop);

/**
 * Replaces the Popover's mounted content Panel (detaching any previous one).
 * @param pop     popover instance
 * @param content content Panel to mount inside the Popover (or nullptr to clear)
 */
fn Popover_setContentRaw(Popover *pop, Panel *content);

#define Popover_setContent(pop, contentLike) \
    Popover_setContentRaw((pop), Panel_as(contentLike))

/**
 * Returns the currently bound content Panel inside the Popover.
 * @param pop popover instance
 * @return content Panel pointer, or nullptr if unset
 */
Panel *Popover_content(const Popover *pop);

/**
 * Opens the Popover anchored to anchor's resolved bounds, flipping vertically
 * if needed and clamping within Frame_root(frame).
 * @param pop    popover instance
 * @param frame  host Frame owning OverlayRoot
 * @param anchor target anchor Panel
 */
fn Popover_openFor(Popover *pop, Frame *frame, Panel *anchor);

/**
 * Opens the Popover at explicit (x, y) coordinates clamped inside Frame_root(frame).
 * @param pop   popover instance
 * @param frame host Frame owning OverlayRoot
 * @param x     desired left coordinate in Frame units
 * @param y     desired top coordinate in Frame units
 */
fn Popover_openAt(Popover *pop, Frame *frame, f32 x, f32 y);

/**
 * Closes the Popover and unmounts it from Frame_overlay if open.
 * @param pop popover instance
 */
fn Popover_close(Popover *pop);

/**
 * Queries whether the Popover is currently open in Frame_overlay.
 * @param pop popover instance
 * @return true while open, false otherwise
 */
bool Popover_isOpen(const Popover *pop);

/**
 * Sets the gap distance between anchor and Popover in Popover_openFor.
 * @param pop popover instance
 * @param gap spacing in Frame units (>= 0.0f)
 */
fn Popover_setGap(Popover *pop, f32 gap);

/**
 * Registers a callback fired whenever the Popover closes or light-dismisses.
 * @param pop      popover instance
 * @param cb       close callback
 * @param userdata caller context pointer
 */
fn Popover_onClose(Popover *pop, PopoverCloseFn cb, any userdata);

#endif
