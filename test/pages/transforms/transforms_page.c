#include "vex.h"
#include "pages/transforms/transforms_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TransformsPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing Panel geometry scale (scaleX/Y),
 * uniform uiScale from tiny (0.45x) to HUGE (1.95x), clockwise rotation around
 * configurable pivots, and aspect-ratio locking.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TransformsPage (test/pages/transforms/transforms_page.c)
 * ============================================================================
 * Scrollable vertical FlexPanel hosting an interactive transform sandbox plus
 * small-to-LARGE scale and uiScale comparison galleries.
 *
 * --CONSTRUCTORS-------------------------
 * public   TransformsPage_3(...)       builds the transform exhibit
 *
 * --FUNCTIONS----------------------------
 * public   TransformsPage_destroy(...) frees page wrapper and unmounted root
 * public   TransformsPage_panel(...)   returns root Panel  public   TransformsPage_sandboxCard  returns interactive target Panel  ============================================================================
 */

static const PanelAnchor kPivotPresets[3] = {
    PART_CENTER,
    PART_TOP_LEFT,
    PART_BOTTOM_RIGHT
};

static string kPivotNames[3] = {
    "CENTER",
    "TOP_LEFT",
    "BOTTOM_RIGHT"
};

;;GETTER
static Panel xfGetRoot(const TransformsPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn xfSetRoot(TransformsPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn xfSetFlow(TransformsPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}
;;GETTER
static Panel xfGetSandbox(const TransformsPage *p)
{
    return p ? (*p).sandboxCard : Panel_zero();
}
;;SETTER
static fn xfSetSandbox(TransformsPage *p, Panel card)
{
    if (p)
        (*p).sandboxCard = card;
}
;;GETTER
static Label xfGetReadout(const TransformsPage *p)
{
    return p ? (*p).readout : Label_zero();
}
;;SETTER
static fn xfSetReadout(TransformsPage *p, Label lbl)
{
    if (p)
        (*p).readout = lbl;
}
;;GETTER
static Button xfGetLockBtn(const TransformsPage *p)
{
    return p ? (*p).lockBtn : Button_zero();
}
;;SETTER
static fn xfSetLockBtn(TransformsPage *p, Button btn)
{
    if (p)
        (*p).lockBtn = btn;
}
;;GETTER
static f32 xfGetScaleX(const TransformsPage *p)
{
    return p ? (*p).scaleX : 1.0f;
}
;;GETTER
static f32 xfGetScaleY(const TransformsPage *p)
{
    return p ? (*p).scaleY : 1.0f;
}
;;SETTER
static fn xfSetScale(TransformsPage *p, f32 sx, f32 sy)
{
    if (!p)
        return;
    (*p).scaleX = sx;
    (*p).scaleY = sy;
}
;;GETTER
static f32 xfGetUiScale(const TransformsPage *p)
{
    return p ? (*p).uiScale : 1.0f;
}
;;SETTER
static fn xfSetUiScale(TransformsPage *p, f32 u)
{
    if (p)
        (*p).uiScale = u;
}
;;GETTER
static f32 xfGetRotX(const TransformsPage *p)
{
    return p ? (*p).rotationX : 0.0f;
}
;;SETTER
static fn xfSetRotX(TransformsPage *p, f32 deg)
{
    if (p)
        (*p).rotationX = deg;
}
;;GETTER
static f32 xfGetRotY(const TransformsPage *p)
{
    return p ? (*p).rotationY : 0.0f;
}
;;SETTER
static fn xfSetRotY(TransformsPage *p, f32 deg)
{
    if (p)
        (*p).rotationY = deg;
}
;;GETTER
static f32 xfGetRot(const TransformsPage *p)
{
    return p ? (*p).rotationDeg : 0.0f;
}
;;SETTER
static fn xfSetRot(TransformsPage *p, f32 deg)
{
    if (p)
        (*p).rotationDeg = deg;
}
;;GETTER
static u32 xfGetPivotIdx(const TransformsPage *p)
{
    return p ? (*p).pivotIndex : 0u;
}
;;SETTER
static fn xfSetPivotIdx(TransformsPage *p, u32 idx)
{
    if (p)
        (*p).pivotIndex = idx % 3u;
}
;;GETTER
static bool xfGetAspectLocked(const TransformsPage *p)
{
    return p ? (*p).aspectLocked : false;
}
;;SETTER
static fn xfSetAspectLocked(TransformsPage *p, bool locked)
{
    if (p)
        (*p).aspectLocked = locked;
}
;;GETTER
static utf8 *xfGetBuf(TransformsPage *p)
{
    return p ? (*p).readoutBuf : nullptr;
}

static fn xfSyncSandbox(TransformsPage *page)
{
    if (!page)
        return;

    Panel card = xfGetSandbox(page);
    f32 sx = xfGetScaleX(page);
    f32 sy = xfGetScaleY(page);
    f32 us = xfGetUiScale(page);
    f32 rx = xfGetRotX(page);
    f32 ry = xfGetRotY(page);
    f32 rot = xfGetRot(page);
    u32 pidx = xfGetPivotIdx(page);
    bool locked = xfGetAspectLocked(page);

    if (card.pointer) {
        Panel_setPivot(card, kPivotPresets[pidx]);
        Panel_setScaleX(card, sx);
        Panel_setScaleY(card, sy);
        Panel_setUiScale(card, us);
        Panel_setPerspective(card, 900.0f);
        Panel_setRotation(card, rx, ry, rot);
        Panel_setLockAspectRatio(card, locked);
    }
    Button_setActive(xfGetLockBtn(page), locked);

    Label ro = xfGetReadout(page);
    utf8 *buf = xfGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 192u,
                 "scale=(%.2f, %.2f) | uiScale=%.2fx | rot=(%.0f, %.0f, %.0f) | pivot=%s | lock=%s",
                 (d64) sx, (d64) sy, (d64) us, (d64) rx, (d64) ry, (d64) rot,
                 kPivotNames[pidx], locked ? "ON" : "OFF");
        Label_setText(ro, buf);
    }
}

