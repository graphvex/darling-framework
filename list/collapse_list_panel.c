/** darling/list/collapse_list_panel.c -- collapsible hierarchical tree list. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "list/collapse_list_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define COLLAPSE_INITIAL_CAP     16u
#define COLLAPSE_DEFAULT_WIDTH   260.0f
#define COLLAPSE_DEFAULT_HEIGHT  320.0f
#define COLLAPSE_DEFAULT_INDENT  16.0f
#define COLLAPSE_DEFAULT_ROW_H   28.0f

_Static_assert(offsetof(CollapseListPanelData, base) == 0,
               "CollapseListPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CollapseListPanel ============================================================================
 * Collapsible hierarchical tree and file-list container inheriting Panel at
 * offset 0. Owns a growable array of CollapseNode records in Darling_arena()
 * and renders visible rows in DFS pre-order with indentation, folder
 * chevrons, optional right-aligned badges, selection highlight, and
 * auto-sized content height for ScrollPanel integration.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CollapseListPanel (list/collapse_list_panel.c)
 * ============================================================================
 * Tree container supporting nested folders/leaves, expand/collapse, badges,
 * and selection callbacks.
 *
 * --CONSTANTS----------------------------
 * private  const u32 COLLAPSE_INITIAL_CAP      initial node slab capacity
 * private  const f32 COLLAPSE_DEFAULT_WIDTH    default 0-arity width
 * private  const f32 COLLAPSE_DEFAULT_HEIGHT   default 0-arity height
 * private  const f32 COLLAPSE_DEFAULT_INDENT   default per-depth indent px
 * private  const f32 COLLAPSE_DEFAULT_ROW_H    default row height px
 *
 * --FIELDS-------------------------------
 * public   Panel            base               embedded Panel at offset 0
 * private  CollapseNode    *nodes              owns CollapseNode slab, 1:N
 * private  u32              nodeCount          active node count
 * private  u32              nodeCap            allocated node capacity
 * private  u32              selectedId         active 1-based nodeId (0 = none)
 * private  f32              indentPx           horizontal indent per depth level
 * private  f32              rowHeight          height per row in Frame units
 * private  f32              spacingHeight      vertical gap between rows
 * private  f32              spacingWidth       horizontal row inset padding
 * private  CollapseSelectFn onSelectCb         optional selection callback
 * private  any              onSelectUd         selection callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   CollapseListPanel(...)              0/2-arity constructors
 * private  CollapseListPanel_init(...)         shared arena-backed initializer
 *
 * --FUNCTIONS----------------------------
 * public   CollapseListPanel_destroy           destroys detached tree panel
 * public   CollapseListPanel_addNode           adds folder or leaf node
 * public   CollapseListPanel_clear             removes all rows and resets tree
 * public   CollapseListPanel_toggle            toggles folder expansion state
 * public   CollapseListPanel_expandAll         expands all folder nodes
 * public   CollapseListPanel_collapseAll       collapses all folder nodes
 * public   CollapseListPanel_onResolveLayout   lays out visible DFS tree rows
 * public   CollapseListPanel_onCleanup         frees owned CollapseNode slab
 * private  collapseSanitizeNonNeg              clamps negative or NaN to 0.0f
 * private  collapseCopyText                    bounded UTF-8 buffer copy
 * private  collapsePanelHandler                builds PanelHandler for Panel_initBase
 * private  collapseRebindLabels                rebinds node Labels after slab grow
 * private  collapseApplyFontToNode             applies active tree font to row Labels
 * private  collapseGrowNodes                   grows CollapseNode slab in arena
 * private  collapseFindNode                    looks up mutable node by 1-based id
 * private  collapseFindNodeConst               looks up const node by 1-based id
 * private  collapseIsVisible                   checks ancestor expansion chain
 * private  collapseSyncVisuals                 updates row colors and chevrons
 * private  collapseLayoutSubtree               recursive DFS pre-order layout
 * private  collapseRowOnHover                  hover handler for tree rows
 * private  collapseRowOnRelease                click handler for tree rows
 *
 * --GETTERS------------------------------
 * public   CollapseListPanel_panel             returns base Panel pointer
 * public   CollapseListPanel_isExpanded        queries node expansion state
 * public   CollapseListPanel_nodeCount         returns total node count
 * public   CollapseListPanel_selectedId        returns selected nodeId
 *
 * --SETTERS------------------------------
 * public   CollapseListPanel_setBadge          sets optional right badge text
 * public   CollapseListPanel_setNodeTitleColor overrides one node title color
 * public   CollapseListPanel_setExpanded       sets folder expansion state
 * public   CollapseListPanel_setIndent         sets per-depth indent pixels
 * public   CollapseListPanel_setRowHeight      sets row height in pixels
 * public   CollapseListPanel_setListSpacing    sets row and horizontal spacing
 * public   CollapseListPanel_setFont           sets font family/size/weight for rows
 * public   CollapseListPanel_setRowColors      sets row normal/hover/selected colors
 * public   CollapseListPanel_setSelected       sets selected nodeId and refreshes
 * public   CollapseListPanel_onSelect          registers selection callback
 * ============================================================================
 */

