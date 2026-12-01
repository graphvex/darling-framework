/** darling/panel/scene_panel.c -- live 3D ScenePanel inheriting Panel over meld. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/scene_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(offsetof(ScenePanel, base) == 0, "ScenePanel must inherit Panel at offset 0");

#define SCENE_PANEL_DEFAULT_W 520.0f
#define SCENE_PANEL_DEFAULT_H 360.0f
#define SCENE_PANEL_MAX_W     480u
#define SCENE_PANEL_MAX_H     320u
#define SCENE_PANEL_MIN_DIM   2u
#define SCENE_PANEL_PI        3.1415926535f
#define SCENE_PANEL_TICK_STEP 0.016f

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ScenePanel (graphvex/darling/panel/scene_panel.c)
 * ============================================================================
 * Interactive 3D viewport widget inheriting Panel at offset 0 and owning a
 * live meld MeldView (Camera with reversed-Z infinite projection, FloatingOrigin,
 * PostChain, and 3-slot SceneImageRing), animated Transform meshes (outer cube
 * and nested octahedron crystal), ground coordinate grid, orbit/zoom mouse
 * bindings, auto-spin tick hook, and Panel_setOnCleanup teardown.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScenePanel (panel/scene_panel.c)
 * ============================================================================
 * Embedded 3D meld viewport backed by triple-buffered SceneImageRing slots.
 *
 * --CONSTANTS----------------------------
 * private  const f32  SCENE_PANEL_DEFAULT_W   default width (520)
 * private  const f32  SCENE_PANEL_DEFAULT_H   default height (360)
 * private  const u32  SCENE_PANEL_MAX_DIM     max raster dimension (2048)
 * private  const u32  SCENE_PANEL_MIN_DIM     min raster dimension (2)
 * private  const f32  SCENE_PANEL_PI          pi constant
 *
 * --FIELDS-------------------------------
 * private  Panel base                         embedded Panel at offset 0
 * private  MeldView view                      embedded meld MeldView
 * private  const SceneImage *heldImage        consumer-held ring slot
 * private  Transform cubeTransform            outer cube world Transform
 * private  Transform crystalTransform         inner octahedron Transform
 * private  Space worldSpace                   Euclidean CoordSpace descriptor
 * private  Graphics *graphics                 borrows Graphics, 1:1
 * private  ImageArena *videoArena             borrows ImageArena, 1:1
 * private  f32 *depthBuf                      reversed-Z scratch depth buffer
 * private  u32 depthCapPixels                 depth buffer pixel capacity
 * private  u32 renderW / renderH              active render target dimensions
 * private  f32 yawDeg / pitchDeg / distance   orbit camera parameters
 * private  f32 spinAngleRad                   object rotation angle
 * private  bool autoSpin / wireframe          animation and shading toggles
 * private  u64 frameCounter / latestVersion   render counters
 * private  Label *hudLabel                    HUD status label
 *
 * --CONSTRUCTORS-------------------------
 * public   ScenePanel_0                       default 520x360 ScenePanel
 * public   ScenePanel_2                       sized ScenePanel(width, height)
 * public   ScenePanel_destroy                 destroys detached ScenePanel
 *
 * --FUNCTIONS----------------------------
 * public   ScenePanel_bindGraphics            binds Graphics and ImageArena
 * public   ScenePanel_renderFrameNow          renders and publishes 3D frame
 * private  scenePanelCleanupHook              releases ring slots and GPU buffers
 * private  scenePanelTickHook                 advances auto-spin animation
 * private  scenePanelLayoutHook               resizes and re-renders on layout
 *
 * --GETTERS------------------------------
 * public   ScenePanel_panel                   returns base Panel pointer
 * public   ScenePanel_autoSpin                returns auto-spin state
 * public   ScenePanel_wireframe               returns wireframe toggle
 * public   ScenePanel_publishedVersion        returns newest published version
 * public   ScenePanel_meldView                returns mutable MeldView pointer
 *
 * --SETTERS------------------------------
 * public   ScenePanel_setOrbit                updates orbit angles and distance
 * public   ScenePanel_setAutoSpin             toggles auto-spin animation
 * public   ScenePanel_setWireframe            toggles wireframe mode
 * ============================================================================
 */

;;GETTER
static Panel *ScenePanel_baseMut(ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (Panel*) &(*sp).base;
}

;;GETTER
static const Panel *ScenePanel_baseConst(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (Panel*) &(*sp).base;
}

;;GETTER
static MeldView *ScenePanel_viewMut(ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return &(*sp).view;
}

;;SETTER
static fn ScenePanel_setViewField(ScenePanel *sp, MeldView view)
{
    if (!sp)
        return;

    (*sp).view = view;
}

;;GETTER
static const SceneImage *ScenePanel_heldImageField(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).heldImage;
}

;;SETTER
static fn ScenePanel_setHeldImageField(ScenePanel *sp, const SceneImage *held)
{
    if (!sp)
        return;

    (*sp).heldImage = held;
}

;;GETTER
static Transform ScenePanel_cubeTransformField(const ScenePanel *sp)
{
    if (!sp)
        return Transform();

    return (*sp).cubeTransform;
}

;;SETTER
static fn ScenePanel_setCubeTransformField(ScenePanel *sp, Transform t)
{
    if (!sp)
        return;

    (*sp).cubeTransform = t;
}

;;GETTER
static Transform ScenePanel_crystalTransformField(const ScenePanel *sp)
{
    if (!sp)
        return Transform();

    return (*sp).crystalTransform;
}

;;SETTER
static fn ScenePanel_setCrystalTransformField(ScenePanel *sp, Transform t)
{
    if (!sp)
        return;

    (*sp).crystalTransform = t;
}

;;SETTER
static fn ScenePanel_setWorldSpaceField(ScenePanel *sp, Space s)
{
    if (!sp)
        return;

    (*sp).worldSpace = s;
}

;;GETTER
static Graphics *ScenePanel_graphicsField(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).graphics;
}

;;SETTER
static fn ScenePanel_setGraphicsField(ScenePanel *sp, Graphics *g)
{
    if (!sp)
        return;

    (*sp).graphics = g;
}

;;GETTER
static ImageArena *ScenePanel_arenaField(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).videoArena;
}

;;SETTER
static fn ScenePanel_setArenaField(ScenePanel *sp, ImageArena *a)
{
    if (!sp)
        return;

    (*sp).videoArena = a;
}

;;GETTER
static f32 *ScenePanel_depthBufField(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).depthBuf;
}

;;GETTER
static u32 ScenePanel_depthCapField(const ScenePanel *sp)
{
    if (!sp)
        return 0u;

    return (*sp).depthCapPixels;
}

;;SETTER
static fn ScenePanel_setDepthFields(ScenePanel *sp, f32 *buf, u32 cap)
{
    if (!sp)
        return;

    (*sp).depthBuf = buf;
    (*sp).depthCapPixels = cap;
}

;;GETTER
static u32 ScenePanel_renderWField(const ScenePanel *sp)
{
    if (!sp)
        return 0u;

    return (*sp).renderW;
}

;;GETTER
static u32 ScenePanel_renderHField(const ScenePanel *sp)
{
    if (!sp)
        return 0u;

    return (*sp).renderH;
}

