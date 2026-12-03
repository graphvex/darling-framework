#include "vex.h"
#include "pages/scroll/scroll_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ScrollPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing ScrollPanel across all modes:
 * recursive nested scrolling (inner ScrollPanel inside outer ScrollPanel with
 * edge-latch handoff), vertical DEADSTOP, horizontal INERTIA strip, 2D
 * pannable STRETCH canvas, pixel-snapped BLIT, and custom thick neon thumbs.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScrollPage (test/pages/scroll/scroll_page.c)
 * ============================================================================
 * Scrollable column hosting the Recursive Nested ScrollPanel exhibit and a
 * multi-mode ScrollPanel gallery.
 *
 * --CONSTRUCTORS-------------------------
 * public   ScrollPage_3(...)         builds the ScrollPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ScrollPage_destroy(...)   frees page wrapper and unmounted root
 * public   ScrollPage_panel(...)     returns root Panel  public   ScrollPage_outerScroll    returns outer recursive ScrollPanel  public   ScrollPage_innerScroll    returns inner nested ScrollPanel  ============================================================================
 */

;;GETTER
static Panel scrGetRoot(const ScrollPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn scrSetRoot(ScrollPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn scrSetFlow(ScrollPage *p, FlexPanel f)
{
    if (p)
        (*p).flow = f;
}
;;GETTER
static ScrollPanel scrGetOuter(const ScrollPage *p)
{
    return p ? (*p).outerSp : ScrollPanel_zero();
}
;;SETTER
static fn scrSetOuter(ScrollPage *p, ScrollPanel s)
{
    if (p)
        (*p).outerSp = s;
}
;;GETTER
static ScrollPanel scrGetInner(const ScrollPage *p)
{
    return p ? (*p).innerSp : ScrollPanel_zero();
}
;;SETTER
static fn scrSetInner(ScrollPage *p, ScrollPanel s)
{
    if (p)
        (*p).innerSp = s;
}
;;GETTER
static ScrollPanel scrGetSticky(const ScrollPage *p)
{
    if (!p)
        return ScrollPanel_zero();

    return (*p).stickySp;
}
;;SETTER
static fn scrSetSticky(ScrollPage *p, ScrollPanel s)
{
    if (!p)
        return;

    (*p).stickySp = s;
}
;;GETTER
static Panel scrGetPinnedHeader(const ScrollPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).pinnedHeader;
}
;;SETTER
static fn scrSetPinnedHeader(ScrollPage *p, Panel hdr)
{
    if (!p)
        return;

    (*p).pinnedHeader = hdr;
}
;;GETTER
static Panel scrGetPinnedFab(const ScrollPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).pinnedFab;
}
;;SETTER
static fn scrSetPinnedFab(ScrollPage *p, Panel fab)
{
    if (!p)
        return;

    (*p).pinnedFab = fab;
}
;;GETTER
static Panel scrGetFirstStickyRow(const ScrollPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).firstStickyRow;
}
;;SETTER
static fn scrSetFirstStickyRow(ScrollPage *p, Panel row)
{
    if (!p)
        return;

    (*p).firstStickyRow = row;
}
;;GETTER
static Label scrGetReadout(const ScrollPage *p)
{
    return p ? (*p).chainReadout : Label_zero();
}
;;SETTER
static fn scrSetReadout(ScrollPage *p, Label l)
{
    if (p)
        (*p).chainReadout = l;
}
;;GETTER
static utf8 *scrGetBuf(ScrollPage *p)
{
    return p ? (*p).readoutBuf : nullptr;
}

static fn onRecursiveLayout([[maybe_unused]] Panel p, [[maybe_unused]] Rect r, any ud)
{
    ScrollPage *page = (ScrollPage*) ud;
    if (!page)
        return;

    Label ro = scrGetReadout(page);
    utf8 *buf = scrGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 160u,
                 "Outer Scroll Y=%.1f | Inner Scroll Y=%.1f (mid-gesture edge hits stay latched; fresh scroll at edge bubbles)",
                 (d64) ScrollPanel_getOffsetY(scrGetOuter(page)),
                 (d64) ScrollPanel_getOffsetY(scrGetInner(page)));
        Label_setText(ro, buf);
    }
}

