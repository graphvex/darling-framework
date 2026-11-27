/** darling/panel/layout_panel.c -- grammar-driven multi-way split container inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_internal.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

#define LAYOUT_DEFAULT_DIVIDER_THICKNESS 6.0f
#define LAYOUT_DEFAULT_MIN_PANE_SIZE     48.0f

_Static_assert(offsetof(LayoutPanel, base) == 0, "LayoutPanel must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * Grammar-driven multi-way split layout container inheriting Panel at offset 0.
 * Replaces SplitPanel with recursive vertical ('|') and horizontal ('-') split
 * grammars, numbered slot handler indices, anchored panes, custom split ratios,
 * dynamic slot splitting, and interactive draggable split dividers.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LayoutPanel (panel/layout_panel.c)
 * ============================================================================
 * Parses split-tree grammar strings into LayoutNode trees, solves child Panel
 * rectangles on layout passes, and manages interactive draggable divider
 * handles across every split seam.
 *
 * --CONSTRUCTORS-------------------------
 * public   LayoutPanel(...)                  0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   LayoutPanel_setLayout             parses split grammar into nodes
 * public   LayoutPanel_splitSlot             dynamically splits an existing leaf slot
 * public   LayoutPanel_add/setContentPanel   binds a Panel to a leaf slot
 * public   LayoutPanel_layout                solves pane rects and dividers
 * public   LayoutPanel_destroy               destroys detached LayoutPanel
 *
 * --GETTERS------------------------------
 * public   LayoutPanel_panel/slot            host and slot Panel accessors
 * public   LayoutPanel_grammar               active grammar string
 * public   LayoutPanel_minPaneSize           minimum draggable pane dimension
 * public   LayoutPanel_isGroup/isAnchored    slot metadata queries
 * public   LayoutPanel_ratio                 group split ratio query
 * public   LayoutPanel_dividersEnabled       divider enabled state
 * public   LayoutPanel_dividerThickness      divider grab thickness
 * public   LayoutPanel_dividerCount/divider  active divider handles
 *
 * --SETTERS------------------------------
 * public   LayoutPanel_setPanelAnchor        toggles fixed-axis anchoring
 * public   LayoutPanel_setRatio              sets group primary split ratio
 * public   LayoutPanel_setGap/setPadding     sets sibling gap and outer pad
 * public   LayoutPanel_setMinPaneSize        sets minimum pane clamp
 * public   LayoutPanel_setDividersEnabled    enables or hides split dividers
 * public   LayoutPanel_setDividerThickness   sets divider grab thickness
 * public   LayoutPanel_setDividerColor       sets normal and hover colors
 * ============================================================================
 */