;;SETTER
static fn ScenePanel_setRenderSizeFields(ScenePanel *sp, u32 w, u32 h)
{
    if (!sp)
        return;

    (*sp).renderW = w;
    (*sp).renderH = h;
}

;;GETTER
static f32 ScenePanel_yawField(const ScenePanel *sp)
{
    if (!sp)
        return 32.0f;

    return (*sp).yawDeg;
}

;;GETTER
static f32 ScenePanel_pitchField(const ScenePanel *sp)
{
    if (!sp)
        return 22.0f;

    return (*sp).pitchDeg;
}

;;GETTER
static f32 ScenePanel_distanceField(const ScenePanel *sp)
{
    if (!sp)
        return 4.6f;

    return (*sp).distance;
}

;;SETTER
static fn ScenePanel_setOrbitFields(ScenePanel *sp, f32 yaw, f32 pitch, f32 dist)
{
    if (!sp)
        return;

    (*sp).yawDeg = yaw;
    (*sp).pitchDeg = pitch;
    (*sp).distance = dist;
}

;;GETTER
static f32 ScenePanel_spinField(const ScenePanel *sp)
{
    if (!sp)
        return 0.0f;

    return (*sp).spinAngleRad;
}

;;SETTER
static fn ScenePanel_setSpinField(ScenePanel *sp, f32 angle)
{
    if (!sp)
        return;

    (*sp).spinAngleRad = angle;
}

;;GETTER
static f32 ScenePanel_tickAccumField(const ScenePanel *sp)
{
    if (!sp)
        return 0.0f;

    return (*sp).tickAccumSec;
}

;;SETTER
static fn ScenePanel_setTickAccumField(ScenePanel *sp, f32 sec)
{
    if (!sp)
        return;

    (*sp).tickAccumSec = sec;
}

;;GETTER
static bool ScenePanel_autoSpinField(const ScenePanel *sp)
{
    if (!sp)
        return false;

    return (*sp).autoSpin;
}

;;SETTER
static fn ScenePanel_setAutoSpinField(ScenePanel *sp, bool enabled)
{
    if (!sp)
        return;

    (*sp).autoSpin = enabled;
}

;;GETTER
static bool ScenePanel_wireframeField(const ScenePanel *sp)
{
    if (!sp)
        return false;

    return (*sp).wireframe;
}

;;SETTER
static fn ScenePanel_setWireframeField(ScenePanel *sp, bool wireframe)
{
    if (!sp)
        return;

    (*sp).wireframe = wireframe;
}

;;GETTER
static u64 ScenePanel_frameCounterField(const ScenePanel *sp)
{
    if (!sp)
        return 0u;

    return (*sp).frameCounter;
}

;;SETTER
static fn ScenePanel_setFrameCounterField(ScenePanel *sp, u64 c)
{
    if (!sp)
        return;

    (*sp).frameCounter = c;
}

;;GETTER
static u64 ScenePanel_latestVersionField(const ScenePanel *sp)
{
    if (!sp)
        return 0u;

    return (*sp).latestVersion;
}

;;SETTER
static fn ScenePanel_setLatestVersionField(ScenePanel *sp, u64 ver)
{
    if (!sp)
        return;

    (*sp).latestVersion = ver;
}

;;GETTER
static Label *ScenePanel_hudLabelField(const ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).hudLabel;
}

;;SETTER
static fn ScenePanel_setHudLabelField(ScenePanel *sp, Label *lbl)
{
    if (!sp)
        return;

    (*sp).hudLabel = lbl;
}

;;GETTER
static utf8 *ScenePanel_hudTextBuf(ScenePanel *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).hudText;
}

;;GETTER
static u32 ringWriteSlot(const SceneImageRing *ring)
{
    if (!ring)
        return 0u;

    return (*ring).writeSlot;
}

;;GETTER
static u32 ringNewestSlot(const SceneImageRing *ring)
{
    if (!ring)
        return 0u;

    return (*ring).newestSlot;
}

;;GETTER
static bool ringHasPublished(const SceneImageRing *ring)
{
    if (!ring)
        return false;

    return (*ring).hasPublished;
}

;;GETTER
static SceneImage *ringSlotPtr(SceneImageRing *ring, u32 idx)
{
    if (!ring || idx >= SCENE_IMAGE_RING_SLOTS)
        return nullptr;

    return &(*ring).slots[idx];
}

;;GETTER
static u32 slotRefCount(const SceneImage *slot)
{
    if (!slot)
        return 0u;

    return (*slot).refCount;
}

;;SETTER
static fn slotSetImage(SceneImage *slot, GraphicsImage img)
{
    if (!slot)
        return;

    (*slot).image = img;
}

;;SETTER
static fn MeldView_setCameraField(MeldView *view, Camera cam)
{
    if (!view)
        return;

    (*view).camera = cam;
}

;;SETTER
static fn MeldView_setDimensions(MeldView *view, u32 w, u32 h)
{
    if (!view)
        return;

    (*view).width = w;
    (*view).height = h;
}

;;GETTER
static Camera MeldView_cameraField(const MeldView *view)
{
    if (!view)
        return Camera();

    return (*view).camera;
}

;;GETTER
static FloatingOrigin MeldView_originField(const MeldView *view)
{
    if (!view)
        return FloatingOrigin();

    return (*view).origin;
}

static u8 sceneClampU8(f32 x)
{
    if (x <= 0.0f)
        return 0u;

    if (x >= 1.0f)
        return 255u;

    return (u8) (x * 255.0f + 0.5f);
}

static fn sceneBlendPixel(u8 *px, u32 stride, u32 w, u32 h, i32 x, i32 y,
                          u8 r, u8 g, u8 b, f32 cov)
{
    if (x < 0 || y < 0 || x >= (i32) w || y >= (i32) h || cov <= 0.002f)
        return;

    if (cov > 1.0f)
        cov = 1.0f;

    bytes off = (bytes) y * (bytes) stride + (bytes) x * 4u;
    f32 inv = 1.0f - cov;
    px[off + 0u] = (u8) ((f32) r * cov + (f32) px[off + 0u] * inv + 0.5f);
    px[off + 1u] = (u8) ((f32) g * cov + (f32) px[off + 1u] * inv + 0.5f);
    px[off + 2u] = (u8) ((f32) b * cov + (f32) px[off + 2u] * inv + 0.5f);
    px[off + 3u] = 255u;
}

