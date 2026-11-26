#ifndef DARLING_LIST_LIST_PANEL_H
#define DARLING_LIST_LIST_PANEL_H

/**
 * darling/list/list_panel.h -- indexed vertical, horizontal, and wrapping
 * list container over darling Panel.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("ListOrientation")

/**
 * Primary flow axis for items inside a ListPanel.
 *
 * LIST_VERTICAL   - top-to-bottom single column stack
 * LIST_HORIZONTAL - left-to-right single row stack
 * LIST_WRAP       - left-to-right flow wrapping onto new rows
 */
typedef enum ListOrientation {
    LIST_VERTICAL   = 0,
    LIST_HORIZONTAL = 1,
    LIST_WRAP       = 2
} ListOrientation;

;;CLASSNAME("ListPanel")

typedef struct ListPanel ListPanel;

typedef fn (*ListSelectFn)(ListPanel *list, i32 index, any userdata);

ListPanel *ListPanel_0();
ListPanel *ListPanel_2(f32 width, f32 height);
#define ListPanel(...) CONSTRUCTOR_DISPATCH(ListPanel, __VA_ARGS__)
fn ListPanel_destroy(ListPanel *list);

Panel *ListPanel_panel(const ListPanel *list);

fn ListPanel_setListSpacing(ListPanel *list, f32 height, f32 width);
fn ListPanel_setPadding(ListPanel *list, f32 padX, f32 padY);
fn ListPanel_setOrientation(ListPanel *list, ListOrientation orient);

bool ListPanel_addItemRaw(ListPanel *list, Panel *item);
#define ListPanel_addItem(list, itemLike) ListPanel_addItemRaw((list), Panel_as(itemLike))
i32 ListPanel_addTextItem(ListPanel *list, string text);
fn ListPanel_clear(ListPanel *list);

u32 ListPanel_count(const ListPanel *list);
Panel *ListPanel_item(const ListPanel *list, u32 index);

fn ListPanel_setSelectedIndex(ListPanel *list, i32 index);
i32 ListPanel_selectedIndex(const ListPanel *list);
fn ListPanel_onSelect(ListPanel *list, ListSelectFn cb, any userdata);

fn ListPanel_onResolveLayout(ListPanel *list, Rect resolvedRect);

#endif
