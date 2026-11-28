#ifndef DARLING_OVERLAY_MENU_INTERNAL_H
#define DARLING_OVERLAY_MENU_INTERNAL_H

#include "overlay/menu.h"
#include "panel/panel_element.h"

/**
 * Single item or separator row stored inside Menu.
 *
 * Menu *owner            - borrowed owning Menu pointer
 * u32 itemId             - caller-assigned item identifier
 * utf8 title[]           - NUL-terminated item label
 * utf8 shortcut[]        - NUL-terminated shortcut hint text
 * MenuActionFn cb        - click callback
 * any userdata           - caller context pointer
 * bool isSeparator       - true for separator divider rows
 * bool checked           - checkmark toggle state
 * bool enabled           - interactive enabled state
 * Button *rowButton      - owned Button row (nullptr for separators)
 * Panel *separatorPanel  - owned separator line Panel (nullptr for items)
 */
typedef struct MenuItemSlot {
    Menu *owner;
    u32 itemId;
    utf8 title[MENU_TITLE_CAP];
    utf8 shortcut[MENU_SHORTCUT_CAP];
    MenuActionFn cb;
    any userdata;
    bool isSeparator;
    bool checked;
    bool enabled;
    Button *rowButton;
    Panel *separatorPanel;
} MenuItemSlot;

/**
 * Menu overlay storage embedding Panel at offset 0.
 *
 * Panel base             - embedded Panel node (PANEL_KIND_MENU)
 * MenuItemSlot items[]   - fixed-capacity item and separator slots
 * u32 itemCount          - active item slot count
 * f32 menuWidth          - configured menu width in Frame units
 * Frame *hostFrame       - borrowed Frame when opened in OverlayRoot
 * bool open              - true while mounted in OverlayRoot
 */
struct Menu {
    ContentPanel base;
    MenuItemSlot items[MENU_MAX_ITEMS];
    u32 itemCount;
    f32 menuWidth;
    Frame *hostFrame;
    bool open;
};

;;GETTER
MenuItemSlot *Menu_itemPtrMut(Menu *m, u32 index);

#endif
