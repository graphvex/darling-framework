#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "frame/frame.h"
#include "panel/scene_panel_internal.h"
#include "nio/darling_memory.h"
#include "vexspoke/time/nanotime.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(offsetof(ScenePanelData, base) == 0, "ScenePanel must inherit Panel at offset 0");

#define SCENE_PANEL_DEFAULT_W       520.0f
#define SCENE_PANEL_DEFAULT_H       360.0f
#define SCENE_PANEL_DEFAULT_GPU_W   1280u
#define SCENE_PANEL_DEFAULT_GPU_H   720u
#define SCENE_PANEL_DEFAULT_FPS_CAP 120.0f
#define SCENE_PANEL_PI              3.1415926535f

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ScenePanel (graphvex/darling/panel/scene_panel.c)
 * ============================================================================
 * Interactive 3D viewport widget inheriting Panel at offset 0. Delegates all
 * 3D rendering to meld's hardware GPU MeldSceneGpu + off-Thread-0 MeldSceneLane backed by a triple-buffered SceneImageRing allocated once at fixed monitor
 * physical LCD glass resolution. Thread 0 never runs CPU rasterization and
 * never reallocates GPU textures during resize; instead, collage naturally
 * middle-center scissors the full-resolution SceneImage into the panel bounds.
 *
 * When hidden, MeldSceneLane parks at 0% CPU and 0% GPU while keeping the
 * latest SceneImage pinned for instant paint on return.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScenePanel (panel/scene_panel.c)
 * ============================================================================
 * Embedded 3D meld viewport backed by off-thread GPU MeldSceneGpu + 3-slot ring.
 *
 * --CONSTANTS----------------------------
 * private  const f32 SCENE_PANEL_DEFAULT_W       default panel width (520)
 * private  const f32 SCENE_PANEL_DEFAULT_H       default panel height (360)
 * private  const u32 SCENE_PANEL_DEFAULT_GPU_W   default GPU target width (1280)
 * private  const u32 SCENE_PANEL_DEFAULT_GPU_H   default GPU target height (720)
 *
 * --FIELDS-------------------------------
 * private  LeafPanel      base                   embedded Panel at offset 0
 * private  MeldView       view                   embedded meld view + 3-slot ring
 * private  MeldSceneGpu gpu                    owns MeldSceneGpu, 1:1
 * private  MeldSceneLane lane                   owns MeldSceneLane, 1:1
 * private  const SceneImage *heldImage           pinned ring slot on Thread 0
 * private  Graphics hostGraphics           borrows host Graphics, 1:1
 * private  u32            targetW / targetH      fixed GPU ring dimensions
 * private  SpinLock       stateLock              guards orbit/spin/wireframe params
 * private  f32            yawDeg / pitchDeg / distance / spinAngleRad
 * private  bool           autoSpin / wireframe
 * private  _Atomic bool   demandActive / sceneDirty
 * private  _Atomic u64    latestVersion
 * private  u64            heldVersion
 * private  Label hudLabel
 *
 * --CONSTRUCTORS-------------------------
 * public   ScenePanel_0 / _2                     allocates ScenePanel * --FUNCTIONS----------------------------
 * public   ScenePanel_destroy                    destroys detached ScenePanel public   ScenePanel_setRenderResolution        sets fixed GPU ring resolution
 * public   ScenePanel_bindGraphics               attaches ScenePool + starts GPU ring
 * public   ScenePanel_setDemand                  parks or wakes off-thread GPU lane
 * public   ScenePanel_renderFrameNow             renders 1 GPU frame immediately
 * private  scenePanelLaneTick                    off-Thread-0 GPU render loop tick
 * private  scenePanelAttachHeld                  middle-center scissor image bind
 * private  scenePanelSwapNewest                  non-blocking Thread-0 ring acquire
 * private  scenePanelCleanupHook                 stops lane, detaches pool, frees GPU
 * private  scenePanelLayoutHook                  zero-alloc middle-center scissor update
 * private  scenePanelTickHook                    acquires newest GPU slot on visible tick
 *
 * --GETTERS------------------------------
 * public   ScenePanel_panel / autoSpin / wireframe / publishedVersion / meldView
 *
 * --SETTERS------------------------------
 * public   ScenePanel_setOrbit / setAutoSpin / setWireframe
 * ============================================================================
 */

