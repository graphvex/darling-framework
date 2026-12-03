#ifndef DARLING_SCENE_PANEL_H
#define DARLING_SCENE_PANEL_H

/**
 * darling/panel/scene_panel.h -- live interactive 3D ScenePanel inheriting
 * Panel at offset 0 and backed by meld MeldView, 3-slot SceneImageRing,
 * off-thread GPU MeldSceneGpu + MeldSceneLane, and middle-center scissoring.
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
 * Destroys a detached ScenePanel and stops its MeldSceneLane and GPU ring.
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
 * Sets the fixed backing resolution for the 3-slot GPU SceneImageRing before
 * ScenePanel_bindGraphics (e.g. monitor physical LCD glass width x height).
 * @param sp     target ScenePanel
 * @param width  fixed GPU render width in pixels
 * @param height fixed GPU render height in pixels
 */
fn ScenePanel_setRenderResolution(ScenePanel *sp, u32 width, u32 height);

/**
 * Binds the host Graphics context, attaches meld's isolated ScenePool for
 * zero-copy sampling, allocates the 3-slot GPU SceneImageRing once at fixed
 * resolution, creates the off-thread MeldSceneLane, and renders frame 0.
 * @param sp    target ScenePanel
 * @param g     borrowed host Graphics context
 * @param arena borrowed host ImageArena (retained for API compatibility)
 */
fn ScenePanel_bindGraphics(ScenePanel *sp, Graphics *g, ImageArena *arena);

/**
 * Controls on-demand visibility parking for the off-thread MeldSceneLane.
 * When false, the GPU render lane parks at 0% CPU and 0% GPU while keeping
 * the latest SceneImage pinned for instant paint on return.
 * @param sp      target ScenePanel
 * @param visible true when panel is visible on screen, false when hidden
 */
fn ScenePanel_setDemand(ScenePanel *sp, bool visible);

/**
 * Sets the GPU frame rate cap for the off-thread MeldSceneLane (default 120).
 * Passing <= 0.0f truly uncaps the lane (zero inter-frame timer sleep) while
 * still parking at 0% whenever the scene is static or hidden.
 * @param sp     target ScenePanel
 * @param maxFps target FPS cap (> 0.0f), or <= 0.0f for uncapped
 */
fn ScenePanel_setFPSCap(ScenePanel *sp, f32 maxFps);

/**
 * Returns the configured FPS cap (0.0f means uncapped).
 * @param sp target ScenePanel
 * @return configured FPS cap
 */
f32 ScenePanel_fpsCap(const ScenePanel *sp);

/**
 * Returns the live measured GPU frames-per-second of this ScenePanel.
 * @param sp target ScenePanel
 * @return smoothed measured GPU FPS
 */
f32 ScenePanel_fps(const ScenePanel *sp);

/**
 * Sets orbit camera yaw/pitch angles in degrees and orbit radius.
 * @param sp       target ScenePanel
 * @param yawDeg   horizontal orbit angle in degrees
 * @param pitchDeg vertical orbit angle in degrees (clamped [-85, 85])
 * @param distance orbit radius from origin (clamped [1.8, 32.0])
 */
fn ScenePanel_setOrbit(ScenePanel *sp, f32 yawDeg, f32 pitchDeg, f32 distance);

/**
 * Enables or disables automatic scene rotation on the off-thread GPU lane.
 * @param sp      target ScenePanel
 * @param enabled true to rotate continuously while visible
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
 * Selects the hardware rasterization pipeline (Clustered Forward or Clustered Deferred).
 * @param sp       target ScenePanel
 * @param pipeline target MeldRenderPipeline mode
 */
fn ScenePanel_setPipeline(ScenePanel *sp, MeldRenderPipeline pipeline);

/**
 * Queries the active hardware rasterization pipeline.
 * @param sp target ScenePanel
 * @return active MeldRenderPipeline
 */
MeldRenderPipeline ScenePanel_pipeline(const ScenePanel *sp);

/**
 * Synchronously renders one GPU 3D frame into the next free SceneImageRing
 * slot, publishes it, acquires it, and attaches it with middle-center scissor.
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