;;LAYERS
/**
 * <split dividers (draggable handles)>
 * <slot child panels (in declaration order)>
 * <panel>
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static Panel *LayoutPanel_panelField(const LayoutPanel *lp)
{
    if (!lp)
        return nullptr;

    return (Panel*) &(*lp).base;
}

;;GETTER
static f32 LayoutPanel_minPaneSizeField(const LayoutPanel *lp)
{
    if (!lp || (*lp).minPaneSize <= 0.0f)
        return LAYOUT_DEFAULT_MIN_PANE_SIZE;

    return (*lp).minPaneSize;
}

;;SETTER
static fn LayoutPanel_setMinPaneSizeField(LayoutPanel *lp, f32 minSize)
{
    if (!lp)
        return;

    (*lp).minPaneSize = minSize >= 16.0f ? minSize : 16.0f;
}

;;GETTER
static string LayoutPanel_grammarField(const LayoutPanel *lp)
{
    if (!lp)
        return "";

    return (*lp).grammarText;
}

;;SETTER
static fn LayoutPanel_setGrammarField(LayoutPanel *lp, string grammar)
{
    if (!lp)
        return;

    if (!grammar) {
        (*lp).grammarText[0] = '\0';
        return;
    }

    bytes len = strlen(grammar);
    if (len >= LAYOUT_PANEL_GRAMMAR_CAP)
        len = LAYOUT_PANEL_GRAMMAR_CAP - 1u;

    for (bytes i = 0u; i < len; i++)
        (*lp).grammarText[i] = grammar[i];

    (*lp).grammarText[len] = '\0';
}
;;SETTER
static fn LayoutPanel_setNodeCountField(LayoutPanel *lp, u32 n)
{
    if (lp)
        (*lp).nodeCount = n;
}
;;GETTER
static i32 LayoutPanel_rootNodeField(const LayoutPanel *lp)
{
    return lp ? (*lp).rootNode : -1;
}
;;SETTER
static fn LayoutPanel_setRootNodeField(LayoutPanel *lp, i32 r)
{
    if (lp)
        (*lp).rootNode = r;
}
;;GETTER
static f32 LayoutPanel_gapField(const LayoutPanel *lp)
{
    return lp ? (*lp).gap : 0.0f;
}
;;SETTER
static fn LayoutPanel_setGapField(LayoutPanel *lp, f32 g)
{
    if (lp)
        (*lp).gap = g;
}
;;GETTER
static f32 LayoutPanel_padXField(const LayoutPanel *lp)
{
    return lp ? (*lp).padX : 0.0f;
}
;;GETTER
static f32 LayoutPanel_padYField(const LayoutPanel *lp)
{
    return lp ? (*lp).padY : 0.0f;
}
;;SETTER
static fn LayoutPanel_setPadFields(LayoutPanel *lp, f32 px, f32 py) {
    if (!lp)
        return;
    (*lp).padX = px;
    (*lp).padY = py;
}
;;GETTER
static bool LayoutPanel_dividersEnabledField(const LayoutPanel *lp)
{
    return lp ? (*lp).dividersEnabled : false;
}
;;SETTER
static fn LayoutPanel_setDividersEnabledField(LayoutPanel *lp, bool enabled)
{
    if (lp)
        (*lp).dividersEnabled = enabled;
}
;;GETTER
static f32 LayoutPanel_dividerThicknessField(const LayoutPanel *lp)
{
    return lp ? (*lp).dividerThickness : LAYOUT_DEFAULT_DIVIDER_THICKNESS;
}
;;SETTER
static fn LayoutPanel_setDividerThicknessField(LayoutPanel *lp, f32 thick)
{
    if (lp)
        (*lp).dividerThickness = thick > 1.0f ? thick : 1.0f;
}
;;GETTER
static u32 LayoutPanel_dividerColorField(const LayoutPanel *lp)
{
    return lp ? (*lp).dividerColorRGBA : ColorRGBA_pack(68u, 92u, 134u, 150u);
}
;;GETTER
static u32 LayoutPanel_dividerHoverField(const LayoutPanel *lp)
{
    return lp ? (*lp).dividerHoverRGBA : ColorRGBA_pack(120u, 178u, 255u, 255u);
}
;;SETTER
static fn LayoutPanel_setDividerColorsField(LayoutPanel *lp, u32 normalRGBA, u32 hoverRGBA) {
    if (!lp)
        return;
    (*lp).dividerColorRGBA = normalRGBA;
    (*lp).dividerHoverRGBA = hoverRGBA;
}
;;GETTER
static u32 LayoutPanel_dividerCountField(const LayoutPanel *lp)
{
    return lp ? (*lp).dividerCount : 0u;
}
;;SETTER
static fn LayoutPanel_setDividerCountField(LayoutPanel *lp, u32 n)
{
    if (lp)
        (*lp).dividerCount = n;
}
;;GETTER
static LayoutDivider *LayoutPanel_dividerMut(LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_DIVIDERS) ? &(*lp).dividers[idx] : nullptr;
}
;;GETTER
static const LayoutDivider *LayoutPanel_dividerConst(const LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_DIVIDERS) ? &(*lp).dividers[idx] : nullptr;
}
;;GETTER
static LayoutNode *LayoutPanel_nodeMut(LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_NODES) ? &(*lp).nodes[idx] : nullptr;
}
;;GETTER
static const LayoutNode *LayoutPanel_nodeConst(const LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_NODES) ? &(*lp).nodes[idx] : nullptr;
}
;;GETTER
static LayoutSlotState *LayoutPanel_slotMut(LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_SLOTS) ? &(*lp).slots[idx] : nullptr;
}
;;GETTER
static const LayoutSlotState *LayoutPanel_slotConst(const LayoutPanel *lp, u32 idx) {
    return (lp && idx < LAYOUT_PANEL_MAX_SLOTS) ? &(*lp).slots[idx] : nullptr;
}

;;GETTER
static LayoutPanel *LayoutDivider_owner(const LayoutDivider *d)
{
    return d ? (*d).owner : nullptr;
}
;;GETTER
static Panel *LayoutDivider_handle(const LayoutDivider *d)
{
    return d ? (*d).handle : nullptr;
}
;;GETTER
static u32 LayoutDivider_nodeIndex(const LayoutDivider *d)
{
    return d ? (*d).nodeIndex : 0u;
}
;;GETTER
static u32 LayoutDivider_childIndex(const LayoutDivider *d)
{
    return d ? (*d).childIndex : 0u;
}
;;GETTER
static LayoutAxis LayoutDivider_axis(const LayoutDivider *d)
{
    return d ? (*d).axis : LAYOUT_AXIS_NONE;
}
;;GETTER
static f32 LayoutDivider_primarySpan(const LayoutDivider *d)
{
    return d ? (*d).primarySpan : 0.0f;
}
;;GETTER
static f32 LayoutDivider_flexSpan(const LayoutDivider *d)
{
    return d ? (*d).flexSpan : 0.0f;
}
;;GETTER
static bool LayoutDivider_active(const LayoutDivider *d)
{
    return d ? (*d).active : false;
}
;;SETTER
static fn LayoutDivider_setBinding(LayoutDivider *d, LayoutPanel *owner, Panel *handle,
                                   u32 nodeIdx, u32 childIdx, LayoutAxis axis,
                                   f32 primarySpan, f32 flexSpan, bool active) {
    if (!d)
        return;
    (*d).owner = owner;
    (*d).handle = handle;
    (*d).nodeIndex = nodeIdx;
    (*d).childIndex = childIdx;
    (*d).axis = axis;
    (*d).primarySpan = primarySpan;
    (*d).flexSpan = flexSpan;
    (*d).active = active;
}
;;SETTER
static fn LayoutDivider_setActive(LayoutDivider *d, bool active)
{
    if (d)
        (*d).active = active;
}

;;GETTER
static bool LayoutNode_isGroup(const LayoutNode *n)
{
    return n ? (*n).isGroup : false;
}
;;GETTER
static bool LayoutNode_hasSlot(const LayoutNode *n)
{
    return n ? (*n).hasSlotIndex : false;
}
;;GETTER
static bool LayoutNode_hasCustomRatio(const LayoutNode *n)
{
    return n ? (*n).hasCustomRatio : false;
}
;;GETTER
static u32 LayoutNode_slotIndex(const LayoutNode *n)
{
    return n ? (*n).slotIndex : 0u;
}
;;GETTER
static LayoutAxis LayoutNode_axis(const LayoutNode *n)
{
    return n ? (*n).axis : LAYOUT_AXIS_NONE;
}
;;GETTER
static f32 LayoutNode_ratio(const LayoutNode *n)
{
    return n ? (*n).ratio : 0.5f;
}
;;GETTER
static u32 LayoutNode_childCount(const LayoutNode *n)
{
    return n ? (*n).childCount : 0u;
}
;;GETTER
static u32 LayoutNode_childAt(const LayoutNode *n, u32 i) {
    return (n && i < (*n).childCount) ? (*n).children[i] : 0u;
}
;;SETTER
static fn LayoutNode_setInit(LayoutNode *n, bool isGroup, bool hasSlot, u32 slotIdx, LayoutAxis axis) {
    if (!n)
        return;
    (*n).isGroup = isGroup;
    (*n).hasSlotIndex = hasSlot;
    (*n).hasCustomRatio = false;
    (*n).slotIndex = slotIdx;
    (*n).axis = axis;
    (*n).ratio = 0.5f;
    (*n).childCount = 0u;
}
;;SETTER
static fn LayoutNode_setAxis(LayoutNode *n, LayoutAxis axis)
{
    if (n)
        (*n).axis = axis;
}
;;SETTER
static fn LayoutNode_setRatio(LayoutNode *n, f32 ratio) {
    if (!n)
        return;
    (*n).ratio = ratio;
    (*n).hasCustomRatio = true;
}
;;SETTER
static fn LayoutNode_setChildAt(LayoutNode *n, u32 idx, u32 childIdx) {
    if (!n || idx >= LAYOUT_PANEL_MAX_CHILDREN)
        return;
    (*n).children[idx] = childIdx;
    (*n).childCount = idx + 1u;
}

static bool layoutNodeAddChild(LayoutNode *n, u32 childIdx) {
    u32 count = LayoutNode_childCount(n);
    if (!n || count >= LAYOUT_PANEL_MAX_CHILDREN)
        return false;
    LayoutNode_setChildAt(n, count, childIdx);
    return true;
}

;;GETTER
static bool LayoutSlot_declared(const LayoutSlotState *s)
{
    return s ? (*s).declared : false;
}
;;GETTER
static bool LayoutSlot_isGroup(const LayoutSlotState *s)
{
    return s ? (*s).isGroup : false;
}
;;GETTER
static bool LayoutSlot_anchored(const LayoutSlotState *s)
{
    return s ? (*s).anchored : false;
}
;;GETTER
static u32 LayoutSlot_nodeIndex(const LayoutSlotState *s)
{
    return s ? (*s).nodeIndex : 0u;
}
;;GETTER
static Panel *LayoutSlot_panel(const LayoutSlotState *s)
{
    return s ? (*s).panel : nullptr;
}
;;GETTER
static PanelHandler LayoutSlot_handler(const LayoutSlotState *s) {
    PanelHandler empty = { nullptr, nullptr, PANEL_KIND_NONE };
    return s ? (*s).handler : empty;
}
;;GETTER
static f32 LayoutSlot_fixedW(const LayoutSlotState *s)
{
    return s ? (*s).fixedWidth : 0.0f;
}
;;GETTER
static f32 LayoutSlot_fixedH(const LayoutSlotState *s)
{
    return s ? (*s).fixedHeight : 0.0f;
}
;;SETTER
static fn LayoutSlot_setDeclared(LayoutSlotState *s, bool declared, bool isGroup, u32 nodeIdx) {
    if (!s)
        return;
    (*s).declared = declared;
    (*s).isGroup = isGroup;
    (*s).nodeIndex = nodeIdx;
}
;;SETTER
static fn LayoutSlot_setAnchored(LayoutSlotState *s, bool anchored)
{
    if (s)
        (*s).anchored = anchored;
}
;;SETTER
static fn LayoutSlot_setHandler(LayoutSlotState *s, PanelHandler h, f32 fw, f32 fh) {
    if (!s)
        return;
    (*s).panel = h.panel;
    (*s).handler = h;
    (*s).fixedWidth = fw;
    (*s).fixedHeight = fh;
}
;;SETTER
static fn LayoutSlot_setFixedSize(LayoutSlotState *s, f32 fw, f32 fh) {
    if (!s)
        return;
    (*s).fixedWidth = fw;
    (*s).fixedHeight = fh;
}

;;GETTER
static string LayoutParse_src(const LayoutParseState *ps)
{
    return ps ? (*ps).src : nullptr;
}
;;GETTER
static bytes LayoutParse_pos(const LayoutParseState *ps)
{
    return ps ? (*ps).pos : 0u;
}
;;SETTER
static fn LayoutParse_setPos(LayoutParseState *ps, bytes pos)
{
    if (ps)
        (*ps).pos = pos;
}
;;GETTER
static u32 LayoutParse_nodeCount(const LayoutParseState *ps)
{
    return ps ? (*ps).nodeCount : 0u;
}
;;SETTER
static fn LayoutParse_setNodeCount(LayoutParseState *ps, u32 n)
{
    if (ps)
        (*ps).nodeCount = n;
}
;;GETTER
static LayoutNode *LayoutParse_nodeMut(LayoutParseState *ps, u32 idx) {
    return (ps && idx < LAYOUT_PANEL_MAX_NODES) ? &(*ps).nodes[idx] : nullptr;
}
;;GETTER
static bool LayoutParse_declared(const LayoutParseState *ps, u32 slot) {
    return (ps && slot < LAYOUT_PANEL_MAX_SLOTS) ? (*ps).declared[slot] : false;
}
;;GETTER
static bool LayoutParse_isGroup(const LayoutParseState *ps, u32 slot) {
    return (ps && slot < LAYOUT_PANEL_MAX_SLOTS) ? (*ps).isGroup[slot] : false;
}
;;GETTER
static u32 LayoutParse_slotNode(const LayoutParseState *ps, u32 slot) {
    return (ps && slot < LAYOUT_PANEL_MAX_SLOTS) ? (*ps).slotNode[slot] : 0u;
}
;;SETTER
static fn LayoutParse_setSlot(LayoutParseState *ps, u32 slot, bool isGroup, u32 nodeIdx) {
    if (!ps || slot >= LAYOUT_PANEL_MAX_SLOTS)
        return;
    (*ps).declared[slot] = true;
    (*ps).isGroup[slot] = isGroup;
    (*ps).slotNode[slot] = nodeIdx;
}
;;GETTER
static bool LayoutParse_failed(const LayoutParseState *ps)
{
    return ps ? (*ps).failed : true;
}
;;SETTER
static fn LayoutParse_setFailed(LayoutParseState *ps, bool v)
{
    if (ps)
        (*ps).failed = v;
}
;;SETTER
static fn LayoutParse_setSource(LayoutParseState *ps, string src) {
    if (!ps)
        return;
    (*ps).src = src;
    (*ps).pos = 0u;
}

/** ---------------------------------------------------------------- Grammar parser */

