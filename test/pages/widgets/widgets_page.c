/**
 * darling/test/pages/widgets/widgets_page.c -- showcases TabPanel switching between
 * a clipped ScrollPanel + FlexPanel list and a CardPanel grid.
 */

#include "vex.h"
#include "pages/widgets/widgets_page.h"
#include "panel/flex_panel.h"
#include "panel/card_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct WidgetsPage {
    Panel *root;
    TabPanel *tabs;
    ScrollPanel *scroll;
    FlexPanel *list;
    FlexPanel *controls;
    Button *upBtn;
    Button *downBtn;
    Button *topBtn;
    CardPanel *cards[3];
};

;;DEFINITION
/** Showcases TabPanel switching between a ScrollPanel list and a CardPanel grid. */

;;OVERVIEW
/**
 * CLASS: WidgetsPage (test/pages/widgets/widgets_page.c)
 * Composes TabPanel, ScrollPanel, FlexPanel, Buttons, and draggable CardPanels.
 */

;;GETTER
static Panel *widgetsGetRoot(const WidgetsPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn WidgetsPage_setRoot(WidgetsPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}
;;GETTER
static TabPanel *widgetsGetTabs(const WidgetsPage *p)
{
    return p ? (*p).tabs : nullptr;
}
;;SETTER
static fn WidgetsPage_setTabs(WidgetsPage *p, TabPanel *tabs)
{
    if (p)
        (*p).tabs = tabs;
}
;;GETTER
static ScrollPanel *widgetsGetScroll(const WidgetsPage *p)
{
    return p ? (*p).scroll : nullptr;
}
;;SETTER
static fn WidgetsPage_setScroll(WidgetsPage *p, ScrollPanel *scroll)
{
    if (p)
        (*p).scroll = scroll;
}
;;GETTER
static FlexPanel *widgetsGetList(const WidgetsPage *p)
{
    return p ? (*p).list : nullptr;
}
;;SETTER
static fn WidgetsPage_setList(WidgetsPage *p, FlexPanel *list)
{
    if (p)
        (*p).list = list;
}
;;GETTER
static FlexPanel *widgetsGetControls(const WidgetsPage *p)
{
    return p ? (*p).controls : nullptr;
}
;;SETTER
static fn WidgetsPage_setControls(WidgetsPage *p, FlexPanel *controls)
{
    if (p)
        (*p).controls = controls;
}
;;GETTER
static Button *widgetsGetUpBtn(const WidgetsPage *p)
{
    return p ? (*p).upBtn : nullptr;
}
;;SETTER
static fn WidgetsPage_setUpBtn(WidgetsPage *p, Button *btn)
{
    if (p)
        (*p).upBtn = btn;
}
;;GETTER
static Button *widgetsGetDownBtn(const WidgetsPage *p)
{
    return p ? (*p).downBtn : nullptr;
}
;;SETTER
static fn WidgetsPage_setDownBtn(WidgetsPage *p, Button *btn)
{
    if (p)
        (*p).downBtn = btn;
}
;;GETTER
static Button *widgetsGetTopBtn(const WidgetsPage *p)
{
    return p ? (*p).topBtn : nullptr;
}
;;SETTER
static fn WidgetsPage_setTopBtn(WidgetsPage *p, Button *btn)
{
    if (p)
        (*p).topBtn = btn;
}
;;GETTER
static CardPanel *widgetsGetCard(const WidgetsPage *p, u32 idx)
{
    return p ? (*p).cards[idx] : nullptr;
}
;;SETTER
static fn WidgetsPage_setCard(WidgetsPage *p, u32 idx, CardPanel *card)
{
    if (p)
        (*p).cards[idx] = card;
}


/** Scrolls the list upward by 80px. */
static fn onWidgetScrollUp([[maybe_unused]] Button *btn, any ud) {
    ScrollPanel_scrollBy((ScrollPanel*) ud, 0.0f, -80.0f);
}

/** Scrolls the list downward by 80px. */
static fn onWidgetScrollDown([[maybe_unused]] Button *btn, any ud) {
    ScrollPanel_scrollBy((ScrollPanel*) ud, 0.0f, 80.0f);
}

/** Resets the scroll offset to the top. */
static fn onWidgetScrollTop([[maybe_unused]] Button *btn, any ud) {
    ScrollPanel_setOffset((ScrollPanel*) ud, 0.0f, 0.0f);
}

/** Builds the Widgets showcase page. */
;;CONSTRUCTOR
WidgetsPage *WidgetsPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    WidgetsPage *page = (WidgetsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(WidgetsPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(WidgetsPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_widgets");
    WidgetsPage_setRoot(page, root);

    Label *hdr = Label("Widgets & Scroll", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("TabPanel, clipped ScrollPanel, FlexPanel column, Buttons, and CardPanels",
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

    TabPanel *tabs = TabPanel(width - 48.0f, height - 108.0f, 44.0f);
    if (!tabs) {
        WidgetsPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(TabPanel_panel(tabs), 24.0f, 88.0f);
    WidgetsPage_setTabs(page, tabs);

    Panel *scrollTab = Panel(width - 48.0f, height - 160.0f);
    ScrollPanel *scroll = ScrollPanel(660.0f, height - 180.0f);
    FlexPanel *list = FlexPanel(FLEX_COLUMN, 644.0f, 680.0f);
    FlexPanel *controls = FlexPanel(FLEX_COLUMN, 188.0f, 200.0f);
    if (!scrollTab || !scroll || !list || !controls) {
        WidgetsPage_destroy(page);
        return nullptr;
    }
    WidgetsPage_setScroll(page, scroll);
    WidgetsPage_setList(page, list);
    WidgetsPage_setControls(page, controls);

    FlexPanel_setPadding(list, 12.0f, 12.0f);
    FlexPanel_setGap(list, 12.0f);

    static const utf8 *rowTitles[7] = {
        "Panel (Base SDF + Clip)",
        "Label (CoreText R8 Atlas)",
        "Button (Hover + Click)",
        "FlexPanel (Row / Column)",
        "ScrollPanel (Clamped Viewport)",
        "CardPanel (Title + Accent)",
        "TabPanel (Bar + Page Switch)"
    };
    static const utf8 *rowSubs[7] = {
        "Instanced rounded rects via collage RectBatch",
        "Bilinear alpha text rendered in linear light",
        "Interactive hover, press, and active state styling",
        "Automatic flow layout with gap and cross-axis align",
        "Nested clip intersection across rects, images, and text",
        "Composed container with badge dot and optional image body",
        "Header FlexPanel + Buttons toggling active page visibility"
    };
    static const u32 rowColors[7] = {
        0x60A5FAFFu, 0x38BDF8FFu, 0x34D399FFu, 0xF472B6FFu,
        0xFBBF24FFu, 0xA78BFAFFu, 0xFB923CFFu
    };

    for (u32 i = 0u; i < 7u; i++) {
        Panel *row = Panel(620.0f, 82.0f);
        if (!row) {
            WidgetsPage_destroy(page);
            return nullptr;
        }
        Panel_setRadius(row, 10.0f);
        Panel_setBackground(row, ColorRGBA_pack(24u, 33u, 52u, 255u));
        Panel_setBorder(row, rowColors[i], 1.5f);
        Panel_setBadge(row, 600.0f, 20.0f, 5.0f, rowColors[i], ColorRGBA_pack(255u, 255u, 255u, 90u));

        Label *rt = Label(rowTitles[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
        Label *rs = Label(rowSubs[i], ColorRGBA_pack(148u, 174u, 214u, 255u));
        if (rt) {
            Label_setFont(rt, "Comic Sans MS", 18.0f, false);
            Label_setOffset(rt, 16.0f, 12.0f);
            Panel_addLabel(row, rt);
        }
        if (rs) {
            Label_setFont(rs, "Comic Sans MS", 14.0f, false);
            Label_setOffset(rs, 16.0f, 44.0f);
            Panel_addLabel(row, rs);
        }
        FlexPanel_add(list, row);
    }

    ScrollPanel_setContent(scroll, FlexPanel_panel(list));
    Panel_setOffset(ScrollPanel_panel(scroll), 0.0f, 8.0f);
    Panel_add(scrollTab, ScrollPanel_panel(scroll));

    FlexPanel_setPadding(controls, 8.0f, 8.0f);
    FlexPanel_setGap(controls, 10.0f);
    Panel_setOffset(FlexPanel_panel(controls), 680.0f, 8.0f);

    Button *upBtn = Button("Scroll Up", 172.0f, 40.0f);
    Button *downBtn = Button("Scroll Down", 172.0f, 40.0f);
    Button *topBtn = Button("Reset Top", 172.0f, 40.0f);
    if (!upBtn || !downBtn || !topBtn) {
        Button_destroy(upBtn);
        Button_destroy(downBtn);
        Button_destroy(topBtn);
        WidgetsPage_destroy(page);
        return nullptr;
    }
    Button_setFont(upBtn, "Comic Sans MS", 14.0f, false);
    Button_setFont(downBtn, "Comic Sans MS", 14.0f, false);
    Button_setFont(topBtn, "Comic Sans MS", 14.0f, false);
    WidgetsPage_setUpBtn(page, upBtn);
    WidgetsPage_setDownBtn(page, downBtn);
    WidgetsPage_setTopBtn(page, topBtn);
    Button_onClick(upBtn, onWidgetScrollUp, scroll);
    Button_onClick(downBtn, onWidgetScrollDown, scroll);
    Button_onClick(topBtn, onWidgetScrollTop, scroll);
    FlexPanel_add(controls, Button_panel(upBtn));
    FlexPanel_add(controls, Button_panel(downBtn));
    FlexPanel_add(controls, Button_panel(topBtn));
    Panel_add(scrollTab, FlexPanel_panel(controls));

    Panel *cardsTab = Panel(width - 48.0f, height - 160.0f);
    if (!cardsTab) {
        WidgetsPage_destroy(page);
        return nullptr;
    }
    static const utf8 *cardTitles[3] = { "graphvex", "collage", "darling" };
    static const utf8 *cardSubs[3]   = { "Pure Metal / UMA GPU", "Rect + Text Compositor", "Retained UI Framework" };
    static const u32 cardDots[3]     = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu };
    for (u32 i = 0u; i < 3u; i++) {
        CardPanel *c = CardPanel(cardTitles[i], cardSubs[i], 274.0f, 220.0f);
        if (!c) {
            WidgetsPage_destroy(page);
            return nullptr;
        }
        CardPanel_setAccent(c, cardDots[i]);
        Panel_setOffset(CardPanel_panel(c), 12.0f + (f32) i * 290.0f, 20.0f);
        Panel_setDraggable(CardPanel_panel(c), true);
        Panel_add(cardsTab, CardPanel_panel(c));
        WidgetsPage_setCard(page, i, c);
    }

    TabPanel_addTab(tabs, "Scroll & Flex", 150.0f, scrollTab);
    TabPanel_addTab(tabs, "Card Grid", 130.0f, cardsTab);
    Panel_add(root, TabPanel_panel(tabs));
    return page;
}

;;DECONSTRUCT
fn WidgetsPage_destroy(WidgetsPage *page) {
    if (!page)
        return;
    for (u32 i = 0u; i < 3u; i++) {
        CardPanel_destroy(widgetsGetCard(page, i));
    }
    Button_destroy(widgetsGetUpBtn(page));
    Button_destroy(widgetsGetDownBtn(page));
    Button_destroy(widgetsGetTopBtn(page));
    FlexPanel_destroy(widgetsGetControls(page));
    FlexPanel_destroy(widgetsGetList(page));
    ScrollPanel_destroy(widgetsGetScroll(page));
    TabPanel_destroy(widgetsGetTabs(page));
    Panel *root = widgetsGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *WidgetsPage_panel(const WidgetsPage *page) {
    return page ? widgetsGetRoot(page) : nullptr;
}

ScrollPanel *WidgetsPage_scroll(const WidgetsPage *page) {
    return page ? widgetsGetScroll(page) : nullptr;
}

TabPanel *WidgetsPage_tabs(const WidgetsPage *page) {
    return page ? widgetsGetTabs(page) : nullptr;
}

Panel *WidgetsPage_scrollDownButtonPanel(const WidgetsPage *page) {
    if (!page)
        return nullptr;
    Button *btn = widgetsGetDownBtn(page);
    return btn ? Button_panel(btn) : nullptr;
}
