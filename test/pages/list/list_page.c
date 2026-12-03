#include "vex.h"
#include "pages/list/list_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ListPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing ListPanel across LIST_VERTICAL,
 * LIST_HORIZONTAL, and LIST_WRAP orientations with live ListPanel_setListSpacing
 * controls and indexed selection readouts.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ListPage (test/pages/list/list_page.c)
 * ============================================================================
 * Scrollable column hosting spacing controls, a selection readout, and three
 * live ListPanel containers demonstrating vertical, horizontal, and wrap flow.
 *
 * --CONSTRUCTORS-------------------------
 * public   ListPage_3(...)         builds the ListPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ListPage_destroy(...)   frees page wrapper and unmounted root
 * public   ListPage_panel(...)     returns root Panel  private  listSync(...)           applies spacing and updates readout
 * private  makeListBtn(...)        creates a styled toolbar button
 * private  makeWrapChip(...)       creates a styled wrap-list chip item
 *
 * --GETTERS------------------------------
 * private  listGetRoot(...)        borrows root Panel  private  listGetVert(...)        borrows vertical ListPanel  private  listGetHoriz(...)       borrows horizontal ListPanel  private  listGetWrap(...)        borrows wrap ListPanel  private  listGetReadout(...)     borrows readout Label  private  listGetSpacingH(...)    returns vertical spacing
 * private  listGetSpacingW(...)    returns horizontal spacing
 * private  listGetBuf(...)         borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  listSetRoot(...)        stores root Panel  private  listSetFlow(...)        stores flow FlexPanel  private  listSetVert(...)        stores vertical ListPanel  private  listSetHoriz(...)       stores horizontal ListPanel  private  listSetWrap(...)        stores wrap ListPanel  private  listSetReadout(...)     stores readout Label  private  listSetSpacing(...)     stores vertical and horizontal spacing
 * ============================================================================
 */

