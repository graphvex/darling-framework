#ifndef DARLING_OVERLAY_CONTEXT_MENU_INTERNAL_H
#define DARLING_OVERLAY_CONTEXT_MENU_INTERNAL_H

#include "overlay/context_menu.h"

/**
 * Internal storage for ContextMenu.
 *
 * Menu *menu       - owned underlying Menu overlay
 * Frame *hostFrame - borrowed Frame bound during attach or openAt
 * Panel *target    - borrowed target Panel wired via Panel_setOnContextMenu
 */
struct ContextMenu {
    Menu *menu;
    Frame *hostFrame;
    Panel *target;
};

#endif
