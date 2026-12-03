#include "vex.h"
#include "pages/location/location_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: LocationPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing Panel (x, y) coordinates,
 * Panel_setLocation vs Panel_setLocation, and Min/Max location bounds clamping
 * with a live coordinate and resolvedRect readout.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LocationPage (test/pages/location/location_page.c)
 * ============================================================================
 * Scrollable column hosting an interactive coordinate/clamp stage and a
 * side-by-side comparison of absolute location, centered offset, and bounds
 * clamping.
 *
 * --CONSTRUCTORS-------------------------
 * public   LocationPage_3(...)     builds the location and clamping exhibit
 *
 * --FUNCTIONS----------------------------
 * public   LocationPage_destroy(...) frees page wrapper and unmounted root
 * public   LocationPage_panel(...)   returns root Panel  private  locSync(...)              applies coordinates, clamp, and readout
 * private  makeLocBtn(...)           builds a toolbar button
 *
 * --GETTERS------------------------------
 * private  locGetRoot(...)           returns root Panel  private  locGetTarget(...)         returns movable target Panel  private  locGetClampZone(...)      returns clamp bounds indicator Panel  private  locGetReadout(...)        returns live readout Label  private  locGetX(...)              returns requested X coordinate
 * private  locGetY(...)              returns requested Y coordinate
 * private  locGetClamped(...)        returns whether clamp bounds are active
 * private  locGetBuf(...)            returns readout text buffer
 *
 * --SETTERS------------------------------
 * private  locSetRoot(...)           stores root Panel  private  locSetFlow(...)           stores vertical FlexPanel  private  locSetTarget(...)         stores movable target Panel  private  locSetClampZone(...)      stores clamp indicator Panel  private  locSetReadout(...)        stores readout Label  private  locSetPos(...)            stores target X and Y coordinates
 * private  locSetClamped(...)        stores clamp toggle state
 * ============================================================================
 */

;;GETTER
static Panel locGetRoot(const LocationPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn locSetRoot(LocationPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn locSetFlow(LocationPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Panel locGetTarget(const LocationPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).targetCard;
}

;;SETTER
static fn locSetTarget(LocationPage *p, Panel target)
{
    if (!p)
        return;

    (*p).targetCard = target;
}

;;GETTER
static Panel locGetClampZone(const LocationPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).clampZone;
}

;;SETTER
static fn locSetClampZone(LocationPage *p, Panel zone)
{
    if (!p)
        return;

    (*p).clampZone = zone;
}

;;GETTER
static Label locGetReadout(const LocationPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn locSetReadout(LocationPage *p, Label ro)
{
    if (!p)
        return;

    (*p).readout = ro;
}

;;GETTER
static f32 locGetX(const LocationPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).targetX;
}

;;GETTER
static f32 locGetY(const LocationPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).targetY;
}

;;SETTER
static fn locSetPos(LocationPage *p, f32 x, f32 y)
{
    if (!p)
        return;

    (*p).targetX = x;
    (*p).targetY = y;
}

;;GETTER
static bool locGetClamped(const LocationPage *p)
{
    if (!p)
        return false;

    return (*p).clamped;
}

;;SETTER
static fn locSetClamped(LocationPage *p, bool clamped)
{
    if (!p)
        return;

    (*p).clamped = clamped;
}

