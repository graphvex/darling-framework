#include "vex.h"
#include "pages/table/table_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TablePage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing TablePanel with 5 sortable and
 * resizable columns (Module, Tier, Lines, Coverage, Status), 14 rows, zebra
 * striping, clickable sort headers, and live row selection readout.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TablePage (test/pages/table/table_page.c)
 * ============================================================================
 * Scrollable column hosting a status readout and a 5-column TablePanel data
 * grid with sortable headers and striped rows.
 *
 * --CONSTRUCTORS-------------------------
 * public   TablePage_3(...)       builds the TablePanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   TablePage_destroy(...) frees page wrapper and unmounted root
 * public   TablePage_panel(...)   returns root Panel  private  onRowSelect(...)       updates readout on row selection
 * private  onHeaderSort(...)      updates readout on header sort
 *
 * --GETTERS------------------------------
 * private  tblGetRoot(...)        borrows root Panel  private  tblGetReadout(...)     borrows readout Label  private  tblGetBuf(...)         borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  tblSetRoot(...)        stores root Panel  private  tblSetFlow(...)        stores flow FlexPanel  private  tblSetTable(...)       stores TablePanel  private  tblSetReadout(...)     stores readout Label  ============================================================================
 */

;;GETTER
static Panel tblGetRoot(const TablePage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn tblSetRoot(TablePage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn tblSetFlow(TablePage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;SETTER
static fn tblSetTable(TablePage *p, TablePanel table)
{
    if (p)
        (*p).table = table;
}

;;GETTER
static Label tblGetReadout(const TablePage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn tblSetReadout(TablePage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static utf8 *tblGetBuf(TablePage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn onRowSelect([[maybe_unused]] TablePanel table, i32 rowIndex, any ud)
{
    TablePage *p = (TablePage*) ud;
    Label ro = tblGetReadout(p);
    utf8 *buf = tblGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Selected row #%d | Click column headers to sort or drag dividers to resize",
                 rowIndex);
        Label_setText(ro, buf);
    }
}

static fn onHeaderSort([[maybe_unused]] TablePanel table, u32 colIndex, bool ascending, any ud)
{
    TablePage *p = (TablePage*) ud;
    static string colNames[5] = { "Module", "Tier", "Lines", "Coverage", "Status" };
    string name = colIndex < 5u ? colNames[colIndex] : "Column";
    Label ro = tblGetReadout(p);
    utf8 *buf = tblGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Sorted by %s (%s)",
                 name, ascending ? "ascending" : "descending");
        Label_setText(ro, buf);
    }
}

;;CONSTRUCTOR
TablePage *TablePage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    TablePage *page = (TablePage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TablePage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TablePage));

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
    Panel_setTag(root, "page_table");
    tblSetRoot(page, root);
    tblSetFlow(page, flow);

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
        Label t = Label("TablePanel -- Sortable & Resizable Data Grid",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("5 sortable/resizable columns, zebra striping, row selection, and scrollable body",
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

    Panel bar = Panel(innerW, 48.0f);
    if (bar.pointer) {
        Panel_setRadius(bar, 5.0f);
        Panel_setBackground(bar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(bar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Click any column header to sort or any row to select",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 14.0f);
            Panel_addLabel(bar, ro);
            tblSetReadout(page, ro);
        }
        FlexPanel_add(flow, bar);
    }

    TablePanel table = TablePanel(innerW, 560.0f);
    if (table.pointer) {
        Panel_setRadius(table, 6.0f);
        Panel_setBackground(table, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(table, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);
        TablePanel_setHeaderHeight(table, 40.0f);
        TablePanel_setRowHeight(table, 36.0f);
        TablePanel_setStriped(table, true);

        TablePanel_addColumn(table, "Module", 220.0f, TABLE_ALIGN_LEFT, true);
        TablePanel_addColumn(table, "Tier", 140.0f, TABLE_ALIGN_LEFT, true);
        TablePanel_addColumn(table, "Lines", 120.0f, TABLE_ALIGN_RIGHT, true);
        TablePanel_addColumn(table, "Coverage", 140.0f, TABLE_ALIGN_RIGHT, true);
        TablePanel_addColumn(table, "Status", 180.0f, TABLE_ALIGN_CENTER, true);

        static string rows[14][5] = {
            { "re/nio/mem.c",        "Pool",      "1420", "98.4%", "Verified" },
            { "vexspoke/time",       "Core",      "612",  "96.0%", "Verified" },
            { "lifetime/window",     "Platform",  "2180", "91.2%", "Verified" },
            { "lifetime/menu_bar",   "Platform",  "490",  "94.5%", "Verified" },
            { "lifetime/status_bar", "Platform",  "365",  "92.0%", "Verified" },
            { "graphvex/api",        "GPU",       "1840", "89.7%", "Verified" },
            { "compositor/rect",     "Renderer",  "1190", "95.1%", "Verified" },
            { "compositor/text",     "Renderer",  "1560", "93.8%", "Verified" },
            { "darling/panel",       "Widget",    "2640", "94.0%", "Verified" },
            { "darling/table_panel", "Widget",    "780",  "96.2%", "Verified" },
            { "darling/list_panel",  "Widget",    "540",  "95.4%", "Verified" },
            { "darling/combo_box",   "Overlay",   "620",  "93.1%", "Verified" },
            { "darling/dialog",      "Overlay",   "890",  "94.8%", "Verified" },
            { "darling/markdown",    "Widget",    "910",  "92.6%", "Verified" }
        };
        for (u32 r = 0u; r < 14u; r++)
            TablePanel_addRow(table, rows[r], 5u);

        TablePanel_onRowSelect(table, onRowSelect, page);
        TablePanel_onSort(table, onHeaderSort, page);
        FlexPanel_add(flow, table);
        tblSetTable(page, table);
    }

    return page;
}

;;DECONSTRUCT
fn TablePage_destroy(TablePage *page)
{
    if (!page)
        return;

    Panel root = tblGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel TablePage_panel(const TablePage *page)
{
    return tblGetRoot(page);
}