static fn sceneDrawLineAA(u8 *px, u32 stride, f32 *zbuf, u32 w, u32 h,
                          vec3f p0, vec3f p1, u8 r, u8 g, u8 b,
                          f32 alpha, f32 thickness, bool useDepth)
{
    f32 x0 = vec3f_x(p0);
    f32 y0 = vec3f_y(p0);
    f32 z0 = vec3f_z(p0);
    f32 x1 = vec3f_x(p1);
    f32 y1 = vec3f_y(p1);
    f32 z1 = vec3f_z(p1);

    if (!isfinite(x0) || !isfinite(y0) || !isfinite(x1) || !isfinite(y1))
        return;

    f32 minX = (x0 < x1 ? x0 : x1) - thickness - 1.5f;
    f32 maxX = (x0 > x1 ? x0 : x1) + thickness + 1.5f;
    f32 minY = (y0 < y1 ? y0 : y1) - thickness - 1.5f;
    f32 maxY = (y0 > y1 ? y0 : y1) + thickness + 1.5f;

    i32 ix0 = (i32) floorf(minX);
    i32 iy0 = (i32) floorf(minY);
    i32 ix1 = (i32) ceilf(maxX);
    i32 iy1 = (i32) ceilf(maxY);
    if (ix0 < 0)
        ix0 = 0;
    if (iy0 < 0)
        iy0 = 0;
    if (ix1 >= (i32) w)
        ix1 = (i32) w - 1;
    if (iy1 >= (i32) h)
        iy1 = (i32) h - 1;

    f32 dx = x1 - x0;
    f32 dy = y1 - y0;
    f32 lenSq = dx * dx + dy * dy;
    if (lenSq < 1e-6f)
        return;

    f32 halfW = thickness * 0.5f;
    for (i32 py = iy0; py <= iy1; py++) {
        for (i32 pxX = ix0; pxX <= ix1; pxX++) {
            f32 cx = (f32) pxX + 0.5f;
            f32 cy = (f32) py + 0.5f;
            f32 t = ((cx - x0) * dx + (cy - y0) * dy) / lenSq;
            if (t < 0.0f)
                t = 0.0f;
            if (t > 1.0f)
                t = 1.0f;

            f32 qx = x0 + t * dx;
            f32 qy = y0 + t * dy;
            f32 dist = sqrtf((cx - qx) * (cx - qx) + (cy - qy) * (cy - qy));
            f32 cov = halfW + 0.75f - dist;
            if (cov <= 0.0f)
                continue;
            if (cov > 1.0f)
                cov = 1.0f;

            if (useDepth && zbuf) {
                f32 z = z0 + t * (z1 - z0);
                f32 zb = zbuf[(bytes) py * (bytes) w + (bytes) pxX];
                if (z + 2e-4f < zb)
                    continue;
            }

            sceneBlendPixel(px, stride, w, h, pxX, py, r, g, b, cov * alpha);
        }
    }
}

static bool sceneClipAndProject(mat4f viewMat, mat4f projMat, f32 nearPlane,
                                vec3f w0, vec3f w1, u32 w, u32 h,
                                vec3f *outS0, vec3f *outS1)
{
    vec4f v0 = mat4f_multiplyVec(viewMat, vec4f_4(vec3f_x(w0), vec3f_y(w0), vec3f_z(w0), 1.0f));
    vec4f v1 = mat4f_multiplyVec(viewMat, vec4f_4(vec3f_x(w1), vec3f_y(w1), vec3f_z(w1), 1.0f));
    f32 z0 = vec4f_z(v0);
    f32 z1 = vec4f_z(v1);

    if (z0 <= nearPlane && z1 <= nearPlane)
        return false;

    if (z0 <= nearPlane) {
        f32 t = (nearPlane - z0) / (z1 - z0);
        v0 = vec4f_add(v0, vec4f_scale(vec4f_sub(v1, v0), t));
    } else if (z1 <= nearPlane) {
        f32 t = (nearPlane - z1) / (z0 - z1);
        v1 = vec4f_add(v1, vec4f_scale(vec4f_sub(v0, v1), t));
    }

    vec4f c0 = mat4f_multiplyVec(projMat, v0);
    vec4f c1 = mat4f_multiplyVec(projMat, v1);
    f32 cw0 = vec4f_w(c0);
    f32 cw1 = vec4f_w(c1);
    if (cw0 <= 1e-4f || cw1 <= 1e-4f)
        return false;

    f32 sx0 = ((vec4f_x(c0) / cw0) * 0.5f + 0.5f) * (f32) w;
    f32 sy0 = (0.5f - (vec4f_y(c0) / cw0) * 0.5f) * (f32) h;
    f32 sz0 = vec4f_z(c0) / cw0;

    f32 sx1 = ((vec4f_x(c1) / cw1) * 0.5f + 0.5f) * (f32) w;
    f32 sy1 = (0.5f - (vec4f_y(c1) / cw1) * 0.5f) * (f32) h;
    f32 sz1 = vec4f_z(c1) / cw1;

    *outS0 = vec3f_3(sx0, sy0, sz0);
    *outS1 = vec3f_3(sx1, sy1, sz1);
    return true;
}

