#include "vex.h"
#include "pages/clipping/clipping_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ClippingPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing independent 4-edge child clipping
 * (ALL, L+R only, U+D only, Left-only) with draggable overflowing child cards,
 * plus a nested double-clip chamber verifying clipped pointer hit rejection.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ClippingPage (test/pages/clipping/clipping_page.c)
 * ============================================================================
 * Scrollable column hosting four directional clip chambers and one nested
 * hit-test proof chamber.
 *
 * --CONSTRUCTORS-------------------------
 * public   ClippingPage_3(...)            builds the clipping exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ClippingPage_destroy(...)      frees page wrapper and unmounted root
 * public   ClippingPage_panel(...)        returns root Panel  public   ClippingPage_nestedBox(...)    returns nested clipped box Panel  public   ClippingPage_clippedButtonPanel returns overhanging Button Panel  public   ClippingPage_clickCount(...)   returns unclipped click count
 * ============================================================================
 */

;;GETTER
static Panel clpGetRoot(const ClippingPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn clpSetRoot(ClippingPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn clpSetFlow(ClippingPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}
;;GETTER
static Panel clpGetNested(const ClippingPage *p)
{
    return p ? (*p).nestedClipBox : Panel_zero();
}
;;SETTER
static fn clpSetNested(ClippingPage *p, Panel b)
{
    if (p)
        (*p).nestedClipBox = b;
}
;;GETTER
static Button clpGetBtn(const ClippingPage *p)
{
    return p ? (*p).clippedBtn : Button_zero();
}
;;SETTER
static fn clpSetBtn(ClippingPage *p, Button b)
{
    if (p)
        (*p).clippedBtn = b;
}
;;GETTER
static Label clpGetStatus(const ClippingPage *p)
{
    return p ? (*p).hitStatus : Label_zero();
}
;;SETTER
static fn clpSetStatus(ClippingPage *p, Label l)
{
    if (p)
        (*p).hitStatus = l;
}
;;GETTER
static u32 clpGetClicks(const ClippingPage *p)
{
    return p ? (*p).validClicks : 0u;
}
;;SETTER
static fn clpSetClicks(ClippingPage *p, u32 c)
{
    if (p)
        (*p).validClicks = c;
}
;;GETTER
static utf8 *clpGetBuf(ClippingPage *p)
{
    return p ? (*p).statusBuf : nullptr;
}

static fn onClippedBtnClick([[maybe_unused]] Button btn, any ud)
{
    ClippingPage *p = (ClippingPage*) ud;
    if (!p)
        return;

    u32 next = clpGetClicks(p) + 1u;
    clpSetClicks(p, next);
    Label st = clpGetStatus(p);
    utf8 *buf = clpGetBuf(p);
    if (st.pointer && buf) {
        snprintf(buf, 128u, "Valid inside-clip clicks: %u (outside overhang rejected by Hit_resolve)", next);
        Label_setText(st, buf);
    }
}

static Panel makeChamber(const DemoTheme *theme, f32 x, f32 y, string title, string sub,
                          bool cL, bool cR, bool cU, bool cD, u32 accent)
{
    Panel frame = Panel(440.0f, 232.0f);
    if (!frame.pointer)
        return Panel_zero();

    Panel_setLocation(frame, x, y);
    Panel_setRadius(frame, 6.0f);
    Panel_setBackground(frame, ColorRGBA_pack(19u, 26u, 42u, 255u));
    Panel_setBorder(frame, ColorRGBA_pack(48u, 66u, 102u, 255u), 1.0f);
    Panel_setClipChildren(frame, false, false, false, false);

    Label lt = Label(title, accent);
    Label ls = Label(sub, ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (lt.pointer) {
        Label_setFont(lt, "Helvetica Neue", 16.0f, true);
        Label_setOffset(lt, 18.0f, 12.0f);
        Panel_addLabel(frame, lt);
    }
    if (ls.pointer) {
        Label_setFont(ls, "Menlo", 14.0f, false);
        Label_setOffset(ls, 18.0f, 36.0f);
        Panel_addLabel(frame, ls);
    }

    Panel clipBox = Panel(260.0f, 130.0f);
    if (clipBox.pointer) {
        Panel_setLocation(clipBox, 90.0f, 74.0f);
        Panel_setRadius(clipBox, 5.0f);
        Panel_setBackground(clipBox, ColorRGBA_pack(11u, 15u, 24u, 255u));
        Panel_setBorder(clipBox, accent, 2.0f);
        Panel_setClipChildren(clipBox, cL, cR, cU, cD);

        Panel child = Panel(210.0f, 96.0f);
        if (child.pointer) {
            Panel_setLocation(child, 96.0f, 54.0f);
            Panel_setRadius(child, 5.0f);
            Panel_setBackground(child, ColorRGBA_pack(34u, 52u, 88u, 255u));
            Panel_setBorder(child, ColorRGBA_pack(240u, 246u, 255u, 190u), 1.5f);
            Panel_setDraggable(child, true);
            GraphicsImage foxImg = DemoTheme_foxPortrait(theme);
            if (GraphicsImage_isValid(&foxImg)) {
                Panel_addImageFitted(child, foxImg, 8.0f, 12.0f, 70.0f, 70.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }
            Label cl = Label("Drag Overflow", ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label cs = Label("Rect + Img + Text", ColorRGBA_pack(162u, 192u, 232u, 255u));
            if (cl.pointer) {
                Label_setFont(cl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(cl, 88.0f, 24.0f);
                Panel_addLabel(child, cl);
            }
            if (cs.pointer) {
                Label_setFont(cs, "Menlo", 14.0f, false);
                Label_setOffset(cs, 88.0f, 50.0f);
                Panel_addLabel(child, cs);
            }
            Panel_add(clipBox, child);
        }
        Panel_add(frame, clipBox);
    }
    return frame;
}

;;CONSTRUCTOR
ClippingPage *ClippingPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ClippingPage *page = (ClippingPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ClippingPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ClippingPage));

    f32 pageH = height > 940.0f ? height : 940.0f;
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
    Panel_setTag(root, "page_clipping");
    clpSetRoot(page, root);
    clpSetFlow(page, flow);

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
        Label t = Label("Clipping -- 4-Edge Scissor & Clipped Hit-Test Rejection", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Drag the overflowing fox cards inside each box to inspect per-edge clipping on rects, photos, and text",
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

    Panel chambers = Panel(innerW, 500.0f);
    if (chambers.pointer) {
        Panel_setBackground(chambers, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Panel_setClipChildren(chambers, false, false, false, false);
        Panel c0 = makeChamber(theme, 0.0f, 0.0f, "1. All 4 Edges Clipped",
                                "setClipChildren(true, true, true, true)",
                                true, true, true, true, 0x60A5FAFFu);
        Panel c1 = makeChamber(theme, 466.0f, 0.0f, "2. Left + Right Only",
                                "setClipChildren(true, true, false, false) -- overflows Y",
                                true, true, false, false, 0x34D399FFu);
        Panel c2 = makeChamber(theme, 0.0f, 254.0f, "3. Up + Down Only",
                                "setClipChildren(false, false, true, true) -- overflows X",
                                false, false, true, true, 0xFBBF24FFu);
        Panel c3 = makeChamber(theme, 466.0f, 254.0f, "4. Single Edge (Left Only)",
                                "setClipChildren(true, false, false, false)",
                                true, false, false, false, 0xF472B6FFu);
        if (c0.pointer)
            Panel_add(chambers, c0);
        if (c1.pointer)
            Panel_add(chambers, c1);
        if (c2.pointer)
            Panel_add(chambers, c2);
        if (c3.pointer)
            Panel_add(chambers, c3);
        FlexPanel_add(flow, chambers);
    }

    Panel nestedSec = Panel(innerW, 250.0f);
    if (nestedSec.pointer) {
        Panel_setRadius(nestedSec, 6.0f);
        Panel_setBackground(nestedSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(nestedSec, ColorRGBA_pack(167u, 139u, 250u, 255u), 1.5f);

        Label nt = Label("5. Nested Double Clip + Clipped Hit-Test Rejection Proof", ColorRGBA_pack(167u, 139u, 250u, 255u));
        Label ns = Label("Valid inside-clip clicks: 0 (click the visible half of the button; clicking past the purple border is ignored)",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (nt.pointer) {
            Label_setFont(nt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(nt, 18.0f, 14.0f);
            Panel_addLabel(nestedSec, nt);
        }
        if (ns.pointer) {
            Label_setFont(ns, "Menlo", 16.0f, false);
            Label_setOffset(ns, 18.0f, 44.0f);
            Panel_addLabel(nestedSec, ns);
            clpSetStatus(page, ns);
        }

        Panel outer = Panel(320.0f, 146.0f);
        if (outer.pointer) {
            Panel_setLocation(outer, 24.0f, 80.0f);
            Panel_setRadius(outer, 5.0f);
            Panel_setBackground(outer, ColorRGBA_pack(12u, 16u, 28u, 255u));
            Panel_setBorder(outer, 0xA78BFAFFu, 2.0f);
            Panel_setClipChildren(outer, true, true, true, true);
            clpSetNested(page, outer);

            Panel inner = Panel(280.0f, 106.0f);
            if (inner.pointer) {
                Panel_setLocation(inner, 60.0f, 20.0f);
                Panel_setRadius(inner, 8.0f);
                Panel_setBackground(inner, ColorRGBA_pack(24u, 32u, 54u, 255u));
                Panel_setBorder(inner, 0x38BDF8FFu, 1.5f);
                Panel_setClipChildren(inner, true, true, true, true);

                Button btn = Button("Half-Clipped Button (Click Visible Left Half)", 320.0f, 48.0f);
                if (btn.pointer) {
                    Button_setFont(btn, "Helvetica Neue", 16.0f, true);
                    Panel_setLocation(btn, 40.0f, 28.0f);
                    Button_onClick(btn, onClippedBtnClick, page);
                    Panel_add(inner, btn);
                    clpSetBtn(page, btn);
                }
                Panel_add(outer, inner);
            }
            Panel_add(nestedSec, outer);
        }

        Label ghostHint = Label("<- Invisible clipped right half extends here; clicks here never fire!",
                                 ColorRGBA_pack(248u, 113u, 113u, 255u));
        if (ghostHint.pointer) {
            Label_setFont(ghostHint, "Menlo", 16.0f, false);
            Label_setOffset(ghostHint, 362.0f, 144.0f);
            Panel_addLabel(nestedSec, ghostHint);
        }
        FlexPanel_add(flow, nestedSec);
    }

    return page;
}

;;DECONSTRUCT
fn ClippingPage_destroy(ClippingPage *page)
{
    if (!page)
        return;

    Panel root = clpGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel ClippingPage_panel(const ClippingPage *page)
{
    return clpGetRoot(page);
}

Panel ClippingPage_nestedBox(const ClippingPage *page)
{
    return clpGetNested(page);
}

Panel ClippingPage_clippedButtonPanel(const ClippingPage *page)
{
    Button b = clpGetBtn(page);
    return b.pointer ? Button_panel(b) : Panel_zero();
}

u32 ClippingPage_clickCount(const ClippingPage *page)
{
    return clpGetClicks(page);
}
