#include "vex.h"
#include "pages/layout/layout_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: LayoutPage
 * ============================================================================
 * Interactive LayoutPanel Grammar Studio demonstrating how LayoutPanel
 * replaces legacy SplitPanel with composable grammar strings ("0[1|2]",
 * "0[1-2]|3[4|5]"), live LayoutPanel_splitSlot horizontal/vertical splitting,
 * pane index handlers, anchor locking, and draggable split dividers.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LayoutPage (test/pages/layout/layout_page.c)
 * ============================================================================
 * Scrollable column hosting grammar preset buttons, live +Split Vertical /
 * +Split Horizontal actions, draggable LayoutPanel canvas, and a simple 2-way
 * draggable split demo below.
 *
 * --CONSTRUCTORS-------------------------
 * public   LayoutPage_3(...)         builds the LayoutPanel Grammar Studio
 *
 * --FUNCTIONS----------------------------
 * public   LayoutPage_destroy(...)   frees page wrapper and unmounted root
 * public   LayoutPage_panel(...)     returns root Panel
 * public   LayoutPage_studio(...)    returns interactive LayoutPanel
 * public   LayoutPage_splitActive    splits the currently selected leaf slot
 * ============================================================================
 */

static const u32 kSlotPalette[8] = {
    0x60A5FAFFu, 0x34D399FFu, 0xFBBF24FFu, 0xF472B6FFu,
    0xA78BFAFFu, 0x38BDF8FFu, 0xFB923CFFu, 0x2DD4BFFFu
};

