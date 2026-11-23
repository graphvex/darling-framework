/** darling/panel/tab_panel.c -- tabbed view switcher composed from FlexPanel + Button + Panel. */

#include "vex.h"
#include "panel/tab_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

#define TAB_PANEL_MAX_TABS 16u



struct TabPanel {
    Panel *root;
    FlexPanel *bar;
    const TextAtlas *tabAtlas;
    f32 tabBarHeight;
    TabSlot slots[TAB_PANEL_MAX_TABS];
    u32 count;
    u32 activeIndex;
    TabChangeFn onChangeCb;
    any onChangeUd;
};

;;DEFINITION
/**
 * Tabbed view switcher composed from a FlexPanel tab bar, tab Buttons, and
 * toggleable page Panels.
 */

;;OVERVIEW
/**
 * CLASS: TabPanel (panel/tab_panel.c)
 * Coordinates tab registration, active tab selection, and change callbacks.
 */

;;GETTER
static Panel *TabPanel_rootField(const TabPanel *t)
{
    return t ? (*t).root : nullptr;
}
;;SETTER
static fn TabPanel_setRootField(TabPanel *t, Panel *p)
{
    if (t)
        (*t).root = p;
}
;;GETTER
static FlexPanel *TabPanel_barField(const TabPanel *t)
{
    return t ? (*t).bar : nullptr;
}
;;SETTER
static fn TabPanel_setBarField(TabPanel *t, FlexPanel *b)
{
    if (t)
        (*t).bar = b;
}
;;GETTER
static const TextAtlas *TabPanel_atlasField(const TabPanel *t)
{
    return t ? (*t).tabAtlas : nullptr;
}
;;SETTER
static fn TabPanel_setAtlasField(TabPanel *t, const TextAtlas *a)
{
    if (t)
        (*t).tabAtlas = a;
}
;;GETTER
static f32 TabPanel_barHeightField(const TabPanel *t)
{
    return t ? (*t).tabBarHeight : 36.0f;
}
;;SETTER
static fn TabPanel_setBarHeightField(TabPanel *t, f32 h)
{
    if (t)
        (*t).tabBarHeight = h;
}
;;GETTER
static u32 TabPanel_countField(const TabPanel *t)
{
    return t ? (*t).count : 0u;
}
;;SETTER
static fn TabPanel_setCountField(TabPanel *t, u32 n)
{
    if (t)
        (*t).count = n;
}
;;GETTER
static u32 TabPanel_activeField(const TabPanel *t)
{
    return t ? (*t).activeIndex : 0u;
}
;;SETTER
static fn TabPanel_setActiveField(TabPanel *t, u32 idx)
{
    if (t)
        (*t).activeIndex = idx;
}
;;GETTER
static TabSlot *TabPanel_slotMut(TabPanel *t, u32 idx) {
    return (t && idx < TAB_PANEL_MAX_TABS) ? &(*t).slots[idx] : nullptr;
}
;;GETTER
static Button *TabPanel_slotButton(const TabPanel *t, u32 idx) {
    return (t && idx < (*t).count) ? (*t).slots[idx].button : nullptr;
}
;;GETTER
static Panel *TabPanel_slotPage(const TabPanel *t, u32 idx) {
    return (t && idx < (*t).count) ? (*t).slots[idx].page : nullptr;
}
;;SETTER
static fn TabPanel_setSlot(TabPanel *t, u32 idx, Button *b, Panel *page) {
    if (!t || idx >= TAB_PANEL_MAX_TABS)
        return;
    TabSlot s = { 0 };
    s.owner = t;
    s.button = b;
    s.page = page;
    s.index = idx;
    (*t).slots[idx] = s;
}
;;GETTER
static TabChangeFn TabPanel_onChangeFn(const TabPanel *t)
{
    return t ? (*t).onChangeCb : nullptr;
}
;;GETTER
static any TabPanel_onChangeData(const TabPanel *t)
{
    return t ? (*t).onChangeUd : nullptr;
}
;;SETTER
static fn TabPanel_setOnChangeFields(TabPanel *t, TabChangeFn cb, any ud) {
    if (!t)
        return;
    (*t).onChangeCb = cb;
    (*t).onChangeUd = ud;
}
;;GETTER
static TabPanel *TabSlot_owner(const TabSlot *s)
{
    return s ? (*s).owner : nullptr;
}
;;GETTER
static u32 TabSlot_index(const TabSlot *s)
{
    return s ? (*s).index : 0u;
}