;;GETTER
static Panel CollapseListPanel_baseMut(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = t.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel CollapseListPanel_baseConst(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = t.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static CollapseNode *CollapseListPanel_nodesField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).nodes;
}

;;SETTER
static fn CollapseListPanel_setNodesField(CollapseListPanel t, CollapseNode *n)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).nodes = n;
}

;;GETTER
static u32 CollapseListPanel_countField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).nodeCount;
}

;;SETTER
static fn CollapseListPanel_setCountField(CollapseListPanel t, u32 n)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).nodeCount = n;
}

;;GETTER
static u32 CollapseListPanel_capField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).nodeCap;
}

;;SETTER
static fn CollapseListPanel_setCapField(CollapseListPanel t, u32 cap)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).nodeCap = cap;
}

;;GETTER
static u32 CollapseListPanel_selField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).selectedId;
}

;;SETTER
static fn CollapseListPanel_setSelField(CollapseListPanel t, u32 id)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).selectedId = id;
}

;;GETTER
static f32 CollapseListPanel_indentField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return COLLAPSE_DEFAULT_INDENT;

    return (*d).indentPx;
}

;;SETTER
static fn CollapseListPanel_setIndentField(CollapseListPanel t, f32 px)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).indentPx = px;
}

;;GETTER
static f32 CollapseListPanel_rowHField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return COLLAPSE_DEFAULT_ROW_H;

    return (*d).rowHeight;
}

;;SETTER
static fn CollapseListPanel_setRowHField(CollapseListPanel t, f32 px)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).rowHeight = px;
}

;;GETTER
static f32 CollapseListPanel_spacingHField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).spacingHeight;
}

;;GETTER
static f32 CollapseListPanel_spacingWField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).spacingWidth;
}

;;SETTER
static fn CollapseListPanel_setSpacingFields(CollapseListPanel t, f32 h, f32 w)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).spacingHeight = h;
    (*d).spacingWidth = w;
}

;;GETTER
static CollapseSelectFn CollapseListPanel_onSelectFn(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectCb;
}

;;GETTER
static any CollapseListPanel_onSelectData(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectUd;
}

;;SETTER
static fn CollapseListPanel_setOnSelectFields(CollapseListPanel t, CollapseSelectFn cb, any ud)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSelectCb = cb;
    (*d).onSelectUd = ud;
}

;;GETTER
static string CollapseListPanel_fontFamilyField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED || (*d).fontFamily[0] == '\0')
        return nullptr;

    return (*d).fontFamily;
}

;;GETTER
static utf8 *CollapseListPanel_fontFamilyMut(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).fontFamily;
}

;;GETTER
static f32 CollapseListPanel_fontSizeField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED || (*d).fontSize <= 0.0f)
        return LABEL_DEFAULT_FONT_SIZE;

    return (*d).fontSize;
}

;;GETTER
static bool CollapseListPanel_fontBoldField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).fontBold;
}

;;SETTER
static fn CollapseListPanel_setFontProps(CollapseListPanel t, f32 sizePx, bool bold)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).fontSize = sizePx;
    (*d).fontBold = bold;
}

;;GETTER
static u32 CollapseListPanel_rowBgNormalField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(22u, 27u, 38u, 255u);

    return (*d).rowBgNormal;
}

;;GETTER
static u32 CollapseListPanel_rowBgHoverField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(34u, 42u, 60u, 255u);

    return (*d).rowBgHover;
}

;;GETTER
static u32 CollapseListPanel_rowBgSelField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(48u, 78u, 128u, 255u);

    return (*d).rowBgSelected;
}

;;GETTER
static u32 CollapseListPanel_rowBorderSelField(CollapseListPanel t)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(110u, 168u, 255u, 255u);

    return (*d).rowBorderSelected;
}

;;SETTER
static fn CollapseListPanel_setRowColorFields(CollapseListPanel t, u32 norm, u32 hov, u32 sel, u32 selBorder)
{
    CollapseListPanelData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).rowBgNormal = norm;
    (*d).rowBgHover = hov;
    (*d).rowBgSelected = sel;
    (*d).rowBorderSelected = selBorder;
}

static f32 collapseSanitizeNonNeg(f32 v)
{
    if (!isfinite(v) || v < 0.0f)
        return 0.0f;

    return v;
}

