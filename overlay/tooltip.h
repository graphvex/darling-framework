#ifndef DARLING_OVERLAY_TOOLTIP_H
#define DARLING_OVERLAY_TOOLTIP_H

/**
 * darling/overlay/tooltip.h -- hover-triggered floating pill Tooltip overlay.
 *
 * Attaches to any target Panel via Panel_onHover and Panel_onTick (0.35s
 * default delay, or immediate via Tooltip_showNow), mounting a non-modal,
 * non-pointer-intercepting pill into Frame_overlay(frame).
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"

#define TOOLTIP_TEXT_CAP          256u
#define TOOLTIP_DEFAULT_DELAY_SEC 0.35f

;;CLASSNAME("TooltipPlacement")

/**
 * Preferred placement side for Tooltip relative to its target Panel.
 *
 * TOOLTIP_TOP    - centered above target (flips below if clipped)
 * TOOLTIP_BOTTOM - centered below target (flips above if clipped)
 * TOOLTIP_LEFT   - vertically centered to the left of target
 * TOOLTIP_RIGHT  - vertically centered to the right of target
 */
typedef enum TooltipPlacement {
    TOOLTIP_TOP    = 0,
    TOOLTIP_BOTTOM = 1,
    TOOLTIP_LEFT   = 2,
    TOOLTIP_RIGHT  = 3
} TooltipPlacement;

;;CLASSNAME("Tooltip")

CLASS(Tooltip);
static inline Tooltip Tooltip_zero()
{
    Tooltip out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


/**
 * Allocates a Tooltip with the specified text and default 0.35s hover delay.
 * @param text initial tooltip text (may be nullptr)
 * @return newly allocated Tooltip, or nullptr on allocation failure
 */
Tooltip Tooltip_1(string text);

/**
 * Allocates a Tooltip with explicit text and hover delay in seconds.
 * @param text     initial tooltip text (may be nullptr)
 * @param delaySec hover delay in seconds (>= 0.0f)
 * @return newly allocated Tooltip, or nullptr on allocation failure
 */
Tooltip Tooltip_2(string text, f32 delaySec);

#define Tooltip(...) CONSTRUCTOR_DISPATCH(Tooltip, __VA_ARGS__)

/**
 * Detaches the Tooltip from any target/overlay and frees all owned memory.
 * @param tt tooltip instance to destroy
 */
fn Tooltip_destroy(Tooltip *tt);

/**
 * Returns the owned floating pill Panel for inspection or styling.
 * @param tt tooltip instance
 * @return floating pill Panel pointer, or nullptr if tt is nullptr
 */
;;GETTER
Panel Tooltip_panel(Tooltip tt);

/**
 * Attaches hover and tick watchers onto target so hovering displays the tooltip
 * inside Frame_overlay(frame) after delaySec seconds.
 * @param tt     tooltip instance
 * @param frame  host Frame owning OverlayRoot @param target target Panel whose hover triggers the tooltip
 */
fn Tooltip_attach(Tooltip tt, Frame frame, Panel target);

/**
 * Detaches the Tooltip from its current target Panel and hides it if open.
 * @param tt tooltip instance
 */
fn Tooltip_detach(Tooltip tt);

/**
 * Immediately mounts the Tooltip pill into Frame_overlay near its target Panel.
 * @param tt tooltip instance
 */
fn Tooltip_showNow(Tooltip tt);

/**
 * Hides the Tooltip and unmounts its pill Panel from Frame_overlay if open.
 * @param tt tooltip instance
 */
fn Tooltip_hide(Tooltip tt);

/**
 * Updates the displayed tooltip text and resizes the floating pill.
 * @param tt   tooltip instance
 * @param text new NUL-terminated text
 */
fn Tooltip_setText(Tooltip tt, string text);

/**
 * Returns the current tooltip text string.
 * @param tt tooltip instance
 * @return NUL-terminated tooltip text, or "" if tt is nullptr
 */
string Tooltip_text(Tooltip tt);

/**
 * Configures the hover delay duration in seconds before auto-showing.
 * @param tt       tooltip instance
 * @param delaySec hover delay in seconds (>= 0.0f)
 */
fn Tooltip_setDelay(Tooltip tt, f32 delaySec);

/**
 * Returns the configured hover delay duration in seconds.
 * @param tt tooltip instance
 * @return hover delay in seconds
 */
f32 Tooltip_delay(Tooltip tt);

/**
 * Sets the preferred placement side relative to the attached target Panel.
 * @param tt        tooltip instance
 * @param placement preferred TooltipPlacement
 */
fn Tooltip_setPlacement(Tooltip tt, TooltipPlacement placement);

/**
 * Queries whether the Tooltip pill is currently open in Frame_overlay.
 * @param tt tooltip instance
 * @return true while open, false otherwise
 */
bool Tooltip_isOpen(Tooltip tt);

#endif
