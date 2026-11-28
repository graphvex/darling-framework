/** darling/panel/tab_panel.c -- responsive tabbed view switcher inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(TabPanel, base) == 0, "TabPanel must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * Responsive tabbed view switcher inheriting Panel at offset 0. Composes a
 * top FlexPanel tab bar, tab Buttons, and toggleable page Panels that
 * automatically resize whenever TabPanel bounds change.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TabPanel (panel/tab_panel.c)
 * ============================================================================
 * Coordinates tab registration, responsive bar/page sizing, active tab
 * selection, and change callbacks.
 *
 * --CONSTRUCTORS-------------------------
 * public   TabPanel(...)           3/4-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   TabPanel_addTab         adds a tab button and page panel
 * public   TabPanel_select         activates a tab by index
 * public   TabPanel_layout         resizes tab bar and all tab pages to fit
 * public   TabPanel_destroy        destroys detached TabPanel
 *
 * --GETTERS------------------------------
 * public   TabPanel_panel          returns base Panel pointer
 * public   TabPanel_bar            returns top FlexPanel tab bar
 * public   TabPanel_activeIndex    returns active tab index
 * public   TabPanel_count          returns tab count
 *
 * --SETTERS------------------------------
 * public   TabPanel_onChange       registers tab change callback
 * ============================================================================
 */

;;LAYERS
/**
 * <border>
 * <active page panel>
 * <tab bar buttons>
 * <panel>
 */

;;GETTER
static Panel *TabPanel_baseMut(TabPanel *t)
{
    if (!t)
        return nullptr;

    return (Panel*) &(*t).base;
}

;;GETTER
static const Panel *TabPanel_baseConst(const TabPanel *t)
{
    if (!t)
        return nullptr;

    return (Panel*) &(*t).base;
}

;;GETTER
static FlexPanel *TabPanel_barField(const TabPanel *t)
{
    if (!t)
        return nullptr;

    return (*t).bar;
}

;;SETTER
static fn TabPanel_setBarField(TabPanel *t, FlexPanel *b)
{
    if (!t)
        return;

    (*t).bar = b;
}

;;GETTER
static const TextAtlas *TabPanel_atlasField(const TabPanel *t)
{
    if (!t)
        return nullptr;

    return (*t).tabAtlas;
}

;;SETTER
static fn TabPanel_setAtlasField(TabPanel *t, const TextAtlas *a)
{
    if (!t)
        return;

    (*t).tabAtlas = a;
}

;;GETTER
static f32 TabPanel_barHeightField(const TabPanel *t)
{
    if (!t)
        return 36.0f;

    return (*t).tabBarHeight;
}

;;SETTER
static fn TabPanel_setBarHeightField(TabPanel *t, f32 h)
{
    if (!t)
        return;

    (*t).tabBarHeight = h;
}

;;GETTER
static u32 TabPanel_countField(const TabPanel *t)
{
    if (!t)
        return 0u;

    return (*t).count;
}

;;SETTER
static fn TabPanel_setCountField(TabPanel *t, u32 n)
{
    if (!t)
        return;

    (*t).count = n;
}

;;GETTER
static u32 TabPanel_activeField(const TabPanel *t)
{
    if (!t)
        return 0u;

    return (*t).activeIndex;
}

;;SETTER
static fn TabPanel_setActiveField(TabPanel *t, u32 idx)
{
    if (!t)
        return;

    (*t).activeIndex = idx;
}

;;GETTER
static TabSlot *TabPanel_slotMut(TabPanel *t, u32 idx)
{
    if (!t || idx >= TAB_PANEL_MAX_TABS)
        return nullptr;

    return &(*t).slots[idx];
}

;;GETTER
static Button *TabPanel_slotButton(const TabPanel *t, u32 idx)
{
    if (!t || idx >= (*t).count)
        return nullptr;

    return (*t).slots[idx].button;
}

;;GETTER
static Panel *TabPanel_slotPage(const TabPanel *t, u32 idx)
{
    if (!t || idx >= (*t).count)
        return nullptr;

    return (*t).slots[idx].page;
}

