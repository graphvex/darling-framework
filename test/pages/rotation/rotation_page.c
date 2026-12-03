#include "vex.h"
#include "pages/rotation/rotation_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: RotationPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing 2D Z rotation, 3D perspective
 * warp (rotX, rotY, rotZ + perspective), and nested-child 3D transform
 * inheritance where child badges, buttons, and labels tilt coherently with
 * their parent Panel.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: RotationPage (test/pages/rotation/rotation_page.c)
 * ============================================================================
 * Scrollable column hosting an interactive 3D nested-child stage, a 2D
 * rotation gallery, and a 3D perspective preset grid.
 *
 * --CONSTRUCTORS-------------------------
 * public   RotationPage_3(...)     builds the 2D/3D rotation exhibit
 *
 * --FUNCTIONS----------------------------
 * public   RotationPage_destroy(...) frees page wrapper and unmounted root
 * public   RotationPage_panel(...)   returns root Panel  private  rotSync(...)              applies 3D rotation/perspective and readout
 * private  makeRotBtn(...)           builds a toolbar button
 *
 * --GETTERS------------------------------
 * private  rotGetRoot(...)           returns root Panel  private  rotGetHero(...)           returns interactive 3D parent Panel  private  rotGetReadout(...)        returns live readout Label  private  rotGetX(...)              returns pitch angle in degrees
 * private  rotGetY(...)              returns yaw angle in degrees
 * private  rotGetZ(...)              returns roll angle in degrees
 * private  rotGetPersp(...)          returns perspective distance
 * private  rotGetBuf(...)            returns readout text buffer
 *
 * --SETTERS------------------------------
 * private  rotSetRoot(...)           stores root Panel  private  rotSetFlow(...)           stores vertical FlexPanel  private  rotSetHero(...)           stores interactive 3D parent Panel  private  rotSetReadout(...)        stores readout Label  private  rotSetAngles(...)         stores rotX, rotY, rotZ, and perspective
 * ============================================================================
 */

;;GETTER
static Panel rotGetRoot(const RotationPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn rotSetRoot(RotationPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn rotSetFlow(RotationPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Panel rotGetHero(const RotationPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).heroCard;
}

;;SETTER
static fn rotSetHero(RotationPage *p, Panel hero)
{
    if (!p)
        return;

    (*p).heroCard = hero;
}

;;GETTER
static Label rotGetReadout(const RotationPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn rotSetReadout(RotationPage *p, Label ro)
{
    if (!p)
        return;

    (*p).readout = ro;
}

;;GETTER
static f32 rotGetX(const RotationPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).rotX;
}

;;GETTER
static f32 rotGetY(const RotationPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).rotY;
}

;;GETTER
static f32 rotGetZ(const RotationPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).rotZ;
}

;;GETTER
static f32 rotGetPersp(const RotationPage *p)
{
    if (!p)
        return 900.0f;

    return (*p).perspective;
}

;;SETTER
static fn rotSetAngles(RotationPage *p, f32 rx, f32 ry, f32 rz, f32 persp)
{
    if (!p)
        return;

    (*p).rotX = rx;
    (*p).rotY = ry;
    (*p).rotZ = rz;
    (*p).perspective = persp;
}

