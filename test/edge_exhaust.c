#include "vex.h"
#include "edge_exhaust.h"
#include "edge_matrix_vectors.h"
#include "edge_layering_vectors.h"
#include "collage.h"
#include "frame/frame.h"
#include "bridge/clipboard.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"
#include "panel/flex_panel.h"
#include "panel/grid_panel.h"
#include "panel/split_panel.h"
#include "panel/layered_panel.h"
#include "panel/card_panel.h"
#include "panel/tab_panel.h"
#include "panel/accordion.h"
#include "panel/section_panel.h"
#include "button/button.h"
#include "button/checkbox.h"
#include "button/switch.h"
#include "button/toggle_group.h"
#include "radio/radio_group.h"
#include "label/label.h"
#include "label/rich_label.h"
#include "label/kbd.h"
#include "kit/avatar.h"
#include "kit/badge.h"
#include "kit/breadcrumb.h"
#include "kit/chip.h"
#include "kit/pagination.h"
#include "kit/pill.h"
#include "kit/separator.h"
#include "kit/stat_card.h"
#include "canvas/canvas.h"
#include "code/code_field.h"
#include "feedback/progress_bar.h"
#include "feedback/alert_banner.h"
#include "feedback/spinner.h"
#include "feedback/skeleton.h"
#include "input/slider.h"
#include "input/range_slider.h"
#include "input/knob.h"
#include "input/scroll_bar.h"
#include "input/search_field.h"
#include "input/text_input.h"
#include "input/password_field.h"
#include "input/input_otp.h"
#include "input/number_input.h"
#include "combo/combo_box.h"
#include "picker/color_swatch.h"
#include "picker/color_picker.h"
#include "picker/date_picker.h"
#include "list/list_panel.h"
#include "list/collapse_list_panel.h"
#include "panel/table_panel.h"
#include "panel/markdown_panel.h"
#include "panel/svg_panel.h"
#include "panel/video_panel.h"
#include "panel/scene_panel.h"
#include "graph/plot.h"
#include "shape/shape.h"
#include "shape/svg.h"
#include "dialog/dialog.h"
#include "dialog/alert_dialog.h"
#include "dialog/option_dialog.h"
#include "dialog/input_dialog.h"
#include "dialog/file_dialog.h"
#include "overlay/menu.h"
#include "overlay/menu_bar.h"
#include "overlay/tooltip.h"
#include "overlay/popover.h"
#include "overlay/context_menu.h"
#include "overlay/toast.h"
#include "overlay/toast_stack.h"
#include "overlay/sheet.h"
#include "overlay/command_palette.h"
#include "overlay/overlay_root.h"
#include "lifetime/dialog/menu_bar.h"
#include "lifetime/dialog/status_bar.h"
#include "nio/darling_memory.h"
#include "re/nio/mem.h"
#include "re/primitive/vex-string.h"
#include "re/reactive/reactive.h"
#include "vexspoke/input/key.h"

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
 *   3. Widget & parser lifecycle / memory stability checks across all 33 exhibits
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
 * public   EdgeExhaust_runAll(...)         executes all exhaustion & CVE probes
 * private  edgeRandU32(...)                deterministic xorshift64 PRNG
 * private  edgeVerifyTransformCase         checks child projection & inverse hit
 * private  edgeTestTransforms              runs 2^6 + 59 pairwise + chaos vectors
 * private  edgeTestControls                sweeps ProgressBar, Slider, ComboBox  private  edgeTestDataViews               sweeps List, CollapseList, TablePanel  private  edgeTestVectorMarkdown          sweeps Shape, SVG, SvgPanel, Markdown
 * private  edgeTestDialogsMenus            sweeps Dialogs, Menu, MenuBar, StatusBar
 * private  edgeTestReCveAndVars            sweeps double-free, UAF, variable/varchar
 * private  edgeTestTextInputs              sweeps TextInput, Password, OTP, Number
 * private  edgeTestTogglesPickers          sweeps Checkbox..DatePicker, FileDialog  private  edgeTestOverlaysFeedback        sweeps Tooltip..CommandPalette, Spinner  private  edgeTestKitCharts               sweeps Plot modes/poison, RichLabel  private  edgeTestMediaSceneGifFlavors    sweeps Markdown flavors, GIF, Video, 3D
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
    Panel root = Panel(800.0f, 600.0f);
    Panel parent = Panel(200.0f, 120.0f);
    Panel child = Panel(80.0f, 40.0f);
    Button btn = Button("Hit", 60.0f, 28.0f);
    if (!root.pointer || !parent.pointer || !child.pointer || !btn.pointer) {
        Panel_destroy(&root);
        return false;
    }

    Panel_setPivot(parent, PART_CENTER);
    Panel_setLocation(parent, 120.0f, 100.0f);
    Panel_setLocation(child, 20.0f, 15.0f);
    Panel_setLocation(btn, 10.0f, 6.0f);
    Panel_add(root, parent);
    Panel_add(parent, child);
    Panel_add(child, btn);

    if (locM == 1u) {
        Panel_setAnchor(parent, PART_CENTER);
        Panel_setLocation(parent, 20.0f, -15.0f);
    } else if (locM == 2u) {
        Panel_setLocation(parent, -40.0f, -30.0f);
    } else if (locM == 3u) {
        Panel_setLocation(parent, NAN, -INFINITY);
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

    Panel_destroy(&root);
    return ok;
}

static bool edgeTestTransforms(Frame frame, u64 seed)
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

    Panel hitStage = Panel(400.0f, 300.0f);
    Panel card = Panel(160.0f, 100.0f);
    Button childBtn = Button("Target", 80.0f, 32.0f);
    if (!hitStage.pointer || !card.pointer || !childBtn.pointer) {
        Panel_destroy(&hitStage);
        return false;
    }
    Panel_setPivot(card, PART_CENTER);
    Panel_setLocation(card, 100.0f, 80.0f);
    Panel_setScale(card, 1.3f, 0.85f);
    Panel_setUiScale(card, 1.25f);
    Panel_setRotation(card, 18.0f, -12.0f, 20.0f);
    Panel_setLocation(childBtn, 40.0f, 34.0f);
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
    if (!hitOk)
        return false;

    Panel uRoot = Panel(800.0f, 600.0f);
    Panel uParent = Panel(200.0f, 120.0f);
    Panel uChild = Panel(80.0f, 40.0f);
    Panel uGrand = Panel(20.0f, 10.0f);
    if (!uRoot.pointer || !uParent.pointer || !uChild.pointer || !uGrand.pointer) {
        Panel_destroy(&uRoot);
        return false;
    }
    Panel_setUiScale(uParent, 2.0f);
    Panel_setLocation(uChild, 10.0f, 5.0f);
    Panel_setUiScale(uChild, 2.0f);
    Panel_setLocation(uGrand, 5.0f, 4.0f);
    Panel_setScale(uGrand, 1.5f, 1.5f);
    Panel_add(uRoot, uParent);
    Panel_add(uParent, uChild);
    Panel_add(uChild, uGrand);
    Panel_resolveLayout(uRoot, Rect_4(0.0f, 0.0f, 800.0f, 600.0f));

    bool uOk = fabsf(Panel_width(uParent) - 200.0f) < 0.05f &&
               fabsf(Panel_height(uParent) - 120.0f) < 0.05f &&
               fabsf(Panel_inheritedUiScale(uParent) - 1.0f) < 0.01f &&
               fabsf(Panel_effectiveUiScale(uParent) - 2.0f) < 0.01f &&
               fabsf(Panel_inheritedUiScale(uChild) - 2.0f) < 0.01f &&
               fabsf(Panel_effectiveUiScale(uChild) - 4.0f) < 0.01f &&
               fabsf(Panel_width(uChild) - 160.0f) < 0.05f &&
               fabsf(Panel_height(uChild) - 80.0f) < 0.05f &&
               fabsf(Panel_initialWidth(uChild) - 80.0f) < 0.05f &&
               fabsf(Panel_locationX(uChild) - 20.0f) < 0.05f &&
               fabsf(Panel_initialLocationX(uChild) - 10.0f) < 0.05f &&
               fabsf(Panel_inheritedUiScale(uGrand) - 4.0f) < 0.01f &&
               fabsf(Panel_width(uGrand) - 80.0f) < 0.05f &&
               fabsf(Panel_initialWidth(uGrand) - 20.0f) < 0.05f &&
               fabsf(Panel_screenBounds(uGrand).width - 120.0f) < 0.1f;

    Panel_setUiScale(uParent, 1.0f);
    Panel_resolveLayout(uRoot, Rect_4(0.0f, 0.0f, 800.0f, 600.0f));
    if (fabsf(Panel_width(uChild) - 80.0f) > 0.05f ||
        fabsf(Panel_width(uGrand) - 40.0f) > 0.05f) {
        uOk = false;
    }
    Panel_destroy(&uRoot);
    if (!uOk)
        return false;

    Panel rStage = Panel(600.0f, 400.0f);
    Panel rBox = Panel(100.0f, 100.0f);
    if (!rStage.pointer || !rBox.pointer) {
        Panel_destroy(&rStage);
        return false;
    }
    Panel_setLocation(rBox, 100.0f, 100.0f);
    Panel_setPivot(rBox, PART_CENTER);
    Panel_setResizable(rBox, true);
    Panel_setResizeAs(rBox, ELEMENT_RESIZE_SCALE);
    Panel_add(rStage, rBox);
    Frame_setContentPanel(frame, rStage);
    Panel_resolveLayout(rStage, Frame_root(frame));
    Rect r0 = Panel_resolvedRect(rBox);
    (discard) Frame_handlePointer(frame, r0.x + r0.width - 4.0f, r0.y + r0.height - 4.0f, true);
    (discard) Frame_handlePointer(frame, r0.x + r0.width + 21.0f, r0.y + r0.height + 21.0f, true);
    (discard) Frame_handlePointer(frame, r0.x + r0.width + 21.0f, r0.y + r0.height + 21.0f, false);
    bool rOk = fabsf(Panel_initialWidth(rBox) - 100.0f) < 0.05f &&
               fabsf(Panel_scaleX(rBox) - 1.5f) < 0.05f &&
               fabsf(Panel_scaleY(rBox) - 1.5f) < 0.05f &&
               Panel_pivot(rBox) == PART_CENTER;

    Panel_setScale(rBox, 1.0f, 1.0f);
    Panel_setPivot(rBox, PART_BOTTOM_RIGHT);
    Panel_resolveLayout(rStage, Frame_root(frame));
    Rect r1 = Panel_resolvedRect(rBox);
    (discard) Frame_handlePointer(frame, r1.x + r1.width - 4.0f, r1.y + r1.height - 4.0f, true);
    (discard) Frame_handlePointer(frame, r1.x + r1.width + 46.0f, r1.y + r1.height + 46.0f, true);
    (discard) Frame_handlePointer(frame, r1.x + r1.width + 46.0f, r1.y + r1.height + 46.0f, false);
    if (Panel_pivot(rBox) != PART_TOP_LEFT ||
        fabsf(Panel_initialWidth(rBox) - 100.0f) > 0.05f ||
        fabsf(Panel_scaleX(rBox) - 1.5f) > 0.05f) {
        rOk = false;
    }

    Frame_removePanels(frame);
    return rOk;
}