;;SETTER
static fn TabPanel_setSlot(TabPanel *t, u32 idx, Button *b, Panel *page)
{
    if (!t || idx >= TAB_PANEL_MAX_TABS)
        return;

    TabSlot s;
    memset(&s, 0, sizeof(TabSlot));
    s.owner = t;
    s.button = b;
    s.page = page;
    s.index = idx;
    (*t).slots[idx] = s;
}

;;GETTER
static TabChangeFn TabPanel_onChangeFn(const TabPanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onChangeCb;
}

;;GETTER
static any TabPanel_onChangeData(const TabPanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onChangeUd;
}

;;SETTER
static fn TabPanel_setOnChangeFields(TabPanel *t, TabChangeFn cb, any ud)
{
    if (!t)
        return;

    (*t).onChangeCb = cb;
    (*t).onChangeUd = ud;
}

;;GETTER
static TabPanel *TabSlot_owner(const TabSlot *s)
{
    if (!s)
        return nullptr;

    return (*s).owner;
}

;;GETTER
static u32 TabSlot_index(const TabSlot *s)
{
    if (!s)
        return 0u;

    return (*s).index;
}

static fn tabOnButtonClick([[maybe_unused]] Button *btn, any ud)
{
    TabSlot *slot = (TabSlot*) ud;
    if (!slot)
        return;

    TabPanel_select(TabSlot_owner(slot), TabSlot_index(slot));
}

/**
 * Stretches the top tab bar horizontally and fits all mounted tab pages into
 * the remaining client area below the tab bar.
 * @param tabs target TabPanel
 */
fn TabPanel_layout(TabPanel *tabs)
{
    if (!tabs)
        return;

    Panel *root = TabPanel_baseMut(tabs);
    f32 w = Panel_width(root);
    f32 h = Panel_height(root);
    f32 barH = TabPanel_barHeightField(tabs);
    FlexPanel *bar = TabPanel_barField(tabs);
    if (bar && w > 0.0f) {
        Panel *barP = FlexPanel_panel(bar);
        Panel_setFillParent(barP, false);
        Panel_setSticky(barP, 0u);
        Panel_setAnchor(barP, PART_TOP_LEFT);
        Panel_setPivot(barP, PART_TOP_LEFT);
        Panel_setOffset(barP, 0.0f, 0.0f);
        Panel_setSize(barP, w, barH);
    }

    f32 pageY = barH + 4.0f;
    f32 pageH = h > pageY ? (h - pageY) : 0.0f;
    u32 n = TabPanel_countField(tabs);
    for (u32 i = 0u; i < n; i++) {
        Panel *page = TabPanel_slotPage(tabs, i);
        if (!page)
            continue;

        Panel_setFillParent(page, false);
        Panel_setSticky(page, 0u);
        Panel_setAnchor(page, PART_TOP_LEFT);
        Panel_setPivot(page, PART_TOP_LEFT);
        Panel_setOffset(page, 0.0f, pageY);
        if (w > 0.0f && pageH > 0.0f)
            Panel_setSize(page, w, pageH);
    }
}

/**
 * Internal layout dispatch invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param tabs         target TabPanel
 * @param resolvedRect resolved rectangle of the TabPanel
 */
fn TabPanel_onResolveLayout(TabPanel *tabs, Rect resolvedRect)
{
    if (!tabs)
        return;

    Panel *p = TabPanel_baseMut(tabs);
    if (resolvedRect.width > 0.0f && resolvedRect.height > 0.0f)
        Panel_setSize(p, resolvedRect.width, resolvedRect.height);

    TabPanel_layout(tabs);
}

;;CONSTRUCTOR
TabPanel *TabPanel_4(const TextAtlas *tabAtlas, f32 width, f32 height, f32 tabBarHeight)
{
    TabPanel *t = (TabPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TabPanel));
    if (!t)
        return nullptr;

    memset(t, 0, sizeof(TabPanel));
    Panel *root = TabPanel_baseMut(t);
    if (!ContentPanel_initBase((ContentPanel*) root, width, height, PanelHandler_fromTab(t))) {
        MemoryArena_free(Darling_arena(), t);
        return nullptr;
    }

    f32 barH = tabBarHeight > 24.0f ? tabBarHeight : 40.0f;
    FlexPanel *bar = FlexPanel(FLEX_ROW, width, barH);
    if (!bar) {
        Panel_destroy(root);
        return nullptr;
    }

    FlexPanel_setGap(bar, 8.0f);
    FlexPanel_setPadding(bar, 8.0f, 4.0f);
    FlexPanel_setAlign(bar, FLEX_CENTER);
    Panel_setAnchor(FlexPanel_panel(bar), PART_TOP_LEFT);
    Panel_setPivot(FlexPanel_panel(bar), PART_TOP_LEFT);
    Panel_setOffset(FlexPanel_panel(bar), 0.0f, 0.0f);
    if (!Panel_add(root, FlexPanel_panel(bar))) {
        FlexPanel_destroy(bar);
        Panel_destroy(root);
        return nullptr;
    }

    TabPanel_setBarField(t, bar);
    TabPanel_setAtlasField(t, tabAtlas);
    TabPanel_setBarHeightField(t, barH);
    return t;
}

