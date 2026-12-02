#ifndef DARLING_PANEL_KEY_OVERLAY_PANEL_H
#define DARLING_PANEL_KEY_OVERLAY_PANEL_H

/**
 * darling/test/pages/events/key_overlay_panel.h -- custom demo rising-bar key
 * visualizer built over public Panel + Key_addLiveEvent (not a core widget).
 *
 * Subscribes each configured key column directly to vexspoke's Key_addLiveEvent
 * so rising note bars grow upward with sub-millisecond hardware timestamp
 * accuracy while keys are held, detach cleanly on release, and scroll upward
 * with top-edge fade alongside live KPS, Peak KPS, and total press counters.
 * Parks automatically at 0% CPU/GPU once no keys are held and all rising bars
 * have scrolled out of view.
 */

#include "vex.h"
#include "panel/panel.h"
#include "vexspoke/input/key.h"

;;CLASSNAME("KeyOverlayPanel")

typedef struct KeyOverlayPanel KeyOverlayPanel;

/**
 * Constructs a default-sized KeyOverlayPanel (380x640) inheriting ContentPanel.
 * @return owned KeyOverlayPanel pointer, or nullptr on allocation failure
 */
KeyOverlayPanel *KeyOverlayPanel_0();

/**
 * Constructs a KeyOverlayPanel of width x height inheriting ContentPanel.
 * @param width  initial panel width in Frame units
 * @param height initial panel height in Frame units
 * @return owned KeyOverlayPanel pointer, or nullptr on allocation failure
 */
KeyOverlayPanel *KeyOverlayPanel_2(f32 width, f32 height);
#define KeyOverlayPanel(...) CONSTRUCTOR_DISPATCH(KeyOverlayPanel, __VA_ARGS__)

/**
 * Destroys a detached KeyOverlayPanel and unregisters all live key watchers.
 * @param ko target KeyOverlayPanel
 */
fn KeyOverlayPanel_destroy(KeyOverlayPanel *ko);

/**
 * Returns the embedded base Panel pointer at offset 0.
 * @param ko target KeyOverlayPanel
 * @return base Panel pointer, or nullptr
 */
Panel *KeyOverlayPanel_panel(const KeyOverlayPanel *ko);

/**
 * Adds a watched key column to the overlay and subscribes it to Key_addLiveEvent.
 * @param ko      target KeyOverlayPanel
 * @param keyCode cross-platform KEY_* code to watch
 * @param label   short display text on the keycap (e.g. "D", "F", "J", "K")
 * @param color   RGBA highlight and rising-bar color
 * @return true when column was added (up to 8 columns)
 */
bool KeyOverlayPanel_addKey(KeyOverlayPanel *ko, i32 keyCode, string label, u32 color);

/**
 * Sets the upward rising-bar scroll speed in Frame units per second (default 340).
 * @param ko          target KeyOverlayPanel
 * @param pxPerSecond upward bar speed (> 0)
 */
fn KeyOverlayPanel_setBarSpeed(KeyOverlayPanel *ko, f32 pxPerSecond);

/**
 * Returns the configured upward bar speed in Frame units per second.
 * @param ko target KeyOverlayPanel
 * @return bar speed
 */
f32 KeyOverlayPanel_barSpeed(const KeyOverlayPanel *ko);

/**
 * Clears active bars, KPS history, peak KPS, and per-key hit counters.
 * @param ko target KeyOverlayPanel
 */
fn KeyOverlayPanel_reset(KeyOverlayPanel *ko);

/**
 * Returns the number of configured key columns.
 * @param ko target KeyOverlayPanel
 * @return column count
 */
u32 KeyOverlayPanel_keyCount(const KeyOverlayPanel *ko);

/**
 * Returns the current rolling 1-second Keys Per Second (KPS) count.
 * @param ko target KeyOverlayPanel
 * @return current KPS
 */
u32 KeyOverlayPanel_kps(const KeyOverlayPanel *ko);

/**
 * Returns the highest 1-second KPS observed since construction or reset.
 * @param ko target KeyOverlayPanel
 * @return peak KPS
 */
u32 KeyOverlayPanel_peakKps(const KeyOverlayPanel *ko);

/**
 * Returns total physical key presses recorded across all columns.
 * @param ko target KeyOverlayPanel
 * @return total press count
 */
u32 KeyOverlayPanel_totalPresses(const KeyOverlayPanel *ko);

#endif