static f32 sceneEdgeFn(f32 ax, f32 ay, f32 bx, f32 by, f32 cx, f32 cy)
{
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

static fn sceneRasterTriangle(u8 *px, u32 stride, f32 *zbuf, u32 w, u32 h,
                              vec3f s0, vec3f s1, vec3f s2,
                              u8 r, u8 g, u8 b)
{
    f32 x0 = vec3f_x(s0);
    f32 y0 = vec3f_y(s0);
    f32 z0 = vec3f_z(s0);
    f32 x1 = vec3f_x(s1);
    f32 y1 = vec3f_y(s1);
    f32 z1 = vec3f_z(s1);
    f32 x2 = vec3f_x(s2);
    f32 y2 = vec3f_y(s2);
    f32 z2 = vec3f_z(s2);

    f32 area = sceneEdgeFn(x0, y0, x1, y1, x2, y2);
    if (fabsf(area) < 1e-4f)
        return;

    if (area < 0.0f) {
        f32 tx = x1;
        f32 ty = y1;
        f32 tz = z1;
        x1 = x2;
        y1 = y2;
        z1 = z2;
        x2 = tx;
        y2 = ty;
        z2 = tz;
        area = -area;
    }

    f32 minXf = x0 < x1 ? x0 : x1;
    if (x2 < minXf)
        minXf = x2;
    f32 maxXf = x0 > x1 ? x0 : x1;
    if (x2 > maxXf)
        maxXf = x2;
    f32 minYf = y0 < y1 ? y0 : y1;
    if (y2 < minYf)
        minYf = y2;
    f32 maxYf = y0 > y1 ? y0 : y1;
    if (y2 > maxYf)
        maxYf = y2;

    i32 ix0 = (i32) floorf(minXf);
    i32 iy0 = (i32) floorf(minYf);
    i32 ix1 = (i32) ceilf(maxXf);
    i32 iy1 = (i32) ceilf(maxYf);
    if (ix0 < 0)
        ix0 = 0;
    if (iy0 < 0)
        iy0 = 0;
    if (ix1 >= (i32) w)
        ix1 = (i32) w - 1;
    if (iy1 >= (i32) h)
        iy1 = (i32) h - 1;

    f32 invArea = 1.0f / area;
    for (i32 py = iy0; py <= iy1; py++) {
        for (i32 pxX = ix0; pxX <= ix1; pxX++) {
            f32 cx = (f32) pxX + 0.5f;
            f32 cy = (f32) py + 0.5f;
            f32 w0 = sceneEdgeFn(x1, y1, x2, y2, cx, cy);
            f32 w1 = sceneEdgeFn(x2, y2, x0, y0, cx, cy);
            f32 w2 = sceneEdgeFn(x0, y0, x1, y1, cx, cy);
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
                continue;

            f32 b0 = w0 * invArea;
            f32 b1 = w1 * invArea;
            f32 b2 = w2 * invArea;
            f32 z = b0 * z0 + b1 * z1 + b2 * z2;
            bytes idx = (bytes) py * (bytes) w + (bytes) pxX;
            if (z > zbuf[idx]) {
                zbuf[idx] = z;
                bytes off = (bytes) py * (bytes) stride + (bytes) pxX * 4u;
                px[off + 0u] = r;
                px[off + 1u] = g;
                px[off + 2u] = b;
                px[off + 3u] = 255u;
            }
        }
    }
}

static fn sceneShadeFace(vec3f p0, vec3f p1, vec3f p2, vec3f eye,
                         vec3f baseColor, vec3f rimColor,
                         u8 *outR, u8 *outG, u8 *outB)
{
    vec3f e1 = vec3f_sub(p1, p0);
    vec3f e2 = vec3f_sub(p2, p0);
    vec3f n = vec3f_normalize(vec3f_cross(e1, e2));
    vec3f center = vec3f_scale(vec3f_add(vec3f_add(p0, p1), p2), 1.0f / 3.0f);
    vec3f viewDir = vec3f_normalize(vec3f_sub(eye, center));
    if (vec3f_dot(n, viewDir) < 0.0f)
        n = vec3f_neg(n);

    vec3f keyDir = vec3f_normalize(vec3f_3(0.55f, 0.85f, -0.5f));
    vec3f backDir = vec3f_normalize(vec3f_3(-0.7f, 0.3f, 0.85f));
    f32 keyDiff = vec3f_dot(n, keyDir);
    if (keyDiff < 0.0f)
        keyDiff = 0.0f;

    f32 backDiff = vec3f_dot(n, backDir);
    if (backDiff < 0.0f)
        backDiff = 0.0f;

    f32 ndv = vec3f_dot(n, viewDir);
    if (ndv < 0.0f)
        ndv = 0.0f;
    f32 fresnel = powf(1.0f - ndv, 2.5f);

    f32 r = vec3f_x(baseColor) * (0.22f + 0.72f * keyDiff) + vec3f_x(rimColor) * (0.35f * backDiff + 0.55f * fresnel);
    f32 g = vec3f_y(baseColor) * (0.22f + 0.72f * keyDiff) + vec3f_y(rimColor) * (0.35f * backDiff + 0.55f * fresnel);
    f32 b = vec3f_z(baseColor) * (0.22f + 0.72f * keyDiff) + vec3f_z(rimColor) * (0.35f * backDiff + 0.55f * fresnel);

    *outR = sceneClampU8(r);
    *outG = sceneClampU8(g);
    *outB = sceneClampU8(b);
}

static bool sceneEnsureDepthBuffer(ScenePanel *sp, u32 w, u32 h)
{
    if (!sp || w == 0u || h == 0u)
        return false;

    u32 needed = w * h;
    f32 *buf = ScenePanel_depthBufField(sp);
    if (buf && ScenePanel_depthCapField(sp) >= needed)
        return true;

    if (buf)
        MemoryArena_free(Darling_arena(), buf);

    f32 *next = (f32*) MemoryArena_alloc(Darling_arena(), 0, (bytes) needed * sizeof(f32));
    if (!next) {
        ScenePanel_setDepthFields(sp, nullptr, 0u);
        return false;
    }

    ScenePanel_setDepthFields(sp, next, needed);
    return true;
}

static fn sceneRenderSoftware3D(ScenePanel *sp, u8 *px, u32 stride, u32 w, u32 h)
{
    if (!sp || !px || w < SCENE_PANEL_MIN_DIM || h < SCENE_PANEL_MIN_DIM)
        return;

    if (!sceneEnsureDepthBuffer(sp, w, h))
        return;

    f32 *zbuf = ScenePanel_depthBufField(sp);
    u32 pixelCount = w * h;
    for (u32 i = 0u; i < pixelCount; i++)
        zbuf[i] = 0.0f;

    for (u32 y = 0u; y < h; y++) {
        f32 t = (f32) y / (f32) (h > 1u ? (h - 1u) : 1u);
        u8 bgR = (u8) (11.0f + 7.0f * t);
        u8 bgG = (u8) (15.0f + 9.0f * t);
        u8 bgB = (u8) (26.0f + 14.0f * t);
        u8 *row = px + (bytes) y * (bytes) stride;
        for (u32 x = 0u; x < w; x++) {
            bytes off = (bytes) x * 4u;
            row[off + 0u] = bgR;
            row[off + 1u] = bgG;
            row[off + 2u] = bgB;
            row[off + 3u] = 255u;
        }
    }

    MeldView *view = ScenePanel_viewMut(sp);
    Camera cam = MeldView_cameraField(view);
    FloatingOrigin origin = MeldView_originField(view);
    f32 nearPlane = cam.nearPlane > 0.01f ? cam.nearPlane : 0.1f;
    mat4f projMat = Camera_reversedZInfiniteProj(&cam);

    f32 yawRad = ScenePanel_yawField(sp) * (SCENE_PANEL_PI / 180.0f);
    f32 pitchRad = ScenePanel_pitchField(sp) * (SCENE_PANEL_PI / 180.0f);
    f32 dist = ScenePanel_distanceField(sp);
    vec3f eye = vec3f_3(
        dist * cosf(pitchRad) * sinf(yawRad),
        dist * sinf(pitchRad),
        -dist * cosf(pitchRad) * cosf(yawRad));

    vec3f fwd = vec3f_normalize(vec3f_neg(eye));
    vec3f worldUp = vec3f_3(0.0f, 1.0f, 0.0f);
    vec3f right = vec3f_normalize(vec3f_cross(worldUp, fwd));
    vec3f up = vec3f_cross(fwd, right);

    mat4f viewMat = mat4f_4(
        vec4f_4(vec3f_x(right), vec3f_x(up), vec3f_x(fwd), 0.0f),
        vec4f_4(vec3f_y(right), vec3f_y(up), vec3f_y(fwd), 0.0f),
        vec4f_4(vec3f_z(right), vec3f_z(up), vec3f_z(fwd), 0.0f),
        vec4f_4(-vec3f_dot(right, eye), -vec3f_dot(up, eye), -vec3f_dot(fwd, eye), 1.0f));

    f32 gridY = -1.25f;
    for (i32 gIdx = -4; gIdx <= 4; gIdx++) {
        f32 c = (f32) gIdx;
        vec3f xA = FloatingOrigin_rebaseD64(&origin, vec3d_3(-4.0, (d64) gridY, (d64) c));
        vec3f xB = FloatingOrigin_rebaseD64(&origin, vec3d_3(4.0, (d64) gridY, (d64) c));
        vec3f sA;
        vec3f sB;
        if (sceneClipAndProject(viewMat, projMat, nearPlane, xA, xB, w, h, &sA, &sB)) {
            if (gIdx == 0)
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 239u, 83u, 80u, 0.85f, 1.6f, true);
            else
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 66u, 90u, 128u, 0.48f, 1.0f, true);
        }

        vec3f zA = FloatingOrigin_rebaseD64(&origin, vec3d_3((d64) c, (d64) gridY, -4.0));
        vec3f zB = FloatingOrigin_rebaseD64(&origin, vec3d_3((d64) c, (d64) gridY, 4.0));
        if (sceneClipAndProject(viewMat, projMat, nearPlane, zA, zB, w, h, &sA, &sB)) {
            if (gIdx == 0)
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 56u, 189u, 248u, 0.85f, 1.6f, true);
            else
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 66u, 90u, 128u, 0.48f, 1.0f, true);
        }
    }

    Transform cubeXf = ScenePanel_cubeTransformField(sp);
    mat4f cubeMat = Transform_toMat4(&cubeXf);
    vec3f cubeLocal[8] = {
        vec3f_3(-1.0f, -1.0f, -1.0f), vec3f_3(1.0f, -1.0f, -1.0f),
        vec3f_3(1.0f,  1.0f, -1.0f),  vec3f_3(-1.0f, 1.0f, -1.0f),
        vec3f_3(-1.0f, -1.0f,  1.0f), vec3f_3(1.0f, -1.0f,  1.0f),
        vec3f_3(1.0f,  1.0f,  1.0f),  vec3f_3(-1.0f, 1.0f,  1.0f)
    };
    vec3f cubeWorld[8];
    vec3f cubeScreen[8];
    bool cubeVis[8];
    for (u32 i = 0u; i < 8u; i++) {
        vec4f wp = mat4f_multiplyVec(cubeMat, vec4f_4(vec3f_x(cubeLocal[i]), vec3f_y(cubeLocal[i]), vec3f_z(cubeLocal[i]), 1.0f));
        cubeWorld[i] = vec3f_3(vec4f_x(wp), vec4f_y(wp), vec4f_z(wp));
        vec4f vp = mat4f_multiplyVec(viewMat, wp);
        cubeVis[i] = vec4f_z(vp) > nearPlane;
        vec4f cp = mat4f_multiplyVec(projMat, vp);
        f32 cw = vec4f_w(cp);
        if (cw > 1e-4f) {
            cubeScreen[i] = vec3f_3(
                ((vec4f_x(cp) / cw) * 0.5f + 0.5f) * (f32) w,
                (0.5f - (vec4f_y(cp) / cw) * 0.5f) * (f32) h,
                vec4f_z(cp) / cw);
        } else {
            cubeScreen[i] = vec3f_0();
        }
    }

    static const u32 cubeTris[12][3] = {
        { 0u, 1u, 2u }, { 0u, 2u, 3u },
        { 5u, 4u, 7u }, { 5u, 7u, 6u },
        { 4u, 0u, 3u }, { 4u, 3u, 7u },
        { 1u, 5u, 6u }, { 1u, 6u, 2u },
        { 3u, 2u, 6u }, { 3u, 6u, 7u },
        { 4u, 5u, 1u }, { 4u, 1u, 0u }
    };
    static const u32 cubeEdges[12][2] = {
        { 0u, 1u }, { 1u, 2u }, { 2u, 3u }, { 3u, 0u },
        { 4u, 5u }, { 5u, 6u }, { 6u, 7u }, { 7u, 4u },
        { 0u, 4u }, { 1u, 5u }, { 2u, 6u }, { 3u, 7u }
    };

    bool wire = ScenePanel_wireframeField(sp);
    if (!wire) {
        vec3f cubeBase = vec3f_3(0.22f, 0.45f, 0.85f);
        vec3f cubeRim = vec3f_3(0.45f, 0.88f, 1.0f);
        for (u32 t = 0u; t < 12u; t++) {
            u32 i0 = cubeTris[t][0];
            u32 i1 = cubeTris[t][1];
            u32 i2 = cubeTris[t][2];
            if (!cubeVis[i0] || !cubeVis[i1] || !cubeVis[i2])
                continue;

            u8 r = 0u;
            u8 g = 0u;
            u8 b = 0u;
            sceneShadeFace(cubeWorld[i0], cubeWorld[i1], cubeWorld[i2], eye,
                           cubeBase, cubeRim, &r, &g, &b);
            sceneRasterTriangle(px, stride, zbuf, w, h,
                                cubeScreen[i0], cubeScreen[i1], cubeScreen[i2], r, g, b);
        }
    }

    for (u32 e = 0u; e < 12u; e++) {
        vec3f sA;
        vec3f sB;
        if (sceneClipAndProject(viewMat, projMat, nearPlane,
                                cubeWorld[cubeEdges[e][0]], cubeWorld[cubeEdges[e][1]],
                                w, h, &sA, &sB)) {
            if (wire)
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 56u, 189u, 248u, 0.95f, 1.8f, true);
            else
                sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 186u, 230u, 253u, 0.85f, 1.4f, true);
        }
    }

    Transform crystalXf = ScenePanel_crystalTransformField(sp);
    mat4f crystalMat = Transform_toMat4(&crystalXf);
    vec3f octLocal[6] = {
        vec3f_3(1.0f, 0.0f, 0.0f),  vec3f_3(-1.0f, 0.0f, 0.0f),
        vec3f_3(0.0f, 1.0f, 0.0f),  vec3f_3(0.0f, -1.0f, 0.0f),
        vec3f_3(0.0f, 0.0f, 1.0f),  vec3f_3(0.0f, 0.0f, -1.0f)
    };
    vec3f octWorld[6];
    vec3f octScreen[6];
    bool octVis[6];
    for (u32 i = 0u; i < 6u; i++) {
        vec4f wp = mat4f_multiplyVec(crystalMat, vec4f_4(vec3f_x(octLocal[i]), vec3f_y(octLocal[i]), vec3f_z(octLocal[i]), 1.0f));
        octWorld[i] = vec3f_3(vec4f_x(wp), vec4f_y(wp), vec4f_z(wp));
        vec4f vp = mat4f_multiplyVec(viewMat, wp);
        octVis[i] = vec4f_z(vp) > nearPlane;
        vec4f cp = mat4f_multiplyVec(projMat, vp);
        f32 cw = vec4f_w(cp);
        if (cw > 1e-4f) {
            octScreen[i] = vec3f_3(
                ((vec4f_x(cp) / cw) * 0.5f + 0.5f) * (f32) w,
                (0.5f - (vec4f_y(cp) / cw) * 0.5f) * (f32) h,
                vec4f_z(cp) / cw);
        } else {
            octScreen[i] = vec3f_0();
        }
    }

    static const u32 octTris[8][3] = {
        { 2u, 4u, 0u }, { 2u, 0u, 5u }, { 2u, 5u, 1u }, { 2u, 1u, 4u },
        { 3u, 0u, 4u }, { 3u, 5u, 0u }, { 3u, 1u, 5u }, { 3u, 4u, 1u }
    };
    static const u32 octEdges[12][2] = {
        { 2u, 0u }, { 2u, 1u }, { 2u, 4u }, { 2u, 5u },
        { 3u, 0u }, { 3u, 1u }, { 3u, 4u }, { 3u, 5u },
        { 0u, 4u }, { 4u, 1u }, { 1u, 5u }, { 5u, 0u }
    };

    if (!wire) {
        vec3f octBase = vec3f_3(0.95f, 0.58f, 0.16f);
        vec3f octRim = vec3f_3(1.0f, 0.92f, 0.55f);
        for (u32 t = 0u; t < 8u; t++) {
            u32 i0 = octTris[t][0];
            u32 i1 = octTris[t][1];
            u32 i2 = octTris[t][2];
            if (!octVis[i0] || !octVis[i1] || !octVis[i2])
                continue;

            u8 r = 0u;
            u8 g = 0u;
            u8 b = 0u;
            sceneShadeFace(octWorld[i0], octWorld[i1], octWorld[i2], eye,
                           octBase, octRim, &r, &g, &b);
            sceneRasterTriangle(px, stride, zbuf, w, h,
                                octScreen[i0], octScreen[i1], octScreen[i2], r, g, b);
        }
    }

    for (u32 e = 0u; e < 12u; e++) {
        vec3f sA;
        vec3f sB;
        if (sceneClipAndProject(viewMat, projMat, nearPlane,
                                octWorld[octEdges[e][0]], octWorld[octEdges[e][1]],
                                w, h, &sA, &sB)) {
            sceneDrawLineAA(px, stride, zbuf, w, h, sA, sB, 253u, 224u, 71u, 0.95f, 1.6f, true);
        }
    }

    f32 gizmoX = (f32) w - 34.0f;
    f32 gizmoY = (f32) h - 34.0f;
    if (gizmoX > 40.0f && gizmoY > 40.0f) {
        vec3f gCenter = vec3f_3(gizmoX, gizmoY, 1.0f);
        f32 axisLen = 20.0f;
        vec3f gx = vec3f_3(gizmoX + vec3f_x(right) * axisLen, gizmoY - vec3f_x(up) * axisLen, 1.0f);
        vec3f gy = vec3f_3(gizmoX + vec3f_y(right) * axisLen, gizmoY - vec3f_y(up) * axisLen, 1.0f);
        vec3f gz = vec3f_3(gizmoX + vec3f_z(right) * axisLen, gizmoY - vec3f_z(up) * axisLen, 1.0f);
        sceneDrawLineAA(px, stride, nullptr, w, h, gCenter, gx, 248u, 113u, 113u, 0.95f, 2.0f, false);
        sceneDrawLineAA(px, stride, nullptr, w, h, gCenter, gy, 74u, 222u, 128u, 0.95f, 2.0f, false);
        sceneDrawLineAA(px, stride, nullptr, w, h, gCenter, gz, 96u, 165u, 250u, 0.95f, 2.0f, false);
    }
}

