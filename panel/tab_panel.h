#ifndef DARLING_PANEL_TAB_PANEL_H
#define DARLING_PANEL_TAB_PANEL_H

/** darling/panel/tab_panel.h -- tabbed view switcher composed from FlexPanel + Button + Panel. */

#include "vex.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"

;;CLASSNAME("TabPanel")

typedef struct TabPanel TabPanel;
typedef fn (*TabChangeFn)(TabPanel *tabs, u32 activeIndex, any userdata);

/**
 * Binding between a tab bar Button and its corresponding page Panel.
 *
 * TabPanel *owner - owning TabPanel instance
 * Button *button - tab bar button
 * Panel *page - page content panel
 * u32 index - zero-based tab index
 */
typedef struct TabSlot {
    TabPanel *owner;
    Button *button;
    Panel *page;
    u32 index;
} TabSlot;

TabPanel *TabPanel_3(f32 width, f32 height, f32 tabBarHeight);
TabPanel *TabPanel_4(const TextAtlas *tabAtlas, f32 width, f32 height, f32 tabBarHeight);
#define TabPanel(...) CONSTRUCTOR_DISPATCH(TabPanel, __VA_ARGS__)
fn TabPanel_destroy(TabPanel *tabs);

Panel *TabPanel_panel(const TabPanel *tabs);
FlexPanel *TabPanel_bar(const TabPanel *tabs);
bool TabPanel_addTab(TabPanel *tabs, string title, f32 tabWidth, Panel *page);
#ifndef DARLING_PANEL_IMPL
#define TabPanel_addTab(tabs, title, w, page) (TabPanel_addTab)((tabs), (title), (w), Panel_as(page))
#endif

fn TabPanel_select(TabPanel *tabs, u32 index);
fn TabPanel_layout(TabPanel *tabs);
u32 TabPanel_activeIndex(const TabPanel *tabs);
u32 TabPanel_count(const TabPanel *tabs);
fn TabPanel_onChange(TabPanel *tabs, TabChangeFn cb, any userdata);

#endif