;;GETTER
static Panel ScenePanel_baseMut(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel ScenePanel_baseConst(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static MeldView *ScenePanel_viewMut(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).view;
}

;;SETTER
static fn ScenePanel_setViewField(ScenePanel sp, MeldView view)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).view = view;
}

;;GETTER
static MeldSceneGpu ScenePanel_gpuField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
    {
        MeldSceneGpu emptyG;
        emptyG.id = 0;
        emptyG.pointer = nullptr;
        return emptyG;
    }

    return (*d).gpu;
}

;;SETTER
static fn ScenePanel_setGpuField(ScenePanel sp, MeldSceneGpu gpu)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).gpu = gpu;
}

;;GETTER
static MeldSceneLane ScenePanel_laneField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
    {
        MeldSceneLane emptyL;
        emptyL.id = 0;
        emptyL.pointer = nullptr;
        return emptyL;
    }

    return (*d).lane;
}

;;SETTER
static fn ScenePanel_setLaneField(ScenePanel sp, MeldSceneLane lane)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).lane = lane;
}

;;GETTER
static const SceneImage *ScenePanel_heldImageField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).heldImage;
}

;;SETTER
static fn ScenePanel_setHeldImageField(ScenePanel sp, const SceneImage *held)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).heldImage = held;
}

;;GETTER
static Graphics ScenePanel_hostGraphicsField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
    {
        Graphics emptyGr;
        emptyGr.id = 0;
        emptyGr.pointer = nullptr;
        return emptyGr;
    }

    return (*d).hostGraphics;
}

;;SETTER
static fn ScenePanel_setHostGraphicsField(ScenePanel sp, Graphics g)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).hostGraphics = g;
}

;;GETTER
static u32 ScenePanel_targetWField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return SCENE_PANEL_DEFAULT_GPU_W;

    return (*d).targetW;
}

;;GETTER
static u32 ScenePanel_targetHField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return SCENE_PANEL_DEFAULT_GPU_H;

    return (*d).targetH;
}

;;SETTER
static fn ScenePanel_setTargetSizeFields(ScenePanel sp, u32 w, u32 h)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).targetW = w;
    (*d).targetH = h;
}

;;GETTER
static SpinLock *ScenePanel_stateLockPtr(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).stateLock;
}

;;SETTER
static fn ScenePanel_initStateLock(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    memset(ScenePanel_stateLockPtr(sp), 0, sizeof(SpinLock));
}

;;GETTER
static f32 ScenePanel_yawField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 32.0f;

    return (*d).yawDeg;
}

;;GETTER
static f32 ScenePanel_pitchField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 22.0f;

    return (*d).pitchDeg;
}

;;GETTER
static f32 ScenePanel_distanceField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 4.6f;

    return (*d).distance;
}

;;SETTER
static fn ScenePanel_setOrbitFields(ScenePanel sp, f32 yaw, f32 pitch, f32 dist)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).yawDeg = yaw;
    (*d).pitchDeg = pitch;
    (*d).distance = dist;
}

;;GETTER
static f32 ScenePanel_spinField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).spinAngleRad;
}

;;SETTER
static fn ScenePanel_setSpinField(ScenePanel sp, f32 angle)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).spinAngleRad = angle;
}

;;GETTER
static bool ScenePanel_autoSpinField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).autoSpin;
}

;;SETTER
static fn ScenePanel_setAutoSpinField(ScenePanel sp, bool enabled)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).autoSpin = enabled;
}

;;GETTER
static bool ScenePanel_wireframeField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).wireframe;
}

;;SETTER
static fn ScenePanel_setWireframeField(ScenePanel sp, bool wireframe)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).wireframe = wireframe;
}

;;GETTER
static MeldRenderPipeline ScenePanel_pipelineField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return MELD_PIPELINE_CLUSTERED_FORWARD;

    return (*d).pipeline;
}

;;SETTER
static fn ScenePanel_setPipelineField(ScenePanel sp, MeldRenderPipeline pipeline)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).pipeline = pipeline;
}

;;GETTER
static any ScenePanel_demandAtomPtr(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).demandActive;
}

;;GETTER
static bool ScenePanel_demandField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return atomic_load(&(*d).demandActive);
}

