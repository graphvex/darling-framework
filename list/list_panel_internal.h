#ifndef DARLING_LIST_LIST_PANEL_INTERNAL_H
#define DARLING_LIST_LIST_PANEL_INTERNAL_H

/**
 * darling/list/list_panel_internal.h -- internal storage for ListPanel embedding Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "list/list_panel.h"

/**
 * ListPanel storage inheriting Panel at offset 0.
 *
 * Panel base               - embedded host Panel ListOrientation orient   - LIST_VERTICAL, LIST_HORIZONTAL, or LIST_WRAP
 * f32 spacingHeight        - vertical gap between rows/items
 * f32 spacingWidth         - horizontal gap between items/columns
 * f32 padX                 - horizontal container padding
 * f32 padY                 - vertical container padding
 * i32 selectedIndex        - active selected item index (-1 = none)
 * ListSelectFn onSelectCb  - optional selection callback
 * any onSelectUd           - caller context forwarded to onSelectCb
 */
struct ListPanelData {
    ContentPanelData base;
    ListOrientation orient;
    f32 spacingHeight;
    f32 spacingWidth;
    f32 padX;
    f32 padY;
    i32 selectedIndex;
    ListSelectFn onSelectCb;
    any onSelectUd;
};

#endif
