#ifndef DARLING_SCENE_PANEL_H
#define DARLING_SCENE_PANEL_H

/**
 * darling/panel/scene_panel.h -- live interactive 3D ScenePanel inheriting
 * Panel at offset 0 and backed by meld MeldView, SceneImageRing, Camera,
 * Transform, and FloatingOrigin.
 */

#include "vex.h"
#include "meld.h"
#include "panel/panel.h"

;;CLASSNAME("ScenePanel")

typedef struct ScenePanel ScenePanel;

/**
 * Constructs a default-sized ScenePanel (520x360) inheriting Panel at offset 0.
 * @return owned ScenePanel pointer, or nullptr on allocation failure
 */
ScenePanel *ScenePanel_0();

/**
 * Constructs a ScenePanel of width x height inheriting Panel at offset 0.
 * @param width  initial panel width in Frame units
 * @param height initial panel height in Frame units
 * @return owned ScenePanel pointer, or nullptr on allocation failure
 */
ScenePanel *ScenePanel_2(f32 width, f32 height);
#define ScenePanel(...) CONSTRUCTOR_DISPATCH(ScenePanel, __VA_ARGS__)

/**
 * Destroys a detached ScenePanel and releases SceneImageRing + VideoArena slots.
 * @param sp target ScenePanel
 */
fn ScenePanel_destroy(ScenePanel *sp);

/**
 * Returns the embedded base Panel pointer at offset 0.
 * @param sp target ScenePanel
 * @return base Panel pointer, or nullptr if sp is nullptr
 */
Panel *ScenePanel_panel(const ScenePanel *sp);

/**
 * Binds a Graphics device and VideoArena for triple-buffered SceneImageRing
 * allocation and renders the first live 3D frame.
 * @param sp    target ScenePanel
 * @param g     borrowed Graphics context
 * @param arena borrowed VideoArena backing SceneImage slots
 */
fn ScenePanel_bindGraphics(ScenePanel *sp, Graphics *g, VideoArena *arena);

/**
 * Sets orbit camera yaw/pitch angles in degrees and orbit radius.
 * @param sp       target ScenePanel
 * @param yawDeg   horizontal orbit angle in degrees
 * @param pitchDeg vertical orbit angle in degrees (clamped [-85, 85])
 * @param distance orbit radius from origin (clamped [1.8, 32.0])
 */
fn ScenePanel_setOrbit(ScenePanel *sp, f32 yawDeg, f32 pitchDeg, f32 distance);

/**
 * Enables or disables automatic scene rotation during Frame ticks.
 * @param sp      target ScenePanel
 * @param enabled true to rotate continuously
 */
fn ScenePanel_setAutoSpin(ScenePanel *sp, bool enabled);

/**
 * Queries whether automatic rotation is enabled.
 * @param sp target ScenePanel
 * @return true when auto-spin is active
 */
bool ScenePanel_autoSpin(const ScenePanel *sp);

/**
 * Enables or disables wireframe rendering mode.
 * @param sp        target ScenePanel
 * @param wireframe true for glowing wireframe edges, false for shaded faces
 */
fn ScenePanel_setWireframe(ScenePanel *sp, bool wireframe);

/**
 * Queries whether wireframe mode is enabled.
 * @param sp target ScenePanel
 * @return true when wireframe mode is active
 */
bool ScenePanel_wireframe(const ScenePanel *sp);

/**
 * Synchronously renders one live 3D frame into the next SceneImageRing slot,
 * publishes it via SceneImageRing_publishNext, acquires it, and attaches it.
 * @param sp target ScenePanel
 */
fn ScenePanel_renderFrameNow(ScenePanel *sp);

/**
 * Returns the version stamp of the newest published/acquired SceneImage.
 * @param sp target ScenePanel
 * @return monotonic version number (0 before first render)
 */
u64 ScenePanel_publishedVersion(const ScenePanel *sp);

/**
 * Returns a mutable pointer to the embedded meld MeldView.
 * @param sp target ScenePanel
 * @return pointer to MeldView, or nullptr if sp is nullptr
 */
MeldView *ScenePanel_meldView(ScenePanel *sp);

#endif