;;SETTER
static fn ScenePanel_setDemandField(ScenePanel sp, bool active)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    atomic_store((_Atomic bool*) ScenePanel_demandAtomPtr(sp), active);
}

;;GETTER
static any ScenePanel_dirtyAtomPtr(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).sceneDirty;
}

;;GETTER
static bool ScenePanel_dirtyField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return atomic_load(&(*d).sceneDirty);
}

;;SETTER
static fn ScenePanel_setDirtyField(ScenePanel sp, bool dirty)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    atomic_store((_Atomic bool*) ScenePanel_dirtyAtomPtr(sp), dirty);
}

;;GETTER
static any ScenePanel_latestVersionAtomPtr(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).latestVersion;
}

;;GETTER
static u64 ScenePanel_latestVersionField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return atomic_load(&(*d).latestVersion);
}

;;SETTER
static fn ScenePanel_setLatestVersionField(ScenePanel sp, u64 ver)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    atomic_store((_Atomic u64*) ScenePanel_latestVersionAtomPtr(sp), ver);
}

;;GETTER
static u64 ScenePanel_heldVersionField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).heldVersion;
}

;;SETTER
static fn ScenePanel_setHeldVersionField(ScenePanel sp, u64 ver)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).heldVersion = ver;
}

;;GETTER
static f32 ScenePanel_fpsCapField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return SCENE_PANEL_DEFAULT_FPS_CAP;

    return (*d).fpsCap;
}

;;SETTER
static fn ScenePanel_setFpsCapField(ScenePanel sp, f32 cap)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).fpsCap = cap;
}

;;GETTER
static any ScenePanel_fpsAtomPtr(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return &(*d).measuredFpsX10;
}

;;GETTER
static u32 ScenePanel_fpsX10Field(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return atomic_load(&(*d).measuredFpsX10);
}

;;SETTER
static fn ScenePanel_setFpsX10Field(ScenePanel sp, u32 fpsX10)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    atomic_store((_Atomic u32*) ScenePanel_fpsAtomPtr(sp), fpsX10);
}

;;GETTER
static u64 ScenePanel_fpsWindowStartField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).fpsWindowStartNs;
}

;;GETTER
static u32 ScenePanel_fpsWindowFramesField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).fpsWindowFrames;
}

;;SETTER
static fn ScenePanel_setFpsWindowFields(ScenePanel sp, u64 startNs, u32 frames)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).fpsWindowStartNs = startNs;
    (*d).fpsWindowFrames = frames;
}

static fn scenePanelRecordGpuFrameFps(ScenePanel sp)
{
    if (!sp.pointer)
        return;

    u64 nowNs = NanoTime_now();
    u64 startNs = ScenePanel_fpsWindowStartField(sp);
    if (startNs == 0u || nowNs < startNs) {
        ScenePanel_setFpsWindowFields(sp, nowNs, 1u);
        return;
    }

    u32 frames = ScenePanel_fpsWindowFramesField(sp) + 1u;
    u64 elapsedNs = nowNs - startNs;
    if (elapsedNs >= 250000000ULL) {
        d64 fps = ((d64) frames * 1000000000.0) / (d64) elapsedNs;
        u32 scaled = fps > 0.0 ? (u32) lround(fps * 10.0) : 0u;
        ScenePanel_setFpsX10Field(sp, scaled);
        ScenePanel_setFpsWindowFields(sp, nowNs, 0u);
    } else {
        ScenePanel_setFpsWindowFields(sp, startNs, frames);
    }
}

;;GETTER
static Label ScenePanel_hudLabelField(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).hudLabel;
}

;;SETTER
static fn ScenePanel_setHudLabelField(ScenePanel sp, Label lbl)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).hudLabel = lbl;
}

;;GETTER
static utf8 *ScenePanel_hudTextBuf(ScenePanel sp)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).hudText;
}

static MeldSceneParams scenePanelSnapshotParams(ScenePanel sp)
{
    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    MeldSceneParams p = MeldSceneParams(
        ScenePanel_yawField(sp),
        ScenePanel_pitchField(sp),
        ScenePanel_distanceField(sp),
        ScenePanel_spinField(sp),
        1.04719755f,
        ScenePanel_wireframeField(sp),
        ScenePanel_pipelineField(sp));
    SpinLock_unlock(lock);
    return p;
}

