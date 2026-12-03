#include "vex.h"
#include "pages/anchoring/anchoring_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: AnchoringPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing a live drag-resizable anchor
 * stage (Panel_setResizable) hosting all 9 PanelAnchor + pivot points, 4-edge
 * sticky stretch bars, margin vs padding insets, and a bounded draggable puck.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: AnchoringPage (test/pages/anchoring/anchoring_page.c)
 * ============================================================================
 * Scrollable vertical FlexPanel hosting a resizable 9-point anchor stage plus
 * a 4-edge stickiness + bounded drag puck sandbox.
 *
 * --CONSTRUCTORS-------------------------
 * public   AnchoringPage_3(...)       builds the Anchors exhibit
 *
 * --FUNCTIONS----------------------------
 * public   AnchoringPage_destroy(...) frees page wrapper and unmounted root
 * public   AnchoringPage_panel(...)   returns root Panel  public   AnchoringPage_anchorBox    returns anchor badge 0..8
 * public   AnchoringPage_stage        returns drag-resizable stage Panel  ============================================================================
 */

;;GETTER
static Panel anchoringGetRoot(const AnchoringPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn AnchoringPage_setRoot(AnchoringPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn AnchoringPage_setPageFlow(AnchoringPage *p, FlexPanel flow)
{
    if (p)
        (*p).pageFlow = flow;
}
;;GETTER
static Panel anchoringGetStage(const AnchoringPage *p)
{
    return p ? (*p).stage : Panel_zero();
}
;;SETTER
static fn AnchoringPage_setStage(AnchoringPage *p, Panel stage)
{
    if (p)
        (*p).stage = stage;
}
;;GETTER
static Panel anchoringGetBadge(const AnchoringPage *p, u32 idx)
{
    return (p && idx < 9u) ? (*p).badges[idx] : Panel_zero();
}
;;SETTER
static fn AnchoringPage_setBadge(AnchoringPage *p, u32 idx, Panel badge)
{
    if (p && idx < 9u)
        (*p).badges[idx] = badge;
}
;;GETTER
static Label anchoringGetReadout(const AnchoringPage *p)
{
    return p ? (*p).stageReadout : Label_zero();
}
;;SETTER
static fn AnchoringPage_setReadout(AnchoringPage *p, Label l)
{
    if (p)
        (*p).stageReadout = l;
}
;;GETTER
static utf8 *anchoringGetBuf(AnchoringPage *p)
{
    return p ? (*p).sizeBuf : nullptr;
}

static fn onStageLayout([[maybe_unused]] Panel stage, Rect r, any ud)
{
    AnchoringPage *page = (AnchoringPage*) ud;
    if (!page)
        return;

    Label ro = anchoringGetReadout(page);
    utf8 *buf = anchoringGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 128u,
                 "Resizable Stage: %.0f x %.0f px (grab the glowing bottom-right corner grip or right/bottom edge to drag-resize!)",
                 (d64) r.width, (d64) r.height);
        Label_setText(ro, buf);
    }
}

