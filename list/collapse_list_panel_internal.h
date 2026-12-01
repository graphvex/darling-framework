#ifndef DARLING_LIST_COLLAPSE_LIST_PANEL_INTERNAL_H
#define DARLING_LIST_COLLAPSE_LIST_PANEL_INTERNAL_H

/**
 * darling/list/collapse_list_panel_internal.h -- internal storage for
 * CollapseListPanel embedding Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "list/collapse_list_panel.h"

#define COLLAPSE_NODE_TITLE_CAP 128u
#define COLLAPSE_NODE_BADGE_CAP 32u

/**
 * Single tree node record owned by CollapseListPanel.
 *
 * u32 id                - 1-based node identifier
 * u32 parentId          - parent nodeId (0 = root level)
 * u32 depth             - nesting depth (0 = root)
 * utf8 title[]          - NUL-terminated node label
 * utf8 badge[]          - NUL-terminated optional right badge text
 * bool isFolder         - true when node can expand/collapse children
 * bool expanded         - current expansion state
 * any userdata          - caller-supplied node context
 * Panel *rowPanel       - mounted child Panel representing this row
 * Label *chevronLabel   - folder chevron / leaf spacer Label
 * Label *titleLabel     - primary title Label
 * Label *badgeLabel     - optional right-aligned badge Label
 */
typedef struct CollapseNode {
    u32 id;
    u32 parentId;
    u32 depth;
    utf8 title[COLLAPSE_NODE_TITLE_CAP];
    utf8 badge[COLLAPSE_NODE_BADGE_CAP];
    bool isFolder;
    bool expanded;
    any userdata;
    Panel *rowPanel;
    Label *chevronLabel;
    Label *titleLabel;
    Label *badgeLabel;
} CollapseNode;

/**
 * CollapseListPanel storage inheriting Panel at offset 0.
 *
 * ContentPanel base           - embedded host Panel
 * CollapseNode *nodes         - growable arena-allocated node array
 * u32 nodeCount               - active node count
 * u32 nodeCap                 - allocated capacity of nodes array
 * u32 selectedId              - active selected nodeId (0 = none)
 * f32 indentPx                - horizontal indent per depth level
 * f32 rowHeight               - height of each tree row
 * f32 spacingHeight           - vertical gap between visible rows
 * f32 spacingWidth            - horizontal padding inside container/rows
 * utf8 fontFamily[]           - optional font family applied to row labels
 * f32 fontSize                - font size in Frame units for row labels
 * bool fontBold               - bold weight flag for row labels
 * u32 rowBgNormal             - packed RGBA8 normal row background
 * u32 rowBgHover              - packed RGBA8 hovered row background
 * u32 rowBgSelected           - packed RGBA8 selected row background
 * u32 rowBorderSelected       - packed RGBA8 selected row border
 * CollapseSelectFn onSelectCb - optional selection callback
 * any onSelectUd              - caller context forwarded to onSelectCb
 */
struct CollapseListPanel {
    ContentPanel base;
    CollapseNode *nodes;
    u32 nodeCount;
    u32 nodeCap;
    u32 selectedId;
    f32 indentPx;
    f32 rowHeight;
    f32 spacingHeight;
    f32 spacingWidth;
    utf8 fontFamily[LABEL_FAMILY_CAP];
    f32 fontSize;
    bool fontBold;
    u32 rowBgNormal;
    u32 rowBgHover;
    u32 rowBgSelected;
    u32 rowBorderSelected;
    CollapseSelectFn onSelectCb;
    any onSelectUd;
};

#endif