static fn sceneUpdateHud(ScenePanel sp)
{
    if (!sp.pointer)
        return;

    Label lbl = ScenePanel_hudLabelField(sp);
    utf8 *buf = ScenePanel_hudTextBuf(sp);
    if (!lbl.pointer || !buf)
        return;

    MeldSceneParams p = scenePanelSnapshotParams(sp);
    MeldSceneGpu gpu = ScenePanel_gpuField(sp);
    u32 gw = gpu.pointer ? MeldSceneGpu_width(gpu) : ScenePanel_targetWField(sp);
    u32 gh = gpu.pointer ? MeldSceneGpu_height(gpu) : ScenePanel_targetHField(sp);

    f32 liveFps = ScenePanel_fps(sp);
    string pipeTag = (p.pipeline == MELD_PIPELINE_CLUSTERED_DEFERRED) ? "C-DEF" : "C-FWD";
    utf8 nextText[SCENE_PANEL_HUD_CAP];
    snprintf(nextText, sizeof(nextText),
             "MELD HW %ux%u | %.1f fps | %s | v%llu | d %.1f | %s",
             (unsigned) gw,
             (unsigned) gh,
             (d64) liveFps,
             pipeTag,
             (unsigned long long) ScenePanel_latestVersionField(sp),
             (d64) p.distance,
             p.wireframe ? "WIRE" : "SHADED");

    bool diff = false;
    for (u32 i = 0u; i < SCENE_PANEL_HUD_CAP; i++) {
        if (buf[i] != nextText[i]) {
            diff = true;
            break;
        }
        if (nextText[i] == '\0')
            break;
    }
    if (!diff)
        return;

    snprintf(buf, SCENE_PANEL_HUD_CAP, "%s", (string) nextText);
    Label_setText(lbl, (string) buf);
}

static fn scenePanelAttachHeld(ScenePanel sp, f32 panelW, f32 panelH)
{
    if (!sp.pointer || panelW < 1.0f || panelH < 1.0f)
        return;

    Panel base = ScenePanel_baseMut(sp);
    const SceneImage *held = ScenePanel_heldImageField(sp);
    if (!held)
        return;

    const Image *img = SceneImage_asImage(held);
    if (!img || !Image_isValid(img))
        return;

    Panel_clearImages(base);
    Panel_addImageRefFitted(base, img, 0.0f, 0.0f, panelW, panelH,
                            IMAGE_FIT_COVER, 1.0f, true);
}

static bool scenePanelSwapNewest(ScenePanel sp)
{
    if (!sp.pointer)
        return false;

    MeldSceneGpu gpu = ScenePanel_gpuField(sp);
    if (!gpu.pointer)
        return false;

    u64 latest = ScenePanel_latestVersionField(sp);
    if (latest == 0u || latest == ScenePanel_heldVersionField(sp))
        return false;

    const SceneImage *newest = MeldSceneGpu_acquireNewest(gpu);
    if (!newest)
        return false;

    u64 ver = SceneImage_version(newest);
    if (ver == ScenePanel_heldVersionField(sp)) {
        MeldSceneGpu_release(gpu, newest);
        return false;
    }

    const SceneImage *prevHeld = ScenePanel_heldImageField(sp);
    ScenePanel_setHeldImageField(sp, newest);
    ScenePanel_setHeldVersionField(sp, ver);

    Panel base = ScenePanel_baseMut(sp);
    Rect r = Panel_resolvedRect(base);
    f32 pw = r.width >= 1.0f ? r.width : Panel_width(base);
    f32 ph = r.height >= 1.0f ? r.height : Panel_height(base);
    scenePanelAttachHeld(sp, pw, ph);

    if (prevHeld)
        MeldSceneGpu_release(gpu, prevHeld);

    sceneUpdateHud(sp);
    return true;
}

