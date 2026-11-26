#ifndef DARLING_PANEL_LAYOUT_PANEL_H
#define DARLING_PANEL_LAYOUT_PANEL_H

/**
 * darling/panel/layout_panel.h -- grammar-driven multi-way split layout
 * container over Panel with interactive draggable split dividers.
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
 * - Draggable divider handles are automatically created between split children
 * and update either anchored pane sizes or split ratios live as the user drags.
 */

#include "vex.h"
#include "panel/panel.h"

#define LAYOUT_PANEL_MAX_SLOTS    64u
#define LAYOUT_PANEL_MAX_NODES    128u
#define LAYOUT_PANEL_MAX_CHILDREN 16u
#define LAYOUT_PANEL_MAX_DIVIDERS 64u
#define LAYOUT_PANEL_GRAMMAR_CAP  256u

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
    PanelHandler handler;
    f32 fixedWidth;
    f32 fixedHeight;
} LayoutSlotState;

/**
 * Transient parser state used by LayoutPanel_setLayout.
 *
 * string src - input grammar string
 * bytes pos - current read offset
 * LayoutNode nodes[LAYOUT_PANEL_MAX_NODES] - parsed nodes
 * u32 nodeCount - number of parsed nodes
 * bool declared[LAYOUT_PANEL_MAX_SLOTS] - slot declaration flags
 * bool isGroup[LAYOUT_PANEL_MAX_SLOTS] - slot group flags
 * u32 slotNode[LAYOUT_PANEL_MAX_SLOTS] - slot-to-node mapping
 * bool failed - true when a parse error occurred
 */
typedef struct LayoutParseState {
    string src;
    bytes pos;
    LayoutNode nodes[LAYOUT_PANEL_MAX_NODES];
    u32 nodeCount;
    bool declared[LAYOUT_PANEL_MAX_SLOTS];
    bool isGroup[LAYOUT_PANEL_MAX_SLOTS];
    u32 slotNode[LAYOUT_PANEL_MAX_SLOTS];
    bool failed;
} LayoutParseState;

typedef struct LayoutPanel LayoutPanel;

/**
 * Interactive draggable divider handle state for one split seam in a LayoutPanel.
 *
 * LayoutPanel *owner - owning LayoutPanel container
 * Panel *handle      - draggable divider Panel positioned on the split seam
 * u32 nodeIndex      - split group LayoutNode index
 * u32 childIndex     - left or top child index adjacent to this divider
 * LayoutAxis axis    - split direction (vertical '|' or horizontal '-')
 * f32 primarySpan    - available primary-axis span of the group during last layout
 * f32 flexSpan       - available flex-child span of the group during last layout
 * bool active        - true when divider is mounted for the current layout
 */
typedef struct LayoutDivider {
    LayoutPanel *owner;
    Panel *handle;
    u32 nodeIndex;
    u32 childIndex;
    LayoutAxis axis;
    f32 primarySpan;
    f32 flexSpan;
    bool active;
} LayoutDivider;

LayoutPanel *LayoutPanel_0();
LayoutPanel *LayoutPanel_2(f32 width, f32 height);
#define LayoutPanel(...) CONSTRUCTOR_DISPATCH(LayoutPanel, __VA_ARGS__)
fn LayoutPanel_destroy(LayoutPanel *layout);

Panel *LayoutPanel_panel(const LayoutPanel *layout);

bool LayoutPanel_setLayout(LayoutPanel *layout, string grammar);
string LayoutPanel_grammar(const LayoutPanel *layout);
bool LayoutPanel_splitSlot(LayoutPanel *layout, u32 targetSlot, LayoutAxis axis,
                           u32 newGroupSlot, u32 newLeafSlot);
bool LayoutPanel_addHandler(LayoutPanel *layout, u32 index, PanelHandler handler);
bool LayoutPanel_addPanel(LayoutPanel *layout, u32 index, Panel *container);
bool LayoutPanel_setContentHandler(LayoutPanel *layout, u32 index, PanelHandler handler);
#define LayoutPanel_add(layout, index, panelLike) \
    LayoutPanel_addHandler((layout), (index), PanelHandler_of(panelLike))
#define LayoutPanel_setContentPanel(layout, index, panelLike) \
    LayoutPanel_setContentHandler((layout), (index), PanelHandler_of(panelLike))
bool LayoutPanel_setPanelAnchor(LayoutPanel *layout, u32 index, bool anchored);
bool LayoutPanel_setRatio(LayoutPanel *layout, u32 groupIndex, f32 ratio);

fn LayoutPanel_setGap(LayoutPanel *layout, f32 gap);
fn LayoutPanel_setPadding(LayoutPanel *layout, f32 padX, f32 padY);
fn LayoutPanel_setMinPaneSize(LayoutPanel *layout, f32 minSize);
f32 LayoutPanel_minPaneSize(const LayoutPanel *layout);
fn LayoutPanel_setDividersEnabled(LayoutPanel *layout, bool enabled);
bool LayoutPanel_dividersEnabled(const LayoutPanel *layout);
fn LayoutPanel_setDividerThickness(LayoutPanel *layout, f32 thickness);
f32 LayoutPanel_dividerThickness(const LayoutPanel *layout);
fn LayoutPanel_setDividerColor(LayoutPanel *layout, u32 normalRGBA, u32 hoverRGBA);
u32 LayoutPanel_dividerCount(const LayoutPanel *layout);
Panel *LayoutPanel_divider(const LayoutPanel *layout, u32 index);
fn LayoutPanel_layout(LayoutPanel *layout);

bool LayoutPanel_isGroup(const LayoutPanel *layout, u32 index);
bool LayoutPanel_isAnchored(const LayoutPanel *layout, u32 index);
f32 LayoutPanel_ratio(const LayoutPanel *layout, u32 groupIndex);
Panel *LayoutPanel_slot(const LayoutPanel *layout, u32 index);
PanelHandler LayoutPanel_slotHandler(const LayoutPanel *layout, u32 index);
PanelKind LayoutPanel_slotKind(const LayoutPanel *layout, u32 index);
any LayoutPanel_slotInstance(const LayoutPanel *layout, u32 index);

#endif