static fn tabOnButtonClick([[maybe_unused]] Button *btn, any ud) {
    TabSlot *slot = (TabSlot*) ud;
    if (!slot)
        return;
    TabPanel_select(TabSlot_owner(slot), TabSlot_index(slot));
}

TabPanel *TabPanel_4(const TextAtlas *tabAtlas, f32 width, f32 height, f32 tabBarHeight) {
    TabPanel *t = (TabPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TabPanel));
    if (!t)
        return nullptr;
    memset(t, 0, sizeof(TabPanel));

    f32 barH = tabBarHeight > 24.0f ? tabBarHeight : 40.0f;
    Panel *root = Panel(width, height);
    FlexPanel *bar = FlexPanel(FLEX_ROW, width, barH);
    if (!root || !bar) {
        FlexPanel_destroy(bar);
        Panel_destroy(root);
        MemoryArena_free(Darling_arena(), t);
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
        MemoryArena_free(Darling_arena(), t);
        return nullptr;
    }

    TabPanel_setRootField(t, root);
    TabPanel_setBarField(t, bar);
    TabPanel_setAtlasField(t, tabAtlas);
    TabPanel_setBarHeightField(t, barH);
    return t;
}

TabPanel *TabPanel_3(f32 width, f32 height, f32 tabBarHeight) {
    return TabPanel_4(nullptr, width, height, tabBarHeight);
}

;;DECONSTRUCT
fn TabPanel_destroy(TabPanel *tabs) {
    if (!tabs)
        return;
    u32 n = TabPanel_countField(tabs);
    for (u32 i = 0u; i < n; i++) {
        Button_destroy(TabPanel_slotButton(tabs, i));
    }
    FlexPanel_destroy(TabPanel_barField(tabs));
    Panel *root = TabPanel_rootField(tabs);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), tabs);
}

Panel *TabPanel_panel(const TabPanel *tabs)
{
    return TabPanel_rootField(tabs);
}
FlexPanel *TabPanel_bar(const TabPanel *tabs)
{
    return TabPanel_barField(tabs);
}

bool TabPanel_addTab(TabPanel *tabs, const utf8 *title, f32 tabWidth, Panel *page) {
    if (!tabs || !page)
        return false;
    u32 idx = TabPanel_countField(tabs);
    if (idx >= TAB_PANEL_MAX_TABS)
        return false;

    f32 btnH = TabPanel_barHeightField(tabs) - 8.0f;
    const TextAtlas *tabAtlas = TabPanel_atlasField(tabs);
    Button *btn = tabAtlas ? Button(tabAtlas, title, tabWidth, btnH) : Button(title, tabWidth, btnH);
    if (!btn)
        return false;
    if (!tabAtlas)
        Button_setFont(btn, "Comic Sans MS", 14.0f, false);

    Panel_setAnchor(page, PART_TOP_LEFT);
    Panel_setPivot(page, PART_TOP_LEFT);
    Panel_setOffset(page, 0.0f, TabPanel_barHeightField(tabs) + 4.0f);

    if (!FlexPanel_add(TabPanel_barField(tabs), Button_panel(btn)) ||
        !Panel_add(TabPanel_rootField(tabs), page)) {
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
    return true;
}

fn TabPanel_select(TabPanel *tabs, u32 index) {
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
    if (TabPanel_onChangeFn(tabs)) {
        TabPanel_onChangeFn(tabs)(tabs, index, TabPanel_onChangeData(tabs));
    }
}

u32 TabPanel_activeIndex(const TabPanel *tabs)
{
    return TabPanel_activeField(tabs);
}
u32 TabPanel_count(const TabPanel *tabs)
{
    return TabPanel_countField(tabs);
}

fn TabPanel_onChange(TabPanel *tabs, TabChangeFn cb, any userdata) {
    TabPanel_setOnChangeFields(tabs, cb, userdata);
}