static bool scenePanelLaneTick(MeldSceneLane lane, d64 dtSeconds,
                               u64 tickIndex, any userdata)
{
    (discard) lane;
    (discard) tickIndex;
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) userdata;
    if (!sp.pointer)
        return false;

    MeldSceneGpu gpu = ScenePanel_gpuField(sp);
    if (!gpu.pointer)
        return false;

    if (!ScenePanel_demandField(sp))
        return false;

    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    bool spinning = ScenePanel_autoSpinField(sp);
    bool dirty = ScenePanel_dirtyField(sp);
    if (!spinning && !dirty) {
        SpinLock_unlock(lock);
        return false;
    }

    if (spinning) {
        f32 dt = (f32) dtSeconds;
        if (!isfinite(dt) || dt <= 0.0f)
            dt = 0.016f;

        if (dt > 0.1f)
            dt = 0.1f;

        f32 nextSpin = ScenePanel_spinField(sp) + dt * 1.15f;
        if (nextSpin > SCENE_PANEL_PI * 200.0f)
            nextSpin = fmodf(nextSpin, SCENE_PANEL_PI * 2.0f);

        ScenePanel_setSpinField(sp, nextSpin);

        f32 yaw = ScenePanel_yawField(sp) + dt * 16.0f;
        if (yaw >= 360.0f)
            yaw -= 360.0f;

        ScenePanel_setOrbitFields(sp, yaw, ScenePanel_pitchField(sp),
                                  ScenePanel_distanceField(sp));
    }

    ScenePanel_setDirtyField(sp, false);
    MeldSceneParams params = MeldSceneParams(
        ScenePanel_yawField(sp),
        ScenePanel_pitchField(sp),
        ScenePanel_distanceField(sp),
        ScenePanel_spinField(sp),
        1.04719755f,
        ScenePanel_wireframeField(sp),
        ScenePanel_pipelineField(sp));
    SpinLock_unlock(lock);

    u64 ver = MeldSceneGpu_render(gpu, &params);
    if (ver > 0u) {
        ScenePanel_setLatestVersionField(sp, ver);
        scenePanelRecordGpuFrameFps(sp);
        Frame_wake();
    }

    return spinning || ScenePanel_dirtyField(sp);
}

static fn scenePanelTeardownGpu(ScenePanel sp)
{
    if (!sp.pointer)
        return;

    ScenePanel_setDemandField(sp, false);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    MeldSceneLane emptyL;
    emptyL.id = 0;
    emptyL.pointer = nullptr;
    ScenePanel_setLaneField(sp, emptyL);
    if (lane.pointer)
        MeldSceneLane_destroy(&lane);

    Panel_clearImages(ScenePanel_baseMut(sp));

    MeldSceneGpu gpu = ScenePanel_gpuField(sp);
    const SceneImage *held = ScenePanel_heldImageField(sp);
    if (held && gpu.pointer)
        MeldSceneGpu_release(gpu, held);

    ScenePanel_setHeldImageField(sp, nullptr);
    ScenePanel_setHeldVersionField(sp, 0u);

    Graphics hostG = ScenePanel_hostGraphicsField(sp);
    if (hostG.pointer && gpu.pointer)
        Graphics_detachPool(hostG, MeldSceneGpu_pool(gpu));

    MeldSceneGpu emptyG;
    emptyG.id = 0;
    emptyG.pointer = nullptr;
    ScenePanel_setGpuField(sp, emptyG);
    if (gpu.pointer)
        MeldSceneGpu_destroy(&gpu);

    Graphics emptyGr;
    emptyGr.id = 0;
    emptyGr.pointer = nullptr;
    ScenePanel_setHostGraphicsField(sp, emptyGr);
}

static fn scenePanelCleanupHook(Panel panel, any ud)
{
    (discard) panel;
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) ud;
    if (!sp.pointer)
        return;

    scenePanelTeardownGpu(sp);
}

static fn scenePanelLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) ud;
    if (!sp.pointer || ScenePanel_baseConst(sp).pointer != panel.pointer)
        return;

    if (!Panel_isVisible(panel)) {
        ScenePanel_setDemand(sp, false);
        return;
    }

    if (!isfinite(resolvedRect.width) || !isfinite(resolvedRect.height) ||
        resolvedRect.width < 1.0f || resolvedRect.height < 1.0f) {
        return;
    }

    Panel_setBadge(panel, resolvedRect.width - 20.0f, 18.0f, 5.0f,
                   ColorRGBA_pack(56u, 189u, 248u, 255u),
                   ColorRGBA_pack(255u, 255u, 255u, 90u));

    (discard) scenePanelSwapNewest(sp);
    scenePanelAttachHeld(sp, resolvedRect.width, resolvedRect.height);
}