static fn psSkipSpaces(LayoutParseState *ps) {
    string src = LayoutParse_src(ps);
    bytes pos = LayoutParse_pos(ps);
    while (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\n' || src[pos] == '\r')
        pos = pos + 1u;
    LayoutParse_setPos(ps, pos);
}

static utf8 psPeek(const LayoutParseState *ps) {
    string src = LayoutParse_src(ps);
    return src ? src[LayoutParse_pos(ps)] : '\0';
}

static i32 psAllocNode(LayoutParseState *ps, bool isGroup, bool hasSlot, u32 slotIdx, LayoutAxis axis) {
    u32 count = LayoutParse_nodeCount(ps);
    if (count >= LAYOUT_PANEL_MAX_NODES) {
        fprint(stderr, "LayoutPanel_setLayout: exceeded max node limit ", (u32) LAYOUT_PANEL_MAX_NODES);
        LayoutParse_setFailed(ps, true);
        return -1;
    }
    LayoutNode_setInit(LayoutParse_nodeMut(ps, count), isGroup, hasSlot, slotIdx, axis);
    LayoutParse_setNodeCount(ps, count + 1u);
    return (i32) count;
}

static bool psParseNumber(LayoutParseState *ps, u32 *outValue) {
    psSkipSpaces(ps);
    string src = LayoutParse_src(ps);
    bytes pos = LayoutParse_pos(ps);
    if (src[pos] < '0' || src[pos] > '9')
        return false;

    u32 val = 0u;
    while (src[pos] >= '0' && src[pos] <= '9') {
        u32 digit = (u32) (src[pos] - '0');
        if (val > 100000u) {
            fprint(stderr, "LayoutPanel_setLayout: slot index overflow at pos ", pos);
            LayoutParse_setFailed(ps, true);
            return false;
        }
        val = val * 10u + digit;
        pos = pos + 1u;
    }
    LayoutParse_setPos(ps, pos);
    if (val >= LAYOUT_PANEL_MAX_SLOTS) {
        fprint(stderr, "LayoutPanel_setLayout: slot index ", val, " exceeds max ", (u32) (LAYOUT_PANEL_MAX_SLOTS - 1u));
        LayoutParse_setFailed(ps, true);
        return false;
    }
    *outValue = val;
    return true;
}

static i32 psParseExpr(LayoutParseState *ps, bool insideBrackets);

static i32 psParseItem(LayoutParseState *ps) {
    psSkipSpaces(ps);
    u32 slot = 0u;
    if (!psParseNumber(ps, &slot)) {
        if (!LayoutParse_failed(ps)) {
            fprint(stderr, "LayoutPanel_setLayout: expected panel index at pos ", LayoutParse_pos(ps));
            LayoutParse_setFailed(ps, true);
        }
        return -1;
    }
    if (LayoutParse_declared(ps, slot)) {
        fprint(stderr, "LayoutPanel_setLayout: duplicate slot index ", slot);
        LayoutParse_setFailed(ps, true);
        return -1;
    }

    psSkipSpaces(ps);
    if (psPeek(ps) == '[') {
        LayoutParse_setPos(ps, LayoutParse_pos(ps) + 1u);
        i32 groupIdx = psAllocNode(ps, true, true, slot, LAYOUT_AXIS_NONE);
        if (groupIdx < 0)
            return -1;
        LayoutParse_setSlot(ps, slot, true, (u32) groupIdx);

        psSkipSpaces(ps);
        if (psPeek(ps) == ']') {
            fprint(stderr, "LayoutPanel_setLayout: empty group ", slot, "[]");
            LayoutParse_setFailed(ps, true);
            return -1;
        }

        i32 inner = psParseExpr(ps, true);
        if (inner < 0 || LayoutParse_failed(ps))
            return -1;

        psSkipSpaces(ps);
        if (psPeek(ps) != ']') {
            fprint(stderr, "LayoutPanel_setLayout: expected ']' to close group ", slot, " at pos ", LayoutParse_pos(ps));
            LayoutParse_setFailed(ps, true);
            return -1;
        }
        LayoutParse_setPos(ps, LayoutParse_pos(ps) + 1u);

        LayoutNode *innerNode = LayoutParse_nodeMut(ps, (u32) inner);
        LayoutNode *groupNode = LayoutParse_nodeMut(ps, (u32) groupIdx);
        if (LayoutNode_isGroup(innerNode) && !LayoutNode_hasSlot(innerNode)) {
            LayoutNode_setAxis(groupNode, LayoutNode_axis(innerNode));
            u32 cc = LayoutNode_childCount(innerNode);
            for (u32 i = 0u; i < cc; i++) {
                if (!layoutNodeAddChild(groupNode, LayoutNode_childAt(innerNode, i))) {
                    fprint(stderr, "LayoutPanel_setLayout: too many children in group ", slot);
                    LayoutParse_setFailed(ps, true);
                    return -1;
                }
            }
        } else {
            LayoutNode_setAxis(groupNode, LAYOUT_AXIS_VERTICAL);
            if (!layoutNodeAddChild(groupNode, (u32) inner)) {
                LayoutParse_setFailed(ps, true);
                return -1;
            }
        }
        return groupIdx;
    }

    i32 leafIdx = psAllocNode(ps, false, true, slot, LAYOUT_AXIS_NONE);
    if (leafIdx < 0)
        return -1;
    LayoutParse_setSlot(ps, slot, false, (u32) leafIdx);
    return leafIdx;
}

static i32 psParseExpr(LayoutParseState *ps, bool insideBrackets) {
    i32 first = psParseItem(ps);
    if (first < 0 || LayoutParse_failed(ps))
        return -1;

    LayoutAxis axis = LAYOUT_AXIS_NONE;
    i32 containerIdx = -1;

    while (true) {
        psSkipSpaces(ps);
        utf8 ch = psPeek(ps);
        if (ch == '\0' || (insideBrackets && ch == ']'))
            break;

        LayoutAxis opAxis = LAYOUT_AXIS_NONE;
        if (ch == '|')
            opAxis = LAYOUT_AXIS_VERTICAL;
        else if (ch == '-')
            opAxis = LAYOUT_AXIS_HORIZONTAL;
        else {
            fprint(stderr, "LayoutPanel_setLayout: expected '|' or '-' between panels at pos ", LayoutParse_pos(ps));
            LayoutParse_setFailed(ps, true);
            return -1;
        }

        if (axis != LAYOUT_AXIS_NONE && axis != opAxis) {
            fprint(stderr, "LayoutPanel_setLayout: cannot mix '|' and '-' at the same level (use brackets) at pos ", LayoutParse_pos(ps));
            LayoutParse_setFailed(ps, true);
            return -1;
        }
        axis = opAxis;
        LayoutParse_setPos(ps, LayoutParse_pos(ps) + 1u);

        if (containerIdx < 0) {
            containerIdx = psAllocNode(ps, true, false, 0u, axis);
            if (containerIdx < 0)
                return -1;
            if (!layoutNodeAddChild(LayoutParse_nodeMut(ps, (u32) containerIdx), (u32) first)) {
                LayoutParse_setFailed(ps, true);
                return -1;
            }
        }

        i32 next = psParseItem(ps);
        if (next < 0 || LayoutParse_failed(ps))
            return -1;
        if (!layoutNodeAddChild(LayoutParse_nodeMut(ps, (u32) containerIdx), (u32) next)) {
            fprint(stderr, "LayoutPanel_setLayout: exceeded max children per split (", (u32) LAYOUT_PANEL_MAX_CHILDREN, ")");
            LayoutParse_setFailed(ps, true);
            return -1;
        }
    }

    return containerIdx >= 0 ? containerIdx : first;
}

/** ---------------------------------------------------------------- Draggable split dividers */

static bool nodeIsAnchored(const LayoutPanel *lp, u32 nodeIdx);

/**
 * Adjusts an anchored slot's fixed primary-axis dimension by delta, clamped
 * within the group's available primary span.
 * @param lp          owning LayoutPanel
 * @param childNode   anchored child node index
 * @param axis        split axis
 * @param delta       signed drag delta in Frame units
 * @param primarySpan total primary-axis span of the split group
 * @return true if an anchored leaf slot was adjusted
 */
static bool layoutAdjustAnchoredChild(LayoutPanel *lp, u32 childNode, LayoutAxis axis,
                                      f32 delta, f32 primarySpan) {
    const LayoutNode *cn = LayoutPanel_nodeConst(lp, childNode);
    if (!cn || LayoutNode_isGroup(cn) || !LayoutNode_hasSlot(cn))
        return false;
    LayoutSlotState *slot = LayoutPanel_slotMut(lp, LayoutNode_slotIndex(cn));
    if (!slot || !LayoutSlot_anchored(slot))
        return false;

    f32 minPane = LayoutPanel_minPaneSizeField(lp);
    f32 maxSpan = primarySpan - minPane;
    if (maxSpan < minPane)
        maxSpan = minPane;

    f32 fw = LayoutSlot_fixedW(slot);
    f32 fh = LayoutSlot_fixedH(slot);
    if (axis == LAYOUT_AXIS_VERTICAL) {
        fw += delta;
        if (fw < minPane)
            fw = minPane;
        if (fw > maxSpan)
            fw = maxSpan;
    } else {
        fh += delta;
        if (fh < minPane)
            fh = minPane;
        if (fh > maxSpan)
            fh = maxSpan;
    }
    LayoutSlot_setFixedSize(slot, fw, fh);
    return true;
}

/**
 * Drag callback bound to each LayoutPanel split divider handle. Updates either
 * an adjacent anchored pane's fixed size or the split group's ratio, then
 * re-solves layout so panes and divider stay synchronized.
 * @param panel    dragged divider handle Panel
 * @param dx       horizontal pointer drag delta in Frame units
 * @param dy       vertical pointer drag delta in Frame units
 * @param userdata owning LayoutDivider pointer
 */
static fn layoutOnDividerDrag([[maybe_unused]] Panel *panel, f32 dx, f32 dy, any userdata) {
    LayoutDivider *div = (LayoutDivider*) userdata;
    if (!div || !LayoutDivider_active(div))
        return;
    LayoutPanel *lp = LayoutDivider_owner(div);
    if (!lp)
        return;

    LayoutAxis axis = LayoutDivider_axis(div);
    f32 delta = axis == LAYOUT_AXIS_VERTICAL ? dx : dy;
    if (delta == 0.0f) {
        LayoutPanel_layout(lp);
        return;
    }

    LayoutNode *node = LayoutPanel_nodeMut(lp, LayoutDivider_nodeIndex(div));
    if (!node || !LayoutNode_isGroup(node))
        return;
    u32 ci = LayoutDivider_childIndex(div);
    if (ci + 1u >= LayoutNode_childCount(node))
        return;

    u32 leftNode = LayoutNode_childAt(node, ci);
    u32 rightNode = LayoutNode_childAt(node, ci + 1u);
    f32 primarySpan = LayoutDivider_primarySpan(div);

    if (nodeIsAnchored(lp, leftNode) &&
        layoutAdjustAnchoredChild(lp, leftNode, axis, delta, primarySpan)) {
        LayoutPanel_layout(lp);
        return;
    }
    if (nodeIsAnchored(lp, rightNode) &&
        layoutAdjustAnchoredChild(lp, rightNode, axis, -delta, primarySpan)) {
        LayoutPanel_layout(lp);
        return;
    }

    f32 flexSpan = LayoutDivider_flexSpan(div);
    if (flexSpan > 1e-4f) {
        f32 nextRatio = LayoutNode_ratio(node) + (delta / flexSpan);
        if (nextRatio < 0.05f)
            nextRatio = 0.05f;
        if (nextRatio > 0.95f)
            nextRatio = 0.95f;
        LayoutNode_setRatio(node, nextRatio);
    }
    LayoutPanel_layout(lp);
}

/**
 * Hides all existing divider handles prior to a layout pass or grammar swap.
 * @param lp target LayoutPanel
 */
static fn layoutResetActiveDividers(LayoutPanel *lp) {
    u32 n = LayoutPanel_dividerCountField(lp);
    for (u32 i = 0u; i < n; i++) {
        LayoutDivider *d = LayoutPanel_dividerMut(lp, i);
        LayoutDivider_setActive(d, false);
        Panel *h = LayoutDivider_handle(d);
        if (h)
            Panel_setVisible(h, false);
    }
}

/**
 * Acquires or reuses a draggable divider handle Panel for the split seam
 * between childIndex and childIndex + 1 of nodeIdx, positioning it above
 * slot child panels.
 * @param lp          owning LayoutPanel
 * @param slotCursor  in-out counter of dividers placed during this layout pass
 * @param nodeIdx     split group LayoutNode index
 * @param childIdx    left/top child index adjacent to this seam
 * @param axis        split axis
 * @param x           divider X offset inside host
 * @param y           divider Y offset inside host
 * @param w           divider width in Frame units
 * @param h           divider height in Frame units
 * @param primarySpan total primary-axis span of the split group
 * @param flexSpan    available flex-child primary-axis span of the split group
 */
static fn layoutPlaceDivider(LayoutPanel *lp, u32 *slotCursor, u32 nodeIdx, u32 childIdx,
                             LayoutAxis axis, f32 x, f32 y, f32 w, f32 h,
                             f32 primarySpan, f32 flexSpan) {
    if (!lp || !slotCursor || !LayoutPanel_dividersEnabledField(lp))
        return;
    u32 idx = *slotCursor;
    if (idx >= LAYOUT_PANEL_MAX_DIVIDERS)
        return;

    Panel *host = LayoutPanel_panelField(lp);
    LayoutDivider *div = LayoutPanel_dividerMut(lp, idx);
    Panel *handle = LayoutDivider_handle(div);
    if (!handle) {
        handle = Panel(w, h);
        if (!handle || !Panel_add(host, handle)) {
            Panel_destroy(handle);
            return;
        }
        Panel_setDraggable(handle, true);
        Panel_onDrag(handle, layoutOnDividerDrag, div);
        if (idx >= LayoutPanel_dividerCountField(lp))
            LayoutPanel_setDividerCountField(lp, idx + 1u);
    }

    LayoutDivider_setBinding(div, lp, handle, nodeIdx, childIdx, axis, primarySpan, flexSpan, true);
    Panel_setAnchor(handle, PART_TOP_LEFT);
    Panel_setPivot(handle, PART_TOP_LEFT);
    Panel_setOffset(handle, x, y);
    Panel_setSize(handle, w, h);
    Panel_setRadius(handle, 0.0f);
    Panel_setBackground(handle, LayoutPanel_dividerColorField(lp));
    Panel_setHoverStyle(handle, LayoutPanel_dividerHoverField(lp), 1.5f, 0.0f);
    Panel_setVisible(handle, true);
    Panel_reorderChild(host, handle, Panel_childCount(host) - 1);
    *slotCursor = idx + 1u;
}

/** ---------------------------------------------------------------- Layout solver */

static f32 nodePreferredAxisSize(const LayoutPanel *lp, u32 nodeIdx, LayoutAxis axis) {
    const LayoutNode *node = LayoutPanel_nodeConst(lp, nodeIdx);
    if (!node)
        return 0.0f;

    if (!LayoutNode_isGroup(node)) {
        const LayoutSlotState *s = LayoutPanel_slotConst(lp, LayoutNode_slotIndex(node));
        if (!s)
            return 0.0f;
        return axis == LAYOUT_AXIS_VERTICAL ? LayoutSlot_fixedW(s) : LayoutSlot_fixedH(s);
    }

    u32 cc = LayoutNode_childCount(node);
    f32 gap = LayoutPanel_gapField(lp);
    f32 total = 0.0f;
    for (u32 i = 0u; i < cc; i++) {
        f32 sz = nodePreferredAxisSize(lp, LayoutNode_childAt(node, i), axis);
        if (LayoutNode_axis(node) == axis) {
            total += sz;
            if (i > 0u)
                total += gap;
        } else if (sz > total) {
            total = sz;
        }
    }
    return total;
}

static bool nodeIsAnchored(const LayoutPanel *lp, u32 nodeIdx) {
    const LayoutNode *node = LayoutPanel_nodeConst(lp, nodeIdx);
    if (!node || !LayoutNode_hasSlot(node))
        return false;
    const LayoutSlotState *s = LayoutPanel_slotConst(lp, LayoutNode_slotIndex(node));
    return LayoutSlot_anchored(s);
}

static fn layoutNodeRect(LayoutPanel *lp, u32 nodeIdx, f32 x, f32 y, f32 w, f32 h, u32 *divCursor) {
    const LayoutNode *node = LayoutPanel_nodeConst(lp, nodeIdx);
    if (!node)
        return;
    if (w < 0.0f)
        w = 0.0f;
    if (h < 0.0f)
        h = 0.0f;

    if (!LayoutNode_isGroup(node)) {
        const LayoutSlotState *s = LayoutPanel_slotConst(lp, LayoutNode_slotIndex(node));
        Panel *p = LayoutSlot_panel(s);
        if (!p)
            return;

        Panel_setFillParent(p, false);
        Panel_setSticky(p, 0u);
        Panel_setAnchor(p, PART_TOP_LEFT);
        Panel_setPivot(p, PART_TOP_LEFT);
        Panel_setOffset(p, x, y);
        Panel_setSize(p, w, h);
        return;
    }

    u32 cc = LayoutNode_childCount(node);
    if (cc == 0u)
        return;

    LayoutAxis axis = LayoutNode_axis(node);
    f32 gap = LayoutPanel_gapField(lp);
    f32 totalGap = cc > 1u ? gap * (f32) (cc - 1u) : 0.0f;
    f32 totalPrimary = (axis == LAYOUT_AXIS_VERTICAL ? w : h) - totalGap;
    if (totalPrimary < 0.0f)
        totalPrimary = 0.0f;

    f32 sizes[LAYOUT_PANEL_MAX_CHILDREN];
    bool anchored[LAYOUT_PANEL_MAX_CHILDREN];
    f32 anchoredSum = 0.0f;
    u32 flexCount = 0u;

    for (u32 i = 0u; i < cc; i++) {
        u32 childIdx = LayoutNode_childAt(node, i);
        anchored[i] = nodeIsAnchored(lp, childIdx);
        if (anchored[i]) {
            f32 pref = nodePreferredAxisSize(lp, childIdx, axis);
            if (pref < 0.0f)
                pref = 0.0f;
            sizes[i] = pref;
            anchoredSum += pref;
        } else {
            sizes[i] = 0.0f;
            flexCount = flexCount + 1u;
        }
    }

    if (anchoredSum > totalPrimary && anchoredSum > 0.0f) {
        f32 scale = totalPrimary / anchoredSum;
        for (u32 i = 0u; i < cc; i++) {
            if (anchored[i])
                sizes[i] = sizes[i] * scale;
        }
        anchoredSum = totalPrimary;
    }

    f32 rem = totalPrimary - anchoredSum;
    if (rem < 0.0f)
        rem = 0.0f;

    if (flexCount == 1u) {
        for (u32 i = 0u; i < cc; i++) {
            if (!anchored[i])
                sizes[i] = rem;
        }
    } else if (flexCount == 2u) {
        f32 r = LayoutNode_ratio(node);
        bool firstAssigned = false;
        for (u32 i = 0u; i < cc; i++) {
            if (anchored[i])
                continue;
            if (!firstAssigned) {
                sizes[i] = rem * r;
                firstAssigned = true;
            } else {
                sizes[i] = rem * (1.0f - r);
            }
        }
    } else if (flexCount > 2u) {
        if (LayoutNode_hasCustomRatio(node)) {
            f32 r = LayoutNode_ratio(node);
            f32 restShare = (rem * (1.0f - r)) / (f32) (flexCount - 1u);
            bool firstAssigned = false;
            for (u32 i = 0u; i < cc; i++) {
                if (anchored[i])
                    continue;
                if (!firstAssigned) {
                    sizes[i] = rem * r;
                    firstAssigned = true;
                } else {
                    sizes[i] = restShare;
                }
            }
        } else {
            f32 each = rem / (f32) flexCount;
            for (u32 i = 0u; i < cc; i++) {
                if (!anchored[i])
                    sizes[i] = each;
            }
        }
    }

    f32 barThick = gap > LayoutPanel_dividerThicknessField(lp)
        ? gap
        : LayoutPanel_dividerThicknessField(lp);
    f32 cursor = axis == LAYOUT_AXIS_VERTICAL ? x : y;
    for (u32 i = 0u; i < cc; i++) {
        u32 childIdx = LayoutNode_childAt(node, i);
        if (axis == LAYOUT_AXIS_VERTICAL) {
            layoutNodeRect(lp, childIdx, cursor, y, sizes[i], h, divCursor);
            if (i + 1u < cc && h > 0.0f) {
                f32 seamX = cursor + sizes[i] + gap * 0.5f - barThick * 0.5f;
                layoutPlaceDivider(lp, divCursor, nodeIdx, i, axis,
                                   seamX, y, barThick, h, totalPrimary, rem);
            }
        } else {
            layoutNodeRect(lp, childIdx, x, cursor, w, sizes[i], divCursor);
            if (i + 1u < cc && w > 0.0f) {
                f32 seamY = cursor + sizes[i] + gap * 0.5f - barThick * 0.5f;
                layoutPlaceDivider(lp, divCursor, nodeIdx, i, axis,
                                   x, seamY, w, barThick, totalPrimary, rem);
            }
        }
        cursor += sizes[i] + gap;
    }
}

fn LayoutPanel_onResolveLayout(LayoutPanel *layout, Rect resolvedRect)
{
    if (!layout)
        return;

    Panel *p = LayoutPanel_panel(layout);
    if (resolvedRect.width > 0.0f && resolvedRect.height > 0.0f)
        Panel_setSize(p, resolvedRect.width, resolvedRect.height);

    LayoutPanel_layout(layout);
}

/** ---------------------------------------------------------------- Public lifecycle & API */

static LayoutPanel *LayoutPanel_init(f32 width, f32 height)
{
    LayoutPanel *lp = (LayoutPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LayoutPanel));
    if (!lp)
        return nullptr;

    memset(lp, 0, sizeof(LayoutPanel));
    Panel *p = LayoutPanel_panelField(lp);
    if (!Panel_initBase(p, width, height, PanelHandler_fromLayout(lp))) {
        MemoryArena_free(Darling_arena(), lp);
        return nullptr;
    }

    LayoutPanel_setRootNodeField(lp, -1);
    LayoutPanel_setGapField(lp, 0.0f);
    LayoutPanel_setPadFields(lp, 0.0f, 0.0f);
    LayoutPanel_setMinPaneSizeField(lp, LAYOUT_DEFAULT_MIN_PANE_SIZE);
    LayoutPanel_setDividersEnabledField(lp, true);
    LayoutPanel_setDividerThicknessField(lp, LAYOUT_DEFAULT_DIVIDER_THICKNESS);
    LayoutPanel_setDividerColorsField(lp,
                                      ColorRGBA_pack(68u, 92u, 134u, 150u),
                                      ColorRGBA_pack(120u, 178u, 255u, 255u));
    LayoutPanel_setGrammarField(lp, "");
    return lp;
}

