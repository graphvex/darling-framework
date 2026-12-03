#include "vex.h"
#include "pages/scene3d/scene3d_page.h"
#include "nio/darling_memory.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Scene3dPage
 * ============================================================================
 * Live DarlingDemo exhibit hosting ScenePanel backed by meld's MeldView and
 * 3-slot SceneImageRing. Renders an animated rotating cube, counter-rotating
 * octahedron crystal, and ground coordinate grid with drag-orbit, scroll-zoom,
 * and toolbar controls for Auto-Spin, Wireframe, Reset Orbit, and Render Step.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Scene3dPage (test/pages/scene3d/scene3d_page.c)
 * ============================================================================
 * Scrollable column hosting toolbar controls, a live 3D ScenePanel viewport,
 * and a live SceneImage ring version + MeldView resolution readout.
 *
 * --CONSTRUCTORS-------------------------
 * public   Scene3dPage_3(...)       builds the live 3D / Meld exhibit
 *
 * --FUNCTIONS----------------------------
 * public   Scene3dPage_destroy(...) frees page wrapper and unmounted root
 * public   Scene3dPage_panel(...)   returns root Panel  public   Scene3dPage_scenePanel   returns live ScenePanel widget
 * private  sceneSyncReadout(...)    updates readout and toolbar button states
 * private  onSceneReadoutTick(...)  refreshes readout as auto-spin renders
 * private  onToggleSpin(...)        toggles ScenePanel auto-spin animation
 * private  onToggleWire(...)        toggles wireframe vs shaded rendering
 * private  onResetOrbit(...)        resets orbit yaw/pitch/distance
 * private  onRenderStep(...)        triggers one synchronous Render Step
 *
 * --GETTERS------------------------------
 * private  sceneGetRoot(...)        borrows root Panel  private  sceneGetPanel(...)       borrows live ScenePanel  private  sceneGetSpinBtn(...)     borrows Auto-Spin Button  private  sceneGetWireBtn(...)     borrows Wireframe Button  private  sceneGetReadout(...)     borrows readout Label  private  sceneGetBuf(...)         borrows readout string buffer
 * private  sceneThemeGraphics(...)  borrows DemoTheme Graphics context
 * private  sceneThemeArena(...)     borrows DemoTheme ImageArena  private  meldViewWidth(...)       returns MeldView width in pixels
 * private  meldViewHeight(...)      returns MeldView height in pixels
 *
 * --SETTERS------------------------------
 * private  sceneSetRoot(...)        stores root Panel  private  sceneSetFlow(...)        stores flow FlexPanel  private  sceneSetPanel(...)       stores ScenePanel  private  sceneSetSpinBtn(...)     stores Auto-Spin Button  private  sceneSetWireBtn(...)     stores Wireframe Button  private  sceneSetReadout(...)     stores readout Label  ============================================================================
 */

;;GETTER
static Panel sceneGetRoot(const Scene3dPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn sceneSetRoot(Scene3dPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn sceneSetFlow(Scene3dPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static ScenePanel sceneGetPanel(const Scene3dPage *p)
{
    if (!p)
        return ScenePanel_zero();

    return (*p).scene;
}

;;SETTER
static fn sceneSetPanel(Scene3dPage *p, ScenePanel sp)
{
    if (p)
        (*p).scene = sp;
}

;;GETTER
static Button sceneGetSpinBtn(const Scene3dPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).spinBtn;
}

;;SETTER
static fn sceneSetSpinBtn(Scene3dPage *p, Button b)
{
    if (p)
        (*p).spinBtn = b;
}

;;GETTER
static Button sceneGetWireBtn(const Scene3dPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).wireBtn;
}

;;SETTER
static fn sceneSetWireBtn(Scene3dPage *p, Button b)
{
    if (p)
        (*p).wireBtn = b;
}

;;GETTER
static Button sceneGetFwdBtn(const Scene3dPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).fwdBtn;
}

;;SETTER
static fn sceneSetFwdBtn(Scene3dPage *p, Button b)
{
    if (p)
        (*p).fwdBtn = b;
}

;;GETTER
static Button sceneGetDefBtn(const Scene3dPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).defBtn;
}