static u32 sceneSelectRingCandidate(SceneImageRing *ring)
{
    if (!ring)
        return 0u;

    u32 candidate = ringWriteSlot(ring);
    bool hasPub = ringHasPublished(ring);
    u32 newest = ringNewestSlot(ring);
    for (u32 i = 0u; i < SCENE_IMAGE_RING_SLOTS; i++) {
        u32 idx = (candidate + i) % SCENE_IMAGE_RING_SLOTS;
        SceneImage *slot = ringSlotPtr(ring, idx);
        if (slotRefCount(slot) == 0u && (!hasPub || idx != newest))
            return idx;
    }

    return candidate;
}

static fn sceneReleaseRingTextures(ScenePanel *sp)
{
    if (!sp)
        return;

    MeldView *view = ScenePanel_viewMut(sp);
    SceneImageRing *ring = MeldView_ring(view);
    const SceneImage *held = ScenePanel_heldImageField(sp);
    if (held && ring) {
        SceneImageRing_release(ring, held);
        ScenePanel_setHeldImageField(sp, nullptr);
    }

    ImageArena *arena = ScenePanel_arenaField(sp);
    if (ring) {
        for (u32 i = 0u; i < SCENE_IMAGE_RING_SLOTS; i++) {
            SceneImage *slot = ringSlotPtr(ring, i);
            const GraphicsImage *img = SceneImage_image(slot);
            if (img && GraphicsImage_isValid(img) && arena)
                ImageArena_free(arena, GraphicsImage_data(img));
            slotSetImage(slot, GraphicsImage());
        }
    }

    Panel_clearImages(ScenePanel_baseMut(sp));
}

