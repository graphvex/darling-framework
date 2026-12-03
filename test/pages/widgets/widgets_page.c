#include "vex.h"
#include "pages/widgets/widgets_page.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: WidgetsPage
 * ============================================================================
 * Responsive Controls & Tabs showcase proving that TabPanel participates in
 * flat Panel layout dispatch: dragging the outer SplitPanel divider resizes
 * the TabPanel, tab bar, inner SplitPanel("0[1|2]"), ScrollPanel list, rows,
 * and anchored control buttons seamlessly.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: WidgetsPage (test/pages/widgets/widgets_page.c)
 * ============================================================================
 * Composes 4-edge sticky TabPanel, nested SplitPanel("0[1|2]"), ScrollPanel,
 * FLEX_STRETCH FlexPanel rows, Buttons, and draggable CardPanels.
 *
 * --CONSTRUCTORS-------------------------
 * public   WidgetsPage_3(...)               builds the responsive Widgets page
 *
 * --FUNCTIONS----------------------------
 * public   WidgetsPage_destroy(...)         frees page wrapper and unmounted root
 * public   WidgetsPage_panel(...)           returns root Panel  public   WidgetsPage_scroll(...)          returns inner ScrollPanel  public   WidgetsPage_tabs(...)            returns responsive TabPanel  public   WidgetsPage_scrollDownButtonPanel returns Scroll Down Button Panel  ============================================================================
 */