static fn collapseCopyText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    if (!src) {
        dst[0] = '\0';
        return;
    }

    bytes i = 0u;
    while (i + 1u < cap && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

;;GETTER
static CollapseNode CollapseNode_read(const CollapseNode *n)
{
    CollapseNode zero;
    memset(&zero, 0, sizeof(CollapseNode));
    if (!n)
        return zero;

    return *n;
}

;;GETTER
static string CollapseNode_titlePtr(const CollapseNode *n)
{
    if (!n)
        return "";

    return (*n).title;
}

;;GETTER
static string CollapseNode_badgePtr(const CollapseNode *n)
{
    if (!n)
        return "";

    return (*n).badge;
}

;;GETTER
static utf8 *CollapseNode_titleMut(CollapseNode *n)
{
    if (!n)
        return nullptr;

    return (*n).title;
}

;;GETTER
static utf8 *CollapseNode_badgeMut(CollapseNode *n)
{
    if (!n)
        return nullptr;

    return (*n).badge;
}

;;SETTER
static fn CollapseNode_setExpandedField(CollapseNode *n, bool exp)
{
    if (!n)
        return;

    (*n).expanded = exp;
}

;;SETTER
static fn CollapseNode_setBadgeText(CollapseNode *n, string badge)
{
    if (!n)
        return;

    collapseCopyText(CollapseNode_badgeMut(n), COLLAPSE_NODE_BADGE_CAP, badge);
}

;;SETTER
static fn CollapseNode_initRecord(CollapseNode *n, u32 id, u32 parentId, u32 depth,
                                  string title, bool isFolder, any userdata,
                                  Panel row, Label chev, Label titleLbl, Label badgeLbl)
{
    if (!n)
        return;

    memset(n, 0, sizeof(CollapseNode));
    (*n).id = id;
    (*n).parentId = parentId;
    (*n).depth = depth;
    collapseCopyText(CollapseNode_titleMut(n), COLLAPSE_NODE_TITLE_CAP, title);
    (*n).badge[0] = '\0';
    (*n).isFolder = isFolder;
    (*n).expanded = true;
    (*n).userdata = userdata;
    (*n).rowPanel = row;
    (*n).chevronLabel = chev;
    (*n).titleLabel = titleLbl;
    (*n).badgeLabel = badgeLbl;
}

static PanelHandler collapsePanelHandler(CollapseListPanel t)
{
    PanelHandler h;
    memset(&h, 0, sizeof(PanelHandler));
    h.panel = CollapseListPanel_baseMut(t);
    h.instance = t.pointer;
    h.kind = t.pointer ? PANEL_KIND_COLLAPSE_LIST : PANEL_KIND_NONE;
    return h;
}

static fn collapseApplyFontToNode(CollapseListPanel t, const CollapseNode *n)
{
    if (!t.pointer || !n)
        return;

    string fam = CollapseListPanel_fontFamilyField(t);
    f32 sz = CollapseListPanel_fontSizeField(t);
    bool bold = CollapseListPanel_fontBoldField(t);
    CollapseNode nd = CollapseNode_read(n);
    if (nd.chevronLabel.pointer)
        Label_setFont(nd.chevronLabel, fam, sz, false);

    if (nd.titleLabel.pointer)
        Label_setFont(nd.titleLabel, fam, sz, nd.isFolder || bold);

    if (nd.badgeLabel.pointer) {
        f32 badgeSz = sz > 2.0f ? (sz - 1.5f) : sz;
        Label_setFont(nd.badgeLabel, fam, badgeSz, false);
    }
}

static fn collapseRebindLabels(CollapseNode *nodes, u32 count)
{
    if (!nodes)
        return;

    for (u32 i = 0u; i < count; i++) {
        CollapseNode nd = CollapseNode_read(&nodes[i]);
        if (nd.titleLabel.pointer)
            (Label_setText)(nd.titleLabel, CollapseNode_titlePtr(&nodes[i]));

        if (nd.badgeLabel.pointer)
            (Label_setText)(nd.badgeLabel, CollapseNode_badgePtr(&nodes[i]));
    }
}

static bool collapseGrowNodes(CollapseListPanel t)
{
    u32 count = CollapseListPanel_countField(t);
    u32 cap = CollapseListPanel_capField(t);
    if (count < cap)
        return true;

    u32 nextCap = cap == 0u ? COLLAPSE_INITIAL_CAP : cap * 2u;
    CollapseNode *next = (CollapseNode*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) nextCap * sizeof(CollapseNode));
    if (!next)
        return false;

    memset(next, 0, (bytes) nextCap * sizeof(CollapseNode));
    CollapseNode *old = CollapseListPanel_nodesField(t);
    if (old && count > 0u) {
        memcpy(next, old, (bytes) count * sizeof(CollapseNode));
        MemoryArena_free(Darling_arena(), old);
    }

    CollapseListPanel_setNodesField(t, next);
    CollapseListPanel_setCapField(t, nextCap);
    collapseRebindLabels(next, count);
    return true;
}