static bool scenePanelTickHook(Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) ud;
    if (!sp.pointer || ScenePanel_baseConst(sp).pointer != panel.pointer)
        return false;

    if (!Panel_isVisible(panel)) {
        ScenePanel_setDemand(sp, false);
        return false;
    }

    if (!ScenePanel_demandField(sp))
        ScenePanel_setDemand(sp, true);

    bool swapped = scenePanelSwapNewest(sp);
    return swapped;
}

static fn scenePanelOnDrag(Panel panel, f32 dx, f32 dy, any ud)
{
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) ud;
    if (!sp.pointer || !panel.pointer || !isfinite(dx) || !isfinite(dy))
        return;

    Panel_moveBy(panel, -dx, -dy);
    MeldSceneParams cur = scenePanelSnapshotParams(sp);
    ScenePanel_setOrbit(sp, cur.yawDeg + dx * 0.45f, cur.pitchDeg + dy * 0.45f, cur.distance);
}

static bool scenePanelOnScroll(Panel panel, f32 dx, f32 dy, any ud)
{
    (discard) panel;
    (discard) dx;
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = (ScenePanelData*) ud;
    if (!sp.pointer || !isfinite(dy))
        return false;

    MeldSceneParams cur = scenePanelSnapshotParams(sp);
    ScenePanel_setOrbit(sp, cur.yawDeg, cur.pitchDeg, cur.distance - dy * 0.25f);
    return true;
}

;;CONSTRUCTOR
ScenePanel ScenePanel_2(f32 width, f32 height)
{
    f32 safeW = (isfinite(width) && width >= 1.0f) ? width : SCENE_PANEL_DEFAULT_W;
    f32 safeH = (isfinite(height) && height >= 1.0f) ? height : SCENE_PANEL_DEFAULT_H;

    ScenePanelData *d = (ScenePanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ScenePanelData));
    if (!d)
        return ScenePanel_zero();

    memset(d, 0, sizeof(ScenePanelData));
    ScenePanel sp = ScenePanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = d;
    Panel base = ScenePanel_baseMut(sp);
    if (!LeafPanel_initBase(LeafPanel_fromPanel(Panel_as(base)), safeW, safeH, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), sp.pointer);
        return ScenePanel_zero();
    }

    Panel_setBackground(base, ColorRGBA_pack(11u, 15u, 26u, 255u));
    Panel_setBorder(base, ColorRGBA_pack(56u, 189u, 248u, 180u), 1.5f);
    Panel_setRadius(base, 12.0f);
    Panel_setClipsChildren(base, true);
    Panel_setDraggable(base, true);

    ScenePanel_initStateLock(sp);
    ScenePanel_setTargetSizeFields(sp, SCENE_PANEL_DEFAULT_GPU_W, SCENE_PANEL_DEFAULT_GPU_H);
    ScenePanel_setViewField(sp, MeldView_2(SCENE_PANEL_DEFAULT_GPU_W, SCENE_PANEL_DEFAULT_GPU_H));
    ScenePanel_setOrbitFields(sp, 32.0f, 22.0f, 4.6f);
    ScenePanel_setAutoSpinField(sp, true);
    ScenePanel_setWireframeField(sp, false);
    ScenePanel_setPipelineField(sp, MELD_PIPELINE_CLUSTERED_FORWARD);
    ScenePanel_setDemandField(sp, false);
    ScenePanel_setDirtyField(sp, true);
    ScenePanel_setLatestVersionField(sp, 0u);
    ScenePanel_setFpsCapField(sp, SCENE_PANEL_DEFAULT_FPS_CAP);
    ScenePanel_setFpsX10Field(sp, 0u);
    ScenePanel_setFpsWindowFields(sp, 0u, 0u);

    Label hud = Label("MELD GPU | init", ColorRGBA_pack(186u, 230u, 253u, 240u));
    if (hud.pointer) {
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
    MouseAdapter_setUserdata(&ma, sp.pointer);
    MouseEvent_bindAdapter(base, ma);

    Panel_setOnCleanup(base, scenePanelCleanupHook, sp.pointer);
    Panel_setOnLayout(base, scenePanelLayoutHook, sp.pointer);
    Panel_onTick(base, scenePanelTickHook, sp.pointer);
    sceneUpdateHud(sp);
    return sp;
}