;;GETTER
static utf8 *locGetBuf(LocationPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn locSync(LocationPage *page)
{
    if (!page)
        return;

    Panel target = locGetTarget(page);
    Panel zone = locGetClampZone(page);
    f32 x = locGetX(page);
    f32 y = locGetY(page);
    bool clamped = locGetClamped(page);

    if (target.pointer) {
        if (clamped) {
            Panel_setMinLocation(target, 40.0f, 16.0f);
            Panel_setMaxLocation(target, 360.0f, 120.0f);
        } else {
            Panel_clearLocationBounds(target);
        }
        Panel_setLocation(target, x, y);
    }

    if (zone.pointer) {
        if (clamped)
            Panel_setBorder(zone, ColorRGBA_pack(52u, 211u, 153u, 220u), 2.0f);
        else
            Panel_setBorder(zone, ColorRGBA_pack(71u, 85u, 105u, 120u), 1.0f);
    }

    Label ro = locGetReadout(page);
    utf8 *buf = locGetBuf(page);
    if (ro.pointer && buf && target.pointer) {
        f32 lx = Panel_locationX(target);
        f32 ly = Panel_locationY(target);
        Rect r = Panel_resolvedRect(target);
        snprintf(buf, 160u,
                 "req=(%.0f, %.0f)  loc=(%.0f, %.0f)  rect=(%.0f, %.0f, %.0f x %.0f)  clamp=%s",
                 (d64) x, (d64) y, (d64) lx, (d64) ly,
                 (d64) r.x, (d64) r.y, (d64) r.width, (d64) r.height,
                 clamped ? "ON [40..360, 16..120]" : "OFF");
        Label_setText(ro, buf);
    }
}

static fn onLocLeft([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetPos(p, locGetX(p) - 24.0f, locGetY(p));
    locSync(p);
}

static fn onLocRight([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetPos(p, locGetX(p) + 24.0f, locGetY(p));
    locSync(p);
}

static fn onLocUp([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetPos(p, locGetX(p), locGetY(p) - 24.0f);
    locSync(p);
}

static fn onLocDown([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetPos(p, locGetX(p), locGetY(p) + 24.0f);
    locSync(p);
}

static fn onLocClampToggle([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetClamped(p, !locGetClamped(p));
    locSync(p);
}

static fn onLocReset([[maybe_unused]] Button b, any ud)
{
    LocationPage *p = (LocationPage*) ud;
    locSetPos(p, 120.0f, 44.0f);
    locSetClamped(p, true);
    locSync(p);
}

static Button makeLocBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 15.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
LocationPage *LocationPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    LocationPage *page = (LocationPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LocationPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(LocationPage));
    locSetPos(page, 120.0f, 44.0f);
    locSetClamped(page, true);

    f32 pageH = height > 900.0f ? height : 900.0f;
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
    Panel_setTag(root, "page_location");
    locSetRoot(page, root);
    locSetFlow(page, flow);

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
        Label t = Label("Location & Coordinate Clamping", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Absolute (x, y) placement, anchor-relative offsets, and Min/Max location bounds",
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

    Panel lab = Panel(innerW, 330.0f);
    if (lab.pointer) {
        Panel_setRadius(lab, 6.0f);
        Panel_setBackground(lab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(lab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (row.pointer) {
            Panel_setStickiness(row, true, true, false, false);
            Panel_setPaddingEdges(row, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(row, 0.0f, 14.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 8.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);

            Button btns[6];
            btns[0] = makeLocBtn("X -24", onLocLeft, page);
            btns[1] = makeLocBtn("X +24", onLocRight, page);
            btns[2] = makeLocBtn("Y -24", onLocUp, page);
            btns[3] = makeLocBtn("Y +24", onLocDown, page);
            btns[4] = makeLocBtn("Toggle Clamp", onLocClampToggle, page);
            btns[5] = makeLocBtn("Reset", onLocReset, page);
            for (u32 i = 0u; i < 6u; i++) {
                if (btns[i].pointer)
                    FlexPanel_add(row, btns[i]);
            }
            Panel_add(lab, row);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 18.0f, 62.0f);
            Panel_addLabel(lab, ro);
            locSetReadout(page, ro);
        }

        Panel stage = Panel(innerW - 32.0f, 224.0f);
        if (stage.pointer) {
            Panel_setStickiness(stage, true, true, false, false);
            Panel_setPaddingEdges(stage, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(stage, 0.0f, 90.0f);
            Panel_setRadius(stage, 5.0f);
            Panel_setBackground(stage, ColorRGBA_pack(12u, 18u, 30u, 255u));
            Panel_setBorder(stage, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
            Panel_setClipsChildren(stage, true);

            Panel zone = Panel(500.0f, 184.0f);
            if (zone.pointer) {
                Panel_setLocation(zone, 40.0f, 16.0f);
                Panel_setRadius(zone, 8.0f);
                Panel_setBackground(zone, ColorRGBA_pack(20u, 44u, 52u, 60u));
                Panel_setBorder(zone, ColorRGBA_pack(52u, 211u, 153u, 220u), 2.0f);
                Label zl = Label("Clamp Zone [40..360, 16..120]", ColorRGBA_pack(110u, 231u, 183u, 200u));
                if (zl.pointer) {
                    Label_setFont(zl, "Menlo", 13.0f, false);
                    Label_setOffset(zl, 10.0f, 8.0f);
                    Panel_addLabel(zone, zl);
                }
                Panel_add(stage, zone);
                locSetClampZone(page, zone);
            }

            Panel target = Panel(180.0f, 80.0f);
            if (target.pointer) {
                Panel_setRadius(target, 5.0f);
                Panel_setBackground(target, ColorRGBA_pack(37u, 99u, 235u, 235u));
                Panel_setBorder(target, ColorRGBA_pack(147u, 197u, 253u, 255u), 2.0f);
                Panel_setShadow(target, 0.0f, 8.0f, 18.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
                Label tl = Label("Target Card", ColorRGBA_pack(248u, 250u, 252u, 255u));
                if (tl.pointer) {
                    Label_setFont(tl, "Helvetica Neue", 16.0f, true);
                    Label_setOffset(tl, 16.0f, 16.0f);
                    Panel_addLabel(target, tl);
                }
                Label ts = Label("Panel_setLocation", ColorRGBA_pack(191u, 219u, 254u, 255u));
                if (ts.pointer) {
                    Label_setFont(ts, "Menlo", 13.0f, false);
                    Label_setOffset(ts, 16.0f, 44.0f);
                    Panel_addLabel(target, ts);
                }
                Panel_add(stage, target);
                locSetTarget(page, target);
            }

            Panel_add(lab, stage);
        }

        FlexPanel_add(flow, lab);
    }

    GridPanel grid = GridPanel(3u, innerW, 390.0f);
    if (grid.pointer) {
        Panel_setBackground(grid, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid, 16.0f, 16.0f);

        Panel absCard = Panel(280.0f, 220.0f);
        if (absCard.pointer) {
            Panel_setRadius(absCard, 6.0f);
            Panel_setBackground(absCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(absCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Label at = Label("Panel_setLocation(x, y)", ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (at.pointer) {
                Label_setFont(at, "Menlo", 15.0f, true);
                Label_setOffset(at, 16.0f, 14.0f);
                Panel_addLabel(absCard, at);
            }

            Panel box = Panel(248.0f, 152.0f);
            if (box.pointer) {
                Panel_setLocation(box, 16.0f, 48.0f);
                Panel_setRadius(box, 8.0f);
                Panel_setBackground(box, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setBorder(box, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.0f);

                Panel p1 = Panel(88.0f, 40.0f);
                if (p1.pointer) {
                    Panel_setLocation(p1, 14.0f, 16.0f);
                    Panel_setRadius(p1, 6.0f);
                    Panel_setBackground(p1, ColorRGBA_pack(30u, 64u, 175u, 255u));
                    Panel_setBorder(p1, ColorRGBA_pack(96u, 165u, 250u, 255u), 1.5f);
                    Label l1 = Label("(14, 16)", ColorRGBA_pack(240u, 246u, 255u, 255u));
                    if (l1.pointer) {
                        Label_setFont(l1, "Menlo", 12.0f, false);
                        Label_setOffset(l1, 12.0f, 12.0f);
                        Panel_addLabel(p1, l1);
                    }
                    Panel_add(box, p1);
                }

                Panel p2 = Panel(96.0f, 40.0f);
                if (p2.pointer) {
                    Panel_setLocation(p2, 132.0f, 92.0f);
                    Panel_setRadius(p2, 6.0f);
                    Panel_setBackground(p2, ColorRGBA_pack(15u, 118u, 110u, 255u));
                    Panel_setBorder(p2, ColorRGBA_pack(45u, 212u, 191u, 255u), 1.5f);
                    Label l2 = Label("(132, 92)", ColorRGBA_pack(240u, 246u, 255u, 255u));
                    if (l2.pointer) {
                        Label_setFont(l2, "Menlo", 12.0f, false);
                        Label_setOffset(l2, 12.0f, 12.0f);
                        Panel_addLabel(p2, l2);
                    }
                    Panel_add(box, p2);
                }
                Panel_add(absCard, box);
            }
            GridPanel_add(grid, absCard);
        }

        Panel offCard = Panel(280.0f, 220.0f);
        if (offCard.pointer) {
            Panel_setRadius(offCard, 6.0f);
            Panel_setBackground(offCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(offCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Label ot = Label("Anchor + Panel_setLocation", ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (ot.pointer) {
                Label_setFont(ot, "Menlo", 15.0f, true);
                Label_setOffset(ot, 16.0f, 14.0f);
                Panel_addLabel(offCard, ot);
            }

            Panel box = Panel(248.0f, 152.0f);
            if (box.pointer) {
                Panel_setLocation(box, 16.0f, 48.0f);
                Panel_setRadius(box, 8.0f);
                Panel_setBackground(box, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setBorder(box, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.0f);

                Panel c0 = Panel(116.0f, 42.0f);
                if (c0.pointer) {
                    Panel_setAnchor(c0, PART_CENTER);
                    Panel_setPivot(c0, PART_CENTER);
                    Panel_setLocation(c0, -34.0f, -24.0f);
                    Panel_setRadius(c0, 6.0f);
                    Panel_setBackground(c0, ColorRGBA_pack(109u, 40u, 217u, 230u));
                    Panel_setBorder(c0, ColorRGBA_pack(196u, 181u, 253u, 255u), 1.5f);
                    Label l0 = Label("off(-34,-24)", ColorRGBA_pack(245u, 243u, 255u, 255u));
                    if (l0.pointer) {
                        Label_setFont(l0, "Menlo", 12.0f, false);
                        Label_setOffset(l0, 10.0f, 13.0f);
                        Panel_addLabel(c0, l0);
                    }
                    Panel_add(box, c0);
                }

                Panel c1 = Panel(116.0f, 42.0f);
                if (c1.pointer) {
                    Panel_setAnchor(c1, PART_CENTER);
                    Panel_setPivot(c1, PART_CENTER);
                    Panel_setLocation(c1, 34.0f, 26.0f);
                    Panel_setRadius(c1, 6.0f);
                    Panel_setBackground(c1, ColorRGBA_pack(190u, 24u, 93u, 230u));
                    Panel_setBorder(c1, ColorRGBA_pack(249u, 168u, 212u, 255u), 1.5f);
                    Label l1 = Label("off(+34,+26)", ColorRGBA_pack(253u, 242u, 248u, 255u));
                    if (l1.pointer) {
                        Label_setFont(l1, "Menlo", 12.0f, false);
                        Label_setOffset(l1, 10.0f, 13.0f);
                        Panel_addLabel(c1, l1);
                    }
                    Panel_add(box, c1);
                }
                Panel_add(offCard, box);
            }
            GridPanel_add(grid, offCard);
        }

        Panel clampCard = Panel(280.0f, 220.0f);
        if (clampCard.pointer) {
            Panel_setRadius(clampCard, 6.0f);
            Panel_setBackground(clampCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(clampCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Label ct = Label("Min / Max Location Clamp", ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (ct.pointer) {
                Label_setFont(ct, "Menlo", 15.0f, true);
                Label_setOffset(ct, 16.0f, 14.0f);
                Panel_addLabel(clampCard, ct);
            }

            Panel box = Panel(248.0f, 152.0f);
            if (box.pointer) {
                Panel_setLocation(box, 16.0f, 48.0f);
                Panel_setRadius(box, 8.0f);
                Panel_setBackground(box, ColorRGBA_pack(12u, 18u, 30u, 255u));
                Panel_setBorder(box, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.0f);

                Panel minP = Panel(106.0f, 40.0f);
                if (minP.pointer) {
                    Panel_setMinLocation(minP, 12.0f, 12.0f);
                    Panel_setMaxLocation(minP, 130.0f, 100.0f);
                    Panel_setLocation(minP, -200.0f, -200.0f);
                    Panel_setRadius(minP, 6.0f);
                    Panel_setBackground(minP, ColorRGBA_pack(180u, 83u, 9u, 235u));
                    Panel_setBorder(minP, ColorRGBA_pack(251u, 191u, 36u, 255u), 1.5f);
                    Label ml = Label("req -200 -> 12", ColorRGBA_pack(255u, 251u, 235u, 255u));
                    if (ml.pointer) {
                        Label_setFont(ml, "Menlo", 11.0f, false);
                        Label_setOffset(ml, 8.0f, 13.0f);
                        Panel_addLabel(minP, ml);
                    }
                    Panel_add(box, minP);
                }

                Panel maxP = Panel(106.0f, 40.0f);
                if (maxP.pointer) {
                    Panel_setMinLocation(maxP, 12.0f, 12.0f);
                    Panel_setMaxLocation(maxP, 130.0f, 100.0f);
                    Panel_setLocation(maxP, 999.0f, 999.0f);
                    Panel_setRadius(maxP, 6.0f);
                    Panel_setBackground(maxP, ColorRGBA_pack(21u, 128u, 61u, 235u));
                    Panel_setBorder(maxP, ColorRGBA_pack(134u, 239u, 172u, 255u), 1.5f);
                    Label xl = Label("999 -> (130,100)", ColorRGBA_pack(240u, 253u, 244u, 255u));
                    if (xl.pointer) {
                        Label_setFont(xl, "Menlo", 11.0f, false);
                        Label_setOffset(xl, 6.0f, 13.0f);
                        Panel_addLabel(maxP, xl);
                    }
                    Panel_add(box, maxP);
                }
                Panel_add(clampCard, box);
            }
            GridPanel_add(grid, clampCard);
        }

        FlexPanel_add(flow, grid);
    }

    Panel_resolveLayout(root, Rect(0.0f, 0.0f, width, pageH));
    locSync(page);
    return page;
}

;;DECONSTRUCT
fn LocationPage_destroy(LocationPage *page)
{
    if (!page)
        return;

    Panel root = locGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel LocationPage_panel(const LocationPage *page)
{
    return locGetRoot(page);
}