;;CONSTRUCTOR
TabPanel *TabPanel_3(f32 width, f32 height, f32 tabBarHeight)
{
    return TabPanel_4(nullptr, width, height, tabBarHeight);
}

;;DECONSTRUCT
fn TabPanel_destroy(TabPanel *tabs)
{
    if (!tabs)
        return;

    Panel *root = TabPanel_baseMut(tabs);
    if (!Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);
}

Panel *TabPanel_panel(const TabPanel *tabs)
{
    return (Panel*) TabPanel_baseConst(tabs);
}

FlexPanel *TabPanel_bar(const TabPanel *tabs)
{
    return TabPanel_barField(tabs);
}

bool TabPanel_addTab(TabPanel *tabs, string title, f32 tabWidth, Panel *page)
{
    if (!tabs || !page)
        return false;

    u32 idx = TabPanel_countField(tabs);
    if (idx >= TAB_PANEL_MAX_TABS)
        return false;

    f32 btnH = TabPanel_barHeightField(tabs) - 8.0f;
    f32 reqW = tabWidth > 0.0f ? tabWidth : SIZE_AUTO;
    const TextAtlas *tabAtlas = TabPanel_atlasField(tabs);
    Button *btn = tabAtlas ? Button(tabAtlas, title, reqW, btnH) : Button(title, reqW, btnH);
    if (!btn)
        return false;

    if (!tabAtlas)
        Button_setFont(btn, "Helvetica Neue", 14.0f, false);

    Panel_setAnchor(page, PART_TOP_LEFT);
    Panel_setPivot(page, PART_TOP_LEFT);
    Panel_setOffset(page, 0.0f, TabPanel_barHeightField(tabs) + 4.0f);

    if (!FlexPanel_add(TabPanel_barField(tabs), Button_panel(btn)) ||
        !Panel_add(TabPanel_baseMut(tabs), page)) {
        Button_destroy(btn);
        return false;
    }

    TabPanel_setSlot(tabs, idx, btn, page);
    TabPanel_setCountField(tabs, idx + 1u);
    Button_onClick(btn, tabOnButtonClick, TabPanel_slotMut(tabs, idx));

    bool isFirst = idx == 0u;
    Button_setActive(btn, isFirst);
    Panel_setVisible(page, isFirst);
    if (isFirst)
        TabPanel_setActiveField(tabs, 0u);

    TabPanel_layout(tabs);
    return true;
}

fn TabPanel_select(TabPanel *tabs, u32 index)
{
    if (!tabs)
        return;

    u32 n = TabPanel_countField(tabs);
    if (index >= n)
        return;

    TabPanel_setActiveField(tabs, index);
    for (u32 i = 0u; i < n; i++) {
        bool active = i == index;
        Button_setActive(TabPanel_slotButton(tabs, i), active);
        Panel_setVisible(TabPanel_slotPage(tabs, i), active);
    }

    if (TabPanel_onChangeFn(tabs))
        TabPanel_onChangeFn(tabs)(tabs, index, TabPanel_onChangeData(tabs));
}

u32 TabPanel_activeIndex(const TabPanel *tabs)
{
    return TabPanel_activeField(tabs);
}

u32 TabPanel_count(const TabPanel *tabs)
{
    return TabPanel_countField(tabs);
}

fn TabPanel_onChange(TabPanel *tabs, TabChangeFn cb, any userdata)
{
    TabPanel_setOnChangeFields(tabs, cb, userdata);
}