;;CONSTRUCTOR
ScenePanel ScenePanel_0()
{
    return ScenePanel_2(SCENE_PANEL_DEFAULT_W, SCENE_PANEL_DEFAULT_H);
}

;;DECONSTRUCT
fn ScenePanel_destroy(ScenePanel *sp)
{
    if (!sp)
        return;

    Panel base = ScenePanel_baseMut(*sp);
    if (Panel_parent(base).pointer || Panel_isOwnedByFrame(base)) {
        THROW("ScenePanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    Panel_destroy(&base);
}

;;GETTER
Panel ScenePanel_panel(ScenePanel sp)
{
    return (Panel ) ScenePanel_baseConst(sp);
}

fn ScenePanel_setRenderResolution(ScenePanel sp, u32 width, u32 height)
{
    if (!sp.pointer || width < 2u || height < 2u)
        return;

    if (width == ScenePanel_targetWField(sp) && height == ScenePanel_targetHField(sp))
        return;

    ScenePanel_setTargetSizeFields(sp, width, height);
    Graphics hostG = ScenePanel_hostGraphicsField(sp);
    if (hostG.pointer) {
        bool wasDemand = ScenePanel_demandField(sp);
        ImageArena emptyA;
        emptyA.id = 0;
        emptyA.pointer = nullptr;
        ScenePanel_bindGraphics(sp, hostG, emptyA);
        if (wasDemand)
            ScenePanel_setDemand(sp, true);
    } else {
        ScenePanel_setViewField(sp, MeldView_2(width, height));
    }
}

fn ScenePanel_bindGraphics(ScenePanel sp, Graphics g, ImageArena arena)
{
    (discard) arena;
    if (!sp.pointer)
        return;

    scenePanelTeardownGpu(sp);
    if (!g.pointer)
        return;

    u32 w = ScenePanel_targetWField(sp);
    u32 h = ScenePanel_targetHField(sp);
    MeldView *view = ScenePanel_viewMut(sp);
    ScenePanel_setViewField(sp, MeldView_2(w, h));

    MeldSceneGpu gpu = MeldSceneGpu(view, w, h);
    if (!gpu.pointer)
        return;

    (discard) Graphics_attachPool(g, MeldSceneGpu_pool(gpu));
    ScenePanel_setHostGraphicsField(sp, g);
    ScenePanel_setGpuField(sp, gpu);

    MeldSceneLane lane = MeldSceneLane(g, view, "meld.scene3d");
    if (lane.pointer) {
        f32 cap = ScenePanel_fpsCapField(sp);
        if (cap > 0.0f) {
            MeldSceneLane_setUncapped(lane, false);
            MeldSceneLane_setRefreshRate(lane, (d64) cap);
        } else {
            MeldSceneLane_setUncapped(lane, true);
        }
        MeldSceneLane_setTickCallback(lane, scenePanelLaneTick, sp.pointer);
        ScenePanel_setLaneField(sp, lane);
    }

    ScenePanel_renderFrameNow(sp);
}

fn ScenePanel_setDemand(ScenePanel sp, bool visible)
{
    if (!sp.pointer)
        return;

    bool prev = ScenePanel_demandField(sp);
    ScenePanel_setDemandField(sp, visible);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (!lane.pointer)
        return;

    if (visible) {
        ScenePanel_setDirtyField(sp, true);
        if (!prev)
            (discard) MeldSceneLane_startTimer(lane);
        MeldSceneLane_wakeTimer(lane);
    } else if (prev) {
        MeldSceneLane_stopTimer(lane);
        ScenePanel_setFpsX10Field(sp, 0u);
        ScenePanel_setFpsWindowFields(sp, 0u, 0u);
    }
}

;;SETTER
fn ScenePanel_setFPSCap(ScenePanel sp, f32 maxFps)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    f32 cap = (isfinite(maxFps) && maxFps > 0.0f) ? maxFps : 0.0f;
    ScenePanel_setFpsCapField(sp, cap);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (lane.pointer) {
        if (cap > 0.0f) {
            MeldSceneLane_setUncapped(lane, false);
            MeldSceneLane_setRefreshRate(lane, (d64) cap);
        } else {
            MeldSceneLane_setUncapped(lane, true);
        }
        if (ScenePanel_demandField(sp))
            MeldSceneLane_wakeTimer(lane);
    }
}

;;GETTER
f32 ScenePanel_fpsCap(ScenePanel sp)
{
    return ScenePanel_fpsCapField(sp);
}

;;GETTER
f32 ScenePanel_fps(ScenePanel sp)
{
    return (f32) ScenePanel_fpsX10Field(sp) * 0.1f;
}

;;SETTER
fn ScenePanel_setOrbit(ScenePanel sp, f32 yawDeg, f32 pitchDeg, f32 distance)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    f32 y = isfinite(yawDeg) ? yawDeg : ScenePanel_yawField(sp);
    f32 p = isfinite(pitchDeg) ? pitchDeg : ScenePanel_pitchField(sp);
    f32 dist = isfinite(distance) ? distance : ScenePanel_distanceField(sp);
    if (p < -85.0f)
        p = -85.0f;

    if (p > 85.0f)
        p = 85.0f;

    if (dist < 1.8f)
    {
        dist = 1.8f;
    }

    if (dist > 32.0f)
    {
        dist = 32.0f;
    }

    ScenePanel_setOrbitFields(sp, y, p, dist);
    ScenePanel_setDirtyField(sp, true);
    SpinLock_unlock(lock);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (lane.pointer && ScenePanel_demandField(sp))
        MeldSceneLane_wakeTimer(lane);

    sceneUpdateHud(sp);
}

