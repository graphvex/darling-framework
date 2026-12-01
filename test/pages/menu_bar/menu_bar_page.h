#ifndef DARLING_TEST_PAGES_MENU_BAR_PAGE_H
#define DARLING_TEST_PAGES_MENU_BAR_PAGE_H

/**
 * darling/test/pages/menu_bar/menu_bar_page.h -- showcase for in-window
 * MenuBar (File, Edit, View, Help), last-action readout, and macOS
 * StatusBarItem + popover Window toggle.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "overlay/menu_bar.h"
#include "lifetime/dialog/status_bar.h"
#include "window/window.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("MenuBarPage")

/**
 * State container for the MenuBar & StatusBarItem exhibit.
 *
 * Panel *root               - scrollable root panel
 * FlexPanel *flow           - vertical page flow
 * Frame *frame              - borrowed host Frame
 * MenuBar *menuBar          - in-window MenuBar with File/Edit/View/Help
 * StatusBarItem *statusItem - macOS menu bar app status item
 * Window *popoverWin        - borderless popover Window for statusItem
 * Button *statusToggleBtn   - toggle button for showing/hiding statusItem
 * Label *readout            - last menu or status bar action readout
 * bool statusVisible        - whether statusItem is currently visible
 * utf8 readoutBuf[]         - formatted readout string buffer
 */
typedef struct MenuBarPage {
    Panel *root;
    FlexPanel *flow;
    Frame *frame;
    MenuBar *menuBar;
    StatusBarItem *statusItem;
    Window *popoverWin;
    Button *statusToggleBtn;
    Label *readout;
    bool statusVisible;
    utf8 readoutBuf[160];
} MenuBarPage;

MenuBarPage *MenuBarPage_3(const DemoTheme *theme, f32 width, f32 height);
#define MenuBarPage(theme, w, h) MenuBarPage_3((theme), (w), (h))
fn MenuBarPage_destroy(MenuBarPage *page);
Panel *MenuBarPage_panel(const MenuBarPage *page);
fn MenuBarPage_bindFrame(MenuBarPage *page, Frame *frame);

#endif