;;SETTER
static fn sceneSetDefBtn(Scene3dPage *p, Button b)
{
    if (p)
        (*p).defBtn = b;
}

;;GETTER
static Label sceneGetReadout(const Scene3dPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn sceneSetReadout(Scene3dPage *p, Label lbl)
{
    if (p)
        (*p).readout = lbl;
}

;;GETTER
static utf8 *sceneGetBuf(Scene3dPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

;;GETTER
static Graphics sceneThemeGraphics(const DemoTheme *t)
{
    if (!t)
    {
        Graphics _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).graphics;
}

;;GETTER
static ImageArena sceneThemeArena(const DemoTheme *t)
{
    if (!t)
    {
        ImageArena _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).assetArena;
}

;;GETTER
static u32 meldViewWidth(const MeldView *view)
{
    if (!view)
        return 0u;

    return (*view).width;
}

;;GETTER
static u32 meldViewHeight(const MeldView *view)
{
    if (!view)
        return 0u;

    return (*view).height;
}

static fn sceneSyncReadout(Scene3dPage *page)
{
    if (!page)
        return;

    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    bool spinning = ScenePanel_autoSpin(sp);
    bool wire = ScenePanel_wireframe(sp);
    MeldRenderPipeline pipe = ScenePanel_pipeline(sp);
    bool isDef = (pipe == MELD_PIPELINE_CLUSTERED_DEFERRED);
    Button spinBtn = sceneGetSpinBtn(page);
    Button wireBtn = sceneGetWireBtn(page);
    Button fwdBtn = sceneGetFwdBtn(page);
    Button defBtn = sceneGetDefBtn(page);
    if (spinBtn.pointer)
        Button_setActive(spinBtn, spinning);

    if (wireBtn.pointer)
        Button_setActive(wireBtn, wire);

    if (fwdBtn.pointer)
        Button_setActive(fwdBtn, !isDef);

    if (defBtn.pointer)
        Button_setActive(defBtn, isDef);

    Label ro = sceneGetReadout(page);
    utf8 *buf = sceneGetBuf(page);
    if (ro.pointer && buf) {
        u64 ver = ScenePanel_publishedVersion(sp);
        f32 gpuFps = ScenePanel_fps(sp);
        f32 cap = ScenePanel_fpsCap(sp);
        MeldView *mv = ScenePanel_meldView(sp);
        u32 vw = meldViewWidth(mv);
        u32 vh = meldViewHeight(mv);
        string pipeName = isDef ? "Clustered Deferred" : "Clustered Forward";
        if (cap > 0.0f) {
            snprintf(buf, 192u,
                     "HW %.1f fps (cap %.0f) | %s | 16 lights | %ux%u | v%" PRIu64 " | %s",
                     (d64) gpuFps, (d64) cap, pipeName, vw, vh, ver,
                     wire ? "WIRE" : "SHADED");
        } else {
            snprintf(buf, 192u,
                     "HW %.1f fps (UNCAPPED) | %s | 16 lights | %ux%u | v%" PRIu64 " | %s",
                     (d64) gpuFps, pipeName, vw, vh, ver,
                     wire ? "WIRE" : "SHADED");
        }
        Label_setText(ro, (string) buf);
    }
}

static fn onCap60([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setFPSCap(sp, 60.0f);
    sceneSyncReadout(page);
}

static fn onCap120([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setFPSCap(sp, 120.0f);
    sceneSyncReadout(page);
}

static fn onCapUncapped([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setFPSCap(sp, 0.0f);
    sceneSyncReadout(page);
}

static fn onPipeForward([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setPipeline(sp, MELD_PIPELINE_CLUSTERED_FORWARD);
    sceneSyncReadout(page);
}

static fn onPipeDeferred([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setPipeline(sp, MELD_PIPELINE_CLUSTERED_DEFERRED);
    sceneSyncReadout(page);
}

static bool onSceneReadoutTick([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    sceneSyncReadout((Scene3dPage*) ud);
    return false;
}

static fn onToggleSpin([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setAutoSpin(sp, !ScenePanel_autoSpin(sp));
    sceneSyncReadout(page);
}

static fn onToggleWire([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setWireframe(sp, !ScenePanel_wireframe(sp));
    sceneSyncReadout(page);
}

static fn onResetOrbit([[maybe_unused]] Button btn, any ud)
{
    Scene3dPage *page = (Scene3dPage*) ud;
    ScenePanel sp = sceneGetPanel(page);
    if (!sp.pointer)
        return;

    ScenePanel_setOrbit(sp, 32.0f, 22.0f, 4.6f);
    ScenePanel_renderFrameNow(sp);
    sceneSyncReadout(page);
}

static Button makeSceneBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 36.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
Scene3dPage *Scene3dPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    Scene3dPage *page = (Scene3dPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Scene3dPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(Scene3dPage));

    f32 pageH = height > 760.0f ? height : 760.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_scene3d");
    sceneSetRoot(page, root);
    sceneSetFlow(page, flow);

    Panel flowPanel = FlexPanel_panel(flow);
    Panel_setRadius(flowPanel, 0.0f);
    Panel_setBackground(flowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flowPanel, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flowPanel);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("3D / Meld World Engine -- Hardware Rasterizer",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Clustered Forward & Clustered Deferred on vthread + vfn + GraphicsCompute (16 dynamic lights, 16x9x8 clusters)",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel toolbar = Panel(innerW, 56.0f);
    if (toolbar.pointer) {
        Panel_setRadius(toolbar, 6.0f);
        Panel_setBackground(toolbar, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(toolbar, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 36.0f);
        if (row.pointer) {
            Panel rowPanel = FlexPanel_panel(row);
            Panel_setLocation(rowPanel, 16.0f, 10.0f);
            Panel_setBackground(rowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 10.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);

            Button bFwd = makeSceneBtn("Forward", onPipeForward, page);
            Button bDef = makeSceneBtn("Deferred", onPipeDeferred, page);
            Button bSpin = makeSceneBtn("Spin", onToggleSpin, page);
            Button bWire = makeSceneBtn("Wire", onToggleWire, page);
            Button bReset = makeSceneBtn("Reset", onResetOrbit, page);
            Button b60 = makeSceneBtn("60", onCap60, page);
            Button b120 = makeSceneBtn("120", onCap120, page);
            Button bUncap = makeSceneBtn("Uncap", onCapUncapped, page);

            sceneSetFwdBtn(page, bFwd);
            sceneSetDefBtn(page, bDef);
            sceneSetSpinBtn(page, bSpin);
            sceneSetWireBtn(page, bWire);
            if (bFwd.pointer)
                FlexPanel_add(row, bFwd);
            if (bDef.pointer)
                FlexPanel_add(row, bDef);
            if (bSpin.pointer)
                FlexPanel_add(row, bSpin);
            if (bWire.pointer)
                FlexPanel_add(row, bWire);
            if (bReset.pointer)
                FlexPanel_add(row, bReset);
            if (b60.pointer)
                FlexPanel_add(row, b60);
            if (b120.pointer)
                FlexPanel_add(row, b120);
            if (bUncap.pointer)
                FlexPanel_add(row, bUncap);

            Panel_add(toolbar, rowPanel);
        }
        FlexPanel_add(flow, toolbar);
    }

    ScenePanel sp = ScenePanel(innerW, 440.0f);
    if (sp.pointer) {
        ScenePanel_bindGraphics(sp, sceneThemeGraphics(theme), sceneThemeArena(theme));
        ScenePanel_setOrbit(sp, 32.0f, 22.0f, 4.6f);
        ScenePanel_renderFrameNow(sp);
        FlexPanel_add(flow, sp);
        sceneSetPanel(page, sp);
    }

    Panel roBar = Panel(innerW, 48.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 14.0f);
            Panel_addLabel(roBar, ro);
            sceneSetReadout(page, ro);
        }
        Panel_onTick(roBar, onSceneReadoutTick, page);
        FlexPanel_add(flow, roBar);
    }

    sceneSyncReadout(page);
    return page;
}

;;DECONSTRUCT
fn Scene3dPage_destroy(Scene3dPage *page)
{
    if (!page)
        return;

    Panel root = sceneGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel Scene3dPage_panel(const Scene3dPage *page)
{
    return sceneGetRoot(page);
}

ScenePanel Scene3dPage_scenePanel(const Scene3dPage *page)
{
    return sceneGetPanel(page);
}