static fn sceneUpdateHud(ScenePanel *sp)
{
    if (!sp)
        return;

    Label *lbl = ScenePanel_hudLabelField(sp);
    utf8 *buf = ScenePanel_hudTextBuf(sp);
    if (!lbl || !buf)
        return;

    snprintf(buf, SCENE_PANEL_HUD_CAP,
             "MELD 3D | v%llu | yaw %.0f pitch %.0f d %.1f | %s",
             (unsigned long long) ScenePanel_latestVersionField(sp),
             (d64) ScenePanel_yawField(sp),
             (d64) ScenePanel_pitchField(sp),
             (d64) ScenePanel_distanceField(sp),
             ScenePanel_wireframeField(sp) ? "WIRE" : "SHADED");
    Label_setText(lbl, (string) buf);
}

static fn scenePanelCleanupHook(Panel *panel, any ud)
{
    (discard) panel;
    ScenePanel *sp = (ScenePanel*) ud;
    if (!sp)
        return;

    sceneReleaseRingTextures(sp);
    f32 *dbuf = ScenePanel_depthBufField(sp);
    if (dbuf) {
        MemoryArena_free(Darling_arena(), dbuf);
        ScenePanel_setDepthFields(sp, nullptr, 0u);
    }

    ScenePanel_setGraphicsField(sp, nullptr);
    ScenePanel_setArenaField(sp, nullptr);
}

static fn sceneClampRenderSize(f32 width, f32 height, u32 *outW, u32 *outH)
{
    f32 safeW = (isfinite(width) && width >= (f32) SCENE_PANEL_MIN_DIM)
                ? width : (f32) SCENE_PANEL_MIN_DIM;
    f32 safeH = (isfinite(height) && height >= (f32) SCENE_PANEL_MIN_DIM)
                ? height : (f32) SCENE_PANEL_MIN_DIM;

    ;;INTENTION("Cap software 3D raster to 480x320 aspect-fitted so live resize and 120 Hz frames stay smooth; GPU stretches cleanly to panel bounds")
    f32 scaleX = safeW > (f32) SCENE_PANEL_MAX_W ? ((f32) SCENE_PANEL_MAX_W / safeW) : 1.0f;
    f32 scaleY = safeH > (f32) SCENE_PANEL_MAX_H ? ((f32) SCENE_PANEL_MAX_H / safeH) : 1.0f;
    f32 scale = scaleX < scaleY ? scaleX : scaleY;

    u32 w = (u32) ceilf(safeW * scale);
    u32 h = (u32) ceilf(safeH * scale);
    if (w < SCENE_PANEL_MIN_DIM)
        w = SCENE_PANEL_MIN_DIM;
    if (h < SCENE_PANEL_MIN_DIM)
        h = SCENE_PANEL_MIN_DIM;
    if (w > SCENE_PANEL_MAX_W)
        w = SCENE_PANEL_MAX_W;
    if (h > SCENE_PANEL_MAX_H)
        h = SCENE_PANEL_MAX_H;

    if (outW)
        *outW = w;
    if (outH)
        *outH = h;
}

