#include "vex.h"
#include "edge_exhaust.h"
#include "edge_matrix_vectors.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "feedback/progress_bar.h"
#include "input/slider.h"
#include "combo/combo_box.h"
#include "list/list_panel.h"
#include "list/collapse_list_panel.h"
#include "panel/table_panel.h"
#include "panel/markdown_panel.h"
#include "panel/svg_panel.h"
#include "shape/shape.h"
#include "shape/svg.h"
#include "dialog/dialog.h"
#include "dialog/alert_dialog.h"
#include "dialog/option_dialog.h"
#include "dialog/input_dialog.h"
#include "overlay/menu.h"
#include "overlay/menu_bar.h"
#include "window/menu_bar.h"
#include "window/status_bar.h"
#include "nio/darling_memory.h"
#include "re/nio/mem.h"
#include "re/primitive/vex-string.h"

#include <math.h>
#include <string.h>

#if !defined(VEX_PLATFORM_WINDOWS_X86_64) && !defined(VEX_PLATFORM_WINDOWS_ARM64)
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: EdgeExhaust
 * ============================================================================
 * Runtime verification harness implementing the 4-tier (2 + e)^k combinatorial
 * exhaustion discipline from skills/feature-edge-matrix/SKILL.md:
 *   1. Exact 2^6 = 64 transform power set + Python-emitted t=2 pairwise array
 *   2. Poison-value sweeps (NaN, +/-Inf, -0.0, min>max, nullptr, malformed)
 *   3. Widget & parser lifecycle / memory stability checks
 *   4. CVE-class fail-fast fork() death tests (FATAL MEMORY FAULT + tip: +
 *      SIGABRT), UAF fail-closed checks, strictly scoped double-free false
 *      return checks, variable/varchar bounds, and seeded chaos vectors.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: EdgeExhaust (test/edge_exhaust.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   EdgeExhaust_runAll(...)     executes all exhaustion & CVE probes
 * private  edgeRandU32(...)            deterministic xorshift64 PRNG
 * private  edgeVerifyTransformCase     checks child projection & inverse hit
 * private  edgeTestTransforms          runs 2^6 + 59 pairwise + chaos vectors
 * private  edgeTestControls            sweeps ProgressBar, Slider, ComboBox
 * private  edgeTestDataViews           sweeps List, CollapseList, TablePanel
 * private  edgeTestVectorMarkdown      sweeps Shape, SVG, SvgPanel, Markdown
 * private  edgeTestDialogsMenus        sweeps Dialogs, Menu, MenuBar, StatusBar
 * private  edgeTestReCveAndVars        sweeps double-free, UAF, variable/varchar
 * ============================================================================
 */

static u32 edgeRandU32(u64 *state)
{
    u64 x = *state;
    if (x == 0u)
        x = 0x9E3779B97F4A7C15ull;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return (u32) ((x * 0x2545F4914F6CDD1Dull) >> 32);
}

static bool edgeRectFinite(Rect r)
{
    return isfinite(r.x) && isfinite(r.y) && isfinite(r.width) && isfinite(r.height);
}

static bool edgeVerifyTransformCase(u8 locM, u8 scM, u8 uiM, u8 rzM, u8 rxyM, u8 clpM)
{
    Panel *root = Panel(800.0f, 600.0f);
    Panel *parent = Panel(200.0f, 120.0f);
    Panel *child = Panel(80.0f, 40.0f);
    Button *btn = Button("Hit", 60.0f, 28.0f);
    if (!root || !parent || !child || !btn) {
        Panel_destroy(root);
        return false;
    }

    Panel_setPivot(parent, PART_CENTER);
    Panel_setOffset(parent, 120.0f, 100.0f);
    Panel_setOffset(child, 20.0f, 15.0f);
    Panel_setOffset(btn, 10.0f, 6.0f);
    Panel_add(root, parent);
    Panel_add(parent, child);
    Panel_add(child, btn);

    if (locM == 1u) {
        Panel_setAnchor(parent, PART_CENTER);
        Panel_setOffset(parent, 20.0f, -15.0f);
    } else if (locM == 2u) {
        Panel_setOffset(parent, -40.0f, -30.0f);
    } else if (locM == 3u) {
        Panel_setOffset(parent, NAN, -INFINITY);
    }

    if (scM == 1u)
        Panel_setScale(parent, 1.4f, 0.75f);
    else if (scM == 2u)
        Panel_setScale(parent, 0.0f, 1.0f);
    else if (scM == 3u)
        Panel_setScale(parent, -1.2f, 0.9f);
    else if (scM == 4u)
        Panel_setScale(parent, NAN, 1.0f);
    else if (scM == 5u)
        Panel_setScale(parent, INFINITY, -INFINITY);

    if (uiM == 1u)
        Panel_setUiScale(parent, 1.5f);
    else if (uiM == 2u)
        Panel_setUiScale(parent, 0.05f);
    else if (uiM == 3u)
        Panel_setUiScale(parent, 4.0f);
    else if (uiM == 4u)
        Panel_setUiScale(parent, 0.0f);
    else if (uiM == 5u)
        Panel_setUiScale(parent, -2.0f);
    else if (uiM == 6u)
        Panel_setUiScale(parent, NAN);

    if (rzM == 1u)
        Panel_setRotation(parent, 28.0f);
    else if (rzM == 2u)
        Panel_setRotation(parent, 385.0f);
    else if (rzM == 3u)
        Panel_setRotation(parent, -720.0f);
    else if (rzM == 4u)
        Panel_setRotation(parent, NAN);

    if (rxyM == 1u) {
        Panel_setRotation(parent, 22.0f, -18.0f, Panel_rotationZ(parent));
        Panel_setPerspective(parent, 900.0f);
    } else if (rxyM == 2u) {
        Panel_setRotation(parent, 90.0f, 0.0f, 0.0f);
    } else if (rxyM == 3u) {
        Panel_setPerspective(parent, 0.0f);
    } else if (rxyM == 4u) {
        Panel_setRotation(parent, NAN, INFINITY, 0.0f);
    }

    if (clpM == 1u)
        Panel_setClipsChildren(parent, true);
    else if (clpM == 2u)
        Panel_setSize(parent, 0.0f, 0.0f);
    else if (clpM == 3u)
        Panel_setClipsChildren(child, true);

    Panel_resolveLayout(root, Rect_4(0.0f, 0.0f, 800.0f, 600.0f));

    bool ok = edgeRectFinite(Panel_resolvedRect(parent)) &&
              edgeRectFinite(Panel_resolvedRect(child)) &&
              edgeRectFinite(Panel_screenBounds(parent)) &&
              edgeRectFinite(Panel_screenBounds(child)) &&
              isfinite(Panel_effectiveUiScale(child));

    if (ok && Panel_homographyInvertible(child)) {
        f32 wx = 0.0f;
        f32 wy = 0.0f;
        f32 lx = 0.0f;
        f32 ly = 0.0f;
        if (Panel_projectPoint(child, 25.0f, 12.0f, &wx, &wy)) {
            if (!isfinite(wx) || !isfinite(wy))
                ok = false;
            else if (!Panel_unprojectPoint(child, wx, wy, &lx, &ly))
                ok = false;
            else if (fabsf(lx - 25.0f) > 0.1f || fabsf(ly - 12.0f) > 0.1f)
                ok = false;
        }
    }

    if (ok && scM == 1u && uiM == 1u && clpM <= 1u && rxyM != 2u) {
        f32 p0x = 0.0f;
        f32 p0y = 0.0f;
        f32 p1x = 0.0f;
        f32 p1y = 0.0f;
        if (Panel_projectPoint(child, 0.0f, 0.0f, &p0x, &p0y) &&
            Panel_projectPoint(child, 40.0f, 0.0f, &p1x, &p1y)) {
            f32 dist = hypotf(p1x - p0x, p1y - p0y);
            if (dist < 10.0f)
                ok = false;
        }
    }

    Panel_destroy(root);
    return ok;
}

static bool edgeTestTransforms(Frame *frame, u64 seed)
{
    for (u32 mask = 0u; mask < 64u; mask++) {
        u8 loc = (u8) ((mask >> 0u) & 1u);
        u8 sc = (u8) ((mask >> 1u) & 1u);
        u8 ui = (u8) ((mask >> 2u) & 1u);
        u8 rz = (u8) ((mask >> 3u) & 1u);
        u8 rxy = (u8) ((mask >> 4u) & 1u);
        u8 clp = (u8) ((mask >> 5u) & 1u);
        if (!edgeVerifyTransformCase(loc, sc, ui, rz, rxy, clp)) {
            fprint(stderr, "edge_exhaust: FAIL transforms 2^6 mask=", mask);
            return false;
        }
    }

    for (u32 i = 0u; i < EDGE_TRANSFORM_PAIRWISE_COUNT; i++) {
        EdgeTransformVector v = g_edgeTransformPairwise[i];
        if (!edgeVerifyTransformCase(v.locationMode, v.scaleMode, v.uiScaleMode,
                                     v.rotZMode, v.rotXYMode, v.clipMode)) {
            fprint(stderr, "edge_exhaust: FAIL transforms pairwise idx=", i);
            return false;
        }
    }

    u64 prng = seed;
    for (u32 i = 0u; i < 64u; i++) {
        u8 loc = (u8) (edgeRandU32(&prng) % 4u);
        u8 sc = (u8) (edgeRandU32(&prng) % 6u);
        u8 ui = (u8) (edgeRandU32(&prng) % 7u);
        u8 rz = (u8) (edgeRandU32(&prng) % 5u);
        u8 rxy = (u8) (edgeRandU32(&prng) % 5u);
        u8 clp = (u8) (edgeRandU32(&prng) % 4u);
        if (!edgeVerifyTransformCase(loc, sc, ui, rz, rxy, clp)) {
            fprint(stderr, "edge_exhaust: FAIL transforms chaos seed=", seed, " iter=", i);
            return false;
        }
    }

    Panel *hitStage = Panel(400.0f, 300.0f);
    Panel *card = Panel(160.0f, 100.0f);
    Button *childBtn = Button("Target", 80.0f, 32.0f);
    if (!hitStage || !card || !childBtn) {
        Panel_destroy(hitStage);
        return false;
    }
    Panel_setPivot(card, PART_CENTER);
    Panel_setOffset(card, 100.0f, 80.0f);
    Panel_setScale(card, 1.3f, 0.85f);
    Panel_setUiScale(card, 1.25f);
    Panel_setRotation(card, 18.0f, -12.0f, 20.0f);
    Panel_setOffset(childBtn, 40.0f, 34.0f);
    Panel_add(hitStage, card);
    Panel_add(card, childBtn);
    Frame_setContentPanel(frame, hitStage);
    Panel_resolveLayout(hitStage, Frame_root(frame));
    f32 bx = 0.0f;
    f32 by = 0.0f;
    bool projOk = Panel_projectPoint(Button_panel(childBtn), 40.0f, 16.0f, &bx, &by);
    bool hitOk = projOk && Frame_handlePointer(frame, bx, by, true);
    (discard) Frame_handlePointer(frame, bx, by, false);
    Frame_removePanels(frame);
    return hitOk;
}

static bool edgeTestControls(Frame *frame)
{
    ProgressBar *pb = ProgressBar(200.0f, 24.0f);
    Slider *sl = Slider(200.0f, 32.0f);
    ComboBox *cb = ComboBox(180.0f, 34.0f);
    if (!pb || !sl || !cb) {
        ProgressBar_destroy(pb);
        Slider_destroy(sl);
        ComboBox_destroy(cb);
        return false;
    }

    ProgressBar_setValue(pb, NAN);
    if (!isfinite(ProgressBar_value(pb)))
        return false;
    ProgressBar_setValue(pb, -5.0f);
    if (ProgressBar_value(pb) != 0.0f)
        return false;
    ProgressBar_setValue(pb, 99.0f);
    if (ProgressBar_value(pb) != 1.0f)
        return false;
    ProgressBar_setOrientation(pb, PROGRESS_VERTICAL);
    ProgressBar_setIndeterminate(pb, true);
    (discard) ProgressBar_onTickStep(pb, 0.016f);

    Slider_setRange(sl, 100.0f, 10.0f);
    Slider_setRange(sl, 0.0f, 100.0f);
    Slider_setStep(sl, NAN);
    Slider_setStep(sl, -2.0f);
    Slider_setStep(sl, 5.0f);
    Slider_setValue(sl, INFINITY);
    if (!isfinite(Slider_value(sl)))
        return false;
    Slider_setShowHandle(sl, true);
    Slider_setHandle(sl, nullptr);

    ComboBox_bindFrame(cb, frame);
    ComboBox_setSelectedIndex(cb, -1);
    ComboBox_setSelectedIndex(cb, 999);
    (discard) ComboBox_addItem(cb, nullptr);
    (discard) ComboBox_addItem(cb, "Alpha");
    (discard) ComboBox_addItem(cb, "Beta");
    ComboBox_open(cb);
    ComboBox_setSelectedIndex(cb, 1);
    ComboBox_close(cb);
    ComboBox_clearItems(cb);

    ProgressBar_destroy(pb);
    Slider_destroy(sl);
    ComboBox_destroy(cb);
    return true;
}

static bool edgeTestDataViews()
{
    ListPanel *lp = ListPanel(300.0f, 200.0f);
    CollapseListPanel *cp = CollapseListPanel(300.0f, 240.0f);
    TablePanel *tp = TablePanel(400.0f, 240.0f);
    if (!lp || !cp || !tp) {
        ListPanel_destroy(lp);
        CollapseListPanel_destroy(cp);
        TablePanel_destroy(tp);
        return false;
    }

    ListPanel_setListSpacing(lp, NAN, -10.0f);
    ListPanel_setSelectedIndex(lp, 99);
    (discard) ListPanel_addTextItem(lp, nullptr);
    (discard) ListPanel_addTextItem(lp, "Row 1");
    ListPanel_onResolveLayout(lp, Rect_4(0.0f, 0.0f, 300.0f, 200.0f));
    ListPanel_clear(lp);

    u32 rootId = CollapseListPanel_addNode(cp, 0u, "root", true, nullptr);
    (discard) CollapseListPanel_addNode(cp, 9999u, "orphan", false, nullptr);
    u32 leafId = CollapseListPanel_addNode(cp, rootId, "leaf", false, nullptr);
    CollapseListPanel_setBadge(cp, leafId, "C23");
    CollapseListPanel_toggle(cp, rootId);
    CollapseListPanel_expandAll(cp);
    CollapseListPanel_collapseAll(cp);
    CollapseListPanel_onResolveLayout(cp, Rect_4(0.0f, 0.0f, 300.0f, 240.0f));

    TablePanel_sortByColumn(tp, 0u, true);
    (discard) TablePanel_addColumn(tp, "Col", -50.0f, TABLE_ALIGN_LEFT, true);
    string row[1] = { "Val" };
    (discard) TablePanel_addRow(tp, row, 1u);
    TablePanel_setCellText(tp, 99u, 99u, "OOB");
    TablePanel_sortByColumn(tp, 0u, false);
    TablePanel_onResolveLayout(tp, Rect_4(0.0f, 0.0f, 400.0f, 240.0f));
    TablePanel_clearRows(tp);

    ListPanel_destroy(lp);
    CollapseListPanel_destroy(cp);
    TablePanel_destroy(tp);
    return true;
}

static bool edgeTestVectorMarkdown()
{
    Shape *sh = Shape();
    SvgPanel *sp = SvgPanel(200.0f, 200.0f);
    MarkdownPanel *mp = MarkdownPanel(400.0f, 300.0f);
    if (!sh || !sp || !mp) {
        Shape_destroy(sh);
        SvgPanel_destroy(sp);
        MarkdownPanel_destroy(mp);
        return false;
    }

    Shape_moveTo(sh, NAN, 10.0f);
    Shape_lineTo(sh, 50.0f, INFINITY);
    Shape_arcTo(sh, 0.0f, 0.0f, 0.0f, false, true, 40.0f, 40.0f);
    Shape_addCircle(sh, 64.0f, 64.0f, 24.0f);
    Gradient g = Gradient_linear(45.0f, 0xFF0000FFu, 0x00FF00FFu);
    Shape_setFillGradient(sh, g);
    u8 px[64u * 64u * 4u];
    memset(px, 0, sizeof(px));
    (discard) Shape_rasterize(sh, px, 64u, 64u, 1.0f, 1.0f, 0.0f, 0.0f);

    SvgDocument *bad = Svg_parse("<svg><path d='M NaN Inf L'/></svg>");
    if (bad)
        Svg_destroy(bad);
    (discard) SvgPanel_setSvg(sp, nullptr);
    (discard) SvgPanel_setSvg(sp, "<svg viewBox='0 0 100 100'><circle cx='50' cy='50' r='30' fill='#ff5500'/></svg>");
    Panel_resolveLayout(Panel_as(sp), Rect_4(0.0f, 0.0f, 200.0f, 200.0f));

    MarkdownPanel_setMarkdown(mp, nullptr);
    MarkdownPanel_setMarkdown(mp, "");
    MarkdownPanel_setMarkdown(mp, "# Title\n\n| A | B |\n| --- | --- |\n| 1 | 2 |\n\n```c\nu32 x = 1;\n");
    Panel_resolveLayout(Panel_as(mp), Rect_4(0.0f, 0.0f, 400.0f, 300.0f));

    Shape_destroy(sh);
    SvgPanel_destroy(sp);
    MarkdownPanel_destroy(mp);
    return true;
}

static bool edgeTestDialogsMenus(Frame *frame)
{
    Dialog *d = Dialog("Edge", 320.0f, 200.0f);
    AlertDialog *ad = AlertDialog("Alert", "Msg");
    OptionDialog *od = OptionDialog("Opt", "Pick");
    InputDialog *id = InputDialog("In", "Prompt", "Default");
    Menu *m = Menu(180.0f);
    MenuBar *mb = MenuBar(400.0f, 28.0f);
    OsMenuBar *omb = OsMenuBar();
    StatusBarItem *sbi = StatusBarItem("EdgeApp");
    if (!d || !ad || !od || !id || !m || !mb || !omb || !sbi) {
        Dialog_destroy(d);
        AlertDialog_destroy(ad);
        OptionDialog_destroy(od);
        InputDialog_destroy(id);
        Menu_destroy(m);
        MenuBar_destroy(mb);
        OsMenuBar_destroy(omb);
        StatusBarItem_destroy(sbi);
        return false;
    }

    Dialog_setMode(d, DIALOG_MODE_IN_FRAME);
    Dialog_setModal(d, true);
    (discard) Dialog_show(d, frame);
    (discard) Dialog_show(d, frame);
    Dialog_close(d);
    Dialog_close(d);

    Dialog_setMode(d, DIALOG_MODE_WINDOW);
    (discard) Dialog_show(d, frame);
    Dialog_close(d);

    (discard) Menu_addItem(m, 1u, nullptr, nullptr, nullptr, nullptr);
    Menu_openAt(m, frame, 10.0f, 10.0f);
    Menu_close(m);

    MenuBar_bindFrame(mb, frame);
    i32 mid = MenuBar_addMenu(mb, "File");
    (discard) MenuBar_addItem(mb, mid, 100u, "Test", "t", nullptr, nullptr);
    (discard) MenuBar_syncNative(mb);

    (discard) OsMenuBar_triggerForTest(omb, 99999u);
    StatusBarItem_setVisible(sbi, true);
    StatusBarItem_triggerClickForTest(sbi);
    StatusBarItem_setVisible(sbi, false);

    Dialog_destroy(d);
    AlertDialog_destroy(ad);
    OptionDialog_destroy(od);
    InputDialog_destroy(id);
    Menu_destroy(m);
    MenuBar_destroy(mb);
    OsMenuBar_destroy(omb);
    StatusBarItem_destroy(sbi);
    return true;
}

static bool edgeAssertAbortWithTip(bool useFreedSentinel)
{
#if defined(VEX_PLATFORM_WINDOWS_X86_64) || defined(VEX_PLATFORM_WINDOWS_ARM64)
    (discard) useFreedSentinel;
    return true;
#else
    i32 pipeFd[2] = { -1, -1 };
    if (pipe(pipeFd) != 0)
        return false;

    pid_t pid = fork();
    if (pid < 0) {
        close(pipeFd[0]);
        close(pipeFd[1]);
        return false;
    }

    if (pid == 0) {
        close(pipeFd[0]);
        (discard) dup2(pipeFd[1], STDERR_FILENO);
        close(pipeFd[1]);
        Memory_setFaultPolicy(MEMORY_FAULT_ABORT);

        if (useFreedSentinel) {
            (discard) MemoryArena_free(Darling_arena(), FREED);
            _exit(0);
        }

        any blk = MemoryArena_alloc(Darling_arena(), 0, 64);
        any keep = MemoryArena_alloc(Darling_arena(), 0, 64);
        (discard) keep;
        (discard) MemoryArena_free(Darling_arena(), blk);
        (discard) MemoryArena_free(Darling_arena(), blk);
        _exit(0);
    }

    close(pipeFd[1]);

    utf8 dump[4096];
    memset(dump, 0, sizeof(dump));
    bytes total = 0u;

    while (total + 1u < sizeof(dump)) {
        i64 n = (i64) read(pipeFd[0], dump + total, sizeof(dump) - 1u - total);
        if (n <= 0)
            break;
        total += (bytes) n;
    }

    close(pipeFd[0]);

    i32 status = 0;
    if (waitpid(pid, &status, 0) != pid)
        return false;

    if (!WIFSIGNALED(status) || WTERMSIG(status) != SIGABRT)
        return false;

    return string_contains(dump, "FATAL MEMORY FAULT") &&
           string_contains(dump, "double-free") &&
           string_contains(dump, "tip:");
#endif
}

static bool edgeTestReCveAndVars()
{
    if (Memory_faultPolicy() != MEMORY_FAULT_ABORT)
        return false;

    if (!edgeAssertAbortWithTip(false) || !edgeAssertAbortWithTip(true))
        return false;

    any blk = MemoryArena_alloc(Darling_arena(), 0, 64);
    any anchor = MemoryArena_alloc(Darling_arena(), 0, 64);
    if (!blk || !anchor) {
        (discard) MemoryArena_free(Darling_arena(), blk);
        (discard) MemoryArena_free(Darling_arena(), anchor);
        return false;
    }

    if (!MemoryArena_free(Darling_arena(), blk))
        return false;
    if (!Memory_isFreed(blk))
        return false;
    if (Memory_safeHeader(blk) != nullptr || Memory_type(blk) != 0 || Memory_length(blk) != 0)
        return false;
    if (Memory_realloc(blk, 128) != nullptr)
        return false;

    Memory_setFaultPolicy(MEMORY_FAULT_RETURN_FALSE);
    bool dfBlk = MemoryArena_free(Darling_arena(), blk);
    bool dfSent = MemoryArena_free(Darling_arena(), FREED);
    Memory_setFaultPolicy(MEMORY_FAULT_ABORT);

    if (dfBlk || dfSent || Memory_faultPolicy() != MEMORY_FAULT_ABORT)
        return false;

    if (!MemoryArena_free(Darling_arena(), anchor))
        return false;

    _Alignas(8) utf8 buf[64];
    if (varchar_initUtf8Into(buf, sizeof(buf), 4u, "abcdef", 6u, FORMAT_UTF8) != nullptr)
        return false;
    varchar vc = varchar_initUtf8Into(buf, sizeof(buf), 4u, "abcd", 4u, FORMAT_UTF8);
    if (!vc || varchar_length(vc) != 4u)
        return false;

    return true;
}

bool EdgeExhaust_runAll(Frame *frame, u64 seed)
{
    if (!frame)
        return false;

    if (!edgeTestTransforms(frame, seed))
        return false;
    if (!edgeTestControls(frame))
        return false;
    if (!edgeTestDataViews())
        return false;
    if (!edgeTestVectorMarkdown())
        return false;
    if (!edgeTestDialogsMenus(frame))
        return false;
    if (!edgeTestReCveAndVars())
        return false;

    return true;
}