static CollapseNode *collapseFindNode(CollapseListPanel t, u32 nodeId)
{
    if (!t.pointer || nodeId == 0u)
        return nullptr;

    u32 count = CollapseListPanel_countField(t);
    if (nodeId > count)
        return nullptr;

    CollapseNode *nodes = CollapseListPanel_nodesField(t);
    if (!nodes)
        return nullptr;

    return &nodes[nodeId - 1u];
}

static const CollapseNode *collapseFindNodeConst(CollapseListPanel t, u32 nodeId)
{
    if (!t.pointer || nodeId == 0u)
        return nullptr;

    u32 count = CollapseListPanel_countField(t);
    if (nodeId > count)
        return nullptr;

    const CollapseNode *nodes = CollapseListPanel_nodesField(t);
    if (!nodes)
        return nullptr;

    return &nodes[nodeId - 1u];
}

static bool collapseIsVisible(CollapseListPanel t, const CollapseNode *node)
{
    if (!t.pointer || !node)
        return false;

    u32 pid = CollapseNode_read(node).parentId;
    u32 guard = CollapseListPanel_countField(t);
    while (pid != 0u && guard > 0u) {
        const CollapseNode *p = collapseFindNodeConst(t, pid);
        if (!p)
            return false;

        CollapseNode pd = CollapseNode_read(p);
        if (!pd.expanded)
            return false;

        pid = pd.parentId;
        guard--;
    }

    return true;
}

static fn collapseSyncVisuals(CollapseListPanel t)
{
    if (!t.pointer)
        return;

    u32 count = CollapseListPanel_countField(t);
    CollapseNode *nodes = CollapseListPanel_nodesField(t);
    u32 selId = CollapseListPanel_selField(t);

    u32 bgNormal = CollapseListPanel_rowBgNormalField(t);
    u32 bgHover = CollapseListPanel_rowBgHoverField(t);
    u32 bgSelected = CollapseListPanel_rowBgSelField(t);
    u32 borderNone = ColorRGBA_pack(0u, 0u, 0u, 0u);
    u32 borderSel = CollapseListPanel_rowBorderSelField(t);

    for (u32 i = 0u; i < count; i++) {
        CollapseNode nd = CollapseNode_read(&nodes[i]);
        if (!nd.rowPanel.pointer)
            continue;

        if (nd.chevronLabel.pointer) {
            if (nd.isFolder)
                Label_setText(nd.chevronLabel, nd.expanded ? "v" : ">");
            else
                Label_setText(nd.chevronLabel, "");
        }

        if (nd.id == selId) {
            Panel_setBackground(nd.rowPanel, bgSelected);
            Panel_setBorder(nd.rowPanel, borderSel, ColorRGBA_alpha(borderSel) > 0u ? 1.0f : 0.0f);
        } else if (Panel_isHovered(nd.rowPanel)) {
            Panel_setBackground(nd.rowPanel, bgHover);
            Panel_setBorder(nd.rowPanel, borderNone, 0.0f);
        } else {
            Panel_setBackground(nd.rowPanel, bgNormal);
            Panel_setBorder(nd.rowPanel, borderNone, 0.0f);
        }
    }
}

static fn collapseLayoutSubtree(CollapseListPanel t, u32 parentId,
                                 f32 availW, f32 *curY, u32 *visibleRows)
{
    u32 count = CollapseListPanel_countField(t);
    CollapseNode *nodes = CollapseListPanel_nodesField(t);
    f32 indent = CollapseListPanel_indentField(t);
    f32 rowH = CollapseListPanel_rowHField(t);
    f32 gapY = CollapseListPanel_spacingHField(t);
    f32 padX = CollapseListPanel_spacingWField(t);

    for (u32 i = 0u; i < count; i++) {
        CollapseNode *n = &nodes[i];
        CollapseNode nd = CollapseNode_read(n);
        if (nd.parentId != parentId)
            continue;

        bool vis = collapseIsVisible(t, n);
        if (nd.rowPanel.pointer) {
            Panel_setVisible(nd.rowPanel, vis);
            Panel_setVisibility(nd.rowPanel, vis ? PANEL_VISIBLE : PANEL_COLLAPSED);

            if (vis) {
                f32 rowW = availW - 2.0f * padX;
                if (rowW < 0.0f)
                    rowW = 0.0f;

                Panel_setLocation(nd.rowPanel, padX, *curY);
                Panel_setSize(nd.rowPanel, rowW, rowH);

                f32 textH = nd.titleLabel.pointer ? Label_height(nd.titleLabel) : CollapseListPanel_fontSizeField(t);
                if (textH <= 0.0f)
                    textH = CollapseListPanel_fontSizeField(t);

                f32 textY = (rowH - textH) * 0.5f;
                if (textY < 1.0f)
                    textY = 1.0f;

                f32 fontPx = CollapseListPanel_fontSizeField(t);
                f32 leftPad = fontPx * 0.55f;
                if (leftPad < 8.0f)
                    leftPad = 8.0f;

                f32 chevGap = fontPx * 0.95f;
                if (chevGap < 16.0f)
                    chevGap = 16.0f;

                f32 leafGap = fontPx * 0.55f;
                if (leafGap < 8.0f)
                    leafGap = 8.0f;

                f32 xIndent = leftPad + (f32) nd.depth * indent;
                if (nd.chevronLabel.pointer)
                    Label_setOffset(nd.chevronLabel, xIndent, textY);

                f32 titleX = xIndent + (nd.isFolder ? chevGap : leafGap);
                if (nd.titleLabel.pointer)
                    Label_setOffset(nd.titleLabel, titleX, textY);

                if (nd.badgeLabel.pointer) {
                    f32 bw = Label_width(nd.badgeLabel);
                    f32 bx = rowW - bw - 10.0f;
                    if (bx < titleX + 12.0f)
                        bx = titleX + 12.0f;

                    Label_setOffset(nd.badgeLabel, bx, textY);
                }

                *curY += rowH + gapY;
                (*visibleRows)++;
            }
        }

        if (nd.isFolder)
            collapseLayoutSubtree(t, nd.id, availW, curY, visibleRows);
    }
}