;;GETTER
static utf8 *rotGetBuf(RotationPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static f32 clampAngle(f32 a)
{
    if (a < -60.0f)
        return -60.0f;

    if (a > 60.0f)
        return 60.0f;

    return a;
}

static fn rotSync(RotationPage *page)
{
    if (!page)
        return;

    f32 rx = rotGetX(page);
    f32 ry = rotGetY(page);
    f32 rz = rotGetZ(page);
    f32 persp = rotGetPersp(page);
    Panel hero = rotGetHero(page);
    if (hero.pointer) {
        Panel_setPerspective(hero, persp);
        Panel_setRotation(hero, rx, ry, rz);
    }

    Label ro = rotGetReadout(page);
    utf8 *buf = rotGetBuf(page);
    if (ro.pointer && buf) {
        snprintf(buf, 160u,
                 "Panel_setRotation(p, %.0f, %.0f, %.0f)  perspective=%.0f",
                 (d64) rx, (d64) ry, (d64) rz, (d64) persp);
        Label_setText(ro, buf);
    }
}

static fn onRotXDown([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, clampAngle(rotGetX(p) - 15.0f), rotGetY(p), rotGetZ(p), rotGetPersp(p));
    rotSync(p);
}

static fn onRotXUp([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, clampAngle(rotGetX(p) + 15.0f), rotGetY(p), rotGetZ(p), rotGetPersp(p));
    rotSync(p);
}

static fn onRotYDown([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, rotGetX(p), clampAngle(rotGetY(p) - 15.0f), rotGetZ(p), rotGetPersp(p));
    rotSync(p);
}

static fn onRotYUp([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, rotGetX(p), clampAngle(rotGetY(p) + 15.0f), rotGetZ(p), rotGetPersp(p));
    rotSync(p);
}

static fn onRotZDown([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, rotGetX(p), rotGetY(p), clampAngle(rotGetZ(p) - 15.0f), rotGetPersp(p));
    rotSync(p);
}

static fn onRotZUp([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, rotGetX(p), rotGetY(p), clampAngle(rotGetZ(p) + 15.0f), rotGetPersp(p));
    rotSync(p);
}

static fn onPerspToggle([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    f32 next = rotGetPersp(p) < 600.0f ? 1050.0f : 480.0f;
    rotSetAngles(p, rotGetX(p), rotGetY(p), rotGetZ(p), next);
    rotSync(p);
}

static fn onRotReset([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, 15.0f, -18.0f, 6.0f, 820.0f);
    rotSync(p);
}

static fn onNestedChildClick([[maybe_unused]] Button b, any ud)
{
    RotationPage *p = (RotationPage*) ud;
    rotSetAngles(p, rotGetX(p), rotGetY(p), clampAngle(rotGetZ(p) + 12.0f), rotGetPersp(p));
    rotSync(p);
}

static Button makeRotBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 15.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
RotationPage *RotationPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    RotationPage *page = (RotationPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(RotationPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(RotationPage));
    rotSetAngles(page, 15.0f, -18.0f, 6.0f, 820.0f);

    f32 pageH = height > 1060.0f ? height : 1060.0f;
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
    Panel_setTag(root, "page_rotation");
    rotSetRoot(page, root);
    rotSetFlow(page, flow);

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
        Label t = Label("2D & 3D Perspective Rotation", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Planar Z rotation, 3D perspective homography, and coherent nested child transforms",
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

    Panel lab = Panel(innerW, 340.0f);
    if (lab.pointer) {
        Panel_setRadius(lab, 6.0f);
        Panel_setBackground(lab, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(lab, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 40.0f);
        if (row.pointer) {
            Panel_setLocation(row, 16.0f, 14.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 8.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);

            Button btns[8];
            btns[0] = makeRotBtn("RotX -", onRotXDown, page);
            btns[1] = makeRotBtn("RotX +", onRotXUp, page);
            btns[2] = makeRotBtn("RotY -", onRotYDown, page);
            btns[3] = makeRotBtn("RotY +", onRotYUp, page);
            btns[4] = makeRotBtn("RotZ -", onRotZDown, page);
            btns[5] = makeRotBtn("RotZ +", onRotZUp, page);
            btns[6] = makeRotBtn("Persp", onPerspToggle, page);
            btns[7] = makeRotBtn("Reset", onRotReset, page);
            for (u32 i = 0u; i < 8u; i++) {
                if (btns[i].pointer)
                    FlexPanel_add(row, btns[i]);
            }
            Panel_add(lab, row);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 62.0f);
            Panel_addLabel(lab, ro);
            rotSetReadout(page, ro);
        }

        Panel hero = Panel(420.0f, 180.0f);
        if (hero.pointer) {
            Panel_setAnchor(hero, PART_CENTER);
            Panel_setPivot(hero, PART_CENTER);
            Panel_setLocation(hero, 0.0f, 38.0f);
            Panel_setRadius(hero, 6.0f);
            Panel_setBackground(hero, ColorRGBA_pack(30u, 48u, 86u, 255u));
            Panel_setBorder(hero, ColorRGBA_pack(56u, 189u, 248u, 255u), 2.5f);
            Panel_setShadow(hero, 0.0f, 16.0f, 28.0f, ColorRGBA_pack(0u, 0u, 0u, 160u));

            Label ht = Label("3D Nested-Child Parent Card", ColorRGBA_pack(240u, 246u, 255u, 255u));
            if (ht.pointer) {
                Label_setFont(ht, "Helvetica Neue", 19.0f, true);
                Label_setOffset(ht, 20.0f, 20.0f);
                Panel_addLabel(hero, ht);
            }

            Label hs = Label("Badge + Button + Label inherit 3D homography", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (hs.pointer) {
                Label_setFont(hs, "Helvetica Neue", 14.0f, false);
                Label_setOffset(hs, 20.0f, 52.0f);
                Panel_addLabel(hero, hs);
            }

            Panel badge = Panel(92.0f, 30.0f);
            if (badge.pointer) {
                Panel_setAnchor(badge, PART_TOP_RIGHT);
                Panel_setPivot(badge, PART_TOP_RIGHT);
                Panel_setLocation(badge, -16.0f, 16.0f);
                Panel_setRadius(badge, 99.0f);
                Panel_setBackground(badge, ColorRGBA_pack(16u, 185u, 129u, 235u));
                Panel_setBorder(badge, ColorRGBA_pack(167u, 243u, 208u, 255u), 1.5f);
                Label bl = Label("3D CHILD", ColorRGBA_pack(6u, 78u, 59u, 255u));
                if (bl.pointer) {
                    Label_setFont(bl, "Menlo", 12.0f, true);
                    Label_setOffset(bl, 14.0f, 7.0f);
                    Panel_addLabel(badge, bl);
                }
                Panel_add(hero, badge);
            }

            Button childBtn = Button("Nested Action (+12Z)", 190.0f, 38.0f);
            if (childBtn.pointer) {
                Panel_setLocation(childBtn, 20.0f, 114.0f);
                Button_setFont(childBtn, "Menlo", 14.0f, true);
                Button_onClick(childBtn, onNestedChildClick, page);
                Panel_add(hero, childBtn);
            }

            Panel_add(lab, hero);
            rotSetHero(page, hero);
        }

        FlexPanel_add(flow, lab);
    }

    GridPanel grid2d = GridPanel(4u, innerW, 210.0f);
    if (grid2d.pointer) {
        Panel_setBackground(grid2d, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid2d, 16.0f, 16.0f);

        static const f32 degs[4] = { -30.0f, -12.0f, 15.0f, 45.0f };
        static string tags[4] = { "-30 deg", "-12 deg", "+15 deg", "+45 deg" };
        static const u32 cols[4] = { 0x38BDF8FFu, 0x34D399FFu, 0xFBBF24FFu, 0xF472B6FFu };

        for (u32 i = 0u; i < 4u; i++) {
            Panel cell = Panel(220.0f, 190.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 6.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel card = Panel(112.0f, 74.0f);
            if (card.pointer) {
                Panel_setAnchor(card, PART_CENTER);
                Panel_setPivot(card, PART_CENTER);
                Panel_setLocation(card, 0.0f, -14.0f);
                Panel_setRadius(card, 5.0f);
                Panel_setBackground(card, ColorRGBA_pack(30u, 44u, 72u, 255u));
                Panel_setBorder(card, cols[i], 2.5f);
                Panel_setRotation(card, degs[i]);
                Label cl = Label("2D Z", ColorRGBA_pack(240u, 246u, 255u, 255u));
                if (cl.pointer) {
                    Label_setFont(cl, "Menlo", 14.0f, true);
                    Label_setOffset(cl, 36.0f, 28.0f);
                    Panel_addLabel(card, cl);
                }
                Panel_add(cell, card);
            }

            Label lt = Label(tags[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Menlo", 14.0f, false);
                Label_setOffset(lt, 16.0f, 152.0f);
                Panel_addLabel(cell, lt);
            }
            GridPanel_add(grid2d, cell);
        }
        FlexPanel_add(flow, grid2d);
    }

    GridPanel grid3d = GridPanel(4u, innerW, 220.0f);
    if (grid3d.pointer) {
        Panel_setBackground(grid3d, ColorRGBA_pack(0u, 0u, 0u, 0u));
        GridPanel_setGap(grid3d, 16.0f, 16.0f);

        static const f32 rx[4] = { 28.0f, 0.0f, 22.0f, -24.0f };
        static const f32 ry[4] = { 0.0f, 32.0f, -26.0f, 22.0f };
        static const f32 rz[4] = { 0.0f, 0.0f, 8.0f, -10.0f };
        static const f32 ps[4] = { 900.0f, 900.0f, 750.0f, 440.0f };
        static string names[4] = { "Pitch X=28", "Yaw Y=32", "Iso (22,-26,8)", "Deep p=440" };

        for (u32 i = 0u; i < 4u; i++) {
            Panel cell = Panel(220.0f, 200.0f);
            if (!cell.pointer)
                continue;
            Panel_setRadius(cell, 6.0f);
            Panel_setBackground(cell, ColorRGBA_pack(19u, 26u, 42u, 255u));
            Panel_setBorder(cell, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Panel card = Panel(128.0f, 86.0f);
            if (card.pointer) {
                Panel_setAnchor(card, PART_CENTER);
                Panel_setPivot(card, PART_CENTER);
                Panel_setLocation(card, 0.0f, -14.0f);
                Panel_setRadius(card, 5.0f);
                Panel_setBackground(card, ColorRGBA_pack(49u, 46u, 129u, 255u));
                Panel_setBorder(card, ColorRGBA_pack(167u, 139u, 250u, 255u), 2.0f);
                Panel_setPerspective(card, ps[i]);
                Panel_setRotation(card, rx[i], ry[i], rz[i]);
                Label cl = Label("3D", ColorRGBA_pack(245u, 243u, 255u, 255u));
                if (cl.pointer) {
                    Label_setFont(cl, "Menlo", 16.0f, true);
                    Label_setOffset(cl, 50.0f, 32.0f);
                    Panel_addLabel(card, cl);
                }
                Panel_add(cell, card);
            }

            Label lt = Label(names[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Menlo", 14.0f, false);
                Label_setOffset(lt, 16.0f, 160.0f);
                Panel_addLabel(cell, lt);
            }
            GridPanel_add(grid3d, cell);
        }
        FlexPanel_add(flow, grid3d);
    }

    rotSync(page);
    return page;
}

;;DECONSTRUCT
fn RotationPage_destroy(RotationPage *page)
{
    if (!page)
        return;

    Panel root = rotGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel RotationPage_panel(const RotationPage *page)
{
    return rotGetRoot(page);
}