static bool edgeTestControls(Frame frame)
{
    ProgressBar pb = ProgressBar(200.0f, 24.0f);
    Slider sl = Slider(200.0f, 32.0f);
    ComboBox cb = ComboBox(180.0f, 34.0f);
    if (!pb.pointer || !sl.pointer || !cb.pointer) {
        ProgressBar_destroy(&pb);
        Slider_destroy(&sl);
        ComboBox_destroy(&cb);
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
    Slider_setHandle(sl, Panel_zero());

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

    ProgressBar_destroy(&pb);
    Slider_destroy(&sl);
    ComboBox_destroy(&cb);
    return true;
}

static bool edgeTestDataViews()
{
    ListPanel lp = ListPanel(300.0f, 200.0f);
    CollapseListPanel cp = CollapseListPanel(300.0f, 240.0f);
    TablePanel tp = TablePanel(400.0f, 240.0f);
    if (!lp.pointer || !cp.pointer || !tp.pointer) {
        ListPanel_destroy(&lp);
        CollapseListPanel_destroy(&cp);
        TablePanel_destroy(&tp);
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

    ScrollPanel defSp = ScrollPanel(200.0f, 120.0f);
    if (!defSp.pointer || !ScrollPanel_content(defSp).pointer) {
        ScrollPanel_destroy(&defSp);
        ListPanel_destroy(&lp);
        CollapseListPanel_destroy(&cp);
        TablePanel_destroy(&tp);
        return false;
    }
    ScrollPanel_destroy(&defSp);

    TablePanel_sortByColumn(tp, 0u, true);
    (discard) TablePanel_addColumn(tp, "Col", -50.0f, TABLE_ALIGN_LEFT, true);
    string row[1] = { "Val" };
    i32 addedRow = TablePanel_addRow(tp, row, 1u);
    if (addedRow != 0 || TablePanel_rowCount(tp) != 1u) {
        ListPanel_destroy(&lp);
        CollapseListPanel_destroy(&cp);
        TablePanel_destroy(&tp);
        return false;
    }
    TablePanel_setCellText(tp, 99u, 99u, "OOB");
    TablePanel_sortByColumn(tp, 0u, false);
    TablePanel_onResolveLayout(tp, Rect_4(0.0f, 0.0f, 400.0f, 240.0f));
    TablePanel_clearRows(tp);

    ListPanel_destroy(&lp);
    CollapseListPanel_destroy(&cp);
    TablePanel_destroy(&tp);
    return true;
}

static bool edgeTestVectorMarkdown()
{
    Shape sh = Shape();
    SvgPanel sp = SvgPanel(200.0f, 200.0f);
    MarkdownPanel mp = MarkdownPanel(400.0f, 300.0f);
    if (!sh.pointer || !sp.pointer || !mp.pointer) {
        Shape_destroy(&sh);
        SvgPanel_destroy(&sp);
        MarkdownPanel_destroy(&mp);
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

    SvgDocument bad = Svg_parse("<svg><path d='M NaN Inf L'/></svg>");
    if (bad.pointer)
        Svg_destroy(bad);
    (discard) SvgPanel_setSvg(sp, nullptr);
    (discard) SvgPanel_setSvg(sp, "<svg viewBox='0 0 100 100'><circle cx='50' cy='50' r='30' fill='#ff5500'/></svg>");
    Panel_resolveLayout(Panel_as(sp), Rect_4(0.0f, 0.0f, 200.0f, 200.0f));

    MarkdownPanel_setMarkdown(mp, nullptr);
    MarkdownPanel_setMarkdown(mp, "");
    MarkdownPanel_setMarkdown(mp, "# Title\n\n| A | B |\n| --- | --- |\n| 1 | 2 |\n\n```c\nu32 x = 1;\n");
    Panel_resolveLayout(Panel_as(mp), Rect_4(0.0f, 0.0f, 400.0f, 300.0f));

    Shape_destroy(&sh);
    SvgPanel_destroy(&sp);
    MarkdownPanel_destroy(&mp);
    return true;
}

static bool edgeTestDialogsMenus(Frame frame)
{
    Dialog d = Dialog("Edge", 320.0f, 200.0f);
    AlertDialog ad = AlertDialog("Alert", "Msg");
    OptionDialog od = OptionDialog("Opt", "Pick");
    InputDialog id = InputDialog("In", "Prompt", "Default");
    Menu m = Menu(180.0f);
    MenuBar mb = MenuBar(400.0f, 28.0f);
    OsMenuBar omb = OsMenuBar();
    StatusBarItem sbi = StatusBarItem("EdgeApp");
    if (!d.pointer || !ad.pointer || !od.pointer || !id.pointer || !m.pointer || !mb.pointer || !omb.pointer || !sbi.pointer) {
        Dialog_destroy(&d);
        AlertDialog_destroy(&ad);
        OptionDialog_destroy(&od);
        InputDialog_destroy(&id);
        Menu_destroy(&m);
        MenuBar_destroy(&mb);
        OsMenuBar_destroy(&omb);
        StatusBarItem_destroy(&sbi);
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

    Dialog_destroy(&d);
    AlertDialog_destroy(&ad);
    OptionDialog_destroy(&od);
    InputDialog_destroy(&id);
    Menu_destroy(&m);
    MenuBar_destroy(&mb);
    OsMenuBar_destroy(&omb);
    StatusBarItem_destroy(&sbi);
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

static u32 edgeCountDirectTables(Panel parent)
{
    if (!parent.pointer)
        return 0u;

    u32 tables = 0u;
    i32 n = Panel_childCount(parent);
    for (i32 i = 0; i < n; i++) {
        Panel ch = Panel_child(parent, i);
        if (Panel_kind(ch) == PANEL_KIND_TABLE)
            tables++;
    }
    return tables;
}

static bool edgeTestTextInputs(Frame frame)
{
    if (!frame.pointer)
        return false;

    Panel host = Panel(600.0f, 400.0f);
    TextInput ti = TextInput(TEXT_INPUT_SINGLE, 260.0f, 36.0f);
    TextInput ta = TextInput(TEXT_INPUT_MULTILINE, 260.0f, 96.0f);
    PasswordField pf = PasswordField(260.0f, 36.0f);
    InputOTP otp = InputOTP(6u, 260.0f, 44.0f);
    NumberInput ni = NumberInput(180.0f, 36.0f);
    if (!host.pointer || !ti.pointer || !ta.pointer || !pf.pointer || !otp.pointer || !ni.pointer) {
        TextInput_destroy(&ti);
        TextInput_destroy(&ta);
        PasswordField_destroy(&pf);
        InputOTP_destroy(&otp);
        NumberInput_destroy(&ni);
        Panel_destroy(&host);
        return false;
    }

    Panel_add(host, ti);
    Panel_add(host, ta);
    Panel_add(host, pf);
    Panel_add(host, otp);
    Panel_add(host, ni);

    if (!Frame_setContentPanel(frame, host)) {
        Frame_removePanels(frame);
        return false;
    }

    Frame_setFocus(frame, TextInput_panel(ti));
    if (!Frame_handleChar(frame, (u32) 'H') ||
        !Frame_handleChar(frame, (u32) 'i') ||
        !string_equals(TextInput_text(ti), "Hi")) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    if (!Frame_handleKey(frame, KEY_BACKSPACE, 0u, false) ||
        !string_equals(TextInput_text(ti), "H")) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    (discard) Frame_handleKey(frame, KEY_Z, PANEL_KEY_MOD_CMD, false);

    TextInput_setMaxLength(ti, 3u);
    TextInput_setText(ti, "abcdef");
    if (strlen(TextInput_text(ti)) > 3u) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    TextInput_setReadOnly(ti, true);
    (discard) Frame_handleChar(frame, (u32) 'X');
    if (strlen(TextInput_text(ti)) > 3u) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    TextInput_setReadOnly(ti, false);
    TextInput_setText(ti, nullptr);
    if (!TextInput_text(ti)) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }

    TextInput_setText(ta, "line1\nline2\nline3");
    if (TextInput_lineCount(ta) != 3u) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }

    PasswordField_setText(pf, "TopSecret99!");
    bool clipOk = DarlingClipboard_setText("darling_mask_guard");
    Frame_setFocus(frame, PasswordField_panel(pf));
    (discard) Frame_handleKey(frame, KEY_A, PANEL_KEY_MOD_CMD, false);
    (discard) Frame_handleKey(frame, KEY_C, PANEL_KEY_MOD_CMD, false);
    if (clipOk) {
        utf8 clipBuf[64];
        memset(clipBuf, 0, sizeof(clipBuf));
        bytes got = DarlingClipboard_getText(clipBuf, sizeof(clipBuf));
        if (got > 0u && string_equals((string) clipBuf, "TopSecret99!")) {
            Frame_setFocus(frame, Panel_zero());
            Frame_removePanels(frame);
            return false;
        }
    }
    PasswordField_setRevealed(pf, true);
    if (!PasswordField_isRevealed(pf)) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }

    InputOTP_setValue(otp, "123456");
    if (!InputOTP_isComplete(otp) || !string_equals(InputOTP_value(otp), "123456")) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    InputOTP_clear(otp);
    if (InputOTP_isComplete(otp)) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }
    InputOTP_setValue(otp, nullptr);

    NumberInput_setRange(ni, 10.0f, 5.0f);
    NumberInput_setValue(ni, NAN);
    NumberInput_setValue(ni, INFINITY);
    NumberInput_setValue(ni, -INFINITY);
    if (!isfinite(NumberInput_value(ni))) {
        Frame_setFocus(frame, Panel_zero());
        Frame_removePanels(frame);
        return false;
    }

    Frame_setFocus(frame, Panel_zero());
    Frame_removePanels(frame);
    return true;
}

static bool edgeTestTogglesPickers()
{
    Checkbox cb = Checkbox("Accept");
    Switch sw = Switch("Enable");
    RadioGroup rg = RadioGroup(240.0f, 120.0f);
    ToggleGroup tg = ToggleGroup(240.0f, 36.0f);
    RangeSlider rs = RangeSlider(220.0f, 32.0f);
    Knob kb = Knob(64.0f);
    ColorSwatch cs = ColorSwatch(0xFF00AAFFu, 28.0f);
    ColorPicker cp = ColorPicker(240.0f, 180.0f);
    DatePicker dp = DatePicker(260.0f, 220.0f);
    FileDialog fd = FileDialog(FILE_DIALOG_OPEN, "Edge Mock");

    bool ok = cb.pointer && sw.pointer && rg.pointer && tg.pointer && rs.pointer && kb.pointer && cs.pointer && cp.pointer && dp.pointer && fd.pointer;
    if (ok) {
        Checkbox_setState(cb, CHECK_INDETERMINATE);
        if (Checkbox_state(cb) != CHECK_INDETERMINATE || Checkbox_isChecked(cb))
            ok = false;

        Checkbox_toggle(cb);
        Switch_setOn(sw, true);
        if (!Switch_isOn(sw))
            ok = false;

        Switch_toggle(sw);
        if (Switch_isOn(sw))
            ok = false;

        (discard) RadioGroup_addItem(rg, "Alpha");
        (discard) RadioGroup_addItem(rg, "Beta");
        RadioGroup_setItemEnabled(rg, 1u, false);
        RadioGroup_setSelectedIndex(rg, -99);
        RadioGroup_setSelectedIndex(rg, 999);

        (discard) ToggleGroup_addOption(tg, "One");
        (discard) ToggleGroup_addOption(tg, "Two");
        ToggleGroup_setSelected(tg, 0u, true);
        ToggleGroup_setSelected(tg, 99u, true);

        RangeSlider_setRange(rs, 20.0f, 10.0f);
        RangeSlider_setValues(rs, NAN, INFINITY);
        if (!isfinite(RangeSlider_lowValue(rs)) ||
            !isfinite(RangeSlider_highValue(rs)) ||
            RangeSlider_lowValue(rs) > RangeSlider_highValue(rs))
            ok = false;

        Knob_setRange(kb, 100.0f, 0.0f);
        Knob_setValue(kb, NAN);
        if (!isfinite(Knob_value(kb)))
            ok = false;

        ColorSwatch_setSelected(cs, true);
        ColorPicker_setHSVA(cp, NAN, INFINITY, -5.0f, 9.0f);
        if (!isfinite(ColorPicker_hue(cp)) ||
            !isfinite(ColorPicker_saturation(cp)) ||
            !isfinite(ColorPicker_value(cp)) ||
            !isfinite(ColorPicker_alpha(cp)))
            ok = false;

        if (!DatePicker_isLeapYear(2024) || DatePicker_isLeapYear(2025) ||
            DatePicker_isLeapYear(1900) || !DatePicker_isLeapYear(2000))
            ok = false;

        utf8 iso[32];
        memset(iso, 0, sizeof(iso));
        DatePicker_setDate(dp, 2024, 2, 29);
        if (!DatePicker_formatIso(dp, iso, sizeof(iso)) ||
            !string_equals((string) iso, "2024-02-29"))
            ok = false;

        DatePicker_setDate(dp, 2025, 2, 31);
        if (!DatePicker_formatIso(dp, iso, sizeof(iso)) ||
            !string_equals((string) iso, "2025-02-28"))
            ok = false;

        FileDialog_setHeadlessMockPath("/tmp/darling_edge_mock.txt");
        if (!FileDialog_show(fd) ||
            !string_equals(FileDialog_path(fd), "/tmp/darling_edge_mock.txt"))
            ok = false;
        FileDialog_setHeadlessMockPath(nullptr);
    }

    Checkbox_destroy(&cb);
    Switch_destroy(&sw);
    RadioGroup_destroy(&rg);
    ToggleGroup_destroy(&tg);
    RangeSlider_destroy(&rs);
    Knob_destroy(&kb);
    ColorSwatch_destroy(&cs);
    ColorPicker_destroy(&cp);
    DatePicker_destroy(&dp);
    FileDialog_destroy(&fd);
    return ok;
}

static bool edgeTestOverlaysFeedback(Frame frame)
{
    if (!frame.pointer)
        return false;

    Panel host = Panel(800.0f, 600.0f);
    Panel anchor = Panel(120.0f, 36.0f);
    Spinner sp = Spinner(32.0f);
    Skeleton sk = Skeleton(200.0f, 24.0f);
    AlertBanner ab = AlertBanner(ALERT_WARNING, "Warn", "Edge alert", 320.0f);

    Tooltip tt = Tooltip("Tip text", 0.1f);
    Popover pop = Popover(180.0f, 80.0f);
    Panel popBody = Panel(160.0f, 60.0f);
    ContextMenu cm = ContextMenu();
    ToastStack ts = ToastStack(320.0f);
    Sheet sh = Sheet(SHEET_RIGHT, 300.0f, "Edge Sheet");
    CommandPalette cp = CommandPalette(420.0f, 260.0f);

    if (!host.pointer || !anchor.pointer || !sp.pointer || !sk.pointer || !ab.pointer ||
        !tt.pointer || !pop.pointer || !popBody.pointer || !cm.pointer || !ts.pointer || !sh.pointer || !cp.pointer) {
        Tooltip_destroy(&tt);
        Popover_destroy(&pop);
        if (pop.pointer && Popover_content(pop).pointer != popBody.pointer)
            Panel_destroy(&popBody);
        ContextMenu_destroy(&cm);
        ToastStack_destroy(&ts);
        Sheet_destroy(&sh);
        CommandPalette_destroy(&cp);
        Panel_destroy(&anchor);
        Spinner_destroy(&sp);
        Skeleton_destroy(&sk);
        AlertBanner_destroy(&ab);
        Panel_destroy(&host);
        return false;
    }

    Panel_add(host, anchor);
    Panel_add(host, sp);
    Panel_add(host, sk);
    Panel_add(host, ab);
    Popover_setContentRaw(pop, popBody);

    bool ok = Frame_setContentPanel(frame, host);
    if (ok) {
        Tooltip_attach(tt, frame, anchor);
        Tooltip_showNow(tt);
        if (!Tooltip_isOpen(tt))
            ok = false;

        Tooltip_hide(tt);
        Tooltip_detach(tt);

        Popover_openFor(pop, frame, anchor);
        if (!Popover_isOpen(pop))
            ok = false;

        Popover_close(pop);

        (discard) ContextMenu_addItem(cm, 1u, "Inspect", "Cmd+I", nullptr, nullptr);
        ContextMenu_attach(cm, frame, anchor);
        ContextMenu_openAt(cm, frame, 40.0f, 40.0f);
        if (!ContextMenu_isOpen(cm))
            ok = false;

        ContextMenu_close(cm);
        ContextMenu_detach(cm);

        ToastStack_bindFrame(ts, frame);
        Toast t = ToastStack_push(ts, "Build", "Done", TOAST_INFO, 2.0f);
        if (!t.pointer || ToastStack_count(ts) != 1u)
            ok = false;

        (discard) Panel_tickTree(ToastStack_panel(ts), NAN);
        (discard) Panel_tickTree(ToastStack_panel(ts), -1.0f);
        (discard) Panel_tickTree(ToastStack_panel(ts), 0.25f);
        ToastStack_clear(ts);
        ToastStack_bindFrame(ts, Frame_zero());

        if (!Sheet_open(sh, frame) || !Sheet_isOpen(sh))
            ok = false;

        (discard) Frame_handleKey(frame, KEY_ESCAPE, 0u, false);
        if (Sheet_isOpen(sh))
            ok = false;

        (discard) CommandPalette_addCommand(cp, 1u, "Open Scene", "Cmd+1", nullptr, nullptr);
        (discard) CommandPalette_addCommand(cp, 2u, "Toggle Theme", "Cmd+T", nullptr, nullptr);
        CommandPalette_setQuery(cp, "Scene");
        if (CommandPalette_filteredCount(cp) != 1u)
            ok = false;

        CommandPalette_open(cp, frame);
        if (!CommandPalette_isOpen(cp))
            ok = false;

        (discard) Frame_handleKey(frame, KEY_ESCAPE, 0u, false);
        if (CommandPalette_isOpen(cp))
            ok = false;

        (discard) Spinner_step(sp, NAN);
        (discard) Spinner_step(sp, -1.0f);
        (discard) Spinner_step(sp, 0.016f);
        if (!isfinite(Spinner_phase(sp)))
            ok = false;

        (discard) Skeleton_step(sk, NAN);
        (discard) Skeleton_step(sk, -1.0f);
        (discard) Skeleton_step(sk, 0.016f);
        if (!isfinite(Skeleton_phase(sk)))
            ok = false;

        AlertBanner_dismiss(ab);
        if (!AlertBanner_isDismissed(ab))
            ok = false;
    }

    Tooltip_destroy(&tt);
    Popover_destroy(&pop);
    ContextMenu_destroy(&cm);
    ToastStack_destroy(&ts);
    Sheet_destroy(&sh);
    CommandPalette_destroy(&cp);
    Frame_setFocus(frame, Panel_zero());
    Frame_removePanels(frame);
    return ok;
}

static bool edgeTestKitCharts()
{
    Plot pl = Plot(320.0f, 180.0f);
    RichLabel rl = RichLabel(280.0f, 80.0f);
    bool ok = pl.pointer && rl.pointer;
    if (ok) {
        f32 good[4] = { 1.0f, 3.0f, 2.0f, 4.0f };
        f32 bad[3] = { NAN, INFINITY, -INFINITY };
        PlotMode modes[4] = { PLOT_LINE, PLOT_BAR, PLOT_AREA, PLOT_SPARKLINE };
        for (u32 mi = 0u; mi < 4u; mi++) {
            Plot_clear(pl);
            Plot_setMode(pl, modes[mi]);
            if (Plot_addSeries(pl, "good", good, 4u, 0x38BDF8FFu) < 0)
                ok = false;

            (discard) Plot_addSeries(pl, "bad", bad, 3u, 0xF87171FFu);
            (discard) Plot_addSeries(pl, "empty", nullptr, 0u, 0xFFFFFFFFu);
            if (!isfinite(Plot_minY(pl)) || !isfinite(Plot_maxY(pl)))
                ok = false;
        }

        (discard) RichLabel_addSpan(rl, RICH_SPAN_TEXT, "Hello ", nullptr, 0xF8FAFCFFu);
        (discard) RichLabel_addSpan(rl, RICH_SPAN_SPOILER, "redacted", nullptr, 0xE2E8F0FFu);
        (discard) RichLabel_addSpan(rl, RICH_SPAN_MENTION, "@vex", nullptr, 0x818CF8FFu);
        (discard) RichLabel_addSpan(rl, RICH_SPAN_TEXT, nullptr, nullptr, 0u);
        if (RichLabel_spanCount(rl) < 3u || !isfinite(RichLabel_contentHeight(rl)))
            ok = false;
    }

    Plot_destroy(&pl);
    RichLabel_destroy(&rl);
    return ok;
}

static bool edgeTestMediaSceneGifFlavors(Frame frame)
{
    if (!frame.pointer)
        return false;

    MarkdownPanel mp = MarkdownPanel(600.0f, 300.0f);
    if (!mp.pointer) {
        fprint(stderr, "EdgeExhaust media: mp null");
        return false;
    }

    Panel mpBase = MarkdownPanel_panel(mp);
    MarkdownPanel_setFlavor(mp, MARKDOWN_FLAVOR_GITHUB);
    MarkdownPanel_setMarkdown(mp, "| A | B |\n| --- |\n| 1 | 2 |\n");
    if (edgeCountDirectTables(mpBase) != 0u) {
        fprint(stderr, "EdgeExhaust media: gfm malformed count=", edgeCountDirectTables(mpBase));
        MarkdownPanel_destroy(&mp);
        return false;
    }
    MarkdownPanel_setMarkdown(mp, "| A | B |\n| --- | --- |\n| 1 | 2 |\n");
    if (edgeCountDirectTables(mpBase) != 1u) {
        fprint(stderr, "EdgeExhaust media: gfm valid count=", edgeCountDirectTables(mpBase));
        MarkdownPanel_destroy(&mp);
        return false;
    }
    MarkdownPanel_setFlavor(mp, MARKDOWN_FLAVOR_DISCORD);
    if (edgeCountDirectTables(mpBase) != 0u) {
        fprint(stderr, "EdgeExhaust media: discord table count=", edgeCountDirectTables(mpBase));
        MarkdownPanel_destroy(&mp);
        return false;
    }
    MarkdownPanel_setMarkdown(mp, "||redacted|| and -# discord subtext\n");
    if (!isfinite(MarkdownPanel_contentHeight(mp)) || MarkdownPanel_contentHeight(mp) <= 0.0f) {
        fprint(stderr, "EdgeExhaust media: discord height=", MarkdownPanel_contentHeight(mp));
        MarkdownPanel_destroy(&mp);
        return false;
    }
    MarkdownPanel_destroy(&mp);

    Graphics g = Frame_graphics(frame);
    ImageArena arena = Frame_assetArena(frame);
    AnimatedImage anim = Compositor_proceduralAnimatedImage(g, arena, 32u, 32u, 8u);
    Panel animPanel = Panel(64.0f, 64.0f);
    if (!anim.pointer || !animPanel.pointer || AnimatedImage_frameCount(anim) != 8u) {
        fprint(stderr, "EdgeExhaust media: anim init failed");
        Panel_destroy(&animPanel);
        AnimatedImage_destroy(&anim);
        return false;
    }
    if (!Panel_addAnimatedImage(animPanel, anim, 0.0f, 0.0f,
                                64.0f, 64.0f, IMAGE_FIT_CONTAIN, 1.0f, false)) {
        fprint(stderr, "EdgeExhaust media: Panel_addAnimatedImage failed");
        Panel_destroy(&animPanel);
        AnimatedImage_destroy(&anim);
        return false;
    }
    if (Panel_tickTree(animPanel, NAN) || Panel_tickTree(animPanel, -1.0f)) {
        fprint(stderr, "EdgeExhaust media: poison anim tick returned true");
        Panel_destroy(&animPanel);
        AnimatedImage_destroy(&anim);
        return false;
    }
    f32 stepSec = ((f32) AnimatedImage_frameDelayMs(anim, 0u) + 5.0f) / 1000.0f;
    if (!Panel_tickTree(animPanel, stepSec)) {
        fprint(stderr, "EdgeExhaust media: anim tick failed stepSec=", stepSec,
               " delayMs=", AnimatedImage_frameDelayMs(anim, 0u));
        Panel_destroy(&animPanel);
        AnimatedImage_destroy(&anim);
        return false;
    }
    Panel_destroy(&animPanel);
    AnimatedImage_destroy(&anim);

    VideoPanel vp = VideoPanel(320.0f, 180.0f);
    if (!vp.pointer) {
        fprint(stderr, "EdgeExhaust media: vp null");
        return false;
    }

    VideoPanel_bindGraphics(vp, g, arena);
    if (VideoPanel_openFile(vp, "/nonexistent/darling_missing.mp4") ||
        !VideoPanel_openSynthetic(vp, 64u, 36u, 30u, 30u)) {
        fprint(stderr, "EdgeExhaust media: vp open failed");
        VideoPanel_destroy(&vp);
        return false;
    }
    VideoPanel_setRate(vp, NAN);
    VideoPanel_setRate(vp, -5.0f);
    if (!VideoPanel_seekUs(vp, 500000u) || !isfinite(VideoPanel_progress(vp))) {
        fprint(stderr, "EdgeExhaust media: vp seek/progress failed");
        VideoPanel_destroy(&vp);
        return false;
    }
    VideoPanel_destroy(&vp);

    ScenePanel sp = ScenePanel(240.0f, 180.0f);
    if (!sp.pointer) {
        fprint(stderr, "EdgeExhaust media: sp null");
        return false;
    }

    ScenePanel_bindGraphics(sp, g, arena);
    u64 v0 = ScenePanel_publishedVersion(sp);
    if (!ScenePanel_meldView(sp) || v0 == 0u) {
        fprint(stderr, "EdgeExhaust media: sp bind v0=", v0);
        ScenePanel_destroy(&sp);
        return false;
    }
    ScenePanel_setOrbit(sp, NAN, INFINITY, -10.0f);
    ScenePanel_setWireframe(sp, true);
    ScenePanel_renderFrameNow(sp);
    if (ScenePanel_publishedVersion(sp) <= v0) {
        fprint(stderr, "EdgeExhaust media: sp render v0=", v0,
               " v1=", ScenePanel_publishedVersion(sp));
        ScenePanel_destroy(&sp);
        return false;
    }
    ScenePanel_destroy(&sp);
    return true;
}

static bool edgeTestCatSnprintSetText()
{
    string s = cat("hello", " ", "world");
    if (!s || !string_equals(s, "hello world") || !string_isOwned(s)) {
        string_free(s);
        return false;
    }
    string_free(s);

    string sIn = catIn(Darling_arena(), "a=", fmtFixed(1.25, 2), " h=", fmtHex(0xABu, 4), " p=", fmtPad0(7, 3));
    if (!sIn || !string_equals(sIn, "a=1.25 h=0x00AB p=007")) {
        string_free(sIn);
        return false;
    }
    string_free(sIn);

    utf8 buf[128];
    bytes n = snprint(buf, sizeof(buf), "v=", 42, " ok=", true);
    if (n != 12u || !string_equals((string) buf, "v=42 ok=true"))
        return false;

    string s100 = cat(
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9");
    if (!s100 || string_length(s100) != 100u) {
        string_free(s100);
        return false;
    }
    string_free(s100);

    Label lbl = Label("init");
    Button btn = Button("init", 120.0f, 32.0f);
    if (!lbl.pointer || !btn.pointer) {
        Label_destroy(&lbl);
        Button_destroy(&btn);
        return false;
    }

    Label_setText(lbl, "scale=(", fmtFixed(1.05, 2), ", ", fmtFixed(0.50, 2), ")");
    Button_setText(btn, "Count ", 7);
    bool ok = string_equals(Label_text(lbl), "scale=(1.05, 0.50)") &&
              string_equals(Label_text(Button_label(btn)), "Count 7");
    Label_setText(lbl, "literal");
    if (!string_equals(Label_text(lbl), "literal"))
        ok = false;

    Label_destroy(&lbl);
    Button_destroy(&btn);
    return ok;
}

static u32 s_edgeGoldChangeCalls = 0u;
static u32 s_edgeGoldChangeLast = 0u;
static u32 s_edgeGoldSetCalls = 0u;
static u32 s_edgeGoldSetLast = 0u;

static fn edgeOnGoldChanged(u32 value)
{
    s_edgeGoldChangeCalls = s_edgeGoldChangeCalls + 1u;
    s_edgeGoldChangeLast = value;
}

static fn edgeOnGoldSet(u32 value)
{
    s_edgeGoldSetCalls = s_edgeGoldSetCalls + 1u;
    s_edgeGoldSetLast = value;
}

static fn edgeImmediatePass([[maybe_unused]] Frame frame, [[maybe_unused]] RectBatch rectBatch,
                            [[maybe_unused]] TextBatch textBatch, [[maybe_unused]] Image *target,
                            [[maybe_unused]] f32 scale, [[maybe_unused]] f32 dtSeconds, any ud)
{
    u32 *counter = (u32*) ud;
    if (counter)
        *counter = *counter + 1u;
}

static bool edgeTestReactiveAndImmediate(Frame frame)
{
    struct EdgeWhatProbe {
        ;;WHAT(u32) ru32 *gold;
    };
    struct EdgeWhatProbe probe;
    memset(&probe, 0, sizeof(probe));

    s_edgeGoldChangeCalls = 0u;
    s_edgeGoldChangeLast = 0u;
    s_edgeGoldSetCalls = 0u;
    s_edgeGoldSetLast = 0u;

    ru32 *gold = ru32(0u);
    rf32 *hp = rf32_in(Darling_arena(), 12.5f);
    rstring *tag = rstring("hero");
    rvec3f *pos = rvec3f(vec3f_3(1.0f, 2.0f, 3.0f));
    if (!gold || !hp || !tag || !pos) {
        rfree(gold);
        rfree(hp);
        rfree(tag);
        rfree(pos);
        return false;
    }
    probe.gold = gold;

    bool ok = rget(probe.gold) == 0u && fabsf(rget(hp) - 12.5f) < 1e-4f &&
              string_equals(rget(tag), "hero") && fabsf(rget(pos).z - 3.0f) < 1e-4f;

    if (ok && (!ronChange(gold, edgeOnGoldChanged) || !ronSet(gold, edgeOnGoldSet)))
        ok = false;

    if (ok) {
        u64 v0 = rversion(gold);
        bool ch1 = rset(gold, 5u);
        if (!ch1 || rversion(gold) <= v0 || s_edgeGoldChangeCalls != 1u ||
            s_edgeGoldChangeLast != 5u || s_edgeGoldSetCalls != 0u) {
            ok = false;
        }
    }

    if (ok) {
        bool ch2 = rset(gold, 5u);
        if (ch2 || s_edgeGoldChangeCalls != 1u ||
            s_edgeGoldSetCalls != 1u || s_edgeGoldSetLast != 5u) {
            ok = false;
        }
    }

    if (ok) {
        runhook(gold, edgeOnGoldChanged);
        bool ch3 = rset(gold, 9u);
        if (!ch3 || s_edgeGoldChangeCalls != 1u ||
            s_edgeGoldSetCalls != 2u || s_edgeGoldSetLast != 9u) {
            ok = false;
        }
    }

    if (ok) {
        utf8 sbuf[128];
        (discard) snprint(sbuf, sizeof(sbuf), "g=", gold, " t=", tag);
        if (!string_equals((string) sbuf, "g=9 t=hero"))
            ok = false;
    }

    if (ok) {
        Panel host = Panel(320.0f, 200.0f);
        Label lbl = Label("");
        Button btn = Button("", 120.0f, 32.0f);
        Badge bdg = Badge("init");
        Switch sw = Switch("init");
        Slider sl = Slider(160.0f, 20.0f);
        ProgressBar pb = ProgressBar(160.0f, 16.0f);
        if (!host.pointer || !lbl.pointer || !btn.pointer || !bdg.pointer || !sw.pointer || !sl.pointer || !pb.pointer) {
            Label_destroy(&lbl);
            Button_destroy(&btn);
            Badge_destroy(&bdg);
            Switch_destroy(&sw);
            Slider_destroy(&sl);
            ProgressBar_destroy(&pb);
            Panel_destroy(&host);
            ok = false;
        } else {
            Label_setText(lbl, "Gold: ", gold);
            Button_setText(btn, "G:", gold);
            Badge_setText(bdg, "B:", gold);
            Switch_setText(sw, "S:", gold);
            Slider_setValue(sl, 0.25f);
            rf32 *slVal = Slider_reactive(sl);
            ProgressBar_bind(pb, slVal);
            (discard) Panel_addLabel(host, lbl);
            (discard) Panel_add(host, btn);
            (discard) Panel_add(host, bdg);
            (discard) Panel_add(host, sw);
            (discard) Panel_add(host, sl);
            (discard) Panel_add(host, pb);
            if (!Frame_setContentPanel(frame, host)) {
                Frame_removePanels(frame);
                ok = false;
            } else {
                if (!string_equals(Label_text(lbl), "Gold: 9") ||
                    !string_equals(Label_text(Button_label(btn)), "G:9") ||
                    !string_equals(Badge_text(bdg), "B:9") ||
                    !string_equals(Switch_text(sw), "S:9") ||
                    fabsf(ProgressBar_value(pb) - 0.25f) > 1e-3f) {
                    ok = false;
                }
                Slider_setValue(sl, 0.80f);
                (discard) Frame_step(frame, 0.016f);
                if (fabsf(ProgressBar_value(pb) - 0.80f) > 1e-3f)
                    ok = false;

                ProgressBar_setValue(pb, 0.40f);
                (discard) Frame_step(frame, 0.016f);
                if (fabsf(Slider_value(sl) - 0.40f) > 1e-3f)
                    ok = false;

                (discard) rset(gold, rget(gold) + 1u);
                if (!string_equals(Label_text(lbl), "Gold: 10"))
                    ok = false;

                (discard) rset(gold, 42u);
                if (!Frame_step(frame, 0.016f))
                    ok = false;
                if (!string_equals(Label_text(lbl), "Gold: 42") ||
                    !string_equals(Label_text(Button_label(btn)), "G:42") ||
                    !string_equals(Badge_text(bdg), "B:42") ||
                    !string_equals(Switch_text(sw), "S:42")) {
                    ok = false;
                }

                ru32 *ephemeral = ru32_in(Darling_arena(), 7u);
                Label tombLbl = Label("");
                if (!ephemeral || !tombLbl.pointer) {
                    Label_destroy(&tombLbl);
                    rfree(ephemeral);
                    ok = false;
                } else {
                    Label_setText(tombLbl, "E:", ephemeral);
                    rfree(ephemeral);
                    if (Label_syncReactive(tombLbl) || Label_hasReactive(tombLbl))
                        ok = false;
                    Label_destroy(&tombLbl);
                }

                u32 immCount = 0u;
                Frame_setImmediatePass(frame, edgeImmediatePass, false, &immCount);
                Frame_setWireframe(frame, true);
                GraphicsImage outImg = GraphicsImage();
                if (!Frame_isWireframe(frame) ||
                    !Frame_renderInto(frame, 320u, 200u, &outImg) ||
                    immCount != 1u) {
                    ok = false;
                }
                Frame_setWireframe(frame, false);
                Frame_setImmediatePass(frame, nullptr, false, nullptr);
                Frame_removePanels(frame);
            }
        }
    }

    rfree(gold);
    rfree(hp);
    rfree(tag);
    rfree(pos);
    return ok;
}

static bool edgeTestLayeringOverrideComboAndNativeDialog(Frame frame)
{
    Panel root = Panel(400.0f, 300.0f);
    Panel midHighZ = Panel(120.0f, 80.0f);
    Panel topLowZ = Panel(120.0f, 80.0f);
    if (!root.pointer || !midHighZ.pointer || !topLowZ.pointer) {
        Panel_destroy(&topLowZ);
        Panel_destroy(&midHighZ);
        Panel_destroy(&root);
        return false;
    }

    Panel_setLocation(midHighZ, 40.0f, 40.0f);
    Panel_setLayer(midHighZ, LAYER_MIDDLE);
    Panel_setZ(midHighZ, 1000);

    Panel_setLocation(topLowZ, 40.0f, 40.0f);
    Panel_setLayer(topLowZ, LAYER_TOP1);
    Panel_setZ(topLowZ, -300);

    (discard) Panel_add(root, topLowZ);
    (discard) Panel_add(root, midHighZ);
    if (!Frame_setContentPanel(frame, root)) {
        Frame_removePanels(frame);
        return false;
    }

    (discard) Frame_handlePointer(frame, 80.0f, 70.0f, false);
    bool layerOk = Panel_isHovered(topLowZ) && !Panel_isHovered(midHighZ);
    Frame_removePanels(frame);
    if (!layerOk)
        return false;

    ScrollPanel sp = ScrollPanel(300.0f, 200.0f);
    Panel content = Panel(300.0f, 600.0f);
    Panel sliding = Panel(100.0f, 40.0f);
    Panel sticky = Panel(100.0f, 40.0f);
    if (!sp.pointer || !content.pointer || !sliding.pointer || !sticky.pointer) {
        Panel_destroy(&sticky);
        Panel_destroy(&sliding);
        Panel_destroy(&content);
        ScrollPanel_destroy(&sp);
        return false;
    }
    Panel_setLocation(sliding, 10.0f, 20.0f);
    Panel_setLocation(sticky, 10.0f, 20.0f);
    Panel_setOverridePlacement(sticky, true);
    (discard) Panel_add(content, sliding);
    (discard) Panel_add(content, sticky);
    (discard) ScrollPanel_setContent(sp, content);
    Panel_resolveLayout(ScrollPanel_panel(sp), Rect_4(0.0f, 0.0f, 300.0f, 200.0f));
    f32 stickyY0 = Panel_resolvedRect(sticky).y;
    ScrollPanel_setOffset(sp, 0.0f, 120.0f);
    Panel_resolveLayout(ScrollPanel_panel(sp), Rect_4(0.0f, 0.0f, 300.0f, 200.0f));
    bool overrideOk = fabsf(Panel_resolvedRect(sticky).y - stickyY0) < 0.5f &&
                      fabsf(Panel_resolvedRect(sliding).y - (stickyY0 - 120.0f)) < 0.5f;
    ScrollPanel_destroy(&sp);
    if (!overrideOk)
        return false;

    Panel cbHost = Panel(400.0f, 300.0f);
    Panel behind = Panel(220.0f, 160.0f);
    ComboBox cb = ComboBox(180.0f, 34.0f);
    if (!cbHost.pointer || !behind.pointer || !cb.pointer) {
        ComboBox_destroy(&cb);
        Panel_destroy(&behind);
        Panel_destroy(&cbHost);
        return false;
    }
    Panel_setLocation(behind, 20.0f, 50.0f);
    Panel_setLocation(cb, 20.0f, 12.0f);
    (discard) ComboBox_addItem(cb, "First");
    (discard) ComboBox_addItem(cb, "Second");
    ComboBox_bindFrame(cb, frame);
    (discard) Panel_add(cbHost, behind);
    (discard) Panel_add(cbHost, cb);
    if (!Frame_setContentPanel(frame, cbHost)) {
        Frame_removePanels(frame);
        return false;
    }
    Panel_resolveLayout(cbHost, Frame_root(frame));
    ComboBox_open(cb);
    (discard) Frame_handlePointer(frame, 60.0f, 70.0f, false);
    bool comboHoverOk = !Panel_isHovered(behind);
    (discard) Frame_handlePointer(frame, 60.0f, 70.0f, true);
    (discard) Frame_handlePointer(frame, 60.0f, 70.0f, false);
    bool comboSelectOk = comboHoverOk && !ComboBox_isOpen(cb) && ComboBox_selectedIndex(cb) == 0;
    ComboBox_open(cb);
    bool comboHideOk = ComboBox_isOpen(cb) && OverlayRoot_count(Frame_overlay(frame)) == 1u;
    Panel_setVisible(cbHost, false);
    (discard) Frame_step(frame, 0.016f);
    if (ComboBox_isOpen(cb) || OverlayRoot_count(Frame_overlay(frame)) != 0u)
        comboHideOk = false;
    Panel_setVisible(cbHost, true);
    Frame_removePanels(frame);
    if (!comboSelectOk || !comboHideOk)
        return false;

    Dialog dlg = Dialog("Native Modal", 320.0f, 180.0f);
    Panel dlgBody = Panel(320.0f, 180.0f);
    if (!dlg.pointer || !dlgBody.pointer) {
        Panel_destroy(&dlgBody);
        Dialog_destroy(&dlg);
        return false;
    }
    Dialog_setModal(dlg, true);
    Dialog_setContent(dlg, dlgBody);
    bool dlgOk = Frame_add(frame, dlg) &&
                 Dialog_isOpen(dlg) &&
                 Frame_hasModalDialog(frame) &&
                 !Frame_handlePointer(frame, 20.0f, 20.0f, true) &&
                 Frame_remove(frame, dlg) &&
                 !Dialog_isOpen(dlg) &&
                 !Frame_hasModalDialog(frame);
    Dialog_destroy(&dlg);
    Panel_destroy(&dlgBody);
    return dlgOk;
}

static bool edgeAssertLayerRejectLoudMessage()
{
#if defined(VEX_PLATFORM_WINDOWS_X86_64) || defined(VEX_PLATFORM_WINDOWS_ARM64)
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

        Panel p = Panel(60.0f, 30.0f);
        Element_setLayer(p, LAYER_TOP2);
        Element_setLayer(p, (PanelLayer) 5);
        i32 kept = (Element_layer(p) == LAYER_TOP2) ? 0 : 1;
        Panel_destroy(&p);
        _exit(kept);
    }

    close(pipeFd[1]);
    utf8 msg[1024];
    memset(msg, 0, sizeof(msg));
    bytes total = 0u;
    while (total + 1u < sizeof(msg)) {
        i64 n = (i64) read(pipeFd[0], msg + total, sizeof(msg) - 1u - total);
        if (n <= 0)
            break;

        total += (bytes) n;
    }
    close(pipeFd[0]);

    i32 status = 0;
    if (waitpid(pid, &status, 0) != pid)
        return false;

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return false;

    return string_contains(msg, "REJECTED") &&
           string_contains(msg, "cannot place") &&
           string_contains(msg, "different layer");
#endif
}

static bool edgeVerifyPanelLayerZContract(Panel p)
{
    if (!p.pointer)
        return false;

    if (Element_layer(p) != LAYER_MIDDLE || Element_z(p) != 0 || Element_zIndex(p) != 0)
        return false;

    for (i32 band = (i32) LAYER_BOTTOM4; band <= (i32) LAYER_TOP4; band++) {
        Element_setLayer(p, (PanelLayer) band);
        if ((i32) Element_layer(p) != band)
            return false;
    }

    Element_setLayer(p, LAYER_TOP2);
    Element_setLayer(p, (PanelLayer) 5);
    if (Element_layer(p) != LAYER_TOP2)
        return false;

    Element_setLayer(p, (PanelLayer) 6);
    if (Element_layer(p) != LAYER_TOP2)
        return false;

    Element_setLayer(p, (PanelLayer) -5);
    if (Element_layer(p) != LAYER_TOP2)
        return false;

    Element_setLayer(p, (PanelLayer) INT32_MAX);
    if (Element_layer(p) != LAYER_TOP2)
        return false;

    Element_setLayer(p, (PanelLayer) INT32_MIN);
    if (Element_layer(p) != LAYER_TOP2)
        return false;

    Element_setZ(p, 42);
    if (Element_z(p) != 42 || Element_zIndex(p) != 42)
        return false;

    Element_setZIndex(p, -17);
    if (Element_z(p) != -17 || Element_zIndex(p) != -17)
        return false;

    return true;
}

#define EDGE_CHECK_ELEMENT_LAYER_Z(TYPE, EXPR, DESTROY_FN) do { \
    TYPE _el = (EXPR); \
    if (!_el.pointer) \
        return false; \
    bool _ok = edgeVerifyPanelLayerZContract(Panel_as(_el)); \
    if (_ok) { \
        Element_setLayer(_el, LAYER_BOTTOM3); \
        Element_setLayer(_el, (PanelLayer) 5); \
        Element_setZ(_el, 19); \
        Element_setWidth(_el, 144.0f); \
        Element_setHeight(_el, 52.0f); \
        Element_setLocation(_el, 12.0f, 18.0f); \
        Element_setOpacity(_el, 0.75f); \
        Element_setRotation(_el, 15.0f); \
        if (Element_layer(_el) != LAYER_BOTTOM3 || \
            Element_z(_el) != 19 || \
            Element_zIndex(_el) != 19 || \
            Panel_z(_el) != 19 || \
            Panel_zIndex(_el) != 19 || \
            fabsf(Element_width(_el) - 144.0f) > 0.05f || \
            fabsf(Element_height(_el) - 52.0f) > 0.05f || \
            fabsf(Element_locationX(_el) - 12.0f) > 0.05f || \
            fabsf(Element_locationY(_el) - 18.0f) > 0.05f || \
            fabsf(Element_opacity(_el) - 0.75f) > 0.01f || \
            fabsf(Element_rotationZ(_el) - 15.0f) > 0.05f) \
            _ok = false; \
    } \
    DESTROY_FN(&_el); \
    if (!_ok) \
        return false; \
} while (0)