static fn collapseRowOnHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    CollapseListPanel _h = CollapseListPanel_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (CollapseListPanelData*) ud;
    collapseSyncVisuals(_h);
}

static fn collapseRowOnRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    CollapseListPanel t = CollapseListPanel_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = (CollapseListPanelData*) ud;
    if (!t.pointer || !panel.pointer)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    u32 nodeId = Panel_id(panel);
    CollapseNode *n = collapseFindNode(t, nodeId);
    if (!n)
        return;

    CollapseNode nd = CollapseNode_read(n);
    CollapseListPanel_setSelField(t, nodeId);
    if (nd.isFolder)
        CollapseListPanel_toggle(t, nodeId);
    else
        collapseSyncVisuals(t);

    CollapseSelectFn cb = CollapseListPanel_onSelectFn(t);
    any cbUd = nd.userdata ? nd.userdata : CollapseListPanel_onSelectData(t);
    if (cb)
        cb(t, nd.id, CollapseNode_titlePtr(n), nd.isFolder, cbUd);
}

static fn collapseRelayoutCurrent(CollapseListPanel t)
{
    Panel base = CollapseListPanel_baseConst(t);
    if (!base.pointer)
        return;

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(base);
    r.height = Panel_height(base);
    CollapseListPanel_onResolveLayout(t, r);
}

/**
 * Reflows visible tree nodes in DFS pre-order and updates base content height
 * so ScrollPanel scrolls naturally.
 * @param tree         target CollapseListPanel @param resolvedRect resolved rectangle of the CollapseListPanel
 */
fn CollapseListPanel_onResolveLayout(CollapseListPanel tree, Rect resolvedRect)
{
    Panel base = CollapseListPanel_baseMut(tree);
    if (!tree.pointer || !base.pointer)
        return;

    f32 availW = resolvedRect.width > 0.0f ? resolvedRect.width : Panel_width(base);
    f32 gapY = CollapseListPanel_spacingHField(tree);
    f32 curY = 4.0f;
    u32 visibleRows = 0u;

    collapseLayoutSubtree(tree, 0u, availW, &curY, &visibleRows);
    collapseSyncVisuals(tree);

    f32 totalH = visibleRows > 0u ? (curY - gapY + 4.0f) : 8.0f;
    if (fabsf(Panel_height(base) - totalH) > 0.5f)
        Panel_setHeight(base, totalH);
}

/**
 * Releases the internal CollapseNode slab during Panel_destroy.
 * @param tree target CollapseListPanel
 */
fn CollapseListPanel_onCleanup(CollapseListPanel tree)
{
    if (!tree.pointer)
        return;

    CollapseNode *nodes = CollapseListPanel_nodesField(tree);
    if (nodes) {
        MemoryArena_free(Darling_arena(), nodes);
        CollapseListPanel_setNodesField(tree, nullptr);
    }

    CollapseListPanel_setCountField(tree, 0u);
    CollapseListPanel_setCapField(tree, 0u);
}

