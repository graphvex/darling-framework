/** darling/panel/layout_panel.c -- grammar-driven split-tree layout container over Panel. */

#include "vex.h"
#include "panel/layout_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

struct LayoutPanel {
    Panel *panel;
    LayoutNode nodes[LAYOUT_PANEL_MAX_NODES];
    u32 nodeCount;
    i32 rootNode;
    LayoutSlotState slots[LAYOUT_PANEL_MAX_SLOTS];
    f32 gap;
    f32 padX;
    f32 padY;
};

;;DEFINITION
/**
 * Grammar-driven split-tree layout container over Panel supporting vertical
 * and horizontal splits, anchored panes, and custom split ratios.
 */

;;OVERVIEW
/**
 * CLASS: LayoutPanel (panel/layout_panel.c)
 * Parses split-tree grammar strings into LayoutNode trees and solves child
 * Panel rectangles on layout passes.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static Panel *LayoutPanel_panelField(const LayoutPanel *lp)
{
    return lp ? (*lp).panel : nullptr;
}
;;SETTER
static fn LayoutPanel_setPanelField(LayoutPanel *lp, Panel *p)
{
    if (lp)
        (*lp).panel = p;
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
static fn LayoutSlot_setPanel(LayoutSlotState *s, Panel *p, f32 fw, f32 fh) {
    if (!s)
        return;
    (*s).panel = p;
    (*s).fixedWidth = fw;
    (*s).fixedHeight = fh;
}

;;GETTER
static const utf8 *LayoutParse_src(const LayoutParseState *ps)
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
static fn LayoutParse_setSource(LayoutParseState *ps, const utf8 *src) {
    if (!ps)
        return;
    (*ps).src = src;
    (*ps).pos = 0u;
}

/** ---------------------------------------------------------------- Grammar parser */

static fn psSkipSpaces(LayoutParseState *ps) {
    const utf8 *src = LayoutParse_src(ps);
    bytes pos = LayoutParse_pos(ps);
    while (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\n' || src[pos] == '\r') {
        pos = pos + 1u;
    }
    LayoutParse_setPos(ps, pos);
}

static utf8 psPeek(const LayoutParseState *ps) {
    const utf8 *src = LayoutParse_src(ps);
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
    const utf8 *src = LayoutParse_src(ps);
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

static fn layoutNodeRect(LayoutPanel *lp, u32 nodeIdx, f32 x, f32 y, f32 w, f32 h) {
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

    f32 cursor = axis == LAYOUT_AXIS_VERTICAL ? x : y;
    for (u32 i = 0u; i < cc; i++) {
        u32 childIdx = LayoutNode_childAt(node, i);
        if (axis == LAYOUT_AXIS_VERTICAL) {
            layoutNodeRect(lp, childIdx, cursor, y, sizes[i], h);
        } else {
            layoutNodeRect(lp, childIdx, x, cursor, w, sizes[i]);
        }
        cursor += sizes[i] + gap;
    }
}

static fn layoutOnPanelLayout([[maybe_unused]] Panel *panel, [[maybe_unused]] Rect r, any userdata) {
    LayoutPanel *lp = (LayoutPanel*) userdata;
    LayoutPanel_layout(lp);
}

/** ---------------------------------------------------------------- Public lifecycle & API */

static LayoutPanel *LayoutPanel_init(f32 width, f32 height) {
    LayoutPanel *lp = (LayoutPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LayoutPanel));
    if (!lp)
        return nullptr;
    memset(lp, 0, sizeof(LayoutPanel));

    Panel *p = Panel(width, height);
    if (!p) {
        MemoryArena_free(Darling_arena(), lp);
        return nullptr;
    }

    LayoutPanel_setPanelField(lp, p);
    LayoutPanel_setRootNodeField(lp, -1);
    LayoutPanel_setGapField(lp, 0.0f);
    LayoutPanel_setPadFields(lp, 0.0f, 0.0f);
    Panel_setOnLayout(p, layoutOnPanelLayout, lp);
    return lp;
}

LayoutPanel *LayoutPanel_0()
{
    return LayoutPanel_init(0.0f, 0.0f);
}
LayoutPanel *LayoutPanel_2(f32 width, f32 height)
{
    return LayoutPanel_init(width, height);
}

;;DECONSTRUCT
fn LayoutPanel_destroy(LayoutPanel *layout) {
    if (!layout)
        return;
    Panel *p = LayoutPanel_panelField(layout);
    if (p) {
        Panel_setOnLayout(p, nullptr, nullptr);
        if (!Panel_parent(p) && !Panel_isOwnedByFrame(p)) {
            Panel_destroy(p);
        }
    }
    MemoryArena_free(Darling_arena(), layout);
}

Panel *LayoutPanel_panel(const LayoutPanel *layout)
{
    return LayoutPanel_panelField(layout);
}

bool LayoutPanel_setLayout(LayoutPanel *layout, const utf8 *grammar) {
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
    for (u32 i = 0u; i < nc; i++) {
        *LayoutPanel_nodeMut(layout, i) = *LayoutParse_nodeMut(&ps, i);
    }
    LayoutPanel_setNodeCountField(layout, nc);
    LayoutPanel_setRootNodeField(layout, root);

    for (u32 s = 0u; s < LAYOUT_PANEL_MAX_SLOTS; s++) {
        LayoutSlotState *slot = LayoutPanel_slotMut(layout, s);
        LayoutSlot_setDeclared(slot, LayoutParse_declared(&ps, s),
                               LayoutParse_isGroup(&ps, s),
                               LayoutParse_slotNode(&ps, s));
    }

    LayoutPanel_layout(layout);
    return true;
}

bool LayoutPanel_add(LayoutPanel *layout, u32 index, Panel *container) {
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
    if (prev && prev != container) {
        Panel_setVisible(prev, false);
    }
    if (Panel_parent(container) != host) {
        if (!Panel_add(host, container))
            return false;
    }
    Panel_setRadius(container, Panel_radius(host));
    Panel_setVisible(container, true);
    LayoutSlot_setPanel(slot, container, Panel_width(container), Panel_height(container));
    LayoutPanel_layout(layout);
    return true;
}

bool LayoutPanel_setContentPanel(LayoutPanel *layout, u32 index, Panel *src) {
    return LayoutPanel_add(layout, index, src);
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

fn LayoutPanel_layout(LayoutPanel *layout) {
    if (!layout)
        return;
    i32 root = LayoutPanel_rootNodeField(layout);
    Panel *host = LayoutPanel_panelField(layout);
    if (root < 0 || !host)
        return;

    f32 px = LayoutPanel_padXField(layout);
    f32 py = LayoutPanel_padYField(layout);
    f32 innerW = Panel_width(host) - px * 2.0f;
    f32 innerH = Panel_height(host) - py * 2.0f;
    layoutNodeRect(layout, (u32) root, px, py, innerW, innerH);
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
