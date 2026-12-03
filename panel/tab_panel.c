/** darling/panel/tab_panel.c -- responsive tabbed view switcher inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(TabPanelData, base) == 0, "TabPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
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
 * public   TabPanel_destroy        destroys detached TabPanel * --GETTERS------------------------------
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
static Panel TabPanel_baseMut(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = t.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel TabPanel_baseConst(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = t.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static FlexPanel TabPanel_barField(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return FlexPanel_zero();

    return (*d).bar;
}

;;SETTER
static fn TabPanel_setBarField(TabPanel t, FlexPanel b)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).bar = b;
}

;;GETTER
static TextAtlas TabPanel_atlasField(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
    {
        TextAtlas emptyAtlas;
        emptyAtlas.id = 0;
        emptyAtlas.pointer = nullptr;
        return emptyAtlas;
    }

    return (*d).tabAtlas;
}

;;SETTER
static fn TabPanel_setAtlasField(TabPanel t, TextAtlas a)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).tabAtlas = a;
}

;;GETTER
static f32 TabPanel_barHeightField(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 36.0f;

    return (*d).tabBarHeight;
}

;;SETTER
static fn TabPanel_setBarHeightField(TabPanel t, f32 h)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).tabBarHeight = h;
}

;;GETTER
static u32 TabPanel_countField(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}

;;SETTER
static fn TabPanel_setCountField(TabPanel t, u32 n)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).count = n;
}

;;GETTER
static u32 TabPanel_activeField(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).activeIndex;
}

;;SETTER
static fn TabPanel_setActiveField(TabPanel t, u32 idx)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).activeIndex = idx;
}

;;GETTER
static TabSlot *TabPanel_slotMut(TabPanel t, u32 idx)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED || idx >= TAB_PANEL_MAX_TABS)
        return nullptr;

    return &(*d).slots[idx];
}

;;GETTER
static Button TabPanel_slotButton(TabPanel t, u32 idx)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED || idx >= (*d).count)
        return Button_zero();

    return (*d).slots[idx].button;
}

;;GETTER
static Panel TabPanel_slotPage(TabPanel t, u32 idx)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED || idx >= (*d).count)
        return Panel_zero();

    return (*d).slots[idx].page;
}

;;SETTER
static fn TabPanel_setSlot(TabPanel t, u32 idx, Button b, Panel page)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED || idx >= TAB_PANEL_MAX_TABS)
        return;

    TabSlot s;
    memset(&s, 0, sizeof(TabSlot));
    s.owner = t;
    s.button = b;
    s.page = page;
    s.index = idx;
    (*d).slots[idx] = s;
}

;;GETTER
static TabChangeFn TabPanel_onChangeFn(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any TabPanel_onChangeData(TabPanel t)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn TabPanel_setOnChangeFields(TabPanel t, TabChangeFn cb, any ud)
{
    TabPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

;;GETTER
static TabPanel TabSlot_owner(const TabSlot *s)
{
    if (!s)
        return TabPanel_zero();

    return (*s).owner;
}

;;GETTER
static u32 TabSlot_index(const TabSlot *s)
{
    if (!s)
        return 0u;

    return (*s).index;
}

static fn tabOnButtonClick([[maybe_unused]] Button btn, any ud)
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
fn TabPanel_layout(TabPanel tabs)
{
    if (!tabs.pointer)
        return;

    Panel root = TabPanel_baseMut(tabs);
    f32 w = Panel_width(root);
    f32 h = Panel_height(root);
    f32 childUis = Panel_effectiveUiScale(root);
    if (childUis < 0.05f)
        childUis = 1.0f;

    f32 barH = TabPanel_barHeightField(tabs) * childUis;
    FlexPanel bar = TabPanel_barField(tabs);
    if (bar.pointer && w > 0.0f) {
        Panel barP = FlexPanel_panel(bar);
        Panel_setFillParent(barP, false);
        Panel_setSticky(barP, 0u);
        Panel_setAnchor(barP, PART_TOP_LEFT);
        Panel_setPivot(barP, PART_TOP_LEFT);
        Panel_setLayoutLocation(barP, 0.0f, 0.0f);
        Panel_setLayoutSize(barP, w, barH);
    }

    f32 pageY = barH + 4.0f * childUis;
    f32 pageH = h > pageY ? (h - pageY) : 0.0f;
    u32 n = TabPanel_countField(tabs);
    for (u32 i = 0u; i < n; i++) {
        Panel page = TabPanel_slotPage(tabs, i);
        if (!page.pointer)
            continue;

        Panel_setFillParent(page, false);
        Panel_setSticky(page, 0u);
        Panel_setAnchor(page, PART_TOP_LEFT);
        Panel_setPivot(page, PART_TOP_LEFT);
        Panel_setLayoutLocation(page, 0.0f, pageY);
        if (w > 0.0f && pageH > 0.0f)
            Panel_setLayoutSize(page, w, pageH);
    }
}

/**
 * Internal layout dispatch invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param tabs         target TabPanel @param resolvedRect resolved rectangle of the TabPanel
 */