static fn onScaleDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sx = xfGetScaleX(p) - 0.15f;
    f32 sy = xfGetScaleY(p) - 0.10f;
    if (sx < 0.40f)
        sx = 0.40f;
    if (sy < 0.40f)
        sy = 0.40f;
    xfSetScale(p, sx, sy);
    xfSyncSandbox(p);
}

static fn onScaleUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sx = xfGetScaleX(p) + 0.15f;
    f32 sy = xfGetScaleY(p) + 0.10f;
    if (sx > 1.85f)
        sx = 1.85f;
    if (sy > 1.65f)
        sy = 1.65f;
    xfSetScale(p, sx, sy);
    xfSyncSandbox(p);
}

static fn onUiScaleDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 u = xfGetUiScale(p) - 0.15f;
    if (u < 0.45f)
        u = 0.45f;
    xfSetUiScale(p, u);
    xfSyncSandbox(p);
}

static fn onUiScaleUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 u = xfGetUiScale(p) + 0.15f;
    if (u > 1.90f)
        u = 1.90f;
    xfSetUiScale(p, u);
    xfSyncSandbox(p);
}

static fn onRotLeft([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRot(p, xfGetRot(p) - 10.0f);
    xfSyncSandbox(p);
}

static fn onRotRight([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRot(p, xfGetRot(p) + 10.0f);
    xfSyncSandbox(p);
}

static fn onCyclePivot([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetPivotIdx(p, xfGetPivotIdx(p) + 1u);
    xfSyncSandbox(p);
}

static fn onToggleAspect([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetAspectLocked(p, !xfGetAspectLocked(p));
    xfSyncSandbox(p);
}

static fn onResetTransform([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetScale(p, 1.0f, 1.0f);
    xfSetUiScale(p, 1.0f);
    xfSetRotX(p, 0.0f);
    xfSetRotY(p, 0.0f);
    xfSetRot(p, 0.0f);
    xfSetPivotIdx(p, 0u);
    xfSetAspectLocked(p, false);
    xfSyncSandbox(p);
}

static fn onScaleXDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sx = xfGetScaleX(p) - 0.15f;
    if (sx < 0.40f)
        sx = 0.40f;
    xfSetScale(p, sx, xfGetScaleY(p));
    xfSyncSandbox(p);
}

static fn onScaleXUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sx = xfGetScaleX(p) + 0.15f;
    if (sx > 1.85f)
        sx = 1.85f;
    xfSetScale(p, sx, xfGetScaleY(p));
    xfSyncSandbox(p);
}

static fn onScaleYDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sy = xfGetScaleY(p) - 0.15f;
    if (sy < 0.40f)
        sy = 0.40f;
    xfSetScale(p, xfGetScaleX(p), sy);
    xfSyncSandbox(p);
}

static fn onScaleYUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    f32 sy = xfGetScaleY(p) + 0.15f;
    if (sy > 1.65f)
        sy = 1.65f;
    xfSetScale(p, xfGetScaleX(p), sy);
    xfSyncSandbox(p);
}

static fn onRotXDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRotX(p, xfGetRotX(p) - 8.0f);
    xfSyncSandbox(p);
}