;;CONSTRUCTOR
AnchoringPage *AnchoringPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    AnchoringPage *page = (AnchoringPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(AnchoringPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(AnchoringPage));

    f32 pageH = height > 980.0f ? height : 980.0f;
    Panel root = Panel(width, pageH);
    FlexPanel pageFlow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !pageFlow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&pageFlow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_anchoring");
    AnchoringPage_setRoot(page, root);
    AnchoringPage_setPageFlow(page, pageFlow);

    Panel_setRadius(pageFlow, 0.0f);
    Panel_setBackground(pageFlow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(pageFlow, true);
    FlexPanel_setPadding(pageFlow, 24.0f, 20.0f);
    FlexPanel_setGap(pageFlow, 18.0f);
    FlexPanel_setAlign(pageFlow, FLEX_STRETCH);
    Panel_add(root, pageFlow);

    f32 innerW = width - 48.0f;

    Panel headerBox = Panel(innerW, 70.0f);
    if (headerBox.pointer) {
        Panel_setBackground(headerBox, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label hdr = Label("Anchors -- Drag-Resizable 9-Point Stage & 4-Edge Stickiness",
                           ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label sub = Label("Drag the bottom-right corner handle of the stage below to watch all 9 anchors and sticky bars react live",
                           ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (hdr.pointer) {
            Label_setFont(hdr, "Helvetica Neue", 28.0f, true);
            Label_setOffset(hdr, 0.0f, 0.0f);
            Panel_addLabel(headerBox, hdr);
        }
        if (sub.pointer) {
            Label_setFont(sub, "Helvetica Neue", 17.0f, false);
            Label_setOffset(sub, 0.0f, 40.0f);
            Panel_addLabel(headerBox, sub);
        }
        FlexPanel_add(pageFlow, headerBox);
    }

    Panel stageHost = Panel(innerW, 470.0f);
    if (stageHost.pointer) {
        Panel_setRadius(stageHost, 6.0f);
        Panel_setBackground(stageHost, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(stageHost, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label ro = Label("Resizable Stage: 740 x 360 px", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 14.0f);
            Panel_addLabel(stageHost, ro);
            AnchoringPage_setReadout(page, ro);
        }

        Panel stage = Panel(740.0f, 360.0f);
        if (!stage.pointer) {
            AnchoringPage_destroy(page);
            return nullptr;
        }
        Panel_setLocation(stage, 18.0f, 44.0f);
        Panel_setMinSize(stage, 440.0f, 220.0f);
        Panel_setMaxSize(stage, 940.0f, 412.0f);
        Panel_setResizable(stage, true);
        Panel_setRadius(stage, 6.0f);
        Panel_setBackground(stage, ColorRGBA_pack(11u, 15u, 24u, 255u));
        Panel_setBorder(stage, ColorRGBA_pack(96u, 165u, 250u, 220u), 2.0f);
        Panel_setMarginEdges(stage, 14.0f, 14.0f, 14.0f, 14.0f);
        Panel_setClipsChildren(stage, true);
        Panel_setOnLayout(stage, onStageLayout, page);
        Panel_add(stageHost, stage);
        AnchoringPage_setStage(page, stage);

        Panel stickyH = Panel(200.0f, 6.0f);
        if (stickyH.pointer) {
            Panel_setStickiness(stickyH, true, true, false, false);
            Panel_setPaddingEdges(stickyH, 0.0f, 148.0f, 0.0f, 148.0f);
            Panel_setAnchor(stickyH, PART_TOP);
            Panel_setPivot(stickyH, PART_TOP);
            Panel_setLocation(stickyH, 0.0f, 66.0f);
            Panel_setRadius(stickyH, 3.0f);
            Panel_setBackground(stickyH, ColorRGBA_pack(56u, 189u, 248u, 130u));
            Panel_add(stage, stickyH);
        }

        Panel stickyV = Panel(6.0f, 120.0f);
        if (stickyV.pointer) {
            Panel_setStickiness(stickyV, false, false, true, true);
            Panel_setPaddingEdges(stickyV, 68.0f, 0.0f, 68.0f, 0.0f);
            Panel_setAnchor(stickyV, PART_LEFT);
            Panel_setPivot(stickyV, PART_LEFT);
            Panel_setLocation(stickyV, 148.0f, 0.0f);
            Panel_setRadius(stickyV, 3.0f);
            Panel_setBackground(stickyV, ColorRGBA_pack(52u, 211u, 153u, 130u));
            Panel_add(stage, stickyV);
        }

        static const PanelAnchor anchors[9] = {
            PART_TOP_LEFT, PART_TOP, PART_TOP_RIGHT,
            PART_LEFT, PART_CENTER, PART_RIGHT,
            PART_BOTTOM_LEFT, PART_BOTTOM, PART_BOTTOM_RIGHT
        };
        static string names[9] = {
            "TOP_LEFT", "TOP", "TOP_RIGHT",
            "LEFT", "CENTER", "RIGHT",
            "BOTTOM_LEFT", "BOTTOM", "BOTTOM_RIGHT"
        };
        static const u32 tints[9] = {
            0x60A5FAFFu, 0x38BDF8FFu, 0x818CF8FFu,
            0x34D399FFu, 0xFBBF24FFu, 0xF472B6FFu,
            0xFB923CFFu, 0xA78BFAFFu, 0x2DD4BFFFu
        };

        for (u32 i = 0u; i < 9u; i++) {
            Panel box = Panel(136.0f, 44.0f);
            if (!box.pointer) {
                AnchoringPage_destroy(page);
                return nullptr;
            }
            Panel_setAnchor(box, anchors[i]);
            Panel_setPivot(box, anchors[i]);
            if (i == 8u)
                Panel_setLocation(box, -18.0f, -18.0f);
            Panel_setRadius(box, 5.0f);
            Panel_setBackground(box, ColorRGBA_pack(24u, 34u, 56u, 255u));
            Panel_setBorder(box, tints[i], 1.5f);
            Panel_setHoverStyle(box, ColorRGBA_pack(255u, 255u, 255u, 220u), 2.0f, -2.0f);
            Panel_setTag(box, names[i]);

            Label lbl = Label(names[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (lbl.pointer) {
                Label_setFont(lbl, "Menlo", 15.0f, true);
                f32 tw = Label_width(lbl);
                f32 th = Label_height(lbl);
                Label_setOffset(lbl, (136.0f - tw) * 0.5f, (44.0f - th) * 0.5f);
                Panel_addLabel(box, lbl);
            }
            Panel_add(stage, box);
            AnchoringPage_setBadge(page, i, box);
        }
        FlexPanel_add(pageFlow, stageHost);
    }

    Panel puckCard = Panel(innerW, 250.0f);
    if (puckCard.pointer) {
        Panel_setRadius(puckCard, 6.0f);
        Panel_setBackground(puckCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(puckCard, ColorRGBA_pack(52u, 211u, 153u, 180u), 1.0f);

        Label pt = Label("Margin (inner child inset) + Padding (outer self inset) + Min/Max Location Clamped Puck",
                          ColorRGBA_pack(52u, 211u, 153u, 255u));
        if (pt.pointer) {
            Label_setFont(pt, "Menlo", 16.0f, true);
            Label_setOffset(pt, 18.0f, 14.0f);
            Panel_addLabel(puckCard, pt);
        }

        Panel arenaBox = Panel(innerW - 36.0f, 184.0f);
        if (arenaBox.pointer) {
            Panel_setStickiness(arenaBox, true, true, false, false);
            Panel_setPaddingEdges(arenaBox, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(arenaBox, 0.0f, 48.0f);
            Panel_setRadius(arenaBox, 6.0f);
            Panel_setBackground(arenaBox, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(arenaBox, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);
            Panel_setMarginEdges(arenaBox, 16.0f, 16.0f, 16.0f, 16.0f);

            Panel puck = Panel(176.0f, 76.0f);
            if (puck.pointer) {
                Panel_setLocation(puck, 40.0f, 36.0f);
                Panel_setMinLocation(puck, 0.0f, 0.0f);
                Panel_setMaxLocation(puck, 520.0f, 74.0f);
                Panel_setRadius(puck, 38.0f);
                Panel_setBackground(puck, ColorRGBA_pack(16u, 96u, 128u, 255u));
                Panel_setBorder(puck, 0x38BDF8FFu, 2.0f);
                Panel_setDraggable(puck, true);
                Label pl = Label("Drag Clamped Puck", ColorRGBA_pack(240u, 246u, 255u, 255u));
                Label ps = Label("min(0,0) max(520,74)", ColorRGBA_pack(186u, 230u, 253u, 255u));
                if (pl.pointer) {
                    Label_setFont(pl, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(pl, 22.0f, 18.0f);
                    Panel_addLabel(puck, pl);
                }
                if (ps.pointer) {
                    Label_setFont(ps, "Menlo", 14.0f, false);
                    Label_setOffset(ps, 20.0f, 42.0f);
                    Panel_addLabel(puck, ps);
                }
                Panel_add(arenaBox, puck);
            }
            Panel_add(puckCard, arenaBox);
        }
        FlexPanel_add(pageFlow, puckCard);
    }

    return page;
}

;;DECONSTRUCT
fn AnchoringPage_destroy(AnchoringPage *page)
{
    if (!page)
        return;

    Panel root = anchoringGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel AnchoringPage_panel(const AnchoringPage *page)
{
    return anchoringGetRoot(page);
}

Panel AnchoringPage_anchorBox(const AnchoringPage *page, u32 index)
{
    return anchoringGetBadge(page, index);
}

Panel AnchoringPage_stage(const AnchoringPage *page)
{
    return anchoringGetStage(page);
}