;;GETTER
static Panel listGetRoot(const ListPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn listSetRoot(ListPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn listSetFlow(ListPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static ListPanel listGetVert(const ListPage *p)
{
    if (!p)
        return ListPanel_zero();

    return (*p).vertList;
}

;;SETTER
static fn listSetVert(ListPage *p, ListPanel list)
{
    if (p)
        (*p).vertList = list;
}

;;GETTER
static ListPanel listGetHoriz(const ListPage *p)
{
    if (!p)
        return ListPanel_zero();

    return (*p).horizList;
}

;;SETTER
static fn listSetHoriz(ListPage *p, ListPanel list)
{
    if (p)
        (*p).horizList = list;
}

;;GETTER
static ListPanel listGetWrap(const ListPage *p)
{
    if (!p)
        return ListPanel_zero();

    return (*p).wrapList;
}

;;SETTER
static fn listSetWrap(ListPage *p, ListPanel list)
{
    if (p)
        (*p).wrapList = list;
}

;;GETTER
static Label listGetReadout(const ListPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn listSetReadout(ListPage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static f32 listGetSpacingH(const ListPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).spacingH;
}

;;GETTER
static f32 listGetSpacingW(const ListPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).spacingW;
}

;;SETTER
static fn listSetSpacing(ListPage *p, f32 h, f32 w)
{
    if (!p)
        return;

    (*p).spacingH = h;
    (*p).spacingW = w;
}

;;GETTER
static utf8 *listGetBuf(ListPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static f32 clampSpacing(f32 v)
{
    if (v < 0.0f)
        return 0.0f;

    if (v > 32.0f)
        return 32.0f;

    return v;
}

static fn listSync(ListPage *page, string source, i32 selectedIdx)
{
    if (!page)
        return;

    f32 sh = listGetSpacingH(page);
    f32 sw = listGetSpacingW(page);

    ListPanel v = listGetVert(page);
    ListPanel h = listGetHoriz(page);
    ListPanel w = listGetWrap(page);
    if (v.pointer)
        ListPanel_setListSpacing(v, sh, sw);
    if (h.pointer)
        ListPanel_setListSpacing(h, sh, sw);
    if (w.pointer)
        ListPanel_setListSpacing(w, sh, sw);

    Label ro = listGetReadout(page);
    utf8 *buf = listGetBuf(page);
    if (ro.pointer && buf) {
        if (selectedIdx >= 0) {
            snprintf(buf, 160u, "Spacing=(%.0f, %.0f) | Selected: %s[%d]",
                     (d64) sh, (d64) sw, source ? source : "list", selectedIdx);
        } else {
            snprintf(buf, 160u, "Spacing=(%.0f, %.0f) | Click any item to select",
                     (d64) sh, (d64) sw);
        }
        Label_setText(ro, buf);
    }
}

static fn onSpacingDown([[maybe_unused]] Button b, any ud)
{
    ListPage *p = (ListPage*) ud;
    f32 nh = clampSpacing(listGetSpacingH(p) - 4.0f);
    f32 nw = clampSpacing(listGetSpacingW(p) - 4.0f);
    listSetSpacing(p, nh, nw);
    listSync(p, "spacing", -1);
}

static fn onSpacingUp([[maybe_unused]] Button b, any ud)
{
    ListPage *p = (ListPage*) ud;
    f32 nh = clampSpacing(listGetSpacingH(p) + 4.0f);
    f32 nw = clampSpacing(listGetSpacingW(p) + 4.0f);
    listSetSpacing(p, nh, nw);
    listSync(p, "spacing", -1);
}

static fn onSpacingReset([[maybe_unused]] Button b, any ud)
{
    ListPage *p = (ListPage*) ud;
    listSetSpacing(p, 8.0f, 10.0f);
    listSync(p, "reset", -1);
}

static fn onVertSelect([[maybe_unused]] ListPanel list, i32 index, any ud)
{
    listSync((ListPage*) ud, "Vertical", index);
}

static fn onHorizSelect([[maybe_unused]] ListPanel list, i32 index, any ud)
{
    listSync((ListPage*) ud, "Horizontal", index);
}

static fn onWrapSelect([[maybe_unused]] ListPanel list, i32 index, any ud)
{
    listSync((ListPage*) ud, "Wrap", index);
}

static Button makeListBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 15.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static Panel makeWrapChip(string title, u32 accent, f32 width)
{
    Panel chip = Panel(width, 38.0f);
    if (!chip.pointer)
        return Panel_zero();

    Panel_setRadius(chip, 5.0f);
    Panel_setBackground(chip, ColorRGBA_pack(26u, 36u, 58u, 255u));
    Panel_setBorder(chip, accent, 1.5f);
    Label lbl = Label(title, ColorRGBA_pack(234u, 242u, 255u, 255u));
    if (lbl.pointer) {
        Label_setFont(lbl, "Menlo", 14.0f, true);
        Label_setOffset(lbl, 14.0f, 10.0f);
        Panel_addLabel(chip, lbl);
    }
    return chip;
}

;;CONSTRUCTOR
ListPage *ListPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ListPage *page = (ListPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ListPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ListPage));
    listSetSpacing(page, 8.0f, 10.0f);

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
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_list");
    listSetRoot(page, root);
    listSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("ListPanel -- Vertical, Horizontal & Wrap Flows",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Indexed container with live ListPanel_setListSpacing(h, w) and selection callbacks",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel bar = Panel(innerW, 88.0f);
    if (bar.pointer) {
        Panel_setRadius(bar, 6.0f);
        Panel_setBackground(bar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(bar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (row.pointer) {
            Panel_setLocation(row, 16.0f, 10.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 10.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);
            Button b0 = makeListBtn("Spacing -4", onSpacingDown, page);
            Button b1 = makeListBtn("Spacing +4", onSpacingUp, page);
            Button b2 = makeListBtn("Reset (8, 10)", onSpacingReset, page);
            if (b0.pointer)
                FlexPanel_add(row, b0);
            if (b1.pointer)
                FlexPanel_add(row, b1);
            if (b2.pointer)
                FlexPanel_add(row, b2);
            Panel_add(bar, row);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 56.0f);
            Panel_addLabel(bar, ro);
            listSetReadout(page, ro);
        }
        FlexPanel_add(flow, bar);
    }

    Panel vertCard = Panel(innerW, 250.0f);
    if (vertCard.pointer) {
        Panel_setRadius(vertCard, 6.0f);
        Panel_setBackground(vertCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(vertCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label vt = Label("LIST_VERTICAL (Text Items)", ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (vt.pointer) {
            Label_setFont(vt, "Helvetica Neue", 16.0f, true);
            Label_setOffset(vt, 16.0f, 12.0f);
            Panel_addLabel(vertCard, vt);
        }

        ListPanel vl = ListPanel(innerW - 32.0f, 194.0f);
        if (vl.pointer) {
            Panel_setStickiness(vl, true, true, false, false);
            Panel_setPaddingEdges(vl, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(vl, 0.0f, 40.0f);
            Panel_setBackground(vl, ColorRGBA_pack(13u, 18u, 30u, 255u));
            Panel_setRadius(vl, 8.0f);
            ListPanel_setOrientation(vl, LIST_VERTICAL);
            ListPanel_setPadding(vl, 10.0f, 10.0f);
            ListPanel_addTextItem(vl, "01. GraphicsContext -- Metal / Vulkan backend");
            ListPanel_addTextItem(vl, "02. RectBatch -- Instanced SDF rounded quads");
            ListPanel_addTextItem(vl, "03. TextAtlas -- Subpixel glyph cache");
            ListPanel_addTextItem(vl, "04. OverlayRoot -- Popups, menus & dialogs");
            ListPanel_addTextItem(vl, "05. LayoutPanel -- Constraint & flex solver");
            ListPanel_onSelect(vl, onVertSelect, page);
            Panel_add(vertCard, vl);
            listSetVert(page, vl);
        }
        FlexPanel_add(flow, vertCard);
    }

    Panel horizCard = Panel(innerW, 134.0f);
    if (horizCard.pointer) {
        Panel_setRadius(horizCard, 6.0f);
        Panel_setBackground(horizCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(horizCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label ht = Label("LIST_HORIZONTAL (Strip)", ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (ht.pointer) {
            Label_setFont(ht, "Helvetica Neue", 16.0f, true);
            Label_setOffset(ht, 16.0f, 12.0f);
            Panel_addLabel(horizCard, ht);
        }

        ListPanel hl = ListPanel(innerW - 32.0f, 76.0f);
        if (hl.pointer) {
            Panel_setStickiness(hl, true, true, false, false);
            Panel_setPaddingEdges(hl, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(hl, 0.0f, 40.0f);
            Panel_setBackground(hl, ColorRGBA_pack(13u, 18u, 30u, 255u));
            Panel_setRadius(hl, 8.0f);
            ListPanel_setOrientation(hl, LIST_HORIZONTAL);
            ListPanel_setPadding(hl, 10.0f, 14.0f);
            ListPanel_addTextItem(hl, "Alpha");
            ListPanel_addTextItem(hl, "Beta");
            ListPanel_addTextItem(hl, "Gamma");
            ListPanel_addTextItem(hl, "Delta");
            ListPanel_addTextItem(hl, "Epsilon");
            ListPanel_addTextItem(hl, "Zeta");
            ListPanel_onSelect(hl, onHorizSelect, page);
            Panel_add(horizCard, hl);
            listSetHoriz(page, hl);
        }
        FlexPanel_add(flow, horizCard);
    }

    Panel wrapCard = Panel(innerW, 224.0f);
    if (wrapCard.pointer) {
        Panel_setRadius(wrapCard, 6.0f);
        Panel_setBackground(wrapCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(wrapCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label wt = Label("LIST_WRAP (Custom Panel Chips)", ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (wt.pointer) {
            Label_setFont(wt, "Helvetica Neue", 16.0f, true);
            Label_setOffset(wt, 16.0f, 12.0f);
            Panel_addLabel(wrapCard, wt);
        }

        ListPanel wl = ListPanel(innerW - 32.0f, 168.0f);
        if (wl.pointer) {
            Panel_setStickiness(wl, true, true, false, false);
            Panel_setPaddingEdges(wl, 0.0f, 16.0f, 0.0f, 16.0f);
            Panel_setLocation(wl, 0.0f, 40.0f);
            Panel_setBackground(wl, ColorRGBA_pack(13u, 18u, 30u, 255u));
            Panel_setRadius(wl, 8.0f);
            ListPanel_setOrientation(wl, LIST_WRAP);
            ListPanel_setPadding(wl, 12.0f, 12.0f);

            static string tags[10] = {
                "C23", "MemoryArena", "SDF Radius", "Compositor",
                "Zero-Alloc Hot", "OverlayRoot", "Apple Silicon",
                "Subpixel Text", "FlexPanel", "ListPanel"
            };
            static const f32 widths[10] = {
                76.0f, 138.0f, 128.0f, 128.0f,
                154.0f, 134.0f, 148.0f, 148.0f, 118.0f, 118.0f
            };
            for (u32 i = 0u; i < 10u; i++) {
                u32 c = (i % 2u == 0u) ? 0x38BDF8FFu : 0xA78BFAFFu;
                Panel chip = makeWrapChip(tags[i], c, widths[i]);
                if (chip.pointer)
                    ListPanel_addItem(wl, chip);
            }
            ListPanel_onSelect(wl, onWrapSelect, page);
            Panel_add(wrapCard, wl);
            listSetWrap(page, wl);
        }
        FlexPanel_add(flow, wrapCard);
    }

    listSync(page, "init", -1);
    return page;
}

;;DECONSTRUCT
fn ListPage_destroy(ListPage *page)
{
    if (!page)
        return;

    Panel root = listGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel ListPage_panel(const ListPage *page)
{
    return listGetRoot(page);
}