static fn onRotXUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRotX(p, xfGetRotX(p) + 8.0f);
    xfSyncSandbox(p);
}

static fn onRotYDown([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRotY(p, xfGetRotY(p) - 8.0f);
    xfSyncSandbox(p);
}

static fn onRotYUp([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRotY(p, xfGetRotY(p) + 8.0f);
    xfSyncSandbox(p);
}

static fn onPreset3D([[maybe_unused]] Button b, any ud)
{
    TransformsPage *p = (TransformsPage*) ud;
    xfSetRotX(p, 18.0f);
    xfSetRotY(p, -24.0f);
    xfSetRot(p, 6.0f);
    xfSyncSandbox(p);
}

static Button makeCtrlBtn(string text, ButtonClickFn cb, any ud)
{
    Button btn = Button(text, SIZE_AUTO, 36.0f);
    if (!btn.pointer)
        return Button_zero();

    Button_setFont(btn, "Helvetica Neue", 16.0f, true);
    Button_onClick(btn, cb, ud);
    return btn;
}

;;CONSTRUCTOR
TransformsPage *TransformsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    TransformsPage *page = (TransformsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TransformsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TransformsPage));
    xfSetScale(page, 1.0f, 1.0f);
    xfSetUiScale(page, 1.0f);
    xfSetRot(page, -6.0f);
    xfSetPivotIdx(page, 0u);

    f32 pageH = height > 1620.0f ? height : 1620.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_transforms");
    xfSetRoot(page, root);
    xfSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdrBox = Panel(innerW, 70.0f);
    if (hdrBox.pointer) {
        Panel_setBackground(hdrBox, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label h1 = Label("Transforms -- Scale, uiScale & Rotation", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label sub = Label("Compare geometry scale vs uniform uiScale from tiny (0.45x) to LARGE (1.95x), plus live pivot rotation",
                           ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (h1.pointer) {
            Label_setFont(h1, "Helvetica Neue", 28.0f, true);
            Label_setOffset(h1, 0.0f, 0.0f);
            Panel_addLabel(hdrBox, h1);
        }
        if (sub.pointer) {
            Label_setFont(sub, "Helvetica Neue", 17.0f, false);
            Label_setOffset(sub, 0.0f, 40.0f);
            Panel_addLabel(hdrBox, sub);
        }
        FlexPanel_add(flow, hdrBox);
    }

    Panel sandboxWrap = Panel(innerW, 384.0f);
    if (sandboxWrap.pointer) {
        Panel_setRadius(sandboxWrap, 6.0f);
        Panel_setBackground(sandboxWrap, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(sandboxWrap, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel ctrlRow = FlexPanel(FLEX_ROW, innerW - 32.0f, 42.0f);
        if (ctrlRow.pointer) {
            Panel_setLocation(ctrlRow, 16.0f, 12.0f);
            Panel_setBackground(ctrlRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(ctrlRow, 8.0f);
            FlexPanel_setAlign(ctrlRow, FLEX_CENTER);
            Button b1 = makeCtrlBtn("Scale -", onScaleDown, page);
            Button b2 = makeCtrlBtn("Scale +", onScaleUp, page);
            Button b3 = makeCtrlBtn("uiScale -", onUiScaleDown, page);
            Button b4 = makeCtrlBtn("uiScale +", onUiScaleUp, page);
            Button b5 = makeCtrlBtn("RotZ -10", onRotLeft, page);
            Button b6 = makeCtrlBtn("RotZ +10", onRotRight, page);
            Button b7 = makeCtrlBtn("Pivot", onCyclePivot, page);
            Button b8 = makeCtrlBtn("Lock Aspect", onToggleAspect, page);
            Button b9 = makeCtrlBtn("Reset", onResetTransform, page);
            xfSetLockBtn(page, b8);
            if (b1.pointer)
                FlexPanel_add(ctrlRow, b1);
            if (b2.pointer)
                FlexPanel_add(ctrlRow, b2);
            if (b3.pointer)
                FlexPanel_add(ctrlRow, b3);
            if (b4.pointer)
                FlexPanel_add(ctrlRow, b4);
            if (b5.pointer)
                FlexPanel_add(ctrlRow, b5);
            if (b6.pointer)
                FlexPanel_add(ctrlRow, b6);
            if (b7.pointer)
                FlexPanel_add(ctrlRow, b7);
            if (b8.pointer)
                FlexPanel_add(ctrlRow, b8);
            if (b9.pointer)
                FlexPanel_add(ctrlRow, b9);
            Panel_add(sandboxWrap, ctrlRow);
        }

        FlexPanel ctrlRow2 = FlexPanel(FLEX_ROW, innerW - 32.0f, 42.0f);
        if (ctrlRow2.pointer) {
            Panel_setLocation(ctrlRow2, 16.0f, 56.0f);
            Panel_setBackground(ctrlRow2, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(ctrlRow2, 8.0f);
            FlexPanel_setAlign(ctrlRow2, FLEX_CENTER);
            Button c1 = makeCtrlBtn("ScaleX -", onScaleXDown, page);
            Button c2 = makeCtrlBtn("ScaleX +", onScaleXUp, page);
            Button c3 = makeCtrlBtn("ScaleY -", onScaleYDown, page);
            Button c4 = makeCtrlBtn("ScaleY +", onScaleYUp, page);
            Button c5 = makeCtrlBtn("RotX -8", onRotXDown, page);
            Button c6 = makeCtrlBtn("RotX +8", onRotXUp, page);
            Button c7 = makeCtrlBtn("RotY -8", onRotYDown, page);
            Button c8 = makeCtrlBtn("RotY +8", onRotYUp, page);
            Button c9 = makeCtrlBtn("3D Tilt", onPreset3D, page);
            if (c1.pointer)
                FlexPanel_add(ctrlRow2, c1);
            if (c2.pointer)
                FlexPanel_add(ctrlRow2, c2);
            if (c3.pointer)
                FlexPanel_add(ctrlRow2, c3);
            if (c4.pointer)
                FlexPanel_add(ctrlRow2, c4);
            if (c5.pointer)
                FlexPanel_add(ctrlRow2, c5);
            if (c6.pointer)
                FlexPanel_add(ctrlRow2, c6);
            if (c7.pointer)
                FlexPanel_add(ctrlRow2, c7);
            if (c8.pointer)
                FlexPanel_add(ctrlRow2, c8);
            if (c9.pointer)
                FlexPanel_add(ctrlRow2, c9);
            Panel_add(sandboxWrap, ctrlRow2);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 108.0f);
            Panel_addLabel(sandboxWrap, ro);
            xfSetReadout(page, ro);
        }

        Panel stage = Panel(innerW - 32.0f, 224.0f);
        if (stage.pointer) {
            Panel_setStickiness(stage, true, true, false, false);
            Panel_setPaddingEdges(stage, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(stage, 0.0f, 140.0f);
            Panel_setRadius(stage, 6.0f);
            Panel_setBackground(stage, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(stage, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel card = Panel(200.0f, 108.0f);
            if (card.pointer) {
                Panel_setAnchor(card, PART_CENTER);
                Panel_setPivot(card, PART_CENTER);
                Panel_setRadius(card, 6.0f);
                Panel_setBackground(card, ColorRGBA_pack(30u, 44u, 74u, 255u));
                Panel_setBorder(card, ColorRGBA_pack(96u, 165u, 250u, 255u), 2.0f);
                Panel_setShadow(card, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 150u));
                Panel_setBadge(card, 182.0f, 18.0f, 6.0f,
                               ColorRGBA_pack(52u, 211u, 153u, 255u),
                               ColorRGBA_pack(255u, 255u, 255u, 120u));
                Panel_setDraggable(card, true);

                Label ct = Label("Transform Target", ColorRGBA_pack(240u, 246u, 255u, 255u));
                Label cs = Label("Drag me or click controls", ColorRGBA_pack(162u, 192u, 232u, 255u));
                if (ct.pointer) {
                    Label_setFont(ct, "Helvetica Neue", 17.0f, true);
                    Label_setOffset(ct, 16.0f, 26.0f);
                    Panel_addLabel(card, ct);
                }
                if (cs.pointer) {
                    Label_setFont(cs, "Helvetica Neue", 16.0f, false);
                    Label_setOffset(cs, 16.0f, 56.0f);
                    Panel_addLabel(card, cs);
                }
                Panel_add(stage, card);
                xfSetSandbox(page, card);
            }
            Panel_add(sandboxWrap, stage);
        }
        FlexPanel_add(flow, sandboxWrap);
    }

    Panel uiScaleBand = Panel(innerW, 410.0f);
    if (uiScaleBand.pointer) {
        Panel_setRadius(uiScaleBand, 6.0f);
        Panel_setBackground(uiScaleBand, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(uiScaleBand, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label uHdr = Label("uiScale Spectrum (0.45x micro to 1.95x LARGE -- scales geometry, border, radius, AND text together)",
                            ColorRGBA_pack(250u, 204u, 21u, 255u));
        if (uHdr.pointer) {
            Label_setFont(uHdr, "Menlo", 16.0f, false);
            Label_setOffset(uHdr, 18.0f, 14.0f);
            Panel_addLabel(uiScaleBand, uHdr);
        }

        static const f32 uVals[5] = { 0.45f, 0.75f, 1.00f, 1.45f, 1.95f };
        static string uNames[5] = { "0.45x", "0.75x", "1.00x", "1.45x", "1.95x" };
        static const f32 uPosX[5] = { 24.0f, 128.0f, 276.0f, 468.0f, 24.0f };
        static const f32 uPosY[5] = { 54.0f, 54.0f, 54.0f, 54.0f, 198.0f };
        static const u32 uCols[5] = { 0x38BDF8FFu, 0x34D399FFu, 0x60A5FAFFu, 0xFBBF24FFu, 0xF472B6FFu };

        for (u32 i = 0u; i < 5u; i++) {
            Panel c = Panel(164.0f, 92.0f);
            if (!c.pointer)
                continue;
            Panel_setLocation(c, uPosX[i], uPosY[i]);
            Panel_setUiScale(c, uVals[i]);
            Panel_setRadius(c, 6.0f);
            Panel_setBackground(c, ColorRGBA_pack(26u, 36u, 58u, 255u));
            Panel_setBorder(c, uCols[i], 2.0f);
            Panel_setShadow(c, 0.0f, 6.0f, 14.0f, ColorRGBA_pack(0u, 0u, 0u, 110u));

            Label lt = Label(uNames[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label ls = Label("uiScale uniform", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 20.0f, true);
                Label_setOffset(lt, 14.0f, 16.0f);
                Panel_addLabel(c, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Menlo", 15.0f, false);
                Label_setOffset(ls, 14.0f, 50.0f);
                Panel_addLabel(c, ls);
            }
            Panel_add(uiScaleBand, c);
        }

        Panel giantCard = Panel(220.0f, 100.0f);
        if (giantCard.pointer) {
            Panel_setLocation(giantCard, 390.0f, 196.0f);
            Panel_setUiScale(giantCard, 1.85f);
            Panel_setRotation(giantCard, -3.0f);
            Panel_setPivot(giantCard, PART_CENTER);
            Panel_setRadius(giantCard, 6.0f);
            Panel_setBackground(giantCard, ColorRGBA_pack(32u, 24u, 58u, 255u));
            Panel_setBorder(giantCard, 0xA78BFAFFu, 2.0f);
            Panel_setShadow(giantCard, 0.0f, 10.0f, 20.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
            Label gt = Label("LARGE 1.85x", ColorRGBA_pack(244u, 240u, 255u, 255u));
            Label gs = Label("Crisp retina glyph scaling", ColorRGBA_pack(196u, 181u, 253u, 255u));
            if (gt.pointer) {
                Label_setFont(gt, "Helvetica Neue", 22.0f, true);
                Label_setOffset(gt, 18.0f, 20.0f);
                Panel_addLabel(giantCard, gt);
            }
            if (gs.pointer) {
                Label_setFont(gs, "Helvetica Neue", 16.0f, false);
                Label_setOffset(gs, 18.0f, 56.0f);
                Panel_addLabel(giantCard, gs);
            }
            Panel_add(uiScaleBand, giantCard);
        }
        FlexPanel_add(flow, uiScaleBand);
    }

    Panel scaleBand = Panel(innerW, 380.0f);
    if (scaleBand.pointer) {
        Panel_setRadius(scaleBand, 6.0f);
        Panel_setBackground(scaleBand, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(scaleBand, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label sHdr = Label("Geometry Scale (scaleX, scaleY) -- stretches layout box while keeping border/text at 1.0x",
                            ColorRGBA_pack(52u, 211u, 153u, 255u));
        if (sHdr.pointer) {
            Label_setFont(sHdr, "Menlo", 16.0f, false);
            Label_setOffset(sHdr, 18.0f, 14.0f);
            Panel_addLabel(scaleBand, sHdr);
        }

        static const f32 sxVals[4] = { 0.55f, 1.00f, 1.65f, 2.20f };
        static const f32 syVals[4] = { 0.55f, 1.00f, 0.85f, 1.45f };
        static string sLabels[4] = { "0.55 x 0.55", "1.00 x 1.00", "1.65 x 0.85", "2.20 x 1.45" };
        static const f32 sPosX[4] = { 24.0f, 150.0f, 354.0f, 24.0f };
        static const f32 sPosY[4] = { 54.0f, 54.0f, 54.0f, 184.0f };
        static const u32 sCols[4] = { 0x38BDF8FFu, 0x34D399FFu, 0xFB923CFFu, 0xF472B6FFu };

        for (u32 i = 0u; i < 4u; i++) {
            Panel c = Panel(176.0f, 100.0f);
            if (!c.pointer)
                continue;
            Panel_setLocation(c, sPosX[i], sPosY[i]);
            Panel_setScale(c, sxVals[i], syVals[i]);
            Panel_setRadius(c, 6.0f);
            Panel_setBackground(c, ColorRGBA_pack(26u, 36u, 58u, 255u));
            Panel_setBorder(c, sCols[i], 2.0f);

            Label lt = Label(sLabels[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label ls = Label("Text stays 14px", ColorRGBA_pack(148u, 174u, 214u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Menlo", 16.0f, true);
                Label_setOffset(lt, 12.0f, 14.0f);
                Panel_addLabel(c, lt);
            }
            if (ls.pointer) {
                Label_setFont(ls, "Helvetica Neue", 16.0f, false);
                Label_setOffset(ls, 12.0f, 40.0f);
                Panel_addLabel(c, ls);
            }
            Panel_add(scaleBand, c);
        }

        Panel rotFan = Panel(410.0f, 160.0f);
        if (rotFan.pointer) {
            Panel_setLocation(rotFan, 444.0f, 184.0f);
            Panel_setRadius(rotFan, 6.0f);
            Panel_setBackground(rotFan, ColorRGBA_pack(12u, 16u, 26u, 255u));
            Panel_setBorder(rotFan, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
            static const f32 degs[3] = { -18.0f, 0.0f, 18.0f };
            static const u32 cols[3] = { 0x60A5FAFFu, 0x34D399FFu, 0xFBBF24FFu };
            for (u32 i = 0u; i < 3u; i++) {
                Panel leaf = Panel(110.0f, 70.0f);
                if (!leaf.pointer)
                    continue;
                Panel_setAnchor(leaf, PART_CENTER);
                Panel_setPivot(leaf, PART_CENTER);
                Panel_setLocation(leaf, ((f32) i - 1.0f) * 116.0f, 0.0f);
                Panel_setRotation(leaf, degs[i]);
                Panel_setRadius(leaf, 5.0f);
                Panel_setBackground(leaf, ColorRGBA_pack(28u, 40u, 66u, 255u));
                Panel_setBorder(leaf, cols[i], 2.0f);
                Label rl = Label(i == 0u ? "-18 deg" : (i == 1u ? "0 deg" : "+18 deg"),
                                  ColorRGBA_pack(240u, 246u, 255u, 255u));
                if (rl.pointer) {
                    Label_setFont(rl, "Menlo", 16.0f, true);
                    Label_setOffset(rl, 16.0f, 24.0f);
                    Panel_addLabel(leaf, rl);
                }
                Panel_add(rotFan, leaf);
            }
            Panel_add(scaleBand, rotFan);
        }
        FlexPanel_add(flow, scaleBand);
    }

    Panel perspBand = Panel(innerW, 240.0f);
    if (perspBand.pointer) {
        Panel_setRadius(perspBand, 6.0f);
        Panel_setBackground(perspBand, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(perspBand, ColorRGBA_pack(48u, 68u, 108u, 255u), 1.5f);
        Label pTitle = Label("3D Perspective Warp Gallery (Panel_setRotation(p, rx, ry, rz) + perspective=900)",
                              ColorRGBA_pack(147u, 197u, 253u, 255u));
        if (pTitle.pointer) {
            Label_setFont(pTitle, "Helvetica Neue", 16.0f, true);
            Label_setOffset(pTitle, 18.0f, 14.0f);
            Panel_addLabel(perspBand, pTitle);
        }
        static const f32 rxList[4] = { 22.0f, -20.0f, 18.0f, 0.0f };
        static const f32 ryList[4] = { -26.0f, 22.0f, 18.0f, -32.0f };
        static const f32 rzList[4] = { 0.0f, 0.0f, -8.0f, 6.0f };
        static string pLabels[4] = {
            "Tilt (22, -26, 0)",
            "Tilt (-20, 22, 0)",
            "Tilt (18, 18, -8)",
            "Yaw (0, -32, 6)"
        };
        static const u32 pCols[4] = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu, 0xFBBF24FFu };
        f32 cardW = (innerW - 96.0f) * 0.25f;
        for (u32 i = 0u; i < 4u; i++) {
            Panel pc = Panel(cardW, 134.0f);
            if (!pc.pointer)
                continue;
            Panel_setLocation(pc, 20.0f + (f32) i * (cardW + 18.0f), 60.0f);
            Panel_setPivot(pc, PART_CENTER);
            Panel_setPerspective(pc, 900.0f);
            Panel_setRotation(pc, rxList[i], ryList[i], rzList[i]);
            Panel_setRadius(pc, 6.0f);
            Panel_setBackground(pc, ColorRGBA_pack(26u, 38u, 64u, 255u));
            Panel_setBorder(pc, pCols[i], 2.0f);
            Panel_setShadow(pc, 0.0f, 8.0f, 18.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
            Label pl = Label(pLabels[i], ColorRGBA_pack(241u, 245u, 249u, 255u));
            if (pl.pointer) {
                Label_setFont(pl, "Menlo", 14.0f, true);
                Label_setOffset(pl, 14.0f, 52.0f);
                Panel_addLabel(pc, pl);
            }
            Panel_add(perspBand, pc);
        }
        FlexPanel_add(flow, perspBand);
    }

    xfSyncSandbox(page);
    return page;
}

;;DECONSTRUCT
fn TransformsPage_destroy(TransformsPage *page)
{
    if (!page)
        return;

    Panel root = xfGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel TransformsPage_panel(const TransformsPage *page)
{
    return xfGetRoot(page);
}

Panel TransformsPage_sandboxCard(const TransformsPage *page)
{
    return xfGetSandbox(page);
}
