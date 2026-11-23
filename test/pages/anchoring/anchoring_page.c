/**
 * darling/test/pages/anchoring/anchoring_page.c -- demonstrates all 9 PanelAnchor
 * positions inside a bounded stage plus a horizontal FlexPanel strip underneath.
 */

#include "vex.h"
#include "pages/anchoring/anchoring_page.h"
#include "panel/flex_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct AnchoringPage {
    Panel *root;
    Panel *stage;
    Panel *badges[9];
    FlexPanel *flexStrip;
};

;;DEFINITION
/** Demonstrates all 9 PanelAnchor positions and a horizontal FlexPanel strip. */

;;OVERVIEW
/**
 * CLASS: AnchoringPage (test/pages/anchoring/anchoring_page.c)
 * Builds a bounded anchor stage with 9 pivoted badges and a 4-item FlexPanel row.
 */

;;GETTER
static Panel *anchoringGetRoot(const AnchoringPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn AnchoringPage_setRoot(AnchoringPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn AnchoringPage_setStage(AnchoringPage *p, Panel *stage)
{
    if (p)
        (*p).stage = stage;
}
;;GETTER
static Panel *anchoringGetBadge(const AnchoringPage *p, u32 idx)
{
    return p ? (*p).badges[idx] : nullptr;
}
;;SETTER
static fn AnchoringPage_setBadge(AnchoringPage *p, u32 idx, Panel *badge)
{
    if (p)
        (*p).badges[idx] = badge;
}
;;GETTER
static FlexPanel *anchoringGetFlex(const AnchoringPage *p)
{
    return p ? (*p).flexStrip : nullptr;
}
;;SETTER
static fn AnchoringPage_setFlex(AnchoringPage *p, FlexPanel *flex)
{
    if (p)
        (*p).flexStrip = flex;
}


/** Builds the Anchoring & Layout showcase page. */
;;CONSTRUCTOR
AnchoringPage *AnchoringPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    AnchoringPage *page = (AnchoringPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(AnchoringPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(AnchoringPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_anchoring");
    AnchoringPage_setRoot(page, root);

    Label *hdr = Label("Anchoring & Layout", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("9-point PanelAnchor + pivot stage and horizontal FlexPanel flow",
                       ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (hdr) {
        Label_setFont(hdr, "Comic Sans MS", 24.0f, true);
        Label_setOffset(hdr, 24.0f, 18.0f);
        Panel_addLabel(root, hdr);
    }
    if (sub) {
        Label_setFont(sub, "Comic Sans MS", 14.0f, false);
        Label_setOffset(sub, 24.0f, 52.0f);
        Panel_addLabel(root, sub);
    }

    Panel *stage = Panel(width - 48.0f, 390.0f);
    if (!stage) {
        AnchoringPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(stage, 24.0f, 88.0f);
    Panel_setRadius(stage, 12.0f);
    Panel_setBackground(stage, ColorRGBA_pack(12u, 16u, 26u, 255u));
    Panel_setBorder(stage, ColorRGBA_pack(56u, 76u, 112u, 255u), 1.5f);
    Panel_setClipsChildren(stage, true);
    Panel_add(root, stage);
    AnchoringPage_setStage(page, stage);

    static const PanelAnchor anchors[9] = {
        PART_TOP_LEFT, PART_TOP, PART_TOP_RIGHT,
        PART_LEFT, PART_CENTER, PART_RIGHT,
        PART_BOTTOM_LEFT, PART_BOTTOM, PART_BOTTOM_RIGHT
    };
    static const utf8 *names[9] = {
        "TOP_LEFT", "TOP", "TOP_RIGHT",
        "LEFT", "CENTER", "RIGHT",
        "BOTTOM_LEFT", "BOTTOM", "BOTTOM_RIGHT"
    };
    static const f32 offX[9] = {
        16.0f, 0.0f, -16.0f,
        16.0f, 0.0f, -16.0f,
        16.0f, 0.0f, -16.0f
    };
    static const f32 offY[9] = {
        16.0f, 16.0f, 16.0f,
        0.0f, 0.0f, 0.0f,
        -16.0f, -16.0f, -16.0f
    };
    static const u32 tints[9] = {
        0x60A5FAFFu, 0x38BDF8FFu, 0x818CF8FFu,
        0x34D399FFu, 0xFBBF24FFu, 0xF472B6FFu,
        0xFB923CFFu, 0xA78BFAFFu, 0x2DD4BFFFu
    };

    for (u32 i = 0u; i < 9u; i++) {
        Panel *box = Panel(156.0f, 54.0f);
        if (!box) {
            AnchoringPage_destroy(page);
            return nullptr;
        }
        Panel_setAnchor(box, anchors[i]);
        Panel_setPivot(box, anchors[i]);
        Panel_setOffset(box, offX[i], offY[i]);
        Panel_setRadius(box, 10.0f);
        Panel_setBackground(box, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(box, tints[i], 1.5f);
        Panel_setHoverStyle(box, ColorRGBA_pack(255u, 255u, 255u, 220u), 2.0f, -2.0f);
        Panel_setTag(box, names[i]);

        Label *lbl = Label(names[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (lbl) {
            Label_setFont(lbl, "Comic Sans MS", 14.0f, false);
            f32 tw = Label_width(lbl);
            f32 th = Label_height(lbl);
            Label_setOffset(lbl, (156.0f - tw) * 0.5f, (54.0f - th) * 0.5f);
            Panel_addLabel(box, lbl);
        }
        Panel_add(stage, box);
        AnchoringPage_setBadge(page, i, box);
    }

    FlexPanel *strip = FlexPanel(FLEX_ROW, width - 48.0f, 128.0f);
    if (!strip) {
        AnchoringPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(FlexPanel_panel(strip), 24.0f, 496.0f);
    Panel_setRadius(FlexPanel_panel(strip), 12.0f);
    Panel_setBackground(FlexPanel_panel(strip), ColorRGBA_pack(12u, 16u, 26u, 255u));
    Panel_setBorder(FlexPanel_panel(strip), ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    FlexPanel_setPadding(strip, 16.0f, 20.0f);
    FlexPanel_setGap(strip, 14.0f);
    FlexPanel_setAlign(strip, FLEX_CENTER);

    static const utf8 *chipTitles[4] = { "Flex Item 1", "Flex Item 2", "Flex Item 3", "Flex Item 4" };
    static const utf8 *chipSubs[4]   = { "gap=14px", "pad=16px", "align=CENTER", "FLEX_ROW" };
    static const u32 chipColors[4]   = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu, 0xFBBF24FFu };

    for (u32 i = 0u; i < 4u; i++) {
        Panel *chip = Panel(200.0f, 84.0f);
        if (!chip) {
            FlexPanel_destroy(strip);
            AnchoringPage_destroy(page);
            return nullptr;
        }
        Panel_setRadius(chip, 10.0f);
        Panel_setBackground(chip, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(chip, chipColors[i], 1.5f);

        Label *ct = Label(chipTitles[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
        Label *cs = Label(chipSubs[i], ColorRGBA_pack(148u, 174u, 214u, 255u));
        if (ct) {
            Label_setFont(ct, "Comic Sans MS", 18.0f, false);
            Label_setOffset(ct, 14.0f, 16.0f);
            Panel_addLabel(chip, ct);
        }
        if (cs) {
            Label_setFont(cs, "Comic Sans MS", 14.0f, false);
            Label_setOffset(cs, 14.0f, 46.0f);
            Panel_addLabel(chip, cs);
        }
        FlexPanel_add(strip, chip);
    }

    Panel_add(root, FlexPanel_panel(strip));
    AnchoringPage_setFlex(page, strip);
    return page;
}

;;DECONSTRUCT
fn AnchoringPage_destroy(AnchoringPage *page) {
    if (!page)
        return;
    FlexPanel_destroy(anchoringGetFlex(page));
    Panel *root = anchoringGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *AnchoringPage_panel(const AnchoringPage *page) {
    return page ? anchoringGetRoot(page) : nullptr;
}

Panel *AnchoringPage_anchorBox(const AnchoringPage *page, u32 index) {
    return (page && index < 9u) ? anchoringGetBadge(page, index) : nullptr;
}