;;GETTER
static Panel *layGetRoot(const LayoutPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn laySetRoot(LayoutPage *p, Panel *r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn laySetFlow(LayoutPage *p, FlexPanel *f)
{
    if (p)
        (*p).flow = f;
}
;;GETTER
static LayoutPanel *layGetStudio(const LayoutPage *p)
{
    return p ? (*p).studio : nullptr;
}
;;SETTER
static fn laySetStudio(LayoutPage *p, LayoutPanel *lp)
{
    if (p)
        (*p).studio = lp;
}
;;GETTER
static Label *layGetReadout(const LayoutPage *p)
{
    return p ? (*p).grammarReadout : nullptr;
}
;;SETTER
static fn laySetReadout(LayoutPage *p, Label *l)
{
    if (p)
        (*p).grammarReadout = l;
}
;;GETTER
static Button *layGetAnchorBtn(const LayoutPage *p)
{
    return p ? (*p).anchorBtn : nullptr;
}
;;SETTER
static fn laySetAnchorBtn(LayoutPage *p, Button *b)
{
    if (p)
        (*p).anchorBtn = b;
}
;;GETTER
static Panel *layGetSlotPane(const LayoutPage *p, u32 slot)
{
    return (p && slot < LAYOUT_PAGE_MAX_SLOTS) ? (*p).slotPanes[slot] : nullptr;
}
;;SETTER
static fn laySetSlotPane(LayoutPage *p, u32 slot, Panel *pane)
{
    if (p && slot < LAYOUT_PAGE_MAX_SLOTS)
        (*p).slotPanes[slot] = pane;
}
;;GETTER
static LayoutSlotBind *layGetBind(LayoutPage *p, u32 slot)
{
    return (p && slot < LAYOUT_PAGE_MAX_SLOTS) ? &(*p).binds[slot] : nullptr;
}
;;SETTER
static fn laySetBind(LayoutSlotBind *b, LayoutPage *page, u32 slot)
{
    if (!b)
        return;
    (*b).page = page;
    (*b).slotId = slot;
}
;;GETTER
static LayoutPage *bindGetPage(const LayoutSlotBind *b)
{
    return b ? (*b).page : nullptr;
}
;;GETTER
static u32 bindGetSlot(const LayoutSlotBind *b)
{
    return b ? (*b).slotId : 0u;
}
;;GETTER
static u32 layGetSelected(const LayoutPage *p)
{
    return p ? (*p).selectedSlot : 1u;
}
;;SETTER
static fn laySetSelected(LayoutPage *p, u32 slot)
{
    if (p)
        (*p).selectedSlot = slot;
}
;;GETTER
static u32 layGetNextSlot(const LayoutPage *p)
{
    return p ? (*p).nextSlot : 6u;
}
;;SETTER
static fn laySetNextSlot(LayoutPage *p, u32 next)
{
    if (p)
        (*p).nextSlot = next;
}
;;GETTER
static bool layGetAnchored(const LayoutPage *p)
{
    return p ? (*p).leftAnchored : false;
}
;;SETTER
static fn laySetAnchored(LayoutPage *p, bool a)
{
    if (p)
        (*p).leftAnchored = a;
}
;;GETTER
static utf8 *layGetBuf(LayoutPage *p)
{
    return p ? (*p).readoutBuf : nullptr;
}
;;GETTER
static utf8 *layGetSlotTitleBuf(LayoutPage *p, u32 slot)
{
    return (p && slot < LAYOUT_PAGE_MAX_SLOTS) ? (*p).slotTitleBufs[slot] : nullptr;
}

static fn laySyncSelection(LayoutPage *page)
{
    if (!page)
        return;

    u32 sel = layGetSelected(page);
    for (u32 i = 0u; i < LAYOUT_PAGE_MAX_SLOTS; i++) {
        Panel *pane = layGetSlotPane(page, i);
        if (!pane)
            continue;
        u32 accent = kSlotPalette[i % 8u];
        if (i == sel) {
            Panel_setBackground(pane, ColorRGBA_pack(34u, 52u, 86u, 255u));
            Panel_setBorder(pane, ColorRGBA_pack(255u, 255u, 255u, 245u), 2.5f);
        } else {
            Panel_setBackground(pane, ColorRGBA_pack(22u, 32u, 52u, 255u));
            Panel_setBorder(pane, accent, 1.5f);
        }
    }

    Button_setActive(layGetAnchorBtn(page), layGetAnchored(page));
    Label *ro = layGetReadout(page);
    utf8 *buf = layGetBuf(page);
    LayoutPanel *st = layGetStudio(page);
    if (ro && buf && st) {
        snprintf(buf, 200u,
                 "Grammar: \"%s\" | Selected Slot: [%u] | Dividers: %u | Slot1 Anchored: %s",
                 LayoutPanel_grammar(st), sel, LayoutPanel_dividerCount(st),
                 layGetAnchored(page) ? "YES" : "NO");
        Label_setText(ro, buf);
    }
}

static fn onSlotPress([[maybe_unused]] Panel *p, [[maybe_unused]] f32 lx,
                      [[maybe_unused]] f32 ly, any ud)
{
    const LayoutSlotBind *b = (const LayoutSlotBind*) ud;
    LayoutPage *page = bindGetPage(b);
    if (!page)
        return;

    laySetSelected(page, bindGetSlot(b));
    laySyncSelection(page);
}

static Panel *layEnsureSlotPane(LayoutPage *page, u32 slot)
{
    if (!page || slot >= LAYOUT_PAGE_MAX_SLOTS)
        return nullptr;

    Panel *existing = layGetSlotPane(page, slot);
    if (existing)
        return existing;

    Panel *pane = Panel(220.0f, 180.0f);
    if (!pane)
        return nullptr;

    u32 accent = kSlotPalette[slot % 8u];
    Panel_setBackground(pane, ColorRGBA_pack(22u, 32u, 52u, 255u));
    Panel_setBorder(pane, accent, 1.5f);

    utf8 *tbuf = layGetSlotTitleBuf(page, slot);
    if (tbuf)
        snprintf(tbuf, 40u, "Slot [%u]", slot);

    Label *lt = Label(tbuf ? tbuf : "Slot", accent);
    Label *ls = Label("Click to select, then split | or -", ColorRGBA_pack(162u, 192u, 232u, 255u));
    if (lt) {
        Label_setFont(lt, "Helvetica Neue", 18.0f, true);
        Label_setOffset(lt, 14.0f, 14.0f);
        Panel_addLabel(pane, lt);
    }
    if (ls) {
        Label_setFont(ls, "Menlo", 14.0f, false);
        Label_setOffset(ls, 14.0f, 44.0f);
        Panel_addLabel(pane, ls);
    }

    LayoutSlotBind *bind = layGetBind(page, slot);
    laySetBind(bind, page, slot);
    Panel_onPress(pane, onSlotPress, bind);
    laySetSlotPane(page, slot, pane);
    return pane;
}

static fn layApplyPreset(LayoutPage *page, string grammar, const u32 *slots, u32 slotCount)
{
    LayoutPanel *st = layGetStudio(page);
    if (!page || !st || !LayoutPanel_setLayout(st, grammar))
        return;

    u32 maxUsed = 0u;
    for (u32 i = 0u; i < slotCount; i++) {
        if (slots[i] > maxUsed)
            maxUsed = slots[i];
        Panel *pane = layEnsureSlotPane(page, slots[i]);
        if (pane)
            (discard) LayoutPanel_add(st, slots[i], pane);
    }
    if (slotCount > 0u)
        laySetSelected(page, slots[0]);
    laySetNextSlot(page, maxUsed + 1u);
    laySetAnchored(page, false);
    laySyncSelection(page);
}

static fn onPresetTwoCol([[maybe_unused]] Button *b, any ud)
{
    static const u32 s[2] = { 1u, 2u };
    layApplyPreset((LayoutPage*) ud, "0[1|2]", s, 2u);
}

static fn onPresetTwoRow([[maybe_unused]] Button *b, any ud)
{
    static const u32 s[2] = { 1u, 2u };
    layApplyPreset((LayoutPage*) ud, "0[1-2]", s, 2u);
}

static fn onPresetThreeCol([[maybe_unused]] Button *b, any ud)
{
    static const u32 s[3] = { 1u, 2u, 3u };
    layApplyPreset((LayoutPage*) ud, "0[1|2|3]", s, 3u);
}

static fn onPresetQuad([[maybe_unused]] Button *b, any ud)
{
    static const u32 s[4] = { 1u, 2u, 4u, 5u };
    layApplyPreset((LayoutPage*) ud, "0[1-2]|3[4|5]", s, 4u);
}

bool LayoutPage_splitActive(LayoutPage *page, bool vertical)
{
    if (!page)
        return false;

    LayoutPanel *st = layGetStudio(page);
    u32 target = layGetSelected(page);
    u32 grpSlot = layGetNextSlot(page);
    u32 newSlot = grpSlot + 1u;
    LayoutAxis axis = vertical ? LAYOUT_AXIS_VERTICAL : LAYOUT_AXIS_HORIZONTAL;
    if (newSlot >= LAYOUT_PAGE_MAX_SLOTS)
        return false;

    if (!LayoutPanel_splitSlot(st, target, axis, grpSlot, newSlot))
        return false;

    laySetNextSlot(page, newSlot + 1u);
    Panel *pane = layEnsureSlotPane(page, newSlot);
    if (pane)
        (discard) LayoutPanel_add(st, newSlot, pane);
    laySetSelected(page, newSlot);
    laySyncSelection(page);
    return true;
}

static fn onSplitVert([[maybe_unused]] Button *b, any ud)
{
    (discard) LayoutPage_splitActive((LayoutPage*) ud, true);
}

static fn onSplitHoriz([[maybe_unused]] Button *b, any ud)
{
    (discard) LayoutPage_splitActive((LayoutPage*) ud, false);
}

static fn onToggleAnchor([[maybe_unused]] Button *b, any ud)
{
    LayoutPage *page = (LayoutPage*) ud;
    LayoutPanel *st = layGetStudio(page);
    bool next = !layGetAnchored(page);
    if (LayoutPanel_setPanelAnchor(st, 1u, next))
        laySetAnchored(page, next);
    laySyncSelection(page);
}

static Button *makeLayBtn(string text, ButtonClickFn cb, any ud)
{
    Button *b = Button(text, SIZE_AUTO, 34.0f);
    if (!b)
        return nullptr;

    Button_setFont(b, "Helvetica Neue", 16.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
LayoutPage *LayoutPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    LayoutPage *page = (LayoutPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LayoutPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(LayoutPage));
    laySetSelected(page, 1u);

    f32 pageH = height > 900.0f ? height : 900.0f;
    Panel *root = Panel(width, pageH);
    FlexPanel *flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root || !flow) {
        Panel_destroy(root);
        FlexPanel_destroy(flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_layout");
    laySetRoot(page, root);
    laySetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel *hdr = Panel(innerW, 70.0f);
    if (hdr) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label *t = Label("LayoutPanel -- Grammar Split & Tiling Studio",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label *s = Label("Click any pane below, then split it Vertically (|) or Horizontally (-), or drag any divider between slots!",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel *studioCard = Panel(innerW, 500.0f);
    if (studioCard) {
        Panel_setRadius(studioCard, 14.0f);
        Panel_setBackground(studioCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(studioCard, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel *ctrlRow = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (ctrlRow) {
            Panel_setOffset(ctrlRow, 16.0f, 14.0f);
            Panel_setBackground(ctrlRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(ctrlRow, 8.0f);
            FlexPanel_setAlign(ctrlRow, FLEX_CENTER);
            Button *b0 = makeLayBtn("+ Split Vertical (|)", onSplitVert, page);
            Button *b1 = makeLayBtn("+ Split Horizontal (-)", onSplitHoriz, page);
            Button *b2 = makeLayBtn("0[1|2]", onPresetTwoCol, page);
            Button *b3 = makeLayBtn("0[1-2]", onPresetTwoRow, page);
            Button *b4 = makeLayBtn("0[1|2|3]", onPresetThreeCol, page);
            Button *b5 = makeLayBtn("0[1-2]|3[4|5]", onPresetQuad, page);
            Button *b6 = makeLayBtn("Anchor Slot 1", onToggleAnchor, page);
            laySetAnchorBtn(page, b6);
            Button *all[7] = { b0, b1, b2, b3, b4, b5, b6 };
            for (u32 i = 0u; i < 7u; i++) {
                if (all[i])
                    FlexPanel_add(ctrlRow, all[i]);
            }
            Panel_add(studioCard, ctrlRow);
        }

        Label *ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 62.0f);
            Panel_addLabel(studioCard, ro);
            laySetReadout(page, ro);
        }

        LayoutPanel *studio = LayoutPanel(innerW - 36.0f, 396.0f);
        if (studio) {
            Panel_setStickiness(studio, true, true, false, false);
            Panel_setPaddingEdges(studio, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setOffset(studio, 0.0f, 88.0f);
            Panel_setRadius(studio, 10.0f);
            Panel_setBackground(studio, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(studio, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);
            laySetStudio(page, studio);
            Panel_add(studioCard, studio);

            static const u32 initSlots[4] = { 1u, 2u, 4u, 5u };
            layApplyPreset(page, "0[1-2]|3[4|5]", initSlots, 4u);
        }
        FlexPanel_add(flow, studioCard);
    }

    Panel *simpleSec = Panel(innerW, 240.0f);
    if (simpleSec) {
        Panel_setRadius(simpleSec, 14.0f);
        Panel_setBackground(simpleSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(simpleSec, ColorRGBA_pack(52u, 211u, 153u, 200u), 1.0f);

        Label *st = Label("Classic 2-Way Split via LayoutPanel(\"0[1|2]\") with Live Draggable Divider",
                          ColorRGBA_pack(52u, 211u, 153u, 255u));
        if (st) {
            Label_setFont(st, "Menlo", 16.0f, true);
            Label_setOffset(st, 18.0f, 14.0f);
            Panel_addLabel(simpleSec, st);
        }

        LayoutPanel *pair = LayoutPanel(innerW - 36.0f, 174.0f);
        if (pair && LayoutPanel_setLayout(pair, "0[1|2]")) {
            Panel_setStickiness(pair, true, true, false, false);
            Panel_setPaddingEdges(pair, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setOffset(pair, 0.0f, 48.0f);
            Panel_setBackground(pair, ColorRGBA_pack(11u, 15u, 24u, 255u));

            Panel *left = Panel(300.0f, 174.0f);
            Panel *right = Panel(600.0f, 174.0f);
            if (left && right) {
                Panel_setBackground(left, ColorRGBA_pack(24u, 38u, 62u, 255u));
                Panel_setBorder(left, 0x38BDF8FFu, 1.5f);
                Panel_setBackground(right, ColorRGBA_pack(26u, 34u, 56u, 255u));
                Panel_setBorder(right, 0x34D399FFu, 1.5f);

                Label *ll = Label("Left Pane (Slot 1)", ColorRGBA_pack(240u, 246u, 255u, 255u));
                Label *rl = Label("Right Pane (Slot 2) -- drag the glowing divider between us!",
                                  ColorRGBA_pack(240u, 246u, 255u, 255u));
                if (ll) {
                    Label_setFont(ll, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(ll, 18.0f, 70.0f);
                    Panel_addLabel(left, ll);
                }
                if (rl) {
                    Label_setFont(rl, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(rl, 18.0f, 70.0f);
                    Panel_addLabel(right, rl);
                }
                (discard) LayoutPanel_add(pair, 1u, left);
                (discard) LayoutPanel_add(pair, 2u, right);
            }
            Panel_add(simpleSec, pair);
        }
        FlexPanel_add(flow, simpleSec);
    }

    return page;
}

;;DECONSTRUCT
fn LayoutPage_destroy(LayoutPage *page)
{
    if (!page)
        return;

    Panel *root = layGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);

    MemoryArena_free(Darling_arena(), page);
}

Panel *LayoutPage_panel(const LayoutPage *page)
{
    return layGetRoot(page);
}

LayoutPanel *LayoutPage_studio(const LayoutPage *page)
{
    return layGetStudio(page);
}