;;CONSTRUCTOR
ScrollPage *ScrollPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ScrollPage *page = (ScrollPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ScrollPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ScrollPage));

    f32 pageH = height > 1580.0f ? height : 1580.0f;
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
    Panel_setTag(root, "page_scroll");
    scrSetRoot(page, root);
    scrSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("ScrollPanel -- Recursive Edge-Latch Chaining & Keystones",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Scroll inside the inner pane to its bottom: momentum stays latched; pause & scroll again at the edge to bubble to outer!",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel recSec = Panel(innerW, 430.0f);
    if (recSec.pointer) {
        Panel_setRadius(recSec, 6.0f);
        Panel_setBackground(recSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(recSec, ColorRGBA_pack(96u, 165u, 250u, 255u), 1.5f);

        Label rt = Label("1. Recursive Nested ScrollPanel (ScrollPanel inside ScrollPanel)",
                          ColorRGBA_pack(96u, 165u, 250u, 255u));
        Label ro = Label("Outer Scroll Y=0.0 | Inner Scroll Y=0.0", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (rt.pointer) {
            Label_setFont(rt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(rt, 18.0f, 14.0f);
            Panel_addLabel(recSec, rt);
        }
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 40.0f);
            Panel_addLabel(recSec, ro);
            scrSetReadout(page, ro);
        }

        ScrollPanel outerSp = ScrollPanel(innerW - 36.0f, 344.0f);
        if (outerSp.pointer) {
            Panel_setStickiness(outerSp, true, true, false, false);
            Panel_setPaddingEdges(outerSp, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(outerSp, 0.0f, 68.0f);
            Panel_setRadius(outerSp, 6.0f);
            Panel_setBackground(outerSp, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(outerSp, ColorRGBA_pack(56u, 189u, 248u, 220u), 1.5f);
            ScrollPanel_setFitWidth(outerSp, true);
            ScrollPanel_setThumbColor(outerSp, ColorRGBA_pack(56u, 189u, 248u, 210u));
            Panel_setOnLayout(ScrollPanel_panel(outerSp), onRecursiveLayout, page);
            scrSetOuter(page, outerSp);

            FlexPanel outerDoc = FlexPanel(FLEX_COLUMN, innerW - 56.0f, 3200.0f);
            if (outerDoc.pointer) {
                Panel_setBackground(outerDoc, ColorRGBA_pack(14u, 20u, 32u, 255u));
                FlexPanel_setPadding(outerDoc, 18.0f, 16.0f);
                FlexPanel_setGap(outerDoc, 14.0f);
                FlexPanel_setAlign(outerDoc, FLEX_STRETCH);

                for (u32 i = 0u; i < 2u; i++) {
                    Panel banner = Panel(innerW - 92.0f, 64.0f);
                    if (!banner.pointer)
                        continue;
                    Panel_setRadius(banner, 5.0f);
                    Panel_setBackground(banner, ColorRGBA_pack(24u, 36u, 58u, 255u));
                    Panel_setBorder(banner, ColorRGBA_pack(56u, 189u, 248u, 150u), 1.0f);
                    Label bl = Label(i == 0u ? "Outer Feed Header -- scroll down to reach the nested Inner ScrollPanel"
                                              : "Outer Feed Block B -- nested Inner ScrollPanel is right below",
                                      ColorRGBA_pack(226u, 238u, 255u, 255u));
                    if (bl.pointer) {
                        Label_setFont(bl, "Helvetica Neue", 16.0f, i == 0u);
                        Label_setOffset(bl, 16.0f, 20.0f);
                        Panel_addLabel(banner, bl);
                    }
                    FlexPanel_add(outerDoc, banner);
                }

                ScrollPanel innerSp = ScrollPanel(innerW - 92.0f, 246.0f);
                if (innerSp.pointer) {
                    Panel_setRadius(innerSp, 6.0f);
                    Panel_setBackground(innerSp, ColorRGBA_pack(16u, 22u, 38u, 255u));
                    Panel_setBorder(innerSp, ColorRGBA_pack(244u, 114u, 182u, 255u), 2.0f);
                    ScrollPanel_setFitWidth(innerSp, true);
                    ScrollPanel_setThumbThickness(innerSp, 10.0f);
                    ScrollPanel_setThumbRadius(innerSp, 5.0f);
                    ScrollPanel_setThumbColor(innerSp, ColorRGBA_pack(244u, 114u, 182u, 230u));
                    scrSetInner(page, innerSp);

                    FlexPanel innerDoc = FlexPanel(FLEX_COLUMN, innerW - 112.0f, 2120.0f);
                    if (innerDoc.pointer) {
                        Panel_setBackground(innerDoc, ColorRGBA_pack(20u, 26u, 44u, 255u));
                        FlexPanel_setPadding(innerDoc, 14.0f, 12.0f);
                        FlexPanel_setGap(innerDoc, 10.0f);
                        FlexPanel_setAlign(innerDoc, FLEX_STRETCH);
                        for (u32 r = 0u; r < 32u; r++) {
                            Panel row = Panel(innerW - 140.0f, 54.0f);
                            if (!row.pointer)
                                continue;
                            Panel_setRadius(row, 8.0f);
                            Panel_setBackground(row, r == 0u || r == 31u
                                ? ColorRGBA_pack(58u, 28u, 58u, 255u)
                                : ColorRGBA_pack(30u, 38u, 62u, 255u));
                            Panel_setBorder(row, ColorRGBA_pack(244u, 114u, 182u, 140u), 1.0f);
                            string rtxt = r == 0u
                                ? "Inner Feed Row 1 -- NESTED ScrollPanel (edge-latch active)"
                                : (r == 31u
                                    ? "Inner Feed Row 32 -- BOTTOM EDGE OF INNER SCROLLPANEL"
                                    : "Inner Feed Row -- keeps outer ScrollPanel locked until fresh edge scroll");
                            Label rl = Label(rtxt, ColorRGBA_pack(244u, 240u, 255u, 255u));
                            if (rl.pointer) {
                                Label_setFont(rl, "Helvetica Neue", 15.0f, r == 0u || r == 31u);
                                Label_setOffset(rl, 14.0f, 17.0f);
                                Panel_addLabel(row, rl);
                            }
                            FlexPanel_add(innerDoc, row);
                        }
                        ScrollPanel_setContent(innerSp, innerDoc);
                    }
                    FlexPanel_add(outerDoc, innerSp);
                }

                for (u32 i = 0u; i < 36u; i++) {
                    Panel tail = Panel(innerW - 92.0f, 74.0f);
                    if (!tail.pointer)
                        continue;
                    Panel_setRadius(tail, 5.0f);
                    Panel_setBackground(tail, ColorRGBA_pack(22u, 34u, 54u, 255u));
                    Panel_setBorder(tail, ColorRGBA_pack(52u, 211u, 153u, 150u), 1.0f);
                    Label tl = Label(i == 35u ? "Outer Feed Footer -- reached via fresh edge handoff!"
                                               : "Outer Document Continuation Feed Item",
                                      ColorRGBA_pack(214u, 232u, 252u, 255u));
                    if (tl.pointer) {
                        Label_setFont(tl, "Helvetica Neue", 16.0f, i == 35u);
                        Label_setOffset(tl, 16.0f, 26.0f);
                        Panel_addLabel(tail, tl);
                    }
                    FlexPanel_add(outerDoc, tail);
                }
                ScrollPanel_setContent(outerSp, outerDoc);
            }
            Panel_add(recSec, outerSp);
        }
        FlexPanel_add(flow, recSec);
    }

    GridPanel grid = GridPanel(2u, innerW, 560.0f);
    if (grid.pointer) {
        Panel_setBackground(grid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid, 16.0f, 16.0f);

        Panel hCard = Panel(460.0f, 266.0f);
        if (hCard.pointer) {
            Panel_setRadius(hCard, 6.0f);
            Panel_setBackground(hCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(hCard, 0x34D399FFu, 1.5f);
            Label hl = Label("2. Horizontal Strip (INERTIA Keystone)", 0x34D399FFu);
            if (hl.pointer) {
                Label_setFont(hl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(hl, 16.0f, 14.0f);
                Panel_addLabel(hCard, hl);
            }
            ScrollPanel hsp = ScrollPanel(428.0f, 200.0f);
            if (hsp.pointer) {
                Panel_setStickiness(hsp, true, true, false, false);
                Panel_setPaddingEdges(hsp, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(hsp, 0.0f, 48.0f);
                Panel_setRadius(hsp, 5.0f);
                Panel_setBackground(hsp, ColorRGBA_pack(11u, 15u, 24u, 255u));
                ScrollPanel_setKeystone(hsp, SCROLL_KEYSTONE_INERTIA);
                ScrollPanel_setThumbColor(hsp, 0x34D399D0u);
                FlexPanel hRow = FlexPanel(FLEX_ROW, 3500.0f, 186.0f);
                if (hRow.pointer) {
                    Panel_setBackground(hRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
                    FlexPanel_setPadding(hRow, 12.0f, 14.0f);
                    FlexPanel_setGap(hRow, 12.0f);
                    for (u32 i = 0u; i < 24u; i++) {
                        Panel tile = Panel(132.0f, 144.0f);
                        if (!tile.pointer)
                            continue;
                        Panel_setRadius(tile, 6.0f);
                        Panel_setBackground(tile, ColorRGBA_pack(28u, 44u, 70u, 255u));
                        Panel_setBorder(tile, 0x34D399FFu, 1.5f);
                        Label tl = Label("Tile", ColorRGBA_pack(240u, 246u, 255u, 255u));
                        if (tl.pointer) {
                            Label_setFont(tl, "Helvetica Neue", 16.0f, true);
                            Label_setOffset(tl, 46.0f, 58.0f);
                            Panel_addLabel(tile, tl);
                        }
                        FlexPanel_add(hRow, tile);
                    }
                    ScrollPanel_setContent(hsp, hRow);
                }
                Panel_add(hCard, hsp);
            }
            GridPanel_add(grid, hCard);
        }

        Panel panCard = Panel(460.0f, 266.0f);
        if (panCard.pointer) {
            Panel_setRadius(panCard, 6.0f);
            Panel_setBackground(panCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(panCard, 0xFBBF24FFu, 1.5f);
            Label pl = Label("3. 2D Pannable Canvas (STRETCH Elastic Bounce)", 0xFBBF24FFu);
            if (pl.pointer) {
                Label_setFont(pl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(pl, 16.0f, 14.0f);
                Panel_addLabel(panCard, pl);
            }
            ScrollPanel psp = ScrollPanel(428.0f, 200.0f);
            if (psp.pointer) {
                Panel_setStickiness(psp, true, true, false, false);
                Panel_setPaddingEdges(psp, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(psp, 0.0f, 48.0f);
                Panel_setRadius(psp, 5.0f);
                Panel_setBackground(psp, ColorRGBA_pack(11u, 15u, 24u, 255u));
                ScrollPanel_setKeystone(psp, SCROLL_KEYSTONE_STRETCH);
                ScrollPanel_setThumbThickness(psp, 12.0f);
                ScrollPanel_setThumbRadius(psp, 6.0f);
                ScrollPanel_setThumbColor(psp, 0xFBBF24D8u);
                Panel canvas = Panel(2200.0f, 1500.0f);
                if (canvas.pointer) {
                    Panel_setBackground(canvas, ColorRGBA_pack(18u, 26u, 44u, 255u));
                    for (u32 gy = 0u; gy < 4u; gy++) {
                        for (u32 gx = 0u; gx < 5u; gx++) {
                            Panel marker = Panel(380.0f, 280.0f);
                            if (marker.pointer) {
                                Panel_setLocation(marker, 24.0f + (f32) gx * 420.0f, 24.0f + (f32) gy * 350.0f);
                                Panel_setBackground(marker, ColorRGBA_pack(24u, 34u, 56u, 255u));
                                Panel_setBorder(marker, ColorRGBA_pack(251u, 191u, 36u, 110u), 1.0f);
                                Panel_setRadius(marker, 5.0f);
                                Panel_add(canvas, marker);
                            }
                        }
                    }
                    GraphicsImage sun = DemoTheme_sunflower(theme);
                    if (GraphicsImage_isValid(&sun)) {
                        Panel_addImageFitted(canvas, sun, 44.0f, 44.0f, 340.0f, 240.0f,
                                             IMAGE_FIT_COVER, 1.0f, true);
                    }
                    GraphicsImage fox = DemoTheme_foxForest(theme);
                    if (GraphicsImage_isValid(&fox)) {
                        Panel_addImageFitted(canvas, fox, 1300.0f, 760.0f, 420.0f, 280.0f,
                                             IMAGE_FIT_COVER, 1.0f, true);
                    }
                    ScrollPanel_setContent(psp, canvas);
                }
                Panel_add(panCard, psp);
            }
            GridPanel_add(grid, panCard);
        }

        Panel blitCard = Panel(460.0f, 266.0f);
        if (blitCard.pointer) {
            Panel_setRadius(blitCard, 6.0f);
            Panel_setBackground(blitCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(blitCard, 0xA78BFAFFu, 1.5f);
            Label bl = Label("4. Pixel-Snapped BLIT Mode (Zero Subpixel Blur)", 0xA78BFAFFu);
            if (bl.pointer) {
                Label_setFont(bl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(bl, 16.0f, 14.0f);
                Panel_addLabel(blitCard, bl);
            }
            ScrollPanel bsp = ScrollPanel(428.0f, 200.0f);
            if (bsp.pointer) {
                Panel_setStickiness(bsp, true, true, false, false);
                Panel_setPaddingEdges(bsp, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(bsp, 0.0f, 48.0f);
                Panel_setRadius(bsp, 5.0f);
                Panel_setBackground(bsp, ColorRGBA_pack(11u, 15u, 24u, 255u));
                ScrollPanel_setKeystone(bsp, SCROLL_KEYSTONE_BLIT);
                ScrollPanel_setFitWidth(bsp, true);
                FlexPanel bList = FlexPanel(FLEX_COLUMN, 410.0f, 2280.0f);
                if (bList.pointer) {
                    Panel_setBackground(bList, ColorRGBA_pack(0u, 0u, 0u, 0u));
                    FlexPanel_setPadding(bList, 10.0f, 10.0f);
                    FlexPanel_setGap(bList, 8.0f);
                    FlexPanel_setAlign(bList, FLEX_STRETCH);
                    for (u32 i = 0u; i < 45u; i++) {
                        Panel r = Panel(380.0f, 42.0f);
                        if (!r.pointer)
                            continue;
                        Panel_setRadius(r, 6.0f);
                        Panel_setBackground(r, ColorRGBA_pack(28u, 36u, 60u, 255u));
                        Label rl = Label("Integer-snapped monospace log row [BLIT]",
                                          ColorRGBA_pack(220u, 232u, 255u, 255u));
                        if (rl.pointer) {
                            Label_setFont(rl, "Menlo", 15.0f, false);
                            Label_setOffset(rl, 12.0f, 13.0f);
                            Panel_addLabel(r, rl);
                        }
                        FlexPanel_add(bList, r);
                    }
                    ScrollPanel_setContent(bsp, bList);
                }
                Panel_add(blitCard, bsp);
            }
            GridPanel_add(grid, blitCard);
        }

        Panel thumbCard = Panel(460.0f, 266.0f);
        if (thumbCard.pointer) {
            Panel_setRadius(thumbCard, 6.0f);
            Panel_setBackground(thumbCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(thumbCard, 0xF472B6FFu, 1.5f);
            Label tl = Label("5. Custom Neon Pill Thumbs (14px thick, drag thumb)", 0xF472B6FFu);
            if (tl.pointer) {
                Label_setFont(tl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(tl, 16.0f, 14.0f);
                Panel_addLabel(thumbCard, tl);
            }
            ScrollPanel tsp = ScrollPanel(428.0f, 200.0f);
            if (tsp.pointer) {
                Panel_setStickiness(tsp, true, true, false, false);
                Panel_setPaddingEdges(tsp, 0.0f, 16.0f, 0.0f, 16.0f);
                Panel_setLocation(tsp, 0.0f, 48.0f);
                Panel_setRadius(tsp, 5.0f);
                Panel_setBackground(tsp, ColorRGBA_pack(11u, 15u, 24u, 255u));
                ScrollPanel_setThumbThickness(tsp, 14.0f);
                ScrollPanel_setThumbRadius(tsp, 7.0f);
                ScrollPanel_setThumbColor(tsp, ColorRGBA_pack(244u, 114u, 182u, 240u));
                ScrollPanel_setFitWidth(tsp, true);
                FlexPanel tList = FlexPanel(FLEX_COLUMN, 410.0f, 2540.0f);
                if (tList.pointer) {
                    Panel_setBackground(tList, ColorRGBA_pack(0u, 0u, 0u, 0u));
                    FlexPanel_setPadding(tList, 10.0f, 10.0f);
                    FlexPanel_setGap(tList, 8.0f);
                    FlexPanel_setAlign(tList, FLEX_STRETCH);
                    for (u32 i = 0u; i < 45u; i++) {
                        Panel r = Panel(380.0f, 48.0f);
                        if (!r.pointer)
                            continue;
                        Panel_setRadius(r, 8.0f);
                        Panel_setBackground(r, ColorRGBA_pack(38u, 28u, 56u, 255u));
                        Label rl = Label("Grab the pink pill scrollbar thumb on the right!",
                                          ColorRGBA_pack(252u, 231u, 243u, 255u));
                        if (rl.pointer) {
                            Label_setFont(rl, "Helvetica Neue", 16.0f, false);
                            Label_setOffset(rl, 12.0f, 15.0f);
                            Panel_addLabel(r, rl);
                        }
                        FlexPanel_add(tList, r);
                    }
                    ScrollPanel_setContent(tsp, tList);
                }
                Panel_add(thumbCard, tsp);
            }
            GridPanel_add(grid, thumbCard);
        }

        FlexPanel_add(flow, grid);
    }

    Panel stickySec = Panel(innerW, 386.0f);
    if (stickySec.pointer) {
        Panel_setRadius(stickySec, 6.0f);
        Panel_setBackground(stickySec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(stickySec, ColorRGBA_pack(56u, 189u, 248u, 230u), 1.5f);

        Label stTitle = Label("6. Non-Scrolling Sticky Children (Panel_setOverridePlacement) + Rubber-Band Overscroll",
                               ColorRGBA_pack(56u, 189u, 248u, 255u));
        Label stSub = Label("Pinned header and bottom-right badge use Panel_setOverridePlacement(child, true) so they stay fixed on the base ScrollPanel viewport while rows scroll.",
                             ColorRGBA_pack(148u, 163u, 184u, 255u));
        if (stTitle.pointer) {
            Label_setFont(stTitle, "Helvetica Neue", 17.0f, true);
            Label_setOffset(stTitle, 18.0f, 14.0f);
            Panel_addLabel(stickySec, stTitle);
        }
        if (stSub.pointer) {
            Label_setFont(stSub, "Helvetica Neue", 14.0f, false);
            Label_setOffset(stSub, 18.0f, 40.0f);
            Panel_addLabel(stickySec, stSub);
        }

        ScrollPanel ssp = ScrollPanel(innerW - 36.0f, 300.0f);
        if (ssp.pointer) {
            Panel_setStickiness(ssp, true, true, false, false);
            Panel_setPaddingEdges(ssp, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(ssp, 0.0f, 68.0f);
            Panel_setRadius(ssp, 6.0f);
            Panel_setBackground(ssp, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(ssp, ColorRGBA_pack(56u, 189u, 248u, 190u), 1.5f);
            ScrollPanel_setKeystone(ssp, SCROLL_KEYSTONE_STRETCH);
            ScrollPanel_setFitWidth(ssp, true);
            ScrollPanel_setThumbColor(ssp, ColorRGBA_pack(56u, 189u, 248u, 220u));
            scrSetSticky(page, ssp);

            FlexPanel sDoc = FlexPanel(FLEX_COLUMN, innerW - 56.0f, 1740.0f);
            if (sDoc.pointer) {
                Panel_setBackground(sDoc, ColorRGBA_pack(14u, 20u, 32u, 255u));
                FlexPanel_setPadding(sDoc, 16.0f, 12.0f);
                FlexPanel_setGap(sDoc, 10.0f);
                FlexPanel_setAlign(sDoc, FLEX_STRETCH);

                Panel topSpacer = Panel(innerW - 88.0f, 42.0f);
                if (topSpacer.pointer) {
                    Panel_setBackground(topSpacer, ColorRGBA_pack(0u, 0u, 0u, 0u));
                    FlexPanel_add(sDoc, topSpacer);
                }

                for (u32 i = 0u; i < 28u; i++) {
                    Panel row = Panel(innerW - 88.0f, 48.0f);
                    if (!row.pointer)
                        continue;

                    Panel_setRadius(row, 6.0f);
                    Panel_setBackground(row, (i % 2u == 0u)
                        ? ColorRGBA_pack(24u, 34u, 54u, 255u)
                        : ColorRGBA_pack(20u, 29u, 46u, 255u));
                    Panel_setBorder(row, ColorRGBA_pack(51u, 65u, 85u, 180u), 1.0f);
                    Label rl = Label("", ColorRGBA_pack(226u, 232u, 240u, 255u));
                    if (rl.pointer) {
                        Label_setText(rl, "Scrolling Feed Row ", i + 1u,
                                      " -- scrolls underneath pinned overridePlacement header & badge");
                        Label_setFont(rl, "Helvetica Neue", 14.0f, i == 0u);
                        Label_setOffset(rl, 14.0f, 15.0f);
                        Panel_addLabel(row, rl);
                    }
                    if (i == 0u)
                        scrSetFirstStickyRow(page, row);

                    FlexPanel_add(sDoc, row);
                }

                Panel pinnedHdr = Panel(innerW - 56.0f, 42.0f);
                if (pinnedHdr.pointer) {
                    Panel_setOverridePlacement(pinnedHdr, true);
                    Panel_setLayer(pinnedHdr, LAYER_TOP2);
                    Panel_setStickiness(pinnedHdr, true, true, false, false);
                    Panel_setPaddingEdges(pinnedHdr, 0.0f, 14.0f, 0.0f, 0.0f);
                    Panel_setLocation(pinnedHdr, 0.0f, 0.0f);
                    Panel_setRadius(pinnedHdr, 0.0f);
                    Panel_setBackground(pinnedHdr, ColorRGBA_pack(15u, 37u, 68u, 242u));
                    Panel_setBorder(pinnedHdr, ColorRGBA_pack(56u, 189u, 248u, 220u), 1.2f);
                    Label phl = Label("PINNED HEADER (Panel_setOverridePlacement = true) -- excluded from scroll & stretch",
                                       ColorRGBA_pack(186u, 230u, 253u, 255u));
                    if (phl.pointer) {
                        Label_setFont(phl, "Menlo", 13.0f, true);
                        Label_setOffset(phl, 14.0f, 13.0f);
                        Panel_addLabel(pinnedHdr, phl);
                    }
                    Panel_add(sDoc, pinnedHdr);
                    scrSetPinnedHeader(page, pinnedHdr);
                }

                Panel pinnedFab = Panel(176.0f, 36.0f);
                if (pinnedFab.pointer) {
                    Panel_setOverridePlacement(pinnedFab, true);
                    Panel_setLayer(pinnedFab, LAYER_TOP2);
                    Panel_setAnchor(pinnedFab, PART_BOTTOM_RIGHT);
                    Panel_setPivot(pinnedFab, PART_BOTTOM_RIGHT);
                    Panel_setLocation(pinnedFab, -22.0f, -14.0f);
                    Panel_setRadius(pinnedFab, 18.0f);
                    Panel_setBackground(pinnedFab, ColorRGBA_pack(244u, 114u, 182u, 240u));
                    Panel_setBorder(pinnedFab, ColorRGBA_pack(255u, 255u, 255u, 180u), 1.2f);
                    Label fl = Label("PINNED BADGE", ColorRGBA_pack(15u, 23u, 42u, 255u));
                    if (fl.pointer) {
                        Label_setFont(fl, "Menlo", 12.0f, true);
                        Label_setOffset(fl, 38.0f, 10.0f);
                        Panel_addLabel(pinnedFab, fl);
                    }
                    Panel_add(sDoc, pinnedFab);
                    scrSetPinnedFab(page, pinnedFab);
                }

                ScrollPanel_setContent(ssp, sDoc);
            }
            Panel_add(stickySec, ssp);
        }
        FlexPanel_add(flow, stickySec);
    }

    return page;
}

;;DECONSTRUCT
fn ScrollPage_destroy(ScrollPage *page)
{
    if (!page)
        return;

    Panel root = scrGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel ScrollPage_panel(const ScrollPage *page)
{
    return scrGetRoot(page);
}

ScrollPanel ScrollPage_outerScroll(const ScrollPage *page)
{
    return scrGetOuter(page);
}

ScrollPanel ScrollPage_innerScroll(const ScrollPage *page)
{
    return scrGetInner(page);
}

ScrollPanel ScrollPage_stickyScroll(const ScrollPage *page)
{
    return scrGetSticky(page);
}

Panel ScrollPage_pinnedHeader(const ScrollPage *page)
{
    return scrGetPinnedHeader(page);
}

Panel ScrollPage_pinnedFab(const ScrollPage *page)
{
    return scrGetPinnedFab(page);
}

Panel ScrollPage_firstStickyRow(const ScrollPage *page)
{
    return scrGetFirstStickyRow(page);
}
