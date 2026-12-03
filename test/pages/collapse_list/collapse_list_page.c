#include "vex.h"
#include "pages/collapse_list/collapse_list_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CollapseListPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing CollapseListPanel as a file
 * explorer tree with nested folders, item badges, Expand All / Collapse All
 * controls, and a live selected node readout.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CollapseListPage (test/pages/collapse_list/collapse_list_page.c)
 * ============================================================================
 * Scrollable column hosting Expand All / Collapse All buttons, a selection
 * readout, and a populated CollapseListPanel tree.
 *
 * --CONSTRUCTORS-------------------------
 * public   CollapseListPage_3(...)       builds the CollapseListPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   CollapseListPage_destroy(...) frees page wrapper and unmounted root
 * public   CollapseListPage_panel(...)   returns root Panel  private  onExpandAll(...)              expands every folder in the tree
 * private  onCollapseAll(...)            collapses every folder in the tree
 * private  onNodeSelect(...)             updates readout with selected node
 *
 * --GETTERS------------------------------
 * private  colGetRoot(...)               borrows root Panel  private  colGetTree(...)               borrows CollapseListPanel  private  colGetReadout(...)            borrows readout Label  private  colGetBuf(...)                borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  colSetRoot(...)               stores root Panel  private  colSetFlow(...)               stores flow FlexPanel  private  colSetTree(...)               stores CollapseListPanel  private  colSetReadout(...)            stores readout Label  ============================================================================
 */

;;GETTER
static Panel colGetRoot(const CollapseListPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn colSetRoot(CollapseListPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn colSetFlow(CollapseListPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static CollapseListPanel colGetTree(const CollapseListPage *p)
{
    if (!p)
        return CollapseListPanel_zero();

    return (*p).tree;
}

;;SETTER
static fn colSetTree(CollapseListPage *p, CollapseListPanel tree)
{
    if (p)
        (*p).tree = tree;
}

;;GETTER
static Label colGetReadout(const CollapseListPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn colSetReadout(CollapseListPage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static utf8 *colGetBuf(CollapseListPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn onExpandAll([[maybe_unused]] Button b, any ud)
{
    CollapseListPage *p = (CollapseListPage*) ud;
    CollapseListPanel tree = colGetTree(p);
    if (tree.pointer)
        CollapseListPanel_expandAll(tree);

    Label ro = colGetReadout(p);
    utf8 *buf = colGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Expanded all folders (%u nodes)",
                 tree.pointer ? CollapseListPanel_nodeCount(tree) : 0u);
        Label_setText(ro, buf);
    }
}

static fn onCollapseAll([[maybe_unused]] Button b, any ud)
{
    CollapseListPage *p = (CollapseListPage*) ud;
    CollapseListPanel tree = colGetTree(p);
    if (tree.pointer)
        CollapseListPanel_collapseAll(tree);

    Label ro = colGetReadout(p);
    utf8 *buf = colGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Collapsed all folders (%u nodes)",
                 tree.pointer ? CollapseListPanel_nodeCount(tree) : 0u);
        Label_setText(ro, buf);
    }
}

static fn onNodeSelect([[maybe_unused]] CollapseListPanel tree, u32 nodeId,
                       string title, bool isFolder, any ud)
{
    CollapseListPage *p = (CollapseListPage*) ud;
    Label ro = colGetReadout(p);
    utf8 *buf = colGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Selected #%u: %s (%s)",
                 nodeId, title ? title : "", isFolder ? "folder" : "file");
        Label_setText(ro, buf);
    }
}

static Button makeColBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 15.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
CollapseListPage *CollapseListPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    CollapseListPage *page = (CollapseListPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(CollapseListPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(CollapseListPage));

    f32 pageH = height > 860.0f ? height : 860.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_collapse_list");
    colSetRoot(page, root);
    colSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("CollapseListPanel -- Hierarchical File Explorer",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Collapsible folder/file tree with badges, Expand All / Collapse All, and node selection",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel bar = Panel(innerW, 88.0f);
    if (bar.pointer) {
        Panel_setRadius(bar, 6.0f);
        Panel_setBackground(bar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(bar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);

        FlexPanel row = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (row.pointer) {
            Panel_setLocation(row, 16.0f, 10.0f);
            Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row, 10.0f);
            FlexPanel_setAlign(row, FLEX_CENTER);
            Button b0 = makeColBtn("Expand All", onExpandAll, page);
            Button b1 = makeColBtn("Collapse All", onCollapseAll, page);
            if (b0.pointer)
                FlexPanel_add(row, b0);
            if (b1.pointer)
                FlexPanel_add(row, b1);
            Panel_add(bar, row);
        }

        Label ro = Label("Click any folder chevron or file node", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 18.0f, 56.0f);
            Panel_addLabel(bar, ro);
            colSetReadout(page, ro);
        }
        FlexPanel_add(flow, bar);
    }

    CollapseListPanel tree = CollapseListPanel(innerW, 560.0f);
    if (tree.pointer) {
        Panel_setRadius(tree, 6.0f);
        Panel_setBackground(tree, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(tree, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
        CollapseListPanel_setIndent(tree, 24.0f);
        CollapseListPanel_setRowHeight(tree, 34.0f);
        CollapseListPanel_setListSpacing(tree, 4.0f, 0.0f);

        u32 nRoot = CollapseListPanel_addNode(tree, 0u, "worktree/", true, nullptr);
        CollapseListPanel_setBadge(tree, nRoot, "repo");

        u32 nDarling = CollapseListPanel_addNode(tree, nRoot, "darling/", true, nullptr);
        CollapseListPanel_setBadge(tree, nDarling, "UI");

        u32 nPanel = CollapseListPanel_addNode(tree, nDarling, "panel/", true, nullptr);
        u32 nF1 = CollapseListPanel_addNode(tree, nPanel, "panel.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nF1, "C23");
        u32 nF2 = CollapseListPanel_addNode(tree, nPanel, "table_panel.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nF2, "grid");
        u32 nF3 = CollapseListPanel_addNode(tree, nPanel, "markdown_panel.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nF3, "md");

        u32 nOverlay = CollapseListPanel_addNode(tree, nDarling, "overlay/", true, nullptr);
        u32 nO1 = CollapseListPanel_addNode(tree, nOverlay, "menu_bar.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nO1, "bar");
        u32 nO2 = CollapseListPanel_addNode(tree, nOverlay, "overlay_root.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nO2, "z-top");

        u32 nComp = CollapseListPanel_addNode(tree, nRoot, "compositor/", true, nullptr);
        CollapseListPanel_setBadge(tree, nComp, "GPU");
        u32 nC1 = CollapseListPanel_addNode(tree, nComp, "rect_batch.c", false, nullptr);
        CollapseListPanel_setBadge(tree, nC1, "SDF");
        u32 nC2 = CollapseListPanel_addNode(tree, nComp, "text_cocoa.m", false, nullptr);
        CollapseListPanel_setBadge(tree, nC2, "ObjC");

        CollapseListPanel_setExpanded(tree, nRoot, true);
        CollapseListPanel_setExpanded(tree, nDarling, true);
        CollapseListPanel_setExpanded(tree, nPanel, true);
        CollapseListPanel_setExpanded(tree, nComp, true);

        CollapseListPanel_onSelect(tree, onNodeSelect, page);
        FlexPanel_add(flow, tree);
        colSetTree(page, tree);
    }

    return page;
}

;;DECONSTRUCT
fn CollapseListPage_destroy(CollapseListPage *page)
{
    if (!page)
        return;

    Panel root = colGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel CollapseListPage_panel(const CollapseListPage *page)
{
    return colGetRoot(page);
}
