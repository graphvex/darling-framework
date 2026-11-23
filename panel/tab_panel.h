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
#define TAB_PANEL_CHOOSER(_0, _1, _2, _3, _4, NAME, ...) NAME
#define TabPanel(...) TAB_PANEL_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, \
    TabPanel_4, TabPanel_3, TabPanel_3, TabPanel_3, TabPanel_3)(__VA_ARGS__)
fn TabPanel_destroy(TabPanel *tabs);

Panel *TabPanel_panel(const TabPanel *tabs);
FlexPanel *TabPanel_bar(const TabPanel *tabs);
bool TabPanel_addTab(TabPanel *tabs, const utf8 *title, f32 tabWidth, Panel *page);

fn TabPanel_select(TabPanel *tabs, u32 index);
u32 TabPanel_activeIndex(const TabPanel *tabs);
u32 TabPanel_count(const TabPanel *tabs);
fn TabPanel_onChange(TabPanel *tabs, TabChangeFn cb, any userdata);

#endif