static fn scenePanelLayoutHook(Panel *panel, Rect resolvedRect, any ud)
{
    ScenePanel *sp = (ScenePanel*) ud;
    if (!sp || ScenePanel_baseConst(sp) != panel || !Panel_isVisible(panel))
        return;

    if (!isfinite(resolvedRect.width) || !isfinite(resolvedRect.height) ||
        resolvedRect.width < 1.0f || resolvedRect.height < 1.0f) {
        return;
    }

    u32 w = SCENE_PANEL_MIN_DIM;
    u32 h = SCENE_PANEL_MIN_DIM;
    sceneClampRenderSize(resolvedRect.width, resolvedRect.height, &w, &h);

    Panel_setBadge(panel, resolvedRect.width - 20.0f, 18.0f, 5.0f,
                   ColorRGBA_pack(56u, 189u, 248u, 255u),
                   ColorRGBA_pack(255u, 255u, 255u, 90u));

    u32 prevW = ScenePanel_renderWField(sp);
    u32 prevH = ScenePanel_renderHField(sp);
    u32 diffW = w > prevW ? (w - prevW) : (prevW - w);
    u32 diffH = h > prevH ? (h - prevH) : (prevH - h);

    if (ScenePanel_latestVersionField(sp) == 0u || diffW >= 4u || diffH >= 4u) {
        ScenePanel_setRenderSizeFields(sp, w, h);
        ScenePanel_renderFrameNow(sp);
    } else {
        const SceneImage *held = ScenePanel_heldImageField(sp);
        if (held) {
            const GraphicsImage *srcImg = SceneImage_image(held);
            if (srcImg && GraphicsImage_isValid(srcImg)) {
                Panel_clearImages(panel);
                Panel_addImageFitted(panel, *srcImg, 0.0f, 0.0f,
                                     resolvedRect.width, resolvedRect.height,
                                     IMAGE_FIT_STRETCH, 1.0f, true);
            }
        }
    }
}

static bool scenePanelTickHook(Panel *panel, f32 dtSeconds, any ud)
{
    ScenePanel *sp = (ScenePanel*) ud;
    if (!sp || ScenePanel_baseConst(sp) != panel || !Panel_isVisible(panel))
        return false;

    if (!ScenePanel_autoSpinField(sp) || !isfinite(dtSeconds) || dtSeconds <= 0.0f)
        return false;

    f32 dt = dtSeconds;
    if (dt > 0.25f)
        dt = 0.25f;

    f32 accum = ScenePanel_tickAccumField(sp) + dt;
    if (accum < SCENE_PANEL_TICK_STEP) {
        ScenePanel_setTickAccumField(sp, accum);
        return true;
    }
    ScenePanel_setTickAccumField(sp, 0.0f);

    f32 nextSpin = ScenePanel_spinField(sp) + accum * 1.15f;
    if (nextSpin > SCENE_PANEL_PI * 200.0f)
        nextSpin = fmodf(nextSpin, SCENE_PANEL_PI * 2.0f);
    ScenePanel_setSpinField(sp, nextSpin);

    f32 yaw = ScenePanel_yawField(sp) + accum * 16.0f;
    if (yaw >= 360.0f)
        yaw -= 360.0f;
    ScenePanel_setOrbitFields(sp, yaw, ScenePanel_pitchField(sp), ScenePanel_distanceField(sp));
    ScenePanel_renderFrameNow(sp);
    return true;
}

static fn scenePanelOnDrag(Panel *panel, f32 dx, f32 dy, any ud)
{
    ScenePanel *sp = (ScenePanel*) ud;
    if (!sp || !panel || !isfinite(dx) || !isfinite(dy))
        return;

    Panel_moveBy(panel, -dx, -dy);
    f32 yaw = ScenePanel_yawField(sp) + dx * 0.45f;
    f32 pitch = ScenePanel_pitchField(sp) + dy * 0.45f;
    ScenePanel_setOrbit(sp, yaw, pitch, ScenePanel_distanceField(sp));
    ScenePanel_renderFrameNow(sp);
}

static bool scenePanelOnScroll(Panel *panel, f32 dx, f32 dy, any ud)
{
    (discard) panel;
    (discard) dx;
    ScenePanel *sp = (ScenePanel*) ud;
    if (!sp || !isfinite(dy))
        return false;

    f32 dist = ScenePanel_distanceField(sp) - dy * 0.25f;
    ScenePanel_setOrbit(sp, ScenePanel_yawField(sp), ScenePanel_pitchField(sp), dist);
    ScenePanel_renderFrameNow(sp);
    return true;
}

;;CONSTRUCTOR
ScenePanel *ScenePanel_2(f32 width, f32 height)
{
    f32 safeW = (isfinite(width) && width >= 1.0f) ? width : SCENE_PANEL_DEFAULT_W;
    f32 safeH = (isfinite(height) && height >= 1.0f) ? height : SCENE_PANEL_DEFAULT_H;

    ScenePanel *sp = (ScenePanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ScenePanel));
    if (!sp)
        return nullptr;

    memset(sp, 0, sizeof(ScenePanel));
    Panel *base = ScenePanel_baseMut(sp);
    if (!LeafPanel_initBase((LeafPanel*) base, safeW, safeH, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), sp);
        return nullptr;
    }

    Panel_setBackground(base, ColorRGBA_pack(11u, 15u, 26u, 255u));
    Panel_setBorder(base, ColorRGBA_pack(56u, 189u, 248u, 180u), 1.5f);
    Panel_setRadius(base, 12.0f);
    Panel_setClipsChildren(base, true);
    Panel_setDraggable(base, true);

    u32 pxW = SCENE_PANEL_MIN_DIM;
    u32 pxH = SCENE_PANEL_MIN_DIM;
    sceneClampRenderSize(safeW, safeH, &pxW, &pxH);

    ScenePanel_setViewField(sp, MeldView_2(pxW, pxH));
    ScenePanel_setWorldSpaceField(sp, Space_2(SpaceId_2(1u, 1u), CoordSpace_0()));
    ScenePanel_setCubeTransformField(sp, Transform_3(vec3f_0(), quat32_0(), vec3f_3(1.1f, 1.1f, 1.1f)));
    ScenePanel_setCrystalTransformField(sp, Transform_3(vec3f_0(), quat32_0(), vec3f_3(0.62f, 0.85f, 0.62f)));
    ScenePanel_setRenderSizeFields(sp, pxW, pxH);
    ScenePanel_setOrbitFields(sp, 32.0f, 22.0f, 4.6f);
    ScenePanel_setAutoSpinField(sp, true);
    ScenePanel_setWireframeField(sp, false);

    Label *hud = Label("MELD 3D | init", ColorRGBA_pack(186u, 230u, 253u, 240u));
    if (hud) {
        Label_setFont(hud, "Menlo", 11.0f, false);
        Label_setOffset(hud, 12.0f, 10.0f);
        Panel_addLabel(base, hud);
        ScenePanel_setHudLabelField(sp, hud);
    }

    Panel_setBadge(base, safeW - 20.0f, 18.0f, 5.0f,
                   ColorRGBA_pack(56u, 189u, 248u, 255u),
                   ColorRGBA_pack(255u, 255u, 255u, 90u));

    MouseAdapter ma = MouseAdapter_0();
    MouseAdapter_setMouseDragged(&ma, scenePanelOnDrag);
    MouseAdapter_setMouseScrolled(&ma, scenePanelOnScroll);
    MouseAdapter_setUserdata(&ma, sp);
    MouseEvent_bindAdapter(base, ma);

    Panel_setOnCleanup(base, scenePanelCleanupHook, sp);
    Panel_setOnLayout(base, scenePanelLayoutHook, sp);
    Panel_onTick(base, scenePanelTickHook, sp);
    sceneUpdateHud(sp);
    return sp;
}

;;CONSTRUCTOR
ScenePanel *ScenePanel_0()
{
    return ScenePanel_2(SCENE_PANEL_DEFAULT_W, SCENE_PANEL_DEFAULT_H);
}

