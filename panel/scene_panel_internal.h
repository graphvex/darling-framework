#ifndef DARLING_SCENE_PANEL_INTERNAL_H
#define DARLING_SCENE_PANEL_INTERNAL_H

/**
 * darling/panel/scene_panel_internal.h -- internal ScenePanel layout inheriting
 * Panel at offset 0 and embedding live meld MeldView, Transform, and Camera state.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/scene_panel.h"

#define SCENE_PANEL_HUD_CAP 128u

/**
 * ScenePanel storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded base Panel at offset 0
 * MeldView view               - embedded meld view (Camera, FloatingOrigin, SceneImageRing)
 * const SceneImage *heldImage - consumer-held ring slot retained between frames
 * Transform cubeTransform     - outer rotating cube Transform
 * Transform crystalTransform  - nested counter-rotating octahedron crystal Transform
 * Space worldSpace            - meld Euclidean coordinate space descriptor
 * Graphics *graphics          - borrowed Graphics context for slot textures
 * ImageArena *videoArena      - borrowed ImageArena backing ring GraphicsImages
 * f32 *depthBuf               - Darling_arena-owned reversed-Z depth buffer
 * u32 depthCapPixels          - allocated capacity of depthBuf in pixels
 * u32 renderW                 - active render target width in pixels
 * u32 renderH                 - active render target height in pixels
 * f32 yawDeg                  - camera orbit azimuth in degrees
 * f32 pitchDeg                - camera orbit elevation in degrees
 * f32 distance                - camera orbit distance from origin
 * f32 spinAngleRad            - animated object spin phase in radians
 * bool autoSpin               - true to advance orbit/spin on Panel_onTick
 * bool wireframe              - true for glowing wireframe mode
 * u64 frameCounter            - total rendered 3D frame count
 * u64 latestVersion           - version returned by SceneImageRing_publishNext
 * Label *hudLabel             - owned HUD readout Label on base Panel
 * utf8 hudText[]              - formatted HUD status string buffer
 */
struct ScenePanel {
    LeafPanel base;
    MeldView view;
    const SceneImage *heldImage;
    Transform cubeTransform;
    Transform crystalTransform;
    Space worldSpace;
    Graphics *graphics;
    ImageArena *videoArena;
    f32 *depthBuf;
    u32 depthCapPixels;
    u32 renderW;
    u32 renderH;
    f32 yawDeg;
    f32 pitchDeg;
    f32 distance;
    f32 spinAngleRad;
    f32 tickAccumSec;
    bool autoSpin;
    bool wireframe;
    u64 frameCounter;
    u64 latestVersion;
    Label *hudLabel;
    utf8 hudText[SCENE_PANEL_HUD_CAP];
};

#endif