fn TabPanel_onResolveLayout(TabPanel tabs, [[maybe_unused]] Rect resolvedRect)
{
    if (!tabs.pointer)
        return;

    TabPanel_layout(tabs);
}

;;CONSTRUCTOR
TabPanel TabPanel_4(TextAtlas tabAtlas, f32 width, f32 height, f32 tabBarHeight)
{
    TabPanelData *d = (TabPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(TabPanelData));
    if (!d)
        return TabPanel_zero();

    memset(d, 0, sizeof(TabPanelData));
    TabPanel t = TabPanel_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = d;
    Panel root = TabPanel_baseMut(t);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(root)), width, height, PanelHandler_fromTab(t))) {
        MemoryArena_free(Darling_arena(), t.pointer);
        return TabPanel_zero();
    }

    f32 barH = tabBarHeight > 24.0f ? tabBarHeight : 40.0f;
    FlexPanel bar = FlexPanel(FLEX_ROW, width, barH);
    if (!bar.pointer) {
        Panel_destroy(&root);
        return TabPanel_zero();
    }

    FlexPanel_setGap(bar, 8.0f);
    FlexPanel_setPadding(bar, 8.0f, 4.0f);
    FlexPanel_setAlign(bar, FLEX_CENTER);
    Panel_setAnchor(FlexPanel_panel(bar), PART_TOP_LEFT);
    Panel_setPivot(FlexPanel_panel(bar), PART_TOP_LEFT);
    Panel_setLocation(FlexPanel_panel(bar), 0.0f, 0.0f);
    if (!Panel_add(root, FlexPanel_panel(bar))) {
        FlexPanel_destroy(&bar);
        Panel_destroy(&root);
        return TabPanel_zero();
    }

    TabPanel_setBarField(t, bar);
    TabPanel_setAtlasField(t, tabAtlas);
    TabPanel_setBarHeightField(t, barH);
    return t;
}

;;CONSTRUCTOR
TabPanel TabPanel_3(f32 width, f32 height, f32 tabBarHeight)
{
    TextAtlas emptyAtlas;
    emptyAtlas.id = 0;
    emptyAtlas.pointer = nullptr;
    return TabPanel_4(emptyAtlas, width, height, tabBarHeight);
}

;;DECONSTRUCT
fn TabPanel_destroy(TabPanel *tabs)
{
    if (!tabs)
        return;

    Panel root = TabPanel_baseMut(*tabs);
    if (!Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);
}

Panel TabPanel_panel(TabPanel tabs)
{
    return (Panel ) TabPanel_baseConst(tabs);
}

FlexPanel TabPanel_bar(TabPanel tabs)
{
    return TabPanel_barField(tabs);
}

bool TabPanel_addTab(TabPanel tabs, string title, f32 tabWidth, Panel page)
{
    if (!tabs.pointer || !page.pointer)
        return false;

    u32 idx = TabPanel_countField(tabs);
    if (idx >= TAB_PANEL_MAX_TABS)
        return false;

    f32 btnH = TabPanel_barHeightField(tabs) - 8.0f;
    f32 reqW = tabWidth > 0.0f ? tabWidth : SIZE_AUTO;
    TextAtlas tabAtlas = TabPanel_atlasField(tabs);
    Button btn = tabAtlas.pointer ? Button(tabAtlas, title, reqW, btnH) : Button(title, reqW, btnH);
    if (!btn.pointer)
        return false;

    if (!tabAtlas.pointer)
        Button_setFont(btn, "Helvetica Neue", 14.0f, false);

    Panel_setAnchor(page, PART_TOP_LEFT);
    Panel_setPivot(page, PART_TOP_LEFT);
    Panel_setLocation(page, 0.0f, TabPanel_barHeightField(tabs) + 4.0f);

    if (!FlexPanel_add(TabPanel_barField(tabs), Button_panel(btn)) ||
        !Panel_add(TabPanel_baseMut(tabs), page)) {
        Button_destroy(&btn);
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

fn TabPanel_select(TabPanel tabs, u32 index)
{
    if (!tabs.pointer)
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

u32 TabPanel_activeIndex(TabPanel tabs)
{
    return TabPanel_activeField(tabs);
}

u32 TabPanel_count(TabPanel tabs)
{
    return TabPanel_countField(tabs);
}

fn TabPanel_onChange(TabPanel tabs, TabChangeFn cb, any userdata)
{
    TabPanel_setOnChangeFields(tabs, cb, userdata);
}