;;SETTER
fn ScenePanel_setAutoSpin(ScenePanel sp, bool enabled)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    ScenePanel_setAutoSpinField(sp, enabled);
    if (enabled)
        ScenePanel_setDirtyField(sp, true);
    SpinLock_unlock(lock);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (lane.pointer && enabled && ScenePanel_demandField(sp))
        MeldSceneLane_wakeTimer(lane);
}

;;GETTER
bool ScenePanel_autoSpin(ScenePanel sp)
{
    return ScenePanel_autoSpinField(sp);
}

;;SETTER
fn ScenePanel_setWireframe(ScenePanel sp, bool wireframe)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    ScenePanel_setWireframeField(sp, wireframe);
    ScenePanel_setDirtyField(sp, true);
    SpinLock_unlock(lock);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (lane.pointer && ScenePanel_demandField(sp))
        MeldSceneLane_wakeTimer(lane);
    else
        ScenePanel_renderFrameNow(sp);
}

;;GETTER
bool ScenePanel_wireframe(ScenePanel sp)
{
    return ScenePanel_wireframeField(sp);
}

;;SETTER
fn ScenePanel_setPipeline(ScenePanel sp, MeldRenderPipeline pipeline)
{
    ScenePanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    MeldRenderPipeline safePipe = (pipeline == MELD_PIPELINE_CLUSTERED_DEFERRED)
        ? MELD_PIPELINE_CLUSTERED_DEFERRED
        : MELD_PIPELINE_CLUSTERED_FORWARD;
    SpinLock *lock = ScenePanel_stateLockPtr(sp);
    SpinLock_lock(lock);
    ScenePanel_setPipelineField(sp, safePipe);
    ScenePanel_setDirtyField(sp, true);
    SpinLock_unlock(lock);

    MeldSceneLane lane = ScenePanel_laneField(sp);
    if (lane.pointer && ScenePanel_demandField(sp))
        MeldSceneLane_wakeTimer(lane);
    else
        ScenePanel_renderFrameNow(sp);

    sceneUpdateHud(sp);
}

;;GETTER
MeldRenderPipeline ScenePanel_pipeline(ScenePanel sp)
{
    return ScenePanel_pipelineField(sp);
}

fn ScenePanel_renderFrameNow(ScenePanel sp)
{
    if (!sp.pointer)
        return;

    MeldSceneGpu gpu = ScenePanel_gpuField(sp);
    if (!gpu.pointer)
        return;

    MeldSceneParams params = scenePanelSnapshotParams(sp);
    u64 ver = MeldSceneGpu_render(gpu, &params);
    if (ver > 0u) {
        ScenePanel_setLatestVersionField(sp, ver);
        (discard) scenePanelSwapNewest(sp);
    }
}

;;GETTER
u64 ScenePanel_publishedVersion(ScenePanel sp)
{
    return ScenePanel_latestVersionField(sp);
}

;;GETTER
MeldView *ScenePanel_meldView(ScenePanel sp)
{
    return ScenePanel_viewMut(sp);
}
