#include "vex.h"
#include "pages/layout/layout_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: LayoutPage (SplitPanel Studio)
 * ============================================================================
 * Interactive SplitPanel Studio demonstrating composable SPLIT_ROW and
 * SPLIT_COLUMN nesting, 3-pane divider ratios, per-pane anchoring,
 * non-resizable rigid pane sliding, and zero-gap divider drags.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LayoutPage (test/pages/layout/layout_page.c)
 * ============================================================================
 * Scrollable column hosting SplitPanel controls and a live nested SplitPanel  studio canvas.
 *
 * --CONSTRUCTORS-------------------------
 * public   LayoutPage_3(...)         builds the SplitPanel Studio
 *
 * --FUNCTIONS----------------------------
 * public   LayoutPage_destroy(...)   frees page wrapper and unmounted root
 * public   LayoutPage_panel(...)     returns root Panel  public   LayoutPage_studio(...)    returns interactive SplitPanel  public   LayoutPage_splitActive    appends a pane to the active SplitPanel  ============================================================================
 */

;;GETTER
static Panel layGetRoot(const LayoutPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn laySetRoot(LayoutPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}

;;SETTER
static fn laySetFlow(LayoutPage *p, FlexPanel f)
{
    if (p)
        (*p).flow = f;
}

;;GETTER
static SplitPanel layGetStudio(const LayoutPage *p)
{
    if (!p)
        return SplitPanel_zero();

    return (*p).studio;
}

;;SETTER
static fn laySetStudio(LayoutPage *p, SplitPanel sp)
{
    if (p)
        (*p).studio = sp;
}

;;SETTER
static fn laySetNested(LayoutPage *p, SplitPanel sp)
{
    if (p)
        (*p).nested = sp;
}

;;GETTER
static Label layGetReadout(const LayoutPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn laySetReadout(LayoutPage *p, Label l)
{
    if (p)
        (*p).readout = l;
}

;;GETTER
static Button layGetAnchorBtn(const LayoutPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).anchorBtn;
}

;;SETTER
static fn laySetAnchorBtn(LayoutPage *p, Button b)
{
    if (p)
        (*p).anchorBtn = b;
}

;;GETTER
static Button layGetResizeBtn(const LayoutPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).resizeBtn;
}

;;SETTER
static fn laySetResizeBtn(LayoutPage *p, Button b)
{
    if (p)
        (*p).resizeBtn = b;
}

;;GETTER
static Button layGetOrientBtn(const LayoutPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).orientBtn;
}

;;SETTER
static fn laySetOrientBtn(LayoutPage *p, Button b)
{
    if (p)
        (*p).orientBtn = b;
}

;;GETTER
static bool layGetLeftAnchored(const LayoutPage *p)
{
    if (!p)
        return false;

    return (*p).leftAnchored;
}

;;SETTER
static fn laySetLeftAnchored(LayoutPage *p, bool v)
{
    if (p)
        (*p).leftAnchored = v;
}

;;GETTER
static bool layGetMidResizable(const LayoutPage *p)
{
    if (!p)
        return true;

    return (*p).midResizable;
}

;;SETTER
static fn laySetMidResizable(LayoutPage *p, bool v)
{
    if (p)
        (*p).midResizable = v;
}