static CollapseListPanel CollapseListPanel_init(f32 width, f32 height)
{
    CollapseListPanelData *d = (CollapseListPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CollapseListPanelData));
    if (!d)
        return CollapseListPanel_zero();

    memset(d, 0, sizeof(CollapseListPanelData));
    CollapseListPanel t = CollapseListPanel_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = d;
    Panel base = CollapseListPanel_baseMut(t);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, collapsePanelHandler(t))) {
        MemoryArena_free(Darling_arena(), t.pointer);
        return CollapseListPanel_zero();
    }

    CollapseListPanel_setIndentField(t, COLLAPSE_DEFAULT_INDENT);
    CollapseListPanel_setRowHField(t, COLLAPSE_DEFAULT_ROW_H);
    CollapseListPanel_setSpacingFields(t, 0.0f, 0.0f);
    CollapseListPanel_setFontProps(t, LABEL_DEFAULT_FONT_SIZE, false);
    CollapseListPanel_setRowColorFields(
        t,
        ColorRGBA_pack(0u, 0u, 0u, 0u),
        ColorRGBA_pack(34u, 42u, 60u, 120u),
        ColorRGBA_pack(48u, 78u, 128u, 185u),
        ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setBackground(base, ColorRGBA_pack(18u, 22u, 32u, 255u));
    return t;
}

;;CONSTRUCTOR
/**
 * Constructs a CollapseListPanel with default dimensions.
 * @return newly allocated CollapseListPanel, or nullptr on allocation failure
 */
