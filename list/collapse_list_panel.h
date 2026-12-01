#ifndef DARLING_LIST_COLLAPSE_LIST_PANEL_H
#define DARLING_LIST_COLLAPSE_LIST_PANEL_H

/**
 * darling/list/collapse_list_panel.h -- collapsible hierarchical tree / file
 * list container over darling Panel.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("CollapseListPanel")

typedef struct CollapseListPanel CollapseListPanel;

typedef fn (*CollapseSelectFn)(CollapseListPanel *tree, u32 nodeId,
                               string title, bool isFolder, any userdata);

CollapseListPanel *CollapseListPanel_0();
CollapseListPanel *CollapseListPanel_2(f32 width, f32 height);
#define CollapseListPanel(...) CONSTRUCTOR_DISPATCH(CollapseListPanel, __VA_ARGS__)
fn CollapseListPanel_destroy(CollapseListPanel *tree);

Panel *CollapseListPanel_panel(const CollapseListPanel *tree);

u32 CollapseListPanel_addNode(CollapseListPanel *tree, u32 parentId,
                              string title, bool isFolder, any userdata);
fn CollapseListPanel_clear(CollapseListPanel *tree);
fn CollapseListPanel_setBadge(CollapseListPanel *tree, u32 nodeId, string badge);
fn CollapseListPanel_setNodeTitleColor(CollapseListPanel *tree, u32 nodeId, u32 rgba);
fn CollapseListPanel_setExpanded(CollapseListPanel *tree, u32 nodeId, bool expanded);
fn CollapseListPanel_toggle(CollapseListPanel *tree, u32 nodeId);
bool CollapseListPanel_isExpanded(const CollapseListPanel *tree, u32 nodeId);
fn CollapseListPanel_expandAll(CollapseListPanel *tree);
fn CollapseListPanel_collapseAll(CollapseListPanel *tree);

fn CollapseListPanel_setIndent(CollapseListPanel *tree, f32 px);
fn CollapseListPanel_setRowHeight(CollapseListPanel *tree, f32 px);
fn CollapseListPanel_setListSpacing(CollapseListPanel *tree, f32 height, f32 width);
fn CollapseListPanel_setFont(CollapseListPanel *tree, string family, f32 sizePx, bool bold);
fn CollapseListPanel_setRowColors(CollapseListPanel *tree, u32 normalRGBA, u32 hoverRGBA,
                                  u32 selectedRGBA, u32 selectedBorderRGBA);
fn CollapseListPanel_setSelected(CollapseListPanel *tree, u32 nodeId);

u32 CollapseListPanel_nodeCount(const CollapseListPanel *tree);
u32 CollapseListPanel_selectedId(const CollapseListPanel *tree);
fn CollapseListPanel_onSelect(CollapseListPanel *tree, CollapseSelectFn cb, any userdata);

fn CollapseListPanel_onResolveLayout(CollapseListPanel *tree, Rect resolvedRect);
fn CollapseListPanel_onCleanup(CollapseListPanel *tree);

#endif