;;GETTER
static utf8 *layGetBuf(LayoutPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn laySyncReadout(LayoutPage *page)
{
    if (!page)
        return;

    SplitPanel st = layGetStudio(page);
    Label ro = layGetReadout(page);
    utf8 *buf = layGetBuf(page);
    if (!st.pointer || !ro.pointer || !buf)
        return;

    string ori = SplitPanel_orientation(st) == SPLIT_ROW ? "SPLIT_ROW" : "SPLIT_COLUMN";
    snprintf(buf, 200u,
             "%s | panes=%u | dividers=%u | pane0_anchor=%s | pane1_resizable=%s",
             ori, SplitPanel_paneCount(st), SplitPanel_dividerCount(st),
             layGetLeftAnchored(page) ? "ON" : "OFF",
             layGetMidResizable(page) ? "ON" : "OFF");
    Label_setText(ro, (string) buf);
}

static Panel layMakePane(string title, string sub, u32 borderRGBA, u32 fillRGBA, f32 w, f32 h)
{
    Panel p = Panel(w, h);
    if (!p.pointer)
        return Panel_zero();

    Panel_setRadius(p, 5.0f);
    Panel_setBackground(p, fillRGBA);
    Panel_setBorder(p, borderRGBA, 1.5f);
    Label t = Label(title, ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label s = Label(sub, ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (t.pointer) {
        Label_setFont(t, "Helvetica Neue", 16.0f, true);
        Label_setOffset(t, 14.0f, 14.0f);
        Panel_addLabel(p, t);
    }
    if (s.pointer) {
        Label_setFont(s, "Menlo", 12.0f, false);
        Label_setOffset(s, 14.0f, 38.0f);
        Panel_addLabel(p, s);
    }
    return p;
}

static fn onToggleAnchor([[maybe_unused]] Button btn, any ud)
{
    LayoutPage *page = (LayoutPage*) ud;
    if (!page)
        return;

    bool next = !layGetLeftAnchored(page);
    laySetLeftAnchored(page, next);
    (discard) SplitPanel_setAnchor(layGetStudio(page), 0u, next);
    Button_setActive(layGetAnchorBtn(page), next);
    laySyncReadout(page);
}

static fn onToggleResizable([[maybe_unused]] Button btn, any ud)
{
    LayoutPage *page = (LayoutPage*) ud;
    if (!page)
        return;

    bool next = !layGetMidResizable(page);
    laySetMidResizable(page, next);
    (discard) SplitPanel_setResizable(layGetStudio(page), 1u, next);
    Button_setActive(layGetResizeBtn(page), !next);
    laySyncReadout(page);
}

static fn onToggleOrientation([[maybe_unused]] Button btn, any ud)
{
    LayoutPage *page = (LayoutPage*) ud;
    if (!page)
        return;

    SplitPanel st = layGetStudio(page);
    SplitOrientation next = SplitPanel_orientation(st) == SPLIT_ROW ? SPLIT_COLUMN : SPLIT_ROW;
    SplitPanel_setOrientation(st, next);
    Button_setText(layGetOrientBtn(page), next == SPLIT_ROW ? "Mode: ROW" : "Mode: COLUMN");
    laySyncReadout(page);
}

static fn onEqualRatios([[maybe_unused]] Button btn, any ud)
{
    LayoutPage *page = (LayoutPage*) ud;
    if (!page)
        return;

    SplitPanel st = layGetStudio(page);
    f32 ratios[2] = { 0.333f, 0.666f };
    if (!SplitPanel_setDividerRatios(st, ratios, 2u))
        (discard) SplitPanel_setDividerRatio(st, 0u, 0.5f);

    laySyncReadout(page);
}

static fn onAddPane([[maybe_unused]] Button btn, any ud)
{
    (discard) LayoutPage_splitActive((LayoutPage*) ud, true);
}

bool LayoutPage_splitActive(LayoutPage *page, [[maybe_unused]] bool vertical)
{
    if (!page)
        return false;

    SplitPanel st = layGetStudio(page);
    if (!st.pointer || SplitPanel_paneCount(st) >= 8u)
        return false;

    Panel extra = layMakePane("Added Pane", "Flexible 1/N share",
                               0xF472B6FFu, ColorRGBA_pack(34u, 22u, 44u, 255u), 160.0f, 160.0f);
    if (!extra.pointer)
        return false;

    if (!SplitPanel_add(st, extra)) {
        Panel_destroy(&extra);
        return false;
    }
    laySyncReadout(page);
    return true;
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
    laySetLeftAnchored(page, true);
    laySetMidResizable(page, true);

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
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_layout");
    laySetRoot(page, root);
    laySetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;
    Panel hdr = Panel(innerW, 66.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("SplitPanel -- Composable Nested Splits & Zero-Gap Dividers",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("SPLIT_ROW & SPLIT_COLUMN nesting, per-pane anchors, rigid non-resizable sliding, and 0..1 divider ratios",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 26.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 36.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel bar = Panel(innerW, 84.0f);
    if (bar.pointer) {
        Panel_setRadius(bar, 6.0f);
        Panel_setBackground(bar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(bar, ColorRGBA_pack(56u, 74u, 110u, 255u), 1.5f);

        FlexPanel btnRow = FlexPanel(FLEX_ROW, innerW - 24.0f, 38.0f);
        if (btnRow.pointer) {
            Panel_setLocation(btnRow, 12.0f, 10.0f);
            Panel_setBackground(btnRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(btnRow, 8.0f);
            FlexPanel_setPadding(btnRow, 0.0f, 0.0f);

            Button bOri = Button("Mode: ROW", SIZE_AUTO, 32.0f);
            Button bAnc = Button("Anchor Pane 0", SIZE_AUTO, 32.0f);
            Button bRes = Button("Lock Pane 1 Size", SIZE_AUTO, 32.0f);
            Button bEq = Button("Equal Ratios", SIZE_AUTO, 32.0f);
            Button bAdd = Button("+ Add Pane", SIZE_AUTO, 32.0f);
            if (bOri.pointer) {
                Button_setFont(bOri, "Menlo", 12.0f, true);
                Button_onClick(bOri, onToggleOrientation, page);
                laySetOrientBtn(page, bOri);
                FlexPanel_add(btnRow, bOri);
            }
            if (bAnc.pointer) {
                Button_setFont(bAnc, "Menlo", 12.0f, true);
                Button_setActive(bAnc, true);
                Button_onClick(bAnc, onToggleAnchor, page);
                laySetAnchorBtn(page, bAnc);
                FlexPanel_add(btnRow, bAnc);
            }
            if (bRes.pointer) {
                Button_setFont(bRes, "Menlo", 12.0f, true);
                Button_onClick(bRes, onToggleResizable, page);
                laySetResizeBtn(page, bRes);
                FlexPanel_add(btnRow, bRes);
            }
            if (bEq.pointer) {
                Button_setFont(bEq, "Menlo", 12.0f, true);
                Button_onClick(bEq, onEqualRatios, page);
                FlexPanel_add(btnRow, bEq);
            }
            if (bAdd.pointer) {
                Button_setFont(bAdd, "Menlo", 12.0f, true);
                Button_onClick(bAdd, onAddPane, page);
                FlexPanel_add(btnRow, bAdd);
            }
            Panel_add(bar, btnRow);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 13.0f, false);
            Label_setOffset(ro, 14.0f, 54.0f);
            Panel_addLabel(bar, ro);
            laySetReadout(page, ro);
        }
        FlexPanel_add(flow, bar);
    }

    SplitPanel studio = SplitPanel(SPLIT_ROW, innerW, 500.0f);
    if (!studio.pointer) {
        LayoutPage_destroy(page);
        return nullptr;
    }
    Panel_setRadius(studio, 6.0f);
    Panel_setBackground(studio, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setBorder(studio, ColorRGBA_pack(56u, 189u, 248u, 200u), 1.5f);
    SplitPanel_setPadding(studio, 12.0f, 12.0f);
    SplitPanel_setGap(studio, 8.0f);
    laySetStudio(page, studio);

    Panel p0 = layMakePane("Pane 0 (Anchored)", "Fixed 200px width",
                            0x60A5FAFFu, ColorRGBA_pack(22u, 34u, 58u, 255u), 200.0f, 476.0f);
    Panel p1 = layMakePane("Pane 1 (Middle)", "Lock to test rigid slide",
                            0x34D399FFu, ColorRGBA_pack(18u, 42u, 44u, 255u), 280.0f, 476.0f);
    SplitPanel nested = SplitPanel(SPLIT_COLUMN, 320.0f, 476.0f);
    if (!p0.pointer || !p1.pointer || !nested.pointer) {
        Panel_destroy(&p0);
        Panel_destroy(&p1);
        SplitPanel_destroy(&nested);
        LayoutPage_destroy(page);
        return nullptr;
    }
    Panel_setBackground(nested, ColorRGBA_pack(0u, 0u, 0u, 0u));
    SplitPanel_setGap(nested, 8.0f);
    laySetNested(page, nested);

    Panel nTop = layMakePane("Nested Top (SPLIT_COLUMN)", "Drag bar vertically",
                              0xFBBF24FFu, ColorRGBA_pack(44u, 36u, 22u, 255u), 320.0f, 230.0f);
    Panel nBot = layMakePane("Nested Bottom", "Zero string grammar",
                              0xA78BFAFFu, ColorRGBA_pack(34u, 26u, 54u, 255u), 320.0f, 230.0f);
    if (nTop.pointer)
        (discard) SplitPanel_add(nested, nTop);
    if (nBot.pointer)
        (discard) SplitPanel_add(nested, nBot);

    (discard) SplitPanel_add(studio, p0);
    (discard) SplitPanel_add(studio, p1);
    (discard) SplitPanel_add(studio, nested);
    (discard) SplitPanel_setAnchor(studio, 0u, true);
    (discard) SplitPanel_setFixedSize(studio, 0u, 200.0f);
    FlexPanel_add(flow, studio);

    laySyncReadout(page);
    return page;
}

;;DECONSTRUCT
fn LayoutPage_destroy(LayoutPage *page)
{
    if (!page)
        return;

    Panel root = layGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel LayoutPage_panel(const LayoutPage *page)
{
    return layGetRoot(page);
}

SplitPanel LayoutPage_studio(const LayoutPage *page)
{
    return layGetStudio(page);
}