;;GETTER
static Panel widgetsGetRoot(const WidgetsPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn WidgetsPage_setRoot(WidgetsPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;GETTER
static TabPanel widgetsGetTabs(const WidgetsPage *p)
{
    return p ? (*p).tabs : TabPanel_zero();
}
;;SETTER
static fn WidgetsPage_setTabs(WidgetsPage *p, TabPanel tabs)
{
    if (p)
        (*p).tabs = tabs;
}
;;SETTER
static fn WidgetsPage_setTabSplit(WidgetsPage *p, SplitPanel lp)
{
    if (p)
        (*p).tabSplit = lp;
}
;;GETTER
static ScrollPanel widgetsGetScroll(const WidgetsPage *p)
{
    return p ? (*p).scroll : ScrollPanel_zero();
}
;;SETTER
static fn WidgetsPage_setScroll(WidgetsPage *p, ScrollPanel scroll)
{
    if (p)
        (*p).scroll = scroll;
}
;;SETTER
static fn WidgetsPage_setList(WidgetsPage *p, FlexPanel list)
{
    if (p)
        (*p).list = list;
}
;;SETTER
static fn WidgetsPage_setControls(WidgetsPage *p, FlexPanel controls)
{
    if (p)
        (*p).controls = controls;
}
;;SETTER
static fn WidgetsPage_setUpBtn(WidgetsPage *p, Button btn)
{
    if (p)
        (*p).upBtn = btn;
}
;;GETTER
static Button widgetsGetDownBtn(const WidgetsPage *p)
{
    return p ? (*p).downBtn : Button_zero();
}
;;SETTER
static fn WidgetsPage_setDownBtn(WidgetsPage *p, Button btn)
{
    if (p)
        (*p).downBtn = btn;
}
;;SETTER
static fn WidgetsPage_setTopBtn(WidgetsPage *p, Button btn)
{
    if (p)
        (*p).topBtn = btn;
}
;;SETTER
static fn WidgetsPage_setCard(WidgetsPage *p, u32 idx, CardPanel card)
{
    if (p && idx < 3u)
        (*p).cards[idx] = card;
}

static fn onWidgetScrollUp([[maybe_unused]] Button btn, any ud)
{
    ScrollPanel _sp = ScrollPanel_zero();
    _sp.id = 0;
    _sp.pointer = (ScrollPanelData*) ud;
    ScrollPanel_scrollBy(_sp, 0.0f, -80.0f);
}

static fn onWidgetScrollDown([[maybe_unused]] Button btn, any ud)
{
    ScrollPanel _sp = ScrollPanel_zero();
    _sp.id = 0;
    _sp.pointer = (ScrollPanelData*) ud;
    ScrollPanel_scrollBy(_sp, 0.0f, 80.0f);
}

static fn onWidgetScrollTop([[maybe_unused]] Button btn, any ud)
{
    ScrollPanel _sp = ScrollPanel_zero();
    _sp.id = 0;
    _sp.pointer = (ScrollPanelData*) ud;
    ScrollPanel_setOffset(_sp, 0.0f, 0.0f);
}

;;CONSTRUCTOR
WidgetsPage *WidgetsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    WidgetsPage *page = (WidgetsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(WidgetsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(WidgetsPage));

    Panel root = Panel(width, height);
    if (!root.pointer) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_widgets");
    WidgetsPage_setRoot(page, root);

    Label hdr = Label("Controls & Tabs (Fully Responsive)", ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label sub = Label("Drag the outer SplitPanel divider -- TabPanel, inner split, ScrollPanel rows, and buttons all resize smoothly!",
                       ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (hdr.pointer) {
        Label_setFont(hdr, "Helvetica Neue", 28.0f, true);
        Label_setOffset(hdr, 24.0f, 18.0f);
        Panel_addLabel(root, hdr);
    }
    if (sub.pointer) {
        Label_setFont(sub, "Helvetica Neue", 17.0f, false);
        Label_setOffset(sub, 24.0f, 56.0f);
        Panel_addLabel(root, sub);
    }

    f32 bodyTop = 94.0f;
    TabPanel tabs = TabPanel(width - 48.0f, height - bodyTop - 20.0f, 48.0f);
    if (!tabs.pointer) {
        WidgetsPage_destroy(page);
        return nullptr;
    }
    Panel_setStickiness(tabs, true, true, true, true);
    Panel_setPaddingEdges(tabs, bodyTop, 24.0f, 20.0f, 24.0f);
    WidgetsPage_setTabs(page, tabs);

    SplitPanel tabSplit = SplitPanel(SPLIT_ROW, width - 48.0f, height - bodyTop - 72.0f);
    ScrollPanel scroll = ScrollPanel(640.0f, height - bodyTop - 72.0f);
    FlexPanel list = FlexPanel(FLEX_COLUMN, 620.0f, 3400.0f);
    FlexPanel controls = FlexPanel(FLEX_COLUMN, 210.0f, 260.0f);
    if (!tabSplit.pointer || !scroll.pointer || !list.pointer || !controls.pointer) {
        SplitPanel_destroy(&tabSplit);
        ScrollPanel_destroy(&scroll);
        FlexPanel_destroy(&list);
        FlexPanel_destroy(&controls);
        WidgetsPage_destroy(page);
        return nullptr;
    }
    WidgetsPage_setTabSplit(page, tabSplit);
    WidgetsPage_setScroll(page, scroll);
    WidgetsPage_setList(page, list);
    WidgetsPage_setControls(page, controls);

    Panel_setBackground(tabSplit, ColorRGBA_pack(14u, 19u, 30u, 255u));

    Panel_setBackground(list, ColorRGBA_pack(16u, 22u, 36u, 255u));
    FlexPanel_setPadding(list, 14.0f, 14.0f);
    FlexPanel_setGap(list, 12.0f);
    FlexPanel_setAlign(list, FLEX_STRETCH);

    static string rowTitles[7] = {
        "Panel (Base Offset-0 Inheritance)",
        "Label (CoreText Chained R8 Atlas)",
        "Button (Auto-Centering on Resize)",
        "FlexPanel (FLEX_STRETCH Responsive)",
        "ScrollPanel (Edge-Latch Chaining)",
        "CardPanel (Title + Right-Pinned Accent)",
        "TabPanel (Flat Dispatch Auto-Resize)"
    };
    static string rowSubs[7] = {
        "Single-block arena allocation with zero vtables",
        "Bilinear linear-light glyphs with rotation support",
        "Interactive hover, press, and active state styling",
        "Automatic flow layout stretching to parent width",
        "Nested clip intersection + momentum edge-latch",
        "Composed container keeping badge pinned on resize",
        "Header bar + active tab page auto-resize with SplitPanel"
    };
    static const u32 rowColors[7] = {
        0x60A5FAFFu, 0x38BDF8FFu, 0x34D399FFu, 0xF472B6FFu,
        0xFBBF24FFu, 0xA78BFAFFu, 0xFB923CFFu
    };

    for (u32 i = 0u; i < 36u; i++) {
        u32 idx = i % 7u;
        Panel row = Panel(560.0f, 80.0f);
        if (!row.pointer) {
            WidgetsPage_destroy(page);
            return nullptr;
        }
        Panel_setRadius(row, 5.0f);
        Panel_setBackground(row, ColorRGBA_pack(24u, 34u, 56u, 255u));
        Panel_setBorder(row, rowColors[idx], 1.5f);

        Label rt = Label(rowTitles[idx], ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label rs = Label(rowSubs[idx], ColorRGBA_pack(148u, 174u, 214u, 255u));
        if (rt.pointer) {
            Label_setFont(rt, "Helvetica Neue", 16.0f, true);
            Label_setOffset(rt, 16.0f, 14.0f);
            Panel_addLabel(row, rt);
        }
        if (rs.pointer) {
            Label_setFont(rs, "Helvetica Neue", 16.0f, false);
            Label_setOffset(rs, 16.0f, 44.0f);
            Panel_addLabel(row, rs);
        }
        FlexPanel_add(list, row);
    }

    ScrollPanel_setFitWidth(scroll, true);
    ScrollPanel_setContent(scroll, list);

    Panel_setBackground(controls, ColorRGBA_pack(19u, 26u, 42u, 255u));
    FlexPanel_setPadding(controls, 14.0f, 14.0f);
    FlexPanel_setGap(controls, 10.0f);
    FlexPanel_setAlign(controls, FLEX_STRETCH);

    Button upBtn = Button("Scroll Up", 180.0f, 42.0f);
    Button downBtn = Button("Scroll Down", 180.0f, 42.0f);
    Button topBtn = Button("Reset Top", 180.0f, 42.0f);
    if (!upBtn.pointer || !downBtn.pointer || !topBtn.pointer) {
        Button_destroy(&upBtn);
        Button_destroy(&downBtn);
        Button_destroy(&topBtn);
        WidgetsPage_destroy(page);
        return nullptr;
    }
    Button_setFont(upBtn, "Helvetica Neue", 17.0f, true);
    Button_setFont(downBtn, "Helvetica Neue", 17.0f, true);
    Button_setFont(topBtn, "Helvetica Neue", 17.0f, true);
    WidgetsPage_setUpBtn(page, upBtn);
    WidgetsPage_setDownBtn(page, downBtn);
    WidgetsPage_setTopBtn(page, topBtn);
    Button_onClick(upBtn, onWidgetScrollUp, scroll.pointer);
    Button_onClick(downBtn, onWidgetScrollDown, scroll.pointer);
    Button_onClick(topBtn, onWidgetScrollTop, scroll.pointer);
    FlexPanel_add(controls, upBtn);
    FlexPanel_add(controls, downBtn);
    FlexPanel_add(controls, topBtn);

    (discard) SplitPanel_add(tabSplit, scroll);
    (discard) SplitPanel_add(tabSplit, controls);
    (discard) SplitPanel_setAnchor(tabSplit, 1u, true);

    SplitPanel cardsTab = SplitPanel(SPLIT_COLUMN, width - 48.0f, height - bodyTop - 72.0f);
    SplitPanel topRow = SplitPanel(SPLIT_ROW, width - 80.0f, 220.0f);
    SplitPanel botRow = SplitPanel(SPLIT_ROW, width - 80.0f, 220.0f);
    if (!cardsTab.pointer || !topRow.pointer || !botRow.pointer) {
        SplitPanel_destroy(&topRow);
        SplitPanel_destroy(&botRow);
        SplitPanel_destroy(&cardsTab);
        WidgetsPage_destroy(page);
        return nullptr;
    }
    Panel_setBackground(cardsTab, ColorRGBA_pack(14u, 19u, 30u, 255u));
    SplitPanel_setGap(cardsTab, 14.0f);
    SplitPanel_setPadding(cardsTab, 16.0f, 16.0f);
    SplitPanel_setDividersEnabled(cardsTab, false);
    Panel_setBackground(topRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    SplitPanel_setGap(topRow, 14.0f);
    SplitPanel_setDividersEnabled(topRow, false);
    Panel_setBackground(botRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    SplitPanel_setGap(botRow, 14.0f);
    SplitPanel_setDividersEnabled(botRow, false);
    static string cardTitles[4] = { "graphvex", "collage", "darling", "lifetime" };
    static string cardSubs[4] = {
        "Pure Metal / UMA GPU",
        "Rect + Text + Filter GPU",
        "Retained UI Framework",
        "Native Window & Input"
    };
    static const u32 cardDots[4] = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu, 0xFBBF24FFu };
    for (u32 i = 0u; i < 4u; i++) {
        CardPanel c = CardPanel(cardTitles[i], cardSubs[i], 280.0f, 200.0f);
        if (!c.pointer) {
            WidgetsPage_destroy(page);
            return nullptr;
        }
        CardPanel_setAccent(c, cardDots[i]);
        (discard) SplitPanel_add(i < 2u ? topRow : botRow, c);
        if (i < 3u)
            WidgetsPage_setCard(page, i, c);
    }
    (discard) SplitPanel_add(cardsTab, topRow);
    (discard) SplitPanel_add(cardsTab, botRow);

    TabPanel_addTab(tabs, "Scroll & Flex", SIZE_AUTO, tabSplit);
    TabPanel_addTab(tabs, "Card Grid", SIZE_AUTO, cardsTab);
    Panel_add(root, tabs);
    return page;
}

;;DECONSTRUCT
fn WidgetsPage_destroy(WidgetsPage *page)
{
    if (!page)
        return;

    Panel root = widgetsGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel WidgetsPage_panel(const WidgetsPage *page)
{
    return widgetsGetRoot(page);
}

ScrollPanel WidgetsPage_scroll(const WidgetsPage *page)
{
    return widgetsGetScroll(page);
}

TabPanel WidgetsPage_tabs(const WidgetsPage *page)
{
    return widgetsGetTabs(page);
}

Panel WidgetsPage_scrollDownButtonPanel(const WidgetsPage *page)
{
    Button b = widgetsGetDownBtn(page);
    return b.pointer ? Button_panel(b) : Panel_zero();
}
