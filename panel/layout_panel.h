#ifndef DARLING_PANEL_LAYOUT_PANEL_H
#define DARLING_PANEL_LAYOUT_PANEL_H

/**
 * darling/panel/layout_panel.h -- grammar-driven split-tree layout container over Panel.
 *
 * Grammar:
 * '|' slices vertically   (left | right)
 * '-' slices horizontally (top  - bottom)
 * 'N[expr]' declares group N containing sub-expression expr
 * 'N' declares a leaf panel slot N
 *
 * Examples:
 * "0[1|2]"            -- group 0 splits left=1, right=2
 * "0[1-2]|3[4|5]"     -- left group 0 (1 over 2) | right group 3 (4 beside 5)
 *
 * Rules:
 * - Operators ('|' or '-') are required between sibling items; mixing '|' and '-'
 * at the same bracket depth is rejected loudly.
 * - Group indices cannot receive leaf containers via LayoutPanel_add (rejected loudly).
 * - Anchored panels keep their fixed size along the split axis while stretching along
 * the cross axis. Unanchored panes split 50/50 by default, or by LayoutPanel_setRatio
 * in [0.0f, 1.0f] (1.0f gives 100% to the first pane and collapses the second;
 * 0.0f gives 100% to the second pane and collapses the first).
 */

#include "vex.h"
#include "panel/panel.h"

#define LAYOUT_PANEL_MAX_SLOTS    64u
#define LAYOUT_PANEL_MAX_NODES    128u
#define LAYOUT_PANEL_MAX_CHILDREN 16u

;;CLASSNAME("LayoutPanel")

/**
 * Split axis for a LayoutNode group.
 */
typedef enum LayoutAxis {
    LAYOUT_AXIS_NONE       = 0,
    LAYOUT_AXIS_VERTICAL   = 1,
    LAYOUT_AXIS_HORIZONTAL = 2
} LayoutAxis;

/**
 * Node in a parsed LayoutPanel split tree.
 *
 * bool isGroup - true for split containers, false for leaf slots
 * bool hasSlotIndex - true when assigned a numbered slot index
 * bool hasCustomRatio - true when a custom split ratio was configured
 * u32 slotIndex - declared slot index
 * LayoutAxis axis - split direction
 * f32 ratio - primary split ratio in [0.0f, 1.0f]
 * u32 children[LAYOUT_PANEL_MAX_CHILDREN] - child node indices
 * u32 childCount - number of active children
 */
typedef struct LayoutNode {
    bool isGroup;
    bool hasSlotIndex;
    bool hasCustomRatio;
    u32 slotIndex;
    LayoutAxis axis;
    f32 ratio;
    u32 children[LAYOUT_PANEL_MAX_CHILDREN];
    u32 childCount;
} LayoutNode;

/**
 * Runtime binding state for one declared slot in a LayoutPanel.
 *
 * bool declared - true when declared in the active layout grammar
 * bool isGroup - true when slot refers to a group node
 * bool anchored - true when fixed size along the split axis is preserved
 * u32 nodeIndex - backing LayoutNode index
 * Panel *panel - attached leaf Panel
 * f32 fixedWidth - captured width when attached
 * f32 fixedHeight - captured height when attached
 */
typedef struct LayoutSlotState {
    bool declared;
    bool isGroup;
    bool anchored;
    u32 nodeIndex;
    Panel *panel;
    f32 fixedWidth;
    f32 fixedHeight;
} LayoutSlotState;

/**
 * Transient parser state used by LayoutPanel_setLayout.
 *
 * const utf8 *src - input grammar string
 * bytes pos - current read offset
 * LayoutNode nodes[LAYOUT_PANEL_MAX_NODES] - parsed nodes
 * u32 nodeCount - number of parsed nodes
 * bool declared[LAYOUT_PANEL_MAX_SLOTS] - slot declaration flags
 * bool isGroup[LAYOUT_PANEL_MAX_SLOTS] - slot group flags
 * u32 slotNode[LAYOUT_PANEL_MAX_SLOTS] - slot-to-node mapping
 * bool failed - true when a parse error occurred
 */
typedef struct LayoutParseState {
    const utf8 *src;
    bytes pos;
    LayoutNode nodes[LAYOUT_PANEL_MAX_NODES];
    u32 nodeCount;
    bool declared[LAYOUT_PANEL_MAX_SLOTS];
    bool isGroup[LAYOUT_PANEL_MAX_SLOTS];
    u32 slotNode[LAYOUT_PANEL_MAX_SLOTS];
    bool failed;
} LayoutParseState;

typedef struct LayoutPanel LayoutPanel;

LayoutPanel *LayoutPanel_0();
LayoutPanel *LayoutPanel_2(f32 width, f32 height);
#define LAYOUT_PANEL_CHOOSER(_0, _1, _2, NAME, ...) NAME
#define LayoutPanel(...) LAYOUT_PANEL_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, LayoutPanel_2, LayoutPanel_0, LayoutPanel_0)(__VA_ARGS__)
fn LayoutPanel_destroy(LayoutPanel *layout);

Panel *LayoutPanel_panel(const LayoutPanel *layout);

bool LayoutPanel_setLayout(LayoutPanel *layout, const utf8 *grammar);
bool LayoutPanel_add(LayoutPanel *layout, u32 index, Panel *container);
bool LayoutPanel_setContentPanel(LayoutPanel *layout, u32 index, Panel *src);
bool LayoutPanel_setPanelAnchor(LayoutPanel *layout, u32 index, bool anchored);
bool LayoutPanel_setRatio(LayoutPanel *layout, u32 groupIndex, f32 ratio);

fn LayoutPanel_setGap(LayoutPanel *layout, f32 gap);
fn LayoutPanel_setPadding(LayoutPanel *layout, f32 padX, f32 padY);
fn LayoutPanel_layout(LayoutPanel *layout);

bool LayoutPanel_isGroup(const LayoutPanel *layout, u32 index);
bool LayoutPanel_isAnchored(const LayoutPanel *layout, u32 index);
f32 LayoutPanel_ratio(const LayoutPanel *layout, u32 groupIndex);
Panel *LayoutPanel_slot(const LayoutPanel *layout, u32 index);

#endif