;;DECONSTRUCT
fn ScenePanel_destroy(ScenePanel *sp)
{
    if (!sp)
        return;

    Panel *base = ScenePanel_baseMut(sp);
    if (Panel_parent(base) || Panel_isOwnedByFrame(base)) {
        THROW("ScenePanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    Panel_destroy(base);
}

;;GETTER
Panel *ScenePanel_panel(const ScenePanel *sp)
{
    return (Panel*) ScenePanel_baseConst(sp);
}

fn ScenePanel_bindGraphics(ScenePanel *sp, Graphics *g, ImageArena *arena)
{
    if (!sp)
        return;

    if (ScenePanel_graphicsField(sp) != g || ScenePanel_arenaField(sp) != arena)
        sceneReleaseRingTextures(sp);

    ScenePanel_setGraphicsField(sp, g);
    ScenePanel_setArenaField(sp, arena);
    if (g && arena)
        ScenePanel_renderFrameNow(sp);
}

;;SETTER
fn ScenePanel_setOrbit(ScenePanel *sp, f32 yawDeg, f32 pitchDeg, f32 distance)
{
    if (!sp)
        return;

    f32 y = isfinite(yawDeg) ? yawDeg : ScenePanel_yawField(sp);
    f32 p = isfinite(pitchDeg) ? pitchDeg : ScenePanel_pitchField(sp);
    f32 d = isfinite(distance) ? distance : ScenePanel_distanceField(sp);
    if (p < -85.0f)
        p = -85.0f;
    if (p > 85.0f)
        p = 85.0f;
    if (d < 1.8f)
        d = 1.8f;
    if (d > 32.0f)
        d = 32.0f;

    ScenePanel_setOrbitFields(sp, y, p, d);
    sceneUpdateHud(sp);
}

;;SETTER
fn ScenePanel_setAutoSpin(ScenePanel *sp, bool enabled)
{
    ScenePanel_setAutoSpinField(sp, enabled);
}

;;GETTER
bool ScenePanel_autoSpin(const ScenePanel *sp)
{
    return ScenePanel_autoSpinField(sp);
}

;;SETTER
fn ScenePanel_setWireframe(ScenePanel *sp, bool wireframe)
{
    if (!sp)
        return;

    ScenePanel_setWireframeField(sp, wireframe);
    ScenePanel_renderFrameNow(sp);
}

;;GETTER
bool ScenePanel_wireframe(const ScenePanel *sp)
{
    return ScenePanel_wireframeField(sp);
}

fn ScenePanel_renderFrameNow(ScenePanel *sp)
{
    if (!sp)
        return;

    u32 w = ScenePanel_renderWField(sp);
    u32 h = ScenePanel_renderHField(sp);
    if (w < SCENE_PANEL_MIN_DIM || h < SCENE_PANEL_MIN_DIM) {
        w = SCENE_PANEL_MIN_DIM;
        h = SCENE_PANEL_MIN_DIM;
    }

    MeldView *view = ScenePanel_viewMut(sp);
    MeldView_setDimensions(view, w, h);
    f32 aspect = (h > 0u) ? ((f32) w / (f32) h) : 1.0f;
    MeldView_setCameraField(view, Camera_3(1.04719755f, aspect, 0.1f));

    f32 angle = ScenePanel_spinField(sp);
    vec3f cubeAxis = vec3f_normalize(vec3f_3(0.35f, 1.0f, 0.2f));
    ScenePanel_setCubeTransformField(sp, Transform_3(
        vec3f_0(), quat32_2(cubeAxis, angle), vec3f_3(1.1f, 1.1f, 1.1f)));

    vec3f octAxis = vec3f_normalize(vec3f_3(-0.4f, 0.85f, 0.6f));
    ScenePanel_setCrystalTransformField(sp, Transform_3(
        vec3f_0(), quat32_2(octAxis, -angle * 1.65f), vec3f_3(0.62f, 0.85f, 0.62f)));

    SceneImageRing *ring = MeldView_ring(view);
    u32 slotIdx = sceneSelectRingCandidate(ring);
    SceneImage *slot = ringSlotPtr(ring, slotIdx);

    Graphics *g = ScenePanel_graphicsField(sp);
    ImageArena *arena = ScenePanel_arenaField(sp);
    if (g && arena && slot) {
        const GraphicsImage *cur = SceneImage_image(slot);
        GraphicsImage img = cur ? *cur : GraphicsImage();
        if (!GraphicsImage_isValid(&img) ||
            GraphicsImage_format(&img) != PIXEL_FORMAT_RGBA8_UNORM ||
            GraphicsImage_width(&img) != w ||
            GraphicsImage_height(&img) != h) {
            if (GraphicsImage_isValid(&img))
                ImageArena_free(arena, GraphicsImage_data(&img));

            img = GraphicsImage(g, arena, w, h, PIXEL_FORMAT_RGBA8_UNORM);
            slotSetImage(slot, img);
        }

        if (GraphicsImage_isValid(&img)) {
            const ImagePool *pool = Graphics_pool(g);
            u8 *px = (u8*) ImageMemory_map(pool, GraphicsImage_data(&img));
            u32 stride = GraphicsImage_strideBytes(&img);
            if (px) {
                sceneRenderSoftware3D(sp, px, stride, w, h);
            } else {
                bytes tightBytes = (bytes) w * (bytes) h * 4u;
                u8 *scratch = (u8*) MemoryArena_alloc(Darling_arena(), 0, tightBytes);
                if (scratch) {
                    u32 tightStride = w * 4u;
                    sceneRenderSoftware3D(sp, scratch, tightStride, w, h);
                    vpointer dstAddr = GraphicsImage_data(&img);
                    for (u32 y = 0u; y < h; y++) {
                        ImageMemory_write(pool,
                                          dstAddr + (u64) y * (u64) stride,
                                          scratch + (bytes) y * (bytes) tightStride,
                                          (bytes) tightStride);
                    }
                    MemoryArena_free(Darling_arena(), scratch);
                }
            }
        }
    }

    u64 ver = SceneImageRing_publishNext(ring);
    ScenePanel_setLatestVersionField(sp, ver);
    ScenePanel_setFrameCounterField(sp, ScenePanel_frameCounterField(sp) + 1u);

    const SceneImage *prevHeld = ScenePanel_heldImageField(sp);
    if (prevHeld)
        SceneImageRing_release(ring, prevHeld);

    const SceneImage *newest = SceneImageRing_acquireNewest(ring);
    ScenePanel_setHeldImageField(sp, newest);

    Panel *base = ScenePanel_baseMut(sp);
    if (newest) {
        const GraphicsImage *srcImg = SceneImage_image(newest);
        if (srcImg && GraphicsImage_isValid(srcImg)) {
            Panel_clearImages(base);
            Panel_addImageFitted(base, *srcImg, 0.0f, 0.0f,
                                 Panel_width(base), Panel_height(base),
                                 IMAGE_FIT_STRETCH, 1.0f, true);
        }
    }

    sceneUpdateHud(sp);
}

;;GETTER
u64 ScenePanel_publishedVersion(const ScenePanel *sp)
{
    return ScenePanel_latestVersionField(sp);
}

;;GETTER
MeldView *ScenePanel_meldView(ScenePanel *sp)
{
    return ScenePanel_viewMut(sp);
}
