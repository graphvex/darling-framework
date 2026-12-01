#ifndef DARLING_OVERLAY_MENU_BAR_INTERNAL_H
#define DARLING_OVERLAY_MENU_BAR_INTERNAL_H

#include "overlay/menu_bar.h"
#include "overlay/menu_internal.h"
#include "panel/panel_element.h"
#include "lifetime/dialog/menu_bar.h"

/**
 * Single top-level menu entry owned by MenuBar.
 *
 * MenuBar *owner           - borrowed owning MenuBar pointer
 * u32 index                - slot index within MenuBar
 * utf8 title[]             - NUL-terminated menu title
 * Button *triggerButton    - owned top-level bar button
 * Menu *dropdown           - owned dropdown Menu overlay
 */
typedef struct MenuBarSlot {
    MenuBar *owner;
    u32 index;
    utf8 title[MENU_TITLE_CAP];
    Button *triggerButton;
    Menu *dropdown;
} MenuBarSlot;

/**
 * MenuBar storage embedding Panel at offset 0.
 *
 * Panel base               - embedded Panel node (PANEL_KIND_MENU_BAR)
 * MenuBarSlot menus[]      - fixed-capacity top-level menu slots
 * u32 menuCount            - active top-level menu count
 * Frame *hostFrame         - borrowed host Frame for opening dropdowns
 * OsMenuBar *nativeBar     - owned native OsMenuBar synced on demand
 */
struct MenuBar {
    ContentPanel base;
    MenuBarSlot menus[MENU_BAR_MAX_MENUS];
    u32 menuCount;
    Frame *hostFrame;
    OsMenuBar *nativeBar;
};

#endif
