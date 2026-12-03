#ifndef DARLING_SCENE_PANEL_INTERNAL_H
#define DARLING_SCENE_PANEL_INTERNAL_H

/**
 * darling/panel/scene_panel_internal.h -- internal ScenePanel layout inheriting
 * Panel at offset 0 and owning meld MeldView, MeldSceneGpu, and MeldSceneLane.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/scene_panel.h"
#include "view/scene_lane.h"
#include "re/atomic/atomic.h"

#define SCENE_PANEL_HUD_CAP 128u

/**
 * ScenePanel storage inheriting Panel at offset 0.
 *
 * LeafPanel base              - embedded base Panel at offset 0
 * MeldView view               - embedded meld view owning 3-slot SceneImageRing
 * MeldSceneGpu *gpu           - owned GPU 3D renderer and isolated ScenePool
 * MeldSceneLane *lane         - owned off-Thread-0 VTHREAD_ROLE_MELD lane + Timer
 * const SceneImage *heldImage - consumer-held ring slot retained between frames
 * Graphics *hostGraphics      - borrowed host Graphics context (attached to ScenePool)
 * u32 targetW                 - fixed GPU render width in pixels (e.g. LCD glass width)
 * u32 targetH                 - fixed GPU render height in pixels (e.g. LCD glass height)
 * SpinLock stateLock          - guards shared camera/orbit/wireframe params across threads
 * f32 yawDeg                  - camera orbit azimuth in degrees
 * f32 pitchDeg                - camera orbit elevation in degrees
 * f32 distance                - camera orbit distance from origin
 * f32 spinAngleRad            - animated object spin phase in radians
 * bool autoSpin               - true to advance orbit/spin on background GPU lane
 * bool wireframe              - true for glowing wireframe mode
 * _Atomic bool demandActive   - true while panel is visible on screen
 * _Atomic bool sceneDirty     - true when camera/wireframe changed and needs GPU frame
 * _Atomic u64 latestVersion   - newest published version from MeldSceneGpu
 * u64 heldVersion             - version currently attached to base Panel
 * f32 fpsCap                  - configured GPU FPS cap (default 120.0f, <= 0 uncapped)
 * _Atomic u32 measuredFpsX10  - live measured GPU FPS * 10 (lock-free HUD read)
 * u64 fpsWindowStartNs        - monotonic window start for rolling GPU FPS counter
 * u32 fpsWindowFrames         - completed GPU frames in current rolling window
 * Label *hudLabel             - owned HUD readout Label on base Panel
 * utf8 hudText[]              - formatted HUD status string buffer
 */
struct ScenePanel {
    LeafPanel base;
    MeldView view;
    MeldSceneGpu *gpu;
    MeldSceneLane *lane;
    const SceneImage *heldImage;
    Graphics *hostGraphics;
    u32 targetW;
    u32 targetH;
    SpinLock stateLock;
    f32 yawDeg;
    f32 pitchDeg;
    f32 distance;
    f32 spinAngleRad;
    bool autoSpin;
    bool wireframe;
    MeldRenderPipeline pipeline;
    _Atomic bool demandActive;
    _Atomic bool sceneDirty;
    _Atomic u64 latestVersion;
    u64 heldVersion;
    f32 fpsCap;
    _Atomic u32 measuredFpsX10;
    u64 fpsWindowStartNs;
    u32 fpsWindowFrames;
    Label *hudLabel;
    utf8 hudText[SCENE_PANEL_HUD_CAP];
};

#endif