static bool edgeTestAllElementsLayeringAndZ()
{
    if (!edgeAssertLayerRejectLoudMessage())
        return false;

    EDGE_CHECK_ELEMENT_LAYER_Z(Panel, Panel(80.0f, 40.0f), Panel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ContentPanel, ContentPanel(80.0f, 40.0f), ContentPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(LeafPanel, LeafPanel(80.0f, 40.0f), LeafPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Accordion, Accordion(), Accordion_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(AlertBanner, AlertBanner(ALERT_INFO, "T", "M", 200.0f), AlertBanner_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Avatar, Avatar(), Avatar_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Badge, Badge("B"), Badge_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Breadcrumb, Breadcrumb(), Breadcrumb_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Button, Button("Ok", 80.0f, 30.0f), Button_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Canvas, Canvas(100.0f, 100.0f), Canvas_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(CardPanel, CardPanel("T", "S", 160.0f, 90.0f), CardPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Checkbox, Checkbox("C"), Checkbox_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Chip, Chip("Tag"), Chip_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(CodeField, CodeField(200.0f, 100.0f), CodeField_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(CollapseListPanel, CollapseListPanel(200.0f, 120.0f), CollapseListPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ColorPicker, ColorPicker(180.0f, 140.0f), ColorPicker_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ColorSwatch, ColorSwatch(0xFF00AAFFu, 24.0f), ColorSwatch_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ComboBox, ComboBox(160.0f, 32.0f), ComboBox_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(CommandPalette, CommandPalette(320.0f, 200.0f), CommandPalette_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(DatePicker, DatePicker(220.0f, 180.0f), DatePicker_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(FlexPanel, FlexPanel(FLEX_ROW, 160.0f, 60.0f), FlexPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(GridPanel, GridPanel(), GridPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(InputOTP, InputOTP(4u, 180.0f, 40.0f), InputOTP_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Kbd, Kbd("Cmd+K"), Kbd_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Knob, Knob(48.0f), Knob_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(LayeredPanel, LayeredPanel(), LayeredPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ListPanel, ListPanel(200.0f, 120.0f), ListPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(MarkdownPanel, MarkdownPanel(240.0f, 160.0f), MarkdownPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Menu, Menu(180.0f), Menu_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(MenuBar, MenuBar(300.0f, 28.0f), MenuBar_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(NumberInput, NumberInput(140.0f, 32.0f), NumberInput_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Pagination, Pagination(), Pagination_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(PasswordField, PasswordField(180.0f, 32.0f), PasswordField_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Pill, Pill(), Pill_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Plot, Plot(200.0f, 120.0f), Plot_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Popover, Popover(160.0f, 90.0f), Popover_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ProgressBar, ProgressBar(160.0f, 20.0f), ProgressBar_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(RadioGroup, RadioGroup(180.0f, 80.0f), RadioGroup_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(RangeSlider, RangeSlider(180.0f, 28.0f), RangeSlider_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(RichLabel, RichLabel(180.0f, 40.0f), RichLabel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ScenePanel, ScenePanel(160.0f, 120.0f), ScenePanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ScrollBar, ScrollBar(), ScrollBar_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ScrollPanel, ScrollPanel(180.0f, 120.0f), ScrollPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(SearchField, SearchField(180.0f, 32.0f), SearchField_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(SectionPanel, SectionPanel("Sec"), SectionPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Separator, Separator(), Separator_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Sheet, Sheet(SHEET_RIGHT, 240.0f, "S"), Sheet_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Skeleton, Skeleton(160.0f, 20.0f), Skeleton_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Slider, Slider(160.0f, 28.0f), Slider_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Spinner, Spinner(28.0f), Spinner_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(SplitPanel, SplitPanel(), SplitPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(StatCard, StatCard("KPI", "99", "+1%", true), StatCard_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(SvgPanel, SvgPanel(120.0f, 120.0f), SvgPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Switch, Switch("On"), Switch_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(TabPanel, TabPanel(240.0f, 160.0f, 32.0f), TabPanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(TablePanel, TablePanel(260.0f, 160.0f), TablePanel_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(TextInput, TextInput(TEXT_INPUT_SINGLE, 180.0f, 32.0f), TextInput_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(Toast, Toast("T", "B", TOAST_INFO, 2.0f), Toast_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ToastStack, ToastStack(260.0f), ToastStack_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(ToggleGroup, ToggleGroup(180.0f, 32.0f), ToggleGroup_destroy);
    EDGE_CHECK_ELEMENT_LAYER_Z(VideoPanel, VideoPanel(180.0f, 100.0f), VideoPanel_destroy);

    OverlayRoot ov = OverlayRoot(400.0f, 300.0f);
    if (!ov.pointer)
        return false;

    bool ovOk = ((i32) Element_layer(ov) == 5);
    Element_setLayer(ov, (PanelLayer) 99);
    if ((i32) Element_layer(ov) != 5)
        ovOk = false;

    Element_setZ(ov, 11);
    if (Element_z(ov) != 11 || Panel_z(ov) != 11)
        ovOk = false;

    OverlayRoot_destroy(&ov);
    return ovOk;
}

static bool edgeTestZCollisionAndOver128(Frame frame)
{
    Panel host = Panel(400.0f, 300.0f);
    if (!host.pointer)
        return false;

    Panel chain[8];
    memset(chain, 0, sizeof(chain));
    for (u32 i = 0u; i < 8u; i++) {
        chain[i] = Panel(80.0f, 40.0f);
        if (!chain[i].pointer || !Panel_add(host, chain[i])) {
            Panel_destroy(&host);
            return false;
        }
        Element_setLayer(chain[i], LAYER_TOP2);
    }

    Element_setZ(chain[0], 6);
    Element_setZ(chain[1], 7);
    Element_setZ(chain[2], 8);
    Element_setZ(chain[3], 9);
    Element_setZ(chain[4], 10);
    Element_setZ(chain[5], 10);

    bool chainOk = Element_z(chain[0]) == 5 &&
                   Element_z(chain[1]) == 6 &&
                   Element_z(chain[2]) == 7 &&
                   Element_z(chain[3]) == 8 &&
                   Element_z(chain[4]) == 9 &&
                   Element_z(chain[5]) == 10;

    Element_setZ(chain[6], 20);
    Element_setLayer(chain[7], LAYER_TOP3);
    Element_setZ(chain[7], 10);

    Panel challenger = Panel(80.0f, 40.0f);
    if (!challenger.pointer || !Panel_add(host, challenger)) {
        Panel_destroy(&host);
        return false;
    }
    Element_setLayer(challenger, LAYER_TOP2);
    Element_setZ(challenger, 10);

    if (Element_z(chain[0]) != 4 ||
        Element_z(chain[5]) != 9 ||
        Element_z(challenger) != 10 ||
        Element_z(chain[6]) != 20 ||
        Element_z(chain[7]) != 10) {
        chainOk = false;
    }

    Panel minA = Panel(20.0f, 20.0f);
    Panel minB = Panel(20.0f, 20.0f);
    Panel minC = Panel(20.0f, 20.0f);
    Panel maxA = Panel(20.0f, 20.0f);
    Panel maxB = Panel(20.0f, 20.0f);
    if (!minA.pointer || !minB.pointer || !minC.pointer || !maxA.pointer || !maxB.pointer ||
        !Panel_add(host, minA) || !Panel_add(host, minB) || !Panel_add(host, minC) ||
        !Panel_add(host, maxA) || !Panel_add(host, maxB)) {
        Panel_destroy(&host);
        return false;
    }
    Element_setLayer(minA, LAYER_BOTTOM4);
    Element_setLayer(minB, LAYER_BOTTOM4);
    Element_setLayer(minC, LAYER_BOTTOM4);
    Element_setZ(minA, INT32_MIN);
    Element_setZ(minB, 0);
    Element_setZ(minC, 0);
    if (Element_z(minA) != INT32_MIN || Element_z(minB) != -1 || Element_z(minC) != 0)
        chainOk = false;

    Element_setLayer(maxA, LAYER_BOTTOM3);
    Element_setLayer(maxB, LAYER_BOTTOM3);
    Element_setZ(maxA, INT32_MAX);
    Element_setZ(maxB, INT32_MAX);
    if (Element_z(maxA) != INT32_MAX - 1 || Element_z(maxB) != INT32_MAX)
        chainOk = false;

    Panel_destroy(&host);
    if (!chainOk)
        return false;

    Panel crowd = Panel(400.0f, 300.0f);
    if (!crowd.pointer)
        return false;

    Panel winner = Panel_zero();
    for (i32 i = 0; i < 140; i++) {
        Panel c = Panel(120.0f, 80.0f);
        if (!c.pointer || !Panel_add(crowd, c)) {
            Panel_destroy(&crowd);
            return false;
        }
        Panel_setLocation(c, 40.0f, 40.0f);
        Panel_setBackground(c, ColorRGBA_pack(30u, 40u, 60u, 255u));
        if (i == 7) {
            Element_setLayer(c, LAYER_TOP4);
            Element_setZ(c, 500);
            winner = c;
        } else {
            i32 band = (i % 8) - 4;
            Element_setLayer(c, (PanelLayer) band);
            Element_setZ(c, i);
        }
    }

    if (!Frame_setContentPanel(frame, crowd)) {
        Frame_removePanels(frame);
        return false;
    }

    GraphicsImage img = GraphicsImage();
    bool renderOk = Frame_renderInto(frame, 400u, 300u, &img);
    (discard) Frame_handlePointer(frame, 80.0f, 70.0f, false);
    bool over128Ok = renderOk && winner.pointer != nullptr && Panel_isHovered(winner);
    Frame_removePanels(frame);
    return over128Ok;
}

static bool edgeOverlayChildrenAreTopMaximum(OverlayRoot ov)
{
    if (!ov.pointer)
        return false;

    Panel ovBase = OverlayRoot_panel(ov);
    if ((i32) Element_layer(ovBase) != 5)
        return false;

    i32 n = Panel_childCount(ovBase);
    if (n <= 0)
        return false;

    for (i32 i = 0; i < n; i++) {
        Panel ch = Panel_child(ovBase, i);
        if ((i32) Element_layer(ch) != 5)
            return false;
    }
    return true;
}

static bool edgeTestOverlayTopMaximumPrivilege(Frame frame)
{
    Panel stage = Panel(600.0f, 400.0f);
    Panel top4Blocker = Panel(300.0f, 240.0f);
    Panel anchor = Panel(120.0f, 32.0f);
    ComboBox cb = ComboBox(180.0f, 34.0f);
    if (!stage.pointer || !top4Blocker.pointer || !anchor.pointer || !cb.pointer) {
        ComboBox_destroy(&cb);
        Panel_destroy(&anchor);
        Panel_destroy(&top4Blocker);
        Panel_destroy(&stage);
        return false;
    }

    Panel_setLocation(top4Blocker, 10.0f, 10.0f);
    Element_setLayer(top4Blocker, LAYER_TOP4);
    Element_setZ(top4Blocker, INT32_MAX);
    Panel_setLocation(anchor, 20.0f, 20.0f);
    Panel_setLocation(cb, 20.0f, 12.0f);
    (discard) ComboBox_addItem(cb, "TopMax");
    ComboBox_bindFrame(cb, frame);

    (discard) Panel_add(stage, anchor);
    (discard) Panel_add(stage, cb);
    (discard) Panel_add(stage, top4Blocker);
    if (!Frame_setContentPanel(frame, stage)) {
        Frame_removePanels(frame);
        return false;
    }
    Panel_resolveLayout(stage, Frame_root(frame));

    OverlayRoot ov = Frame_overlay(frame);
    bool ok = true;

    ComboBox_open(cb);
    if (!edgeOverlayChildrenAreTopMaximum(ov))
        ok = false;
    (discard) Frame_handlePointer(frame, 60.0f, 65.0f, false);
    if (Panel_isHovered(top4Blocker))
        ok = false;
    ComboBox_close(cb);

    Menu m = Menu(180.0f);
    Popover pop = Popover(180.0f, 80.0f);
    Tooltip tt = Tooltip("TopTip", 0.1f);
    ContextMenu cm = ContextMenu();
    ToastStack ts = ToastStack(260.0f);
    Sheet sh = Sheet(SHEET_RIGHT, 240.0f, "TopSheet");
    CommandPalette cp = CommandPalette(320.0f, 200.0f);
    if (!m.pointer || !pop.pointer || !tt.pointer || !cm.pointer || !ts.pointer || !sh.pointer || !cp.pointer)
        ok = false;

    if (ok) {
        (discard) Menu_addItem(m, 1u, "Act", "A", nullptr, nullptr);
        Menu_openAt(m, frame, 30.0f, 30.0f);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        Menu_close(m);

        Popover_openAt(pop, frame, 30.0f, 30.0f);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        Popover_close(pop);

        Tooltip_attach(tt, frame, anchor);
        Tooltip_showNow(tt);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        Tooltip_hide(tt);
        Tooltip_detach(tt);

        (discard) ContextMenu_addItem(cm, 1u, "Ctx", "C", nullptr, nullptr);
        ContextMenu_openAt(cm, frame, 30.0f, 30.0f);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        ContextMenu_close(cm);

        ToastStack_bindFrame(ts, frame);
        (discard) ToastStack_push(ts, "Hi", "Msg", TOAST_INFO, 2.0f);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        ToastStack_clear(ts);
        ToastStack_bindFrame(ts, Frame_zero());

        if (Sheet_open(sh, frame)) {
            if (!edgeOverlayChildrenAreTopMaximum(ov))
                ok = false;
            Sheet_close(sh);
        } else {
            ok = false;
        }

        CommandPalette_open(cp, frame);
        if (!edgeOverlayChildrenAreTopMaximum(ov))
            ok = false;
        CommandPalette_close(cp);
    }

    Menu_destroy(&m);
    Popover_destroy(&pop);
    Tooltip_destroy(&tt);
    ContextMenu_destroy(&cm);
    ToastStack_destroy(&ts);
    Sheet_destroy(&sh);
    CommandPalette_destroy(&cp);
    Frame_removePanels(frame);
    return ok;
}

static bool edgeVerifyLayeringVector(Frame frame, u8 elKind, u8 layerMode, u8 zMode,
                                     u8 sibMode, u8 ovMode, u8 hitMode)
{
    Panel root = Panel(400.0f, 300.0f);
    Panel target = Panel_zero();
    if (!root.pointer)
        return false;

    if (elKind == 1u) {
        Button b = Button("Btn", 100.0f, 40.0f);
        target = b.pointer ? Button_panel(b) : Panel_zero();
    } else if (elKind == 2u) {
        ScrollPanel sp = ScrollPanel(120.0f, 60.0f);
        target = sp.pointer ? ScrollPanel_panel(sp) : Panel_zero();
    } else if (elKind == 3u) {
        TextInput ti = TextInput(TEXT_INPUT_SINGLE, 120.0f, 32.0f);
        target = ti.pointer ? TextInput_panel(ti) : Panel_zero();
    } else if (elKind == 4u) {
        Popover pop = Popover(120.0f, 60.0f);
        target = pop.pointer ? Popover_panel(pop) : Panel_zero();
        if (target.pointer)
            Panel_setVisible(target, true);
    } else if (elKind == 5u) {
        Canvas cv = Canvas(100.0f, 60.0f);
        target = cv.pointer ? Canvas_panel(cv) : Panel_zero();
    } else {
        target = Panel(100.0f, 60.0f);
    }

    if (!target.pointer || !Panel_add(root, target)) {
        Panel_destroy(&target);
        Panel_destroy(&root);
        return false;
    }
    Panel_setLocation(target, 40.0f, 40.0f);

    PanelLayer expectLayer = LAYER_MIDDLE;
    if (layerMode == 1u) {
        Element_setLayer(target, LAYER_TOP4);
        expectLayer = LAYER_TOP4;
    } else if (layerMode == 2u) {
        Element_setLayer(target, LAYER_BOTTOM4);
        expectLayer = LAYER_BOTTOM4;
    } else if (layerMode == 3u) {
        Element_setLayer(target, LAYER_TOP1);
        expectLayer = LAYER_TOP1;
        Element_setLayer(target, (PanelLayer) 5);
    } else if (layerMode == 4u) {
        Element_setLayer(target, LAYER_BOTTOM2);
        expectLayer = LAYER_BOTTOM2;
        Element_setLayer(target, (PanelLayer) -5);
    } else if (layerMode == 5u) {
        Element_setLayer(target, LAYER_TOP3);
        expectLayer = LAYER_TOP3;
        Element_setLayer(target, (PanelLayer) INT32_MAX);
    } else if (layerMode == 6u) {
        Element_setLayer(target, LAYER_BOTTOM1);
        expectLayer = LAYER_BOTTOM1;
        Element_setLayer(target, (PanelLayer) INT32_MIN);
    }

    bool ok = Element_layer(target) == expectLayer;

    if (sibMode == 1u) {
        for (i32 zv = 6; zv <= 10; zv++) {
            Panel s = Panel(100.0f, 60.0f);
            if (!s.pointer || !Panel_add(root, s)) {
                Panel_destroy(&root);
                return false;
            }
            Panel_setLocation(s, 40.0f, 40.0f);
            Element_setLayer(s, expectLayer);
            Element_setZ(s, zv);
        }
    } else if (sibMode == 2u) {
        Panel other = Panel(100.0f, 60.0f);
        if (!other.pointer || !Panel_add(root, other)) {
            Panel_destroy(&root);
            return false;
        }
        Panel_setLocation(other, 40.0f, 40.0f);
        Element_setLayer(other, expectLayer == LAYER_TOP4 ? LAYER_TOP3 : LAYER_TOP4);
        Element_setZ(other, 10);
    } else if (sibMode == 3u) {
        for (i32 i = 0; i < 130; i++) {
            Panel s = Panel(40.0f, 40.0f);
            if (!s.pointer || !Panel_add(root, s)) {
                Panel_destroy(&root);
                return false;
            }
            Panel_setLocation(s, 40.0f, 40.0f);
            Element_setLayer(s, LAYER_BOTTOM4);
            Element_setZ(s, i);
        }
    }

    if (zMode == 1u) {
        Element_setZ(target, 10);
        if (Element_z(target) != 10)
            ok = false;
    } else if (zMode == 2u) {
        Element_setZ(target, -10);
        if (Element_z(target) != -10)
            ok = false;
    } else if (zMode == 3u) {
        Element_setZ(target, 10);
        if (Element_z(target) != 10)
            ok = false;
    } else if (zMode == 4u) {
        Element_setZ(target, INT32_MIN);
        if (Element_z(target) != INT32_MIN)
            ok = false;
    } else if (zMode == 5u) {
        Element_setZ(target, INT32_MAX);
        if (Element_z(target) != INT32_MAX)
            ok = false;
    }

    if (hitMode > 0u || ovMode > 0u) {
        if (!Frame_setContentPanel(frame, root)) {
            Frame_removePanels(frame);
            return false;
        }
        Panel_resolveLayout(root, Frame_root(frame));
        if (ovMode == 1u) {
            ComboBox cb = ComboBox(120.0f, 30.0f);
            if (cb.pointer) {
                (discard) ComboBox_addItem(cb, "X");
                ComboBox_bindFrame(cb, frame);
                ComboBox_open(cb);
                if (!edgeOverlayChildrenAreTopMaximum(Frame_overlay(frame)))
                    ok = false;
                ComboBox_close(cb);
                ComboBox_destroy(&cb);
            }
        } else if (ovMode == 2u) {
            Menu m = Menu(140.0f);
            if (m.pointer) {
                Menu_openAt(m, frame, 40.0f, 40.0f);
                if (!edgeOverlayChildrenAreTopMaximum(Frame_overlay(frame)))
                    ok = false;
                Menu_close(m);
                Menu_destroy(&m);
            }
        } else if (ovMode == 3u) {
            Popover p = Popover(140.0f, 60.0f);
            if (p.pointer) {
                Popover_openAt(p, frame, 40.0f, 40.0f);
                if (!edgeOverlayChildrenAreTopMaximum(Frame_overlay(frame)))
                    ok = false;
                Popover_close(p);
                Popover_destroy(&p);
            }
        } else if (ovMode == 4u) {
            CommandPalette cp = CommandPalette(260.0f, 160.0f);
            if (cp.pointer) {
                CommandPalette_open(cp, frame);
                if (!edgeOverlayChildrenAreTopMaximum(Frame_overlay(frame)))
                    ok = false;
                CommandPalette_close(cp);
                CommandPalette_destroy(&cp);
            }
        }
        (discard) Frame_handlePointer(frame, 60.0f, 55.0f, false);
        Frame_removePanels(frame);
    } else {
        Panel_resolveLayout(root, Rect_4(0.0f, 0.0f, 400.0f, 300.0f));
        Panel_destroy(&root);
    }

    return ok;
}

static bool edgeTestLayeringMatrix(Frame frame, u64 seed)
{
    if (!edgeTestAllElementsLayeringAndZ())
        return false;

    if (!edgeTestZCollisionAndOver128(frame))
        return false;

    if (!edgeTestOverlayTopMaximumPrivilege(frame))
        return false;

    for (u32 mask = 0u; mask < 64u; mask++) {
        u8 el = (u8) ((mask >> 0u) & 1u);
        u8 ly = (u8) ((mask >> 1u) & 1u);
        u8 zv = (u8) ((mask >> 2u) & 1u);
        u8 sb = (u8) ((mask >> 3u) & 1u);
        u8 ov = (u8) ((mask >> 4u) & 1u);
        u8 ht = (u8) ((mask >> 5u) & 1u);
        if (!edgeVerifyLayeringVector(frame, el, ly, zv, sb, ov, ht)) {
            fprint(stderr, "edge_exhaust: FAIL layering 2^6 mask=", mask);
            return false;
        }
    }

    for (u32 i = 0u; i < EDGE_LAYERING_PAIRWISE_COUNT; i++) {
        EdgeLayeringVector v = g_edgeLayeringPairwise[i];
        if (!edgeVerifyLayeringVector(frame, v.elementKindMode, v.layerBandMode,
                                      v.zValueMode, v.siblingOrderMode,
                                      v.overlayPrivilegeMode, v.pointerHitMode)) {
            fprint(stderr, "edge_exhaust: FAIL layering pairwise idx=", i);
            return false;
        }
    }

    u64 prng = seed ^ 0x517CC1B727220A95ull;
    for (u32 i = 0u; i < 64u; i++) {
        u8 el = (u8) (edgeRandU32(&prng) % 6u);
        u8 ly = (u8) (edgeRandU32(&prng) % 7u);
        u8 zv = (u8) (edgeRandU32(&prng) % 6u);
        u8 sb = (u8) (edgeRandU32(&prng) % 4u);
        u8 ov = (u8) (edgeRandU32(&prng) % 5u);
        u8 ht = (u8) (edgeRandU32(&prng) % 4u);
        if (!edgeVerifyLayeringVector(frame, el, ly, zv, sb, ov, ht)) {
            fprint(stderr, "edge_exhaust: FAIL layering chaos seed=", seed, " iter=", i);
            return false;
        }
    }

    return true;
}

bool EdgeExhaust_runAll(Frame frame, u64 seed)
{
    if (!frame.pointer)
        return false;

    if (!edgeTestLayeringOverrideComboAndNativeDialog(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestLayeringOverrideComboAndNativeDialog");
        return false;
    }

    if (!edgeTestLayeringMatrix(frame, seed)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestLayeringMatrix");
        return false;
    }

    if (!edgeTestCatSnprintSetText()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestCatSnprintSetText");
        return false;
    }
    if (!edgeTestReactiveAndImmediate(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestReactiveAndImmediate");
        return false;
    }
    if (!edgeTestTransforms(frame, seed)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestTransforms");
        return false;
    }
    if (!edgeTestControls(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestControls");
        return false;
    }
    if (!edgeTestDataViews()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestDataViews");
        return false;
    }
    if (!edgeTestVectorMarkdown()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestVectorMarkdown");
        return false;
    }
    if (!edgeTestDialogsMenus(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestDialogsMenus");
        return false;
    }
    if (!edgeTestTextInputs(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestTextInputs");
        return false;
    }
    if (!edgeTestTogglesPickers()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestTogglesPickers");
        return false;
    }
    if (!edgeTestOverlaysFeedback(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestOverlaysFeedback");
        return false;
    }
    if (!edgeTestKitCharts()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestKitCharts");
        return false;
    }
    if (!edgeTestMediaSceneGifFlavors(frame)) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestMediaSceneGifFlavors");
        return false;
    }
    if (!edgeTestReCveAndVars()) {
        fprint(stderr, "EdgeExhaust: FAIL edgeTestReCveAndVars");
        return false;
    }

    return true;
}