;;CONSTRUCTOR
LayoutPanel *LayoutPanel_0()
{
    return LayoutPanel_init(0.0f, 0.0f);
}

;;CONSTRUCTOR
LayoutPanel *LayoutPanel_2(f32 width, f32 height)
{
    return LayoutPanel_init(width, height);
}

;;DECONSTRUCT
fn LayoutPanel_destroy(LayoutPanel *layout)
{
    if (!layout)
        return;

    Panel *p = LayoutPanel_panelField(layout);
    if (!Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

Panel *LayoutPanel_panel(const LayoutPanel *layout)
{
    return LayoutPanel_panelField(layout);
}

string LayoutPanel_grammar(const LayoutPanel *layout)
{
    return LayoutPanel_grammarField(layout);
}

fn LayoutPanel_setMinPaneSize(LayoutPanel *layout, f32 minSize)
{
    if (!layout)
        return;

    LayoutPanel_setMinPaneSizeField(layout, minSize);
    LayoutPanel_layout(layout);
}

f32 LayoutPanel_minPaneSize(const LayoutPanel *layout)
{
    return LayoutPanel_minPaneSizeField(layout);
}

static bool layoutIsDigit(utf8 ch)
{
    return ch >= '0' && ch <= '9';
}

bool LayoutPanel_splitSlot(LayoutPanel *layout, u32 targetSlot, LayoutAxis axis,
                           u32 newGroupSlot, u32 newLeafSlot)
{
    if (!layout || axis == LAYOUT_AXIS_NONE)
        return false;

    if (targetSlot >= LAYOUT_PANEL_MAX_SLOTS ||
        newGroupSlot >= LAYOUT_PANEL_MAX_SLOTS ||
        newLeafSlot >= LAYOUT_PANEL_MAX_SLOTS) {
        return false;
    }

    const LayoutSlotState *target = LayoutPanel_slotConst(layout, targetSlot);
    if (!LayoutSlot_declared(target) || LayoutSlot_isGroup(target))
        return false;

    if (LayoutSlot_declared(LayoutPanel_slotConst(layout, newGroupSlot)) ||
        LayoutSlot_declared(LayoutPanel_slotConst(layout, newLeafSlot)) ||
        newGroupSlot == newLeafSlot) {
        return false;
    }

    string cur = LayoutPanel_grammarField(layout);
    if (!cur || cur[0] == '\0')
        return false;

    utf8 tok[16];
    snprintf(tok, sizeof(tok), "%u", targetSlot);
    bytes tokLen = strlen(tok);
    utf8 rep[48];
    utf8 op = axis == LAYOUT_AXIS_VERTICAL ? '|' : '-';
    snprintf(rep, sizeof(rep), "%u[%u%c%u]", newGroupSlot, targetSlot, op, newLeafSlot);
    bytes repLen = strlen(rep);

    bytes srcLen = strlen(cur);
    bytes matchPos = srcLen;
    for (bytes i = 0u; i + tokLen <= srcLen; i++) {
        if (memcmp(cur + i, tok, tokLen) != 0)
            continue;

        bool leftOk = (i == 0u) || !layoutIsDigit(cur[i - 1u]);
        bool rightOk = (i + tokLen == srcLen) ||
                       (!layoutIsDigit(cur[i + tokLen]) && cur[i + tokLen] != '[');
        if (leftOk && rightOk) {
            matchPos = i;
            break;
        }
    }

    if (matchPos == srcLen)
        return false;

    if (srcLen - tokLen + repLen >= LAYOUT_PANEL_GRAMMAR_CAP)
        return false;

    utf8 nextGrammar[LAYOUT_PANEL_GRAMMAR_CAP];
    memcpy(nextGrammar, cur, matchPos);
    memcpy(nextGrammar + matchPos, rep, repLen);
    memcpy(nextGrammar + matchPos + repLen, cur + matchPos + tokLen, srcLen - matchPos - tokLen + 1u);
    return LayoutPanel_setLayout(layout, nextGrammar);
}

bool LayoutPanel_setLayout(LayoutPanel *layout, string grammar) {
    if (!layout || !grammar) {
        fprint(stderr, "LayoutPanel_setLayout: null layout or grammar");
        return false;
    }

    LayoutParseState ps;
    memset(&ps, 0, sizeof(LayoutParseState));
    LayoutParse_setSource(&ps, grammar);
    psSkipSpaces(&ps);
    if (psPeek(&ps) == '\0') {
        fprint(stderr, "LayoutPanel_setLayout: empty grammar");
        return false;
    }

    i32 root = psParseExpr(&ps, false);
    if (root < 0 || LayoutParse_failed(&ps))
        return false;

    psSkipSpaces(&ps);
    if (psPeek(&ps) != '\0') {
        fprint(stderr, "LayoutPanel_setLayout: unexpected trailing character at pos ", LayoutParse_pos(&ps));
        return false;
    }

    u32 nc = LayoutParse_nodeCount(&ps);
    for (u32 i = 0u; i < nc; i++)
        *LayoutPanel_nodeMut(layout, i) = *LayoutParse_nodeMut(&ps, i);
    LayoutPanel_setNodeCountField(layout, nc);
    LayoutPanel_setRootNodeField(layout, root);

    for (u32 s = 0u; s < LAYOUT_PANEL_MAX_SLOTS; s++) {
        LayoutSlotState *slot = LayoutPanel_slotMut(layout, s);
        bool nextDeclared = LayoutParse_declared(&ps, s);
        bool nextGroup = LayoutParse_isGroup(&ps, s);
        Panel *oldPanel = LayoutSlot_panel(slot);
        if (oldPanel && (!nextDeclared || nextGroup)) {
            Panel_setVisible(oldPanel, false);
            PanelHandler empty = { nullptr, nullptr, PANEL_KIND_NONE };
            LayoutSlot_setHandler(slot, empty, 0.0f, 0.0f);
        }
        LayoutSlot_setDeclared(slot, nextDeclared, nextGroup, LayoutParse_slotNode(&ps, s));
    }

    LayoutPanel_setGrammarField(layout, grammar);
    LayoutPanel_layout(layout);
    return true;
}

/**
 * Binds any darling Panel container (wrapped in a PanelHandler via C23
 * _Generic dispatch) to a declared leaf slot in layout.
 * @param layout  target LayoutPanel
 * @param index   declared leaf slot index
 * @param handler typed PanelHandler identifying the panel and concrete instance
 * @return true on success, false if index is invalid or refers to a group slot
 */
bool LayoutPanel_addHandler(LayoutPanel *layout, u32 index, PanelHandler handler) {
    Panel *container = handler.panel;
    if (!layout || !container) {
        fprint(stderr, "LayoutPanel_add: null layout or container");
        return false;
    }
    if (index >= LAYOUT_PANEL_MAX_SLOTS) {
        fprint(stderr, "LayoutPanel_add: index ", index, " out of range");
        return false;
    }

    LayoutSlotState *slot = LayoutPanel_slotMut(layout, index);
    if (!LayoutSlot_declared(slot)) {
        fprint(stderr, "LayoutPanel_add: slot ", index, " is not declared in the current layout");
        return false;
    }
    if (LayoutSlot_isGroup(slot)) {
        fprint(stderr, "LayoutPanel_add: cannot add container to group index ", index, " (group slots are layout containers)");
        return false;
    }

    Panel *host = LayoutPanel_panelField(layout);
    Panel *prev = LayoutSlot_panel(slot);
    if (prev && prev != container)
        Panel_setVisible(prev, false);
    if (Panel_parent(container) != host) {
        if (!Panel_add(host, container))
            return false;
    }
    Panel_setFillParent(container, false);
    Panel_setSticky(container, 0u);
    Panel_setRadius(container, Panel_radius(host));
    Panel_setVisible(container, true);
    LayoutSlot_setHandler(slot, handler, Panel_width(container), Panel_height(container));
    LayoutPanel_layout(layout);
    return true;
}

bool LayoutPanel_addPanel(LayoutPanel *layout, u32 index, Panel *container) {
    return LayoutPanel_addHandler(layout, index, PanelHandler_fromPanel(container));
}

bool LayoutPanel_setContentHandler(LayoutPanel *layout, u32 index, PanelHandler handler) {
    return LayoutPanel_addHandler(layout, index, handler);
}

bool LayoutPanel_setPanelAnchor(LayoutPanel *layout, u32 index, bool anchored) {
    if (!layout || index >= LAYOUT_PANEL_MAX_SLOTS)
        return false;
    LayoutSlotState *slot = LayoutPanel_slotMut(layout, index);
    if (!LayoutSlot_declared(slot)) {
        fprint(stderr, "LayoutPanel_setPanelAnchor: slot ", index, " is not declared in the current layout");
        return false;
    }
    LayoutSlot_setAnchored(slot, anchored);
    LayoutPanel_layout(layout);
    return true;
}

bool LayoutPanel_setRatio(LayoutPanel *layout, u32 groupIndex, f32 ratio) {
    if (!layout || groupIndex >= LAYOUT_PANEL_MAX_SLOTS)
        return false;
    const LayoutSlotState *slot = LayoutPanel_slotConst(layout, groupIndex);
    if (!LayoutSlot_declared(slot) || !LayoutSlot_isGroup(slot)) {
        fprint(stderr, "LayoutPanel_setRatio: index ", groupIndex, " is not a group in the current layout");
        return false;
    }
    f32 clamped = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
    LayoutNode_setRatio(LayoutPanel_nodeMut(layout, LayoutSlot_nodeIndex(slot)), clamped);
    LayoutPanel_layout(layout);
    return true;
}

fn LayoutPanel_setGap(LayoutPanel *layout, f32 gap) {
    LayoutPanel_setGapField(layout, gap < 0.0f ? 0.0f : gap);
    LayoutPanel_layout(layout);
}

fn LayoutPanel_setPadding(LayoutPanel *layout, f32 padX, f32 padY) {
    LayoutPanel_setPadFields(layout, padX < 0.0f ? 0.0f : padX, padY < 0.0f ? 0.0f : padY);
    LayoutPanel_layout(layout);
}

/**
 * Enables or disables interactive draggable split dividers across all seams.
 * @param layout  target LayoutPanel
 * @param enabled true to display and allow dragging dividers, false to hide them
 */
fn LayoutPanel_setDividersEnabled(LayoutPanel *layout, bool enabled) {
    if (!layout)
        return;
    LayoutPanel_setDividersEnabledField(layout, enabled);
    LayoutPanel_layout(layout);
}

bool LayoutPanel_dividersEnabled(const LayoutPanel *layout)
{
    return LayoutPanel_dividersEnabledField(layout);
}

/**
 * Sets the minimum grab-handle thickness for split dividers in Frame units.
 * @param layout    target LayoutPanel
 * @param thickness divider thickness (clamped to >= 1.0)
 */
fn LayoutPanel_setDividerThickness(LayoutPanel *layout, f32 thickness) {
    if (!layout)
        return;
    LayoutPanel_setDividerThicknessField(layout, thickness);
    LayoutPanel_layout(layout);
}

f32 LayoutPanel_dividerThickness(const LayoutPanel *layout)
{
    return LayoutPanel_dividerThicknessField(layout);
}

/**
 * Sets the resting fill color and hover highlight border color for split dividers.
 * @param layout     target LayoutPanel
 * @param normalRGBA packed RGBA8 resting divider fill color
 * @param hoverRGBA  packed RGBA8 hovered divider border color
 */
fn LayoutPanel_setDividerColor(LayoutPanel *layout, u32 normalRGBA, u32 hoverRGBA) {
    if (!layout)
        return;
    LayoutPanel_setDividerColorsField(layout, normalRGBA, hoverRGBA);
    LayoutPanel_layout(layout);
}

/**
 * Returns the count of currently active draggable split dividers in layout.
 * @param layout target LayoutPanel
 * @return number of active divider handles
 */
u32 LayoutPanel_dividerCount(const LayoutPanel *layout) {
    if (!layout)
        return 0u;
    u32 total = LayoutPanel_dividerCountField(layout);
    u32 active = 0u;
    for (u32 i = 0u; i < total; i++) {
        if (LayoutDivider_active(LayoutPanel_dividerConst(layout, i)))
            active = active + 1u;
    }
    return active;
}

/**
 * Returns the index-th active draggable divider Panel, or nullptr if out of range.
 * @param layout target LayoutPanel
 * @param index  zero-based active divider index
 * @return divider Panel handle or nullptr
 */
Panel *LayoutPanel_divider(const LayoutPanel *layout, u32 index) {
    if (!layout)
        return nullptr;
    u32 total = LayoutPanel_dividerCountField(layout);
    u32 seen = 0u;
    for (u32 i = 0u; i < total; i++) {
        const LayoutDivider *d = LayoutPanel_dividerConst(layout, i);
        if (!LayoutDivider_active(d))
            continue;
        if (seen == index)
            return LayoutDivider_handle(d);
        seen = seen + 1u;
    }
    return nullptr;
}

fn LayoutPanel_layout(LayoutPanel *layout) {
    if (!layout)
        return;
    i32 root = LayoutPanel_rootNodeField(layout);
    Panel *host = LayoutPanel_panelField(layout);
    if (root < 0 || !host)
        return;

    layoutResetActiveDividers(layout);
    f32 px = LayoutPanel_padXField(layout);
    f32 py = LayoutPanel_padYField(layout);
    f32 innerW = Panel_width(host) - px * 2.0f;
    f32 innerH = Panel_height(host) - py * 2.0f;
    u32 divCursor = 0u;
    layoutNodeRect(layout, (u32) root, px, py, innerW, innerH, &divCursor);
}

bool LayoutPanel_isGroup(const LayoutPanel *layout, u32 index) {
    const LayoutSlotState *s = LayoutPanel_slotConst(layout, index);
    return LayoutSlot_declared(s) && LayoutSlot_isGroup(s);
}

bool LayoutPanel_isAnchored(const LayoutPanel *layout, u32 index) {
    const LayoutSlotState *s = LayoutPanel_slotConst(layout, index);
    return LayoutSlot_declared(s) && LayoutSlot_anchored(s);
}

f32 LayoutPanel_ratio(const LayoutPanel *layout, u32 groupIndex) {
    const LayoutSlotState *s = LayoutPanel_slotConst(layout, groupIndex);
    if (!LayoutSlot_declared(s) || !LayoutSlot_isGroup(s))
        return 0.5f;
    return LayoutNode_ratio(LayoutPanel_nodeConst(layout, LayoutSlot_nodeIndex(s)));
}

Panel *LayoutPanel_slot(const LayoutPanel *layout, u32 index) {
    const LayoutSlotState *s = LayoutPanel_slotConst(layout, index);
    return LayoutSlot_declared(s) ? LayoutSlot_panel(s) : nullptr;
}

/**
 * Returns the full PanelHandler (panel, concrete instance, and PanelKind)
 * currently mounted at slot index.
 * @param layout target LayoutPanel
 * @param index  declared slot index
 * @return bound PanelHandler or an empty PANEL_KIND_NONE handler
 */
PanelHandler LayoutPanel_slotHandler(const LayoutPanel *layout, u32 index) {
    PanelHandler empty = { nullptr, nullptr, PANEL_KIND_NONE };
    const LayoutSlotState *s = LayoutPanel_slotConst(layout, index);
    return LayoutSlot_declared(s) ? LayoutSlot_handler(s) : empty;
}

/**
 * Returns the runtime PanelKind of the container mounted at slot index.
 * @param layout target LayoutPanel
 * @param index  declared slot index
 * @return PanelKind discriminant or PANEL_KIND_NONE if unbound
 */
PanelKind LayoutPanel_slotKind(const LayoutPanel *layout, u32 index) {
    return LayoutPanel_slotHandler(layout, index).kind;
}

/**
 * Returns the concrete typed container pointer mounted at slot index.
 * @param layout target LayoutPanel
 * @param index  declared slot index
 * @return concrete container pointer (e.g. ScrollPanel *) or nullptr
 */
any LayoutPanel_slotInstance(const LayoutPanel *layout, u32 index) {
    return LayoutPanel_slotHandler(layout, index).instance;
}