CollapseListPanel CollapseListPanel_0()
{
    return CollapseListPanel_init(COLLAPSE_DEFAULT_WIDTH, COLLAPSE_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
/**
 * Constructs a CollapseListPanel with explicit width and height.
 * @param width  initial width in Frame units
 * @param height initial height in Frame units
 * @return newly allocated CollapseListPanel, or nullptr on allocation failure
 */
CollapseListPanel CollapseListPanel_2(f32 width, f32 height)
{
    return CollapseListPanel_init(width, height);
}

;;DECONSTRUCT
/**
 * Destroys a detached CollapseListPanel and its child row Panels.
 * @param tree target CollapseListPanel
 */
fn CollapseListPanel_destroy(CollapseListPanel *tree)
{
    if (!tree)
        return;

    CollapseListPanel_onCleanup(*tree);
    Panel _dp = CollapseListPanel_baseMut(*tree);
    Panel_destroy(&_dp);
}

;;GETTER
/**
 * Returns the embedded base Panel pointer for a CollapseListPanel.
 * @param tree target CollapseListPanel @return base Panel pointer, or nullptr
 */
Panel CollapseListPanel_panel(CollapseListPanel tree)
{
    return (Panel ) CollapseListPanel_baseConst(tree);
}

/**
 * Appends a folder or leaf node under parentId (0 = root level).
 * @param tree     target CollapseListPanel @param parentId 1-based parent nodeId, or 0 for root level
 * @param title    UTF-8 node title
 * @param isFolder true for expandable folder, false for leaf item
 * @param userdata caller context pointer
 * @return 1-based nodeId on success, or 0 on failure
 */
u32 CollapseListPanel_addNode(CollapseListPanel tree, u32 parentId,
                              string title, bool isFolder, any userdata)
{
    Panel base = CollapseListPanel_baseMut(tree);
    if (!tree.pointer || !base.pointer)
        return 0u;

    u32 depth = 0u;
    if (parentId != 0u) {
        const CollapseNode *parent = collapseFindNodeConst(tree, parentId);
        if (!parent)
            return 0u;

        depth = CollapseNode_read(parent).depth + 1u;
    }

    if (!collapseGrowNodes(tree))
        return 0u;

    u32 idx = CollapseListPanel_countField(tree);
    u32 newId = idx + 1u;
    Panel row = Panel(Panel_width(base), CollapseListPanel_rowHField(tree));
    if (!row.pointer)
        return 0u;

    Label chev = Label(isFolder ? "v" : "", ColorRGBA_pack(140u, 160u, 195u, 255u));
    u32 titleColor = isFolder
        ? ColorRGBA_pack(226u, 236u, 255u, 255u)
        : ColorRGBA_pack(194u, 206u, 228u, 255u);
    Label titleLbl = Label(title ? title : "", titleColor);
    Label badgeLbl = Label("", ColorRGBA_pack(135u, 185u, 255u, 255u));
    if (!chev.pointer || !titleLbl.pointer || !badgeLbl.pointer) {
        Label_destroy(&chev);
        Label_destroy(&titleLbl);
        Label_destroy(&badgeLbl);
        Panel_destroy(&row);
        return 0u;
    }

    if (!Panel_addLabel(row, chev) || !Panel_addLabel(row, titleLbl) || !Panel_addLabel(row, badgeLbl)) {
        Panel_destroy(&row);
        return 0u;
    }

    Panel_setId(row, newId);
    Panel_setRadius(row, 0.0f);
    Panel_setBorderWidth(row, 0.0f);
    Panel_setClipsChildren(row, true);
    Panel_onHover(row, collapseRowOnHover, tree.pointer);
    Panel_onRelease(row, collapseRowOnRelease, tree.pointer);

    if (!Panel_add(base, row)) {
        Panel_destroy(&row);
        return 0u;
    }

    CollapseNode *nodes = CollapseListPanel_nodesField(tree);
    CollapseNode_initRecord(&nodes[idx], newId, parentId, depth, title,
                            isFolder, userdata, row, chev, titleLbl, badgeLbl);
    (Label_setText)(titleLbl, CollapseNode_titlePtr(&nodes[idx]));
    (Label_setText)(badgeLbl, CollapseNode_badgePtr(&nodes[idx]));
    collapseApplyFontToNode(tree, &nodes[idx]);

    CollapseListPanel_setCountField(tree, newId);
    collapseRelayoutCurrent(tree);
    return newId;
}

/**
 * Removes all nodes and child row panels from the tree and resets selection.
 * @param tree target CollapseListPanel
 */
fn CollapseListPanel_clear(CollapseListPanel tree)
{
    Panel base = CollapseListPanel_baseMut(tree);
    if (!tree.pointer || !base.pointer)
        return;

    while (Panel_childCount(base) > 0) {
        Panel ch = Panel_child(base, Panel_childCount(base) - 1);
        if (!ch.pointer || !(Panel_remove)(base, ch))
            break;

        Panel_destroy(&ch);
    }

    CollapseListPanel_setCountField(tree, 0u);
    CollapseListPanel_setSelField(tree, 0u);
    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Overrides the foreground text color of one node's title label.
 * @param tree   target CollapseListPanel @param nodeId 1-based node identifier
 * @param rgba   packed RGBA8 text color
 */
fn CollapseListPanel_setNodeTitleColor(CollapseListPanel tree, u32 nodeId, u32 rgba)
{
    CollapseNode *n = collapseFindNode(tree, nodeId);
    if (!n)
        return;

    CollapseNode nd = CollapseNode_read(n);
    if (nd.titleLabel.pointer)
        Label_setColor(nd.titleLabel, rgba);
}

;;SETTER
/**
 * Sets an optional right-aligned badge string on a node.
 * @param tree   target CollapseListPanel @param nodeId 1-based node identifier
 * @param badge  UTF-8 badge text (nullptr or "" clears)
 */
fn CollapseListPanel_setBadge(CollapseListPanel tree, u32 nodeId, string badge)
{
    CollapseNode *n = collapseFindNode(tree, nodeId);
    if (!n)
        return;

    CollapseNode_setBadgeText(n, badge);
    CollapseNode nd = CollapseNode_read(n);
    if (nd.badgeLabel.pointer)
        Label_setText(nd.badgeLabel, CollapseNode_badgePtr(n));

    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets the expanded state of a folder node and reflows visible rows.
 * @param tree     target CollapseListPanel @param nodeId   1-based node identifier
 * @param expanded true to expand children, false to collapse
 */
fn CollapseListPanel_setExpanded(CollapseListPanel tree, u32 nodeId, bool expanded)
{
    CollapseNode *n = collapseFindNode(tree, nodeId);
    if (!n)
        return;

    CollapseNode nd = CollapseNode_read(n);
    if (!nd.isFolder || nd.expanded == expanded)
        return;

    CollapseNode_setExpandedField(n, expanded);
    collapseRelayoutCurrent(tree);
}

/**
 * Toggles the expanded state of a folder node and reflows visible rows.
 * @param tree   target CollapseListPanel @param nodeId 1-based node identifier
 */
fn CollapseListPanel_toggle(CollapseListPanel tree, u32 nodeId)
{
    CollapseNode *n = collapseFindNode(tree, nodeId);
    if (!n)
        return;

    CollapseNode nd = CollapseNode_read(n);
    if (!nd.isFolder)
        return;

    CollapseNode_setExpandedField(n, !nd.expanded);
    collapseRelayoutCurrent(tree);
}

;;GETTER
/**
 * Returns whether a node is currently expanded.
 * @param tree   target CollapseListPanel @param nodeId 1-based node identifier
 * @return true if expanded, false otherwise
 */
bool CollapseListPanel_isExpanded(CollapseListPanel tree, u32 nodeId)
{
    const CollapseNode *n = collapseFindNodeConst(tree, nodeId);
    if (!n)
        return false;

    return (*n).expanded;
}

/**
 * Expands all folder nodes in the tree and reflows.
 * @param tree target CollapseListPanel
 */
fn CollapseListPanel_expandAll(CollapseListPanel tree)
{
    if (!tree.pointer)
        return;

    u32 count = CollapseListPanel_countField(tree);
    CollapseNode *nodes = CollapseListPanel_nodesField(tree);
    for (u32 i = 0u; i < count; i++) {
        if (nodes[i].isFolder)
            nodes[i].expanded = true;
    }

    collapseRelayoutCurrent(tree);
}

/**
 * Collapses all folder nodes in the tree and reflows.
 * @param tree target CollapseListPanel
 */
fn CollapseListPanel_collapseAll(CollapseListPanel tree)
{
    if (!tree.pointer)
        return;

    u32 count = CollapseListPanel_countField(tree);
    CollapseNode *nodes = CollapseListPanel_nodesField(tree);
    for (u32 i = 0u; i < count; i++) {
        if (nodes[i].isFolder)
            nodes[i].expanded = false;
    }

    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets horizontal indentation per nesting depth level.
 * @param tree target CollapseListPanel @param px   indent pixels per depth level
 */
fn CollapseListPanel_setIndent(CollapseListPanel tree, f32 px)
{
    if (!tree.pointer)
        return;

    CollapseListPanel_setIndentField(tree, collapseSanitizeNonNeg(px));
    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets the height of each tree row.
 * @param tree target CollapseListPanel @param px   row height in Frame units
 */
fn CollapseListPanel_setRowHeight(CollapseListPanel tree, f32 px)
{
    if (!tree.pointer)
        return;

    f32 clean = collapseSanitizeNonNeg(px);
    if (clean < 12.0f)
        clean = 12.0f;

    CollapseListPanel_setRowHField(tree, clean);
    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets vertical row gap (height) and horizontal row inset (width).
 * @param tree   target CollapseListPanel @param height vertical row gap
 * @param width  horizontal row inset
 */
fn CollapseListPanel_setListSpacing(CollapseListPanel tree, f32 height, f32 width)
{
    if (!tree.pointer)
        return;

    CollapseListPanel_setSpacingFields(
        tree, collapseSanitizeNonNeg(height), collapseSanitizeNonNeg(width));
    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets the font family, size, and bold weight applied to all row labels.
 * @param tree   target CollapseListPanel @param family UTF-8 font family name (nullptr for default)
 * @param sizePx font height in Frame units
 * @param bold   true for bold leaf titles (folders remain bold)
 */
fn CollapseListPanel_setFont(CollapseListPanel tree, string family, f32 sizePx, bool bold)
{
    if (!tree.pointer)
        return;

    f32 cleanSz = (isfinite(sizePx) && sizePx >= 6.0f) ? sizePx : LABEL_DEFAULT_FONT_SIZE;
    collapseCopyText(CollapseListPanel_fontFamilyMut(tree), LABEL_FAMILY_CAP, family);
    CollapseListPanel_setFontProps(tree, cleanSz, bold);

    u32 count = CollapseListPanel_countField(tree);
    CollapseNode *nodes = CollapseListPanel_nodesField(tree);
    for (u32 i = 0u; i < count; i++)
        collapseApplyFontToNode(tree, &nodes[i]);

    collapseRelayoutCurrent(tree);
}

;;SETTER
/**
 * Sets row background and selected-border colors for normal, hover, and
 * selected states.
 * @param tree               target CollapseListPanel @param normalRGBA         normal row fill RGBA8
 * @param hoverRGBA          hovered row fill RGBA8
 * @param selectedRGBA       selected row fill RGBA8
 * @param selectedBorderRGBA selected row border RGBA8
 */
fn CollapseListPanel_setRowColors(CollapseListPanel tree, u32 normalRGBA, u32 hoverRGBA,
                                  u32 selectedRGBA, u32 selectedBorderRGBA)
{
    if (!tree.pointer)
        return;

    CollapseListPanel_setRowColorFields(tree, normalRGBA, hoverRGBA, selectedRGBA, selectedBorderRGBA);
    collapseSyncVisuals(tree);
}

;;SETTER
/**
 * Programmatically selects a nodeId (or 0 to clear selection) and updates row
 * highlight visuals.
 * @param tree   target CollapseListPanel @param nodeId 1-based node identifier, or 0 for none
 */
fn CollapseListPanel_setSelected(CollapseListPanel tree, u32 nodeId)
{
    if (!tree.pointer)
        return;

    if (nodeId > CollapseListPanel_countField(tree))
        nodeId = 0u;

    CollapseListPanel_setSelField(tree, nodeId);
    collapseSyncVisuals(tree);
}

;;GETTER
/**
 * Returns the total number of nodes registered in the tree.
 * @param tree target CollapseListPanel @return node count
 */
u32 CollapseListPanel_nodeCount(CollapseListPanel tree)
{
    return CollapseListPanel_countField(tree);
}

;;GETTER
/**
 * Returns the currently selected 1-based nodeId, or 0 if none.
 * @param tree target CollapseListPanel @return selected nodeId
 */
u32 CollapseListPanel_selectedId(CollapseListPanel tree)
{
    return CollapseListPanel_selField(tree);
}

;;SETTER
/**
 * Registers a callback invoked when a tree node is clicked/selected.
 * @param tree     target CollapseListPanel @param cb       callback function pointer
 * @param userdata caller context pointer
 */
fn CollapseListPanel_onSelect(CollapseListPanel tree, CollapseSelectFn cb, any userdata)
{
    CollapseListPanel_setOnSelectFields(tree, cb, userdata);
}
