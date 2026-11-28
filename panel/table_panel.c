/** darling/panel/table_panel.c -- multi-column data-grid TablePanel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/table_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define TABLE_DEFAULT_WIDTH    520.0f
#define TABLE_DEFAULT_HEIGHT   320.0f
#define TABLE_DEFAULT_ROW_H    30.0f
#define TABLE_DEFAULT_HDR_H    34.0f
#define TABLE_MIN_COL_WIDTH    36.0f
#define TABLE_DIVIDER_WIDTH    6.0f
#define TABLE_INITIAL_COL_CAP  8u
#define TABLE_INITIAL_ROW_CAP  16u

_Static_assert(offsetof(TablePanel, base) == 0, "TablePanel must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TablePanel
 * ============================================================================
 * Multi-column data-grid Panel inheriting Panel at offset 0. Composes a
 * clipped header bar with clickable sortable column headers and draggable
 * column-width dividers above an X+Y ScrollPanel body supporting zebra
 * striping, row hover/selection, custom cell Panels, and lexicographical
 * column sorting.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TablePanel (panel/table_panel.c)
 * ============================================================================
 * Interactive data table with resizable columns, sorting, and scrollable rows.
 *
 * --CONSTANTS----------------------------
 * private  const f32 TABLE_DEFAULT_WIDTH       default 0-arity width
 * private  const f32 TABLE_DEFAULT_HEIGHT      default 0-arity height
 * private  const f32 TABLE_DEFAULT_ROW_H       default row height
 * private  const f32 TABLE_DEFAULT_HDR_H       default header height
 * private  const f32 TABLE_MIN_COL_WIDTH       minimum column width on resize
 * private  const f32 TABLE_DIVIDER_WIDTH       draggable divider hit width
 * private  const u32 TABLE_INITIAL_COL_CAP     initial column slab capacity
 * private  const u32 TABLE_INITIAL_ROW_CAP     initial row slab capacity
 *
 * --FIELDS-------------------------------
 * public   Panel            base               embedded Panel at offset 0
 * private  Panel           *headerClip         owns clipped header viewport
 * private  Panel           *headerBar          owns horizontally synced header strip
 * private  ScrollPanel     *bodyScroll         owns X+Y scrollable row viewport
 * private  TableColumn     *columns            owns TableColumn slab, 1:N
 * private  u32              columnCount        active column count
 * private  u32              columnCap          allocated column capacity
 * private  TableRow        *rows               owns TableRow slab, 1:N
 * private  u32              rowCount           active row count
 * private  u32              rowCap             allocated row capacity
 * private  i32              selectedRow        selected row index (-1 = none)
 * private  i32              sortColumn         sorted column index (-1 = none)
 * private  bool             sortAscending      current sort direction
 * private  f32              rowHeight          body row height in Frame units
 * private  f32              headerHeight       header bar height in Frame units
 * private  bool             striped            zebra row striping toggle
 * private  TableRowSelectFn onSelectCb         optional row select callback
 * private  any              onSelectUd         row select callback userdata
 * private  TableSortFn      onSortCb           optional sort callback
 * private  any              onSortUd           sort callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   TablePanel(...)                     0/2-arity constructors
 * private  TablePanel_init(...)                shared arena-backed initializer
 *
 * --FUNCTIONS----------------------------
 * public   TablePanel_destroy                  destroys detached TablePanel
 * public   TablePanel_addColumn                appends column and header controls
 * public   TablePanel_addRow                   appends data row with cell strings
 * public   TablePanel_sortByColumn             sorts rows by column text
 * public   TablePanel_clearRows                clears all body rows
 * public   TablePanel_onResolveLayout          lays out header and ScrollPanel body
 * public   TablePanel_onCleanup                frees owned column and row slabs
 * private  tableSanitizePos                    clamps non-finite or small sizes
 * private  tableCopyText                       bounded UTF-8 buffer copy
 * private  tableCompareText                    ASCII/UTF-8 case-insensitive compare
 * private  tablePanelHandler                   builds PanelHandler for Panel_initBase
 * private  tableGrowColumns                    grows TableColumn slab in arena
 * private  tableGrowRows                       grows TableRow slab in arena
 * private  tableEnsureRowCells                 ensures row cell array covers columns
 * private  tableFormatHeaderTitle              updates header title with ^ / v
 * private  tableSyncRowVisuals                 updates zebra, hover, selection colors
 * private  tableRelayout                       reflows columns, rows, and scroll size
 * private  tableHeaderOnRelease                click handler for sortable headers
 * private  tableDividerOnHover                 hover highlight for column dividers
 * private  tableDividerOnDrag                  drag resize handler for dividers
 * private  tableRowOnHover                     hover handler for body rows
 * private  tableRowOnRelease                   click handler for body rows
 * private  tableBodyOnTick                     syncs headerBar X with ScrollPanel
 *
 * --GETTERS------------------------------
 * public   TablePanel_panel                    returns base Panel pointer
 * public   TablePanel_columnCount              returns column count
 * public   TablePanel_rowCount                 returns row count
 * public   TablePanel_selectedRow              returns selected row index
 *
 * --SETTERS------------------------------
 * public   TablePanel_setCellText              updates a cell's text string
 * public   TablePanel_setCellPanelRaw          mounts a custom Panel into a cell
 * public   TablePanel_setSelectedRow           sets selected row and refreshes UI
 * public   TablePanel_setRowHeight             sets body row height
 * public   TablePanel_setHeaderHeight          sets header bar height
 * public   TablePanel_setStriped               enables or disables zebra striping
 * public   TablePanel_onRowSelect              registers row selection callback
 * public   TablePanel_onSort                   registers column sort callback
 * ============================================================================
 */

;;GETTER
static Panel *TablePanel_baseMut(TablePanel *t)
{
    if (!t)
        return nullptr;

    return (Panel*) &(*t).base;
}

;;GETTER
static const Panel *TablePanel_baseConst(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (Panel*) &(*t).base;
}

;;GETTER
static Panel *TablePanel_hdrClipField(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).headerClip;
}

;;SETTER
static fn TablePanel_setHdrClipField(TablePanel *t, Panel *p)
{
    if (!t)
        return;

    (*t).headerClip = p;
}

;;GETTER
static Panel *TablePanel_hdrBarField(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).headerBar;
}

;;SETTER
static fn TablePanel_setHdrBarField(TablePanel *t, Panel *p)
{
    if (!t)
        return;

    (*t).headerBar = p;
}

;;GETTER
static ScrollPanel *TablePanel_scrollField(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).bodyScroll;
}

;;SETTER
static fn TablePanel_setScrollField(TablePanel *t, ScrollPanel *sp)
{
    if (!t)
        return;

    (*t).bodyScroll = sp;
}

;;GETTER
static TableColumn *TablePanel_colsField(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).columns;
}

;;SETTER
static fn TablePanel_setColsField(TablePanel *t, TableColumn *cols)
{
    if (!t)
        return;

    (*t).columns = cols;
}

;;GETTER
static u32 TablePanel_colCountField(const TablePanel *t)
{
    if (!t)
        return 0u;

    return (*t).columnCount;
}

;;SETTER
static fn TablePanel_setColCountField(TablePanel *t, u32 n)
{
    if (!t)
        return;

    (*t).columnCount = n;
}

;;GETTER
static u32 TablePanel_colCapField(const TablePanel *t)
{
    if (!t)
        return 0u;

    return (*t).columnCap;
}

;;SETTER
static fn TablePanel_setColCapField(TablePanel *t, u32 cap)
{
    if (!t)
        return;

    (*t).columnCap = cap;
}

;;GETTER
static TableRow *TablePanel_rowsField(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).rows;
}

;;SETTER
static fn TablePanel_setRowsField(TablePanel *t, TableRow *rows)
{
    if (!t)
        return;

    (*t).rows = rows;
}

;;GETTER
static u32 TablePanel_rowCountField(const TablePanel *t)
{
    if (!t)
        return 0u;

    return (*t).rowCount;
}

;;SETTER
static fn TablePanel_setRowCountField(TablePanel *t, u32 n)
{
    if (!t)
        return;

    (*t).rowCount = n;
}

;;GETTER
static u32 TablePanel_rowCapField(const TablePanel *t)
{
    if (!t)
        return 0u;

    return (*t).rowCap;
}

;;SETTER
static fn TablePanel_setRowCapField(TablePanel *t, u32 cap)
{
    if (!t)
        return;

    (*t).rowCap = cap;
}

;;GETTER
static i32 TablePanel_selRowField(const TablePanel *t)
{
    if (!t)
        return -1;

    return (*t).selectedRow;
}

;;SETTER
static fn TablePanel_setSelRowField(TablePanel *t, i32 r)
{
    if (!t)
        return;

    (*t).selectedRow = r;
}

;;GETTER
static i32 TablePanel_sortColField(const TablePanel *t)
{
    if (!t)
        return -1;

    return (*t).sortColumn;
}

;;GETTER
static bool TablePanel_sortAscField(const TablePanel *t)
{
    if (!t)
        return true;

    return (*t).sortAscending;
}

;;SETTER
static fn TablePanel_setSortFields(TablePanel *t, i32 col, bool asc)
{
    if (!t)
        return;

    (*t).sortColumn = col;
    (*t).sortAscending = asc;
}

;;GETTER
static f32 TablePanel_rowHField(const TablePanel *t)
{
    if (!t)
        return TABLE_DEFAULT_ROW_H;

    return (*t).rowHeight;
}

;;SETTER
static fn TablePanel_setRowHField(TablePanel *t, f32 h)
{
    if (!t)
        return;

    (*t).rowHeight = h;
}

;;GETTER
static f32 TablePanel_hdrHField(const TablePanel *t)
{
    if (!t)
        return TABLE_DEFAULT_HDR_H;

    return (*t).headerHeight;
}

;;SETTER
static fn TablePanel_setHdrHField(TablePanel *t, f32 h)
{
    if (!t)
        return;

    (*t).headerHeight = h;
}

;;GETTER
static bool TablePanel_stripedField(const TablePanel *t)
{
    if (!t)
        return true;

    return (*t).striped;
}

;;SETTER
static fn TablePanel_setStripedField(TablePanel *t, bool s)
{
    if (!t)
        return;

    (*t).striped = s;
}

;;GETTER
static TableRowSelectFn TablePanel_onSelectFn(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onSelectCb;
}

;;GETTER
static any TablePanel_onSelectData(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onSelectUd;
}

;;SETTER
static fn TablePanel_setOnSelectFields(TablePanel *t, TableRowSelectFn cb, any ud)
{
    if (!t)
        return;

    (*t).onSelectCb = cb;
    (*t).onSelectUd = ud;
}

;;GETTER
static TableSortFn TablePanel_onSortFn(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onSortCb;
}

;;GETTER
static any TablePanel_onSortData(const TablePanel *t)
{
    if (!t)
        return nullptr;

    return (*t).onSortUd;
}

;;SETTER
static fn TablePanel_setOnSortFields(TablePanel *t, TableSortFn cb, any ud)
{
    if (!t)
        return;

    (*t).onSortCb = cb;
    (*t).onSortUd = ud;
}

static f32 tableSanitizePos(f32 v, f32 minVal)
{
    if (!isfinite(v) || v < minVal)
        return minVal;

    return v;
}

static fn tableCopyText(utf8 *dst, bytes cap, string src)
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

static i32 tableCompareText(string a, string b)
{
    if (!a)
        a = "";

    if (!b)
        b = "";

    bytes i = 0u;
    while (a[i] != '\0' && b[i] != '\0') {
        utf8 ca = a[i];
        utf8 cb = b[i];
        if (ca >= 'A' && ca <= 'Z')
            ca = (utf8) (ca + ('a' - 'A'));

        if (cb >= 'A' && cb <= 'Z')
            cb = (utf8) (cb + ('a' - 'A'));

        if (ca != cb)
            return ca < cb ? -1 : 1;

        i++;
    }

    if (a[i] == b[i])
        return 0;

    return a[i] == '\0' ? -1 : 1;
}

;;GETTER
static TableColumn TableCol_read(const TableColumn *c)
{
    TableColumn zero;
    memset(&zero, 0, sizeof(TableColumn));
    if (!c)
        return zero;

    return *c;
}

;;GETTER
static string TableCol_titlePtr(const TableColumn *c)
{
    if (!c)
        return "";

    return (*c).title;
}

;;GETTER
static utf8 *TableCol_titleMut(TableColumn *c)
{
    if (!c)
        return nullptr;

    return (*c).title;
}

;;SETTER
static fn TableCol_setWidthField(TableColumn *c, f32 w)
{
    if (!c)
        return;

    (*c).width = w;
}

;;SETTER
static fn TableCol_initRecord(TableColumn *c, TablePanel *owner, u32 colIdx,
                              string title, f32 width, TableAlign align,
                              bool sortable, Panel *hdrCell, Label *hdrLbl,
                              Panel *divider)
{
    if (!c)
        return;

    memset(c, 0, sizeof(TableColumn));
    (*c).owner = owner;
    (*c).colIndex = colIdx;
    tableCopyText(TableCol_titleMut(c), TABLE_TITLE_CAP, title);
    (*c).width = width;
    (*c).align = align;
    (*c).sortable = sortable;
    (*c).headerCell = hdrCell;
    (*c).headerLabel = hdrLbl;
    (*c).divider = divider;
}

;;GETTER
static TableRow TableRow_read(const TableRow *r)
{
    TableRow zero;
    memset(&zero, 0, sizeof(TableRow));
    if (!r)
        return zero;

    return *r;
}

;;SETTER
static fn TableRow_setCellsField(TableRow *r, TableCell *cells, u32 cap)
{
    if (!r)
        return;

    (*r).cells = cells;
    (*r).cellCap = cap;
}

;;SETTER
static fn TableRow_setPanelField(TableRow *r, Panel *rp)
{
    if (!r)
        return;

    (*r).rowPanel = rp;
}

;;GETTER
static TableCell TableCell_read(const TableCell *c)
{
    TableCell zero;
    memset(&zero, 0, sizeof(TableCell));
    if (!c)
        return zero;

    return *c;
}

;;GETTER
static string TableCell_textPtr(const TableCell *c)
{
    if (!c)
        return "";

    return (*c).text;
}

;;GETTER
static utf8 *TableCell_textMut(TableCell *c)
{
    if (!c)
        return nullptr;

    return (*c).text;
}

;;SETTER
static fn TableCell_setTextField(TableCell *c, string text)
{
    if (!c)
        return;

    tableCopyText(TableCell_textMut(c), TABLE_CELL_CAP, text);
}

;;SETTER
static fn TableCell_setBoxField(TableCell *c, Panel *box, Label *lbl)
{
    if (!c)
        return;

    (*c).cellBox = box;
    (*c).label = lbl;
}

;;SETTER
static fn TableCell_setCustomViewField(TableCell *c, Panel *view)
{
    if (!c)
        return;

    (*c).customView = view;
}

static PanelHandler tablePanelHandler(TablePanel *t)
{
    PanelHandler h;
    memset(&h, 0, sizeof(PanelHandler));
    h.panel = TablePanel_baseMut(t);
    h.instance = t;
    h.kind = t ? PANEL_KIND_TABLE : PANEL_KIND_NONE;
    return h;
}

static bool tableGrowColumns(TablePanel *t)
{
    u32 count = TablePanel_colCountField(t);
    u32 cap = TablePanel_colCapField(t);
    if (count < cap)
        return true;

    u32 nextCap = cap == 0u ? TABLE_INITIAL_COL_CAP : cap * 2u;
    TableColumn *next = (TableColumn*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) nextCap * sizeof(TableColumn));
    if (!next)
        return false;

    memset(next, 0, (bytes) nextCap * sizeof(TableColumn));
    TableColumn *old = TablePanel_colsField(t);
    if (old && count > 0u) {
        memcpy(next, old, (bytes) count * sizeof(TableColumn));
        MemoryArena_free(Darling_arena(), old);
    }

    TablePanel_setColsField(t, next);
    TablePanel_setColCapField(t, nextCap);
    return true;
}

static bool tableGrowRows(TablePanel *t)
{
    u32 count = TablePanel_rowCountField(t);
    u32 cap = TablePanel_rowCapField(t);
    if (count < cap)
        return true;

    u32 nextCap = cap == 0u ? TABLE_INITIAL_ROW_CAP : cap * 2u;
    TableRow *next = (TableRow*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) nextCap * sizeof(TableRow));
    if (!next)
        return false;

    memset(next, 0, (bytes) nextCap * sizeof(TableRow));
    TableRow *old = TablePanel_rowsField(t);
    if (old && count > 0u) {
        memcpy(next, old, (bytes) count * sizeof(TableRow));
        MemoryArena_free(Darling_arena(), old);
    }

    TablePanel_setRowsField(t, next);
    TablePanel_setRowCapField(t, nextCap);
    return true;
}

static bool tableEnsureRowCells(TableRow *row, u32 needed)
{
    if (!row || needed == 0u)
        return false;

    TableRow rd = TableRow_read(row);
    if (rd.cellCap >= needed)
        return true;

    TableCell *next = (TableCell*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) needed * sizeof(TableCell));
    if (!next)
        return false;

    memset(next, 0, (bytes) needed * sizeof(TableCell));
    if (rd.cells && rd.cellCap > 0u) {
        memcpy(next, rd.cells, (bytes) rd.cellCap * sizeof(TableCell));
        MemoryArena_free(Darling_arena(), rd.cells);
    }

    TableRow_setCellsField(row, next, needed);
    return true;
}

static fn tableFormatHeaderTitle(const TablePanel *t, TableColumn *col)
{
    TableColumn cd = TableCol_read(col);
    if (!t || !col || !cd.headerLabel)
        return;

    utf8 buf[TABLE_TITLE_CAP + 4u];
    tableCopyText(buf, TABLE_TITLE_CAP, TableCol_titlePtr(col));

    i32 sortCol = TablePanel_sortColField(t);
    if (sortCol == (i32) cd.colIndex) {
        bytes len = 0u;
        while (buf[len] != '\0' && len < TABLE_TITLE_CAP)
            len++;

        buf[len] = ' ';
        buf[len + 1u] = TablePanel_sortAscField(t) ? '^' : 'v';
        buf[len + 2u] = '\0';
    }

    Label_setText(cd.headerLabel, buf);
}

static fn tableSyncRowVisuals(TablePanel *t)
{
    if (!t)
        return;

    u32 rCount = TablePanel_rowCountField(t);
    TableRow *rows = TablePanel_rowsField(t);
    i32 sel = TablePanel_selRowField(t);
    bool striped = TablePanel_stripedField(t);

    u32 bgEven = ColorRGBA_pack(22u, 27u, 38u, 255u);
    u32 bgOdd = ColorRGBA_pack(27u, 33u, 46u, 255u);
    u32 bgHover = ColorRGBA_pack(36u, 46u, 66u, 255u);
    u32 bgSel = ColorRGBA_pack(48u, 78u, 128u, 255u);

    for (u32 r = 0u; r < rCount; r++) {
        Panel *rp = rows[r].rowPanel;
        if (!rp)
            continue;

        if ((i32) r == sel)
            Panel_setBackground(rp, bgSel);
        else if (Panel_isHovered(rp))
            Panel_setBackground(rp, bgHover);
        else if (striped && (r & 1u) != 0u)
            Panel_setBackground(rp, bgOdd);
        else
            Panel_setBackground(rp, bgEven);
    }
}

static fn tablePlaceAlignedLabel(Label *lbl, f32 colW, f32 rowH, TableAlign align)
{
    if (!lbl)
        return;

    f32 lw = Label_width(lbl);
    f32 lh = Label_height(lbl);
    f32 y = (rowH - lh) * 0.5f;
    if (y < 2.0f)
        y = 2.0f;

    f32 x = 10.0f;
    if (align == TABLE_ALIGN_CENTER) {
        x = (colW - lw) * 0.5f;
        if (x < 4.0f)
            x = 4.0f;
    } else if (align == TABLE_ALIGN_RIGHT) {
        x = colW - lw - 10.0f;
        if (x < 4.0f)
            x = 4.0f;
    }

    Label_setOffset(lbl, x, y);
}

static fn tableRelayout(TablePanel *t)
{
    Panel *base = TablePanel_baseMut(t);
    Panel *hdrClip = TablePanel_hdrClipField(t);
    Panel *hdrBar = TablePanel_hdrBarField(t);
    ScrollPanel *sp = TablePanel_scrollField(t);
    if (!t || !base || !hdrClip || !hdrBar || !sp)
        return;

    f32 viewW = Panel_width(base);
    f32 viewH = Panel_height(base);
    f32 hdrH = TablePanel_hdrHField(t);
    f32 rowH = TablePanel_rowHField(t);
    if (hdrH > viewH)
        hdrH = viewH;

    f32 bodyH = viewH - hdrH;
    if (bodyH < 0.0f)
        bodyH = 0.0f;

    u32 colCount = TablePanel_colCountField(t);
    TableColumn *cols = TablePanel_colsField(t);
    f32 totalColW = 0.0f;
    for (u32 c = 0u; c < colCount; c++) {
        f32 cw = cols[c].width;
        if (cols[c].headerCell) {
            Panel_setLocation(cols[c].headerCell, totalColW, 0.0f);
            Panel_setSize(cols[c].headerCell, cw, hdrH);
            tableFormatHeaderTitle(t, &cols[c]);
            tablePlaceAlignedLabel(cols[c].headerLabel, cw, hdrH, cols[c].align);
        }

        if (cols[c].divider) {
            Panel_setLocation(cols[c].divider,
                              totalColW + cw - TABLE_DIVIDER_WIDTH * 0.5f, 0.0f);
            Panel_setSize(cols[c].divider, TABLE_DIVIDER_WIDTH, hdrH);
        }

        totalColW += cw;
    }

    if (totalColW < viewW)
        totalColW = viewW;

    Panel_setLocation(hdrClip, 0.0f, 0.0f);
    Panel_setSize(hdrClip, viewW, hdrH);
    Panel_setLocation(hdrBar, -ScrollPanel_getOffsetX(sp), 0.0f);
    Panel_setSize(hdrBar, totalColW, hdrH);

    Panel_setLocation(Panel_as(sp), 0.0f, hdrH);
    ScrollPanel_setViewportSize(sp, viewW, bodyH);

    u32 rowCount = TablePanel_rowCountField(t);
    TableRow *rows = TablePanel_rowsField(t);
    f32 totalRowH = (f32) rowCount * rowH;

    for (u32 r = 0u; r < rowCount; r++) {
        Panel *rp = rows[r].rowPanel;
        if (!rp)
            continue;

        Panel_setLocation(rp, 0.0f, (f32) r * rowH);
        Panel_setSize(rp, totalColW, rowH);

        f32 x = 0.0f;
        for (u32 c = 0u; c < colCount; c++) {
            f32 cw = cols[c].width;
            if (c < rows[r].cellCap) {
                TableCell cell = TableCell_read(&rows[r].cells[c]);
                if (cell.cellBox) {
                    Panel_setLocation(cell.cellBox, x, 0.0f);
                    Panel_setSize(cell.cellBox, cw, rowH);
                    if (cell.label)
                        tablePlaceAlignedLabel(cell.label, cw, rowH, cols[c].align);

                    if (cell.customView)
                        Panel_setSize(cell.customView, cw - 8.0f, rowH - 4.0f);
                }
            }

            x += cw;
        }
    }

    ScrollPanel_setContentSize(sp, totalColW, totalRowH);
    ScrollPanel_revalidate(sp);
    tableSyncRowVisuals(t);
}

static fn tableHeaderOnRelease(Panel *panel, f32 lx, f32 ly, any ud)
{
    TableColumn *col = (TableColumn*) ud;
    TableColumn cd = TableCol_read(col);
    if (!col || !cd.owner || !panel)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    if (!cd.sortable)
        return;

    TablePanel *t = cd.owner;
    i32 curSort = TablePanel_sortColField(t);
    bool asc = true;
    if (curSort == (i32) cd.colIndex)
        asc = !TablePanel_sortAscField(t);

    TablePanel_sortByColumn(t, cd.colIndex, asc);
    TableSortFn cb = TablePanel_onSortFn(t);
    if (cb)
        cb(t, cd.colIndex, asc, TablePanel_onSortData(t));
}

static fn tableDividerOnHover(Panel *panel, bool hovered, [[maybe_unused]] any ud)
{
    if (!panel)
        return;

    if (hovered)
        Panel_setBackground(panel, ColorRGBA_pack(110u, 168u, 255u, 220u));
    else
        Panel_setBackground(panel, ColorRGBA_pack(58u, 70u, 96u, 180u));
}

static fn tableDividerOnDrag([[maybe_unused]] Panel *panel, f32 dx,
                             [[maybe_unused]] f32 dy, any ud)
{
    TableColumn *col = (TableColumn*) ud;
    TableColumn cd = TableCol_read(col);
    if (!col || !cd.owner)
        return;

    f32 nextW = cd.width + dx;
    if (nextW < TABLE_MIN_COL_WIDTH)
        nextW = TABLE_MIN_COL_WIDTH;

    TableCol_setWidthField(col, nextW);
    tableRelayout(cd.owner);
}

static fn tableRowOnHover([[maybe_unused]] Panel *panel, [[maybe_unused]] bool hovered, any ud)
{
    tableSyncRowVisuals((TablePanel*) ud);
}

static fn tableRowOnRelease(Panel *panel, f32 lx, f32 ly, any ud)
{
    TablePanel *t = (TablePanel*) ud;
    if (!t || !panel)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    u32 rCount = TablePanel_rowCountField(t);
    TableRow *rows = TablePanel_rowsField(t);
    i32 found = -1;
    for (u32 r = 0u; r < rCount; r++) {
        if (rows[r].rowPanel == panel) {
            found = (i32) r;
            break;
        }
    }

    if (found < 0)
        return;

    TablePanel_setSelectedRow(t, found);
    TableRowSelectFn cb = TablePanel_onSelectFn(t);
    if (cb)
        cb(t, found, TablePanel_onSelectData(t));
}

static bool tableBodyOnTick([[maybe_unused]] Panel *panel,
                            [[maybe_unused]] f32 dtSeconds, any ud)
{
    TablePanel *t = (TablePanel*) ud;
    Panel *hdrBar = TablePanel_hdrBarField(t);
    ScrollPanel *sp = TablePanel_scrollField(t);
    if (!t || !hdrBar || !sp)
        return false;

    f32 targetX = -ScrollPanel_getOffsetX(sp);
    if (Panel_locationX(hdrBar) != targetX)
        Panel_setLocation(hdrBar, targetX, 0.0f);

    return false;
}

/**
 * Resolves header bar and X+Y ScrollPanel layout inside TablePanel bounds.
 * @param table        target TablePanel
 * @param resolvedRect resolved rectangle of the TablePanel
 */
fn TablePanel_onResolveLayout(TablePanel *table, Rect resolvedRect)
{
    Panel *base = TablePanel_baseMut(table);
    if (!table || !base)
        return;

    if (resolvedRect.width > 0.0f && resolvedRect.height > 0.0f)
        Panel_setSize(base, resolvedRect.width, resolvedRect.height);

    tableRelayout(table);
}

/**
 * Releases internal column and row slabs during Panel_destroy.
 * @param table target TablePanel
 */
fn TablePanel_onCleanup(TablePanel *table)
{
    if (!table)
        return;

    u32 rCount = TablePanel_rowCountField(table);
    TableRow *rows = TablePanel_rowsField(table);
    if (rows) {
        for (u32 r = 0u; r < rCount; r++) {
            if (rows[r].cells)
                MemoryArena_free(Darling_arena(), rows[r].cells);
        }

        MemoryArena_free(Darling_arena(), rows);
        TablePanel_setRowsField(table, nullptr);
    }

    TableColumn *cols = TablePanel_colsField(table);
    if (cols) {
        MemoryArena_free(Darling_arena(), cols);
        TablePanel_setColsField(table, nullptr);
    }

    TablePanel_setColCountField(table, 0u);
    TablePanel_setColCapField(table, 0u);
    TablePanel_setRowCountField(table, 0u);
    TablePanel_setRowCapField(table, 0u);
}

static TablePanel *TablePanel_init(f32 width, f32 height)
{
    TablePanel *t = (TablePanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TablePanel));
    if (!t)
        return nullptr;

    memset(t, 0, sizeof(TablePanel));
    Panel *base = TablePanel_baseMut(t);
    if (!ContentPanel_initBase((ContentPanel*) base, width, height, tablePanelHandler(t))) {
        MemoryArena_free(Darling_arena(), t);
        return nullptr;
    }

    Panel *hdrClip = Panel(width, TABLE_DEFAULT_HDR_H);
    Panel *hdrBar = Panel(width, TABLE_DEFAULT_HDR_H);
    ScrollPanel *sp = ScrollPanel(width, height - TABLE_DEFAULT_HDR_H);
    if (!hdrClip || !hdrBar || !sp) {
        Panel_destroy(hdrClip);
        Panel_destroy(hdrBar);
        ScrollPanel_destroy(sp);
        Panel_destroy(base);
        return nullptr;
    }

    Panel_setClipsChildren(hdrClip, true);
    Panel_setBackground(hdrClip, ColorRGBA_pack(28u, 35u, 50u, 255u));
    Panel_setBackground(hdrBar, ColorRGBA_pack(28u, 35u, 50u, 255u));
    Panel_setBorder(hdrClip, ColorRGBA_pack(56u, 68u, 94u, 255u), 1.0f);

    ScrollPanel_setFitWidth(sp, false);
    Panel_setBackground(Panel_as(sp), ColorRGBA_pack(18u, 22u, 32u, 255u));

    if (!Panel_add(hdrClip, hdrBar) || !Panel_add(base, hdrClip) || !Panel_add(base, Panel_as(sp))) {
        Panel_destroy(hdrClip);
        ScrollPanel_destroy(sp);
        Panel_destroy(base);
        return nullptr;
    }

    TablePanel_setHdrClipField(t, hdrClip);
    TablePanel_setHdrBarField(t, hdrBar);
    TablePanel_setScrollField(t, sp);
    TablePanel_setSelRowField(t, -1);
    TablePanel_setSortFields(t, -1, true);
    TablePanel_setRowHField(t, TABLE_DEFAULT_ROW_H);
    TablePanel_setHdrHField(t, TABLE_DEFAULT_HDR_H);
    TablePanel_setStripedField(t, true);

    Panel_setBackground(base, ColorRGBA_pack(18u, 22u, 32u, 255u));
    Panel_setBorder(base, ColorRGBA_pack(52u, 64u, 88u, 255u), 1.0f);
    Panel_onTick(base, tableBodyOnTick, t);

    tableRelayout(t);
    return t;
}

;;CONSTRUCTOR
/**
 * Constructs a TablePanel with default dimensions.
 * @return newly allocated TablePanel, or nullptr on allocation failure
 */
TablePanel *TablePanel_0()
{
    return TablePanel_init(TABLE_DEFAULT_WIDTH, TABLE_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
/**
 * Constructs a TablePanel with explicit width and height.
 * @param width  initial width in Frame units
 * @param height initial height in Frame units
 * @return newly allocated TablePanel, or nullptr on allocation failure
 */
TablePanel *TablePanel_2(f32 width, f32 height)
{
    return TablePanel_init(width, height);
}

;;DECONSTRUCT
/**
 * Destroys a detached TablePanel and its header, scroll body, and slabs.
 * @param table target TablePanel
 */
fn TablePanel_destroy(TablePanel *table)
{
    if (!table)
        return;

    TablePanel_onCleanup(table);
    Panel_destroy(TablePanel_baseMut(table));
}

;;GETTER
/**
 * Returns the embedded base Panel pointer for a TablePanel.
 * @param table target TablePanel
 * @return base Panel pointer, or nullptr
 */
Panel *TablePanel_panel(const TablePanel *table)
{
    return (Panel*) TablePanel_baseConst(table);
}

/**
 * Appends a column to the table header and initializes its resize divider.
 * @param table    target TablePanel
 * @param title    column header title
 * @param width    initial column width in Frame units
 * @param align    horizontal cell alignment
 * @param sortable true if clicking the header sorts rows
 * @return 0-based column index, or -1 on failure
 */
i32 TablePanel_addColumn(TablePanel *table, string title, f32 width,
                         TableAlign align, bool sortable)
{
    Panel *hdrBar = TablePanel_hdrBarField(table);
    if (!table || !hdrBar)
        return -1;

    if (!tableGrowColumns(table))
        return -1;

    u32 colIdx = TablePanel_colCountField(table);
    f32 colW = tableSanitizePos(width, TABLE_MIN_COL_WIDTH);
    f32 hdrH = TablePanel_hdrHField(table);

    Panel *hdrCell = Panel(colW, hdrH);
    Panel *divider = Panel(TABLE_DIVIDER_WIDTH, hdrH);
    Label *hdrLbl = Label(title ? title : "", ColorRGBA_pack(220u, 230u, 248u, 255u));
    if (!hdrCell || !divider || !hdrLbl) {
        Panel_destroy(hdrCell);
        Panel_destroy(divider);
        Label_destroy(hdrLbl);
        return -1;
    }

    Label_setBold(hdrLbl, true);
    if (!Panel_addLabel(hdrCell, hdrLbl)) {
        Label_destroy(hdrLbl);
        Panel_destroy(hdrCell);
        Panel_destroy(divider);
        return -1;
    }

    Panel_setBackground(hdrCell, ColorRGBA_pack(28u, 35u, 50u, 255u));
    Panel_setBackground(divider, ColorRGBA_pack(58u, 70u, 96u, 180u));
    Panel_setZIndex(divider, 2);

    if (!Panel_add(hdrBar, hdrCell) || !Panel_add(hdrBar, divider)) {
        Panel_destroy(hdrCell);
        Panel_destroy(divider);
        return -1;
    }

    TableColumn *cols = TablePanel_colsField(table);
    TableColumn *col = &cols[colIdx];
    TableCol_initRecord(col, table, colIdx, title, colW, align, sortable,
                        hdrCell, hdrLbl, divider);

    Panel_onRelease(hdrCell, tableHeaderOnRelease, col);
    Panel_onHover(divider, tableDividerOnHover, col);
    Panel_onDrag(divider, tableDividerOnDrag, col);

    TablePanel_setColCountField(table, colIdx + 1u);

    u32 rCount = TablePanel_rowCountField(table);
    TableRow *rows = TablePanel_rowsField(table);
    for (u32 r = 0u; r < rCount; r++) {
        if (tableEnsureRowCells(&rows[r], colIdx + 1u)) {
            Panel *box = Panel(colW, TablePanel_rowHField(table));
            Label *lbl = Label("", ColorRGBA_pack(205u, 215u, 235u, 255u));
            if (box && lbl && Panel_addLabel(box, lbl) && Panel_add(rows[r].rowPanel, box)) {
                Panel_setClipsChildren(box, true);
                Panel_setBackground(box, ColorRGBA_pack(0u, 0u, 0u, 0u));
                rows[r].cells[colIdx].cellBox = box;
                rows[r].cells[colIdx].label = lbl;
            } else {
                Label_destroy(lbl);
                Panel_destroy(box);
            }
        }
    }

    tableRelayout(table);
    return (i32) colIdx;
}

/**
 * Appends a row of text cells to the table body.
 * @param table     target TablePanel
 * @param cells     array of cell strings
 * @param cellCount number of entries in cells
 * @return 0-based row index, or -1 on failure
 */
i32 TablePanel_addRow(TablePanel *table, const string *cells, u32 cellCount)
{
    ScrollPanel *sp = TablePanel_scrollField(table);
    if (!table || !sp)
        return -1;

    Panel *content = ScrollPanel_content(sp);
    if (!content)
        return -1;

    if (!tableGrowRows(table))
        return -1;

    u32 rowIdx = TablePanel_rowCountField(table);
    u32 colCount = TablePanel_colCountField(table);
    u32 allocCols = colCount > 0u ? colCount : 1u;
    f32 rowH = TablePanel_rowHField(table);

    Panel *rowPanel = Panel(Panel_width(TablePanel_baseConst(table)), rowH);
    if (!rowPanel)
        return -1;

    TableRow *rows = TablePanel_rowsField(table);
    TableRow *row = &rows[rowIdx];
    memset(row, 0, sizeof(TableRow));
    if (!tableEnsureRowCells(row, allocCols)) {
        Panel_destroy(rowPanel);
        return -1;
    }

    TableRow rd = TableRow_read(row);
    for (u32 c = 0u; c < colCount; c++) {
        string txt = (cells && c < cellCount && cells[c]) ? cells[c] : "";
        TableCell *tc = &rd.cells[c];
        TableCell_setTextField(tc, txt);

        Panel *box = Panel(100.0f, rowH);
        Label *lbl = Label(TableCell_textPtr(tc), ColorRGBA_pack(205u, 215u, 235u, 255u));
        if (box && lbl && Panel_addLabel(box, lbl) && Panel_add(rowPanel, box)) {
            Panel_setClipsChildren(box, true);
            Panel_setBackground(box, ColorRGBA_pack(0u, 0u, 0u, 0u));
            TableCell_setBoxField(tc, box, lbl);
        } else {
            Label_destroy(lbl);
            Panel_destroy(box);
        }
    }

    Panel_onHover(rowPanel, tableRowOnHover, table);
    Panel_onRelease(rowPanel, tableRowOnRelease, table);

    if (!Panel_add(content, rowPanel)) {
        MemoryArena_free(Darling_arena(), rd.cells);
        TableRow_setCellsField(row, nullptr, 0u);
        Panel_destroy(rowPanel);
        return -1;
    }

    TableRow_setPanelField(row, rowPanel);
    TablePanel_setRowCountField(table, rowIdx + 1u);
    tableRelayout(table);
    return (i32) rowIdx;
}

;;SETTER
/**
 * Updates the text string of a cell at (row, col).
 * @param table target TablePanel
 * @param row   0-based row index
 * @param col   0-based column index
 * @param text  new UTF-8 cell text
 */
fn TablePanel_setCellText(TablePanel *table, u32 row, u32 col, string text)
{
    if (!table)
        return;

    if (row >= TablePanel_rowCountField(table) || col >= TablePanel_colCountField(table))
        return;

    TableRow *rows = TablePanel_rowsField(table);
    TableRow rd = TableRow_read(&rows[row]);
    if (col >= rd.cellCap)
        return;

    TableCell *cell = &rd.cells[col];
    TableCell_setTextField(cell, text);
    TableCell cd = TableCell_read(cell);
    if (cd.label)
        Label_setText(cd.label, TableCell_textPtr(cell));

    tableRelayout(table);
}

;;SETTER
/**
 * Mounts a custom Panel into cell (row, col), replacing any prior custom view.
 * @param table target TablePanel
 * @param row   0-based row index
 * @param col   0-based column index
 * @param cell  custom Panel to mount (or nullptr to restore text label)
 */
fn TablePanel_setCellPanelRaw(TablePanel *table, u32 row, u32 col, Panel *cell)
{
    if (!table)
        return;

    if (row >= TablePanel_rowCountField(table) || col >= TablePanel_colCountField(table))
        return;

    TableRow *rows = TablePanel_rowsField(table);
    TableRow rd = TableRow_read(&rows[row]);
    if (col >= rd.cellCap)
        return;

    TableCell *tc = &rd.cells[col];
    TableCell cd = TableCell_read(tc);
    if (!cd.cellBox)
        return;

    if (cd.customView && cd.customView != cell) {
        Panel_remove(cd.cellBox, cd.customView);
        Panel_destroy(cd.customView);
        TableCell_setCustomViewField(tc, nullptr);
    }

    if (cell) {
        if (cd.label)
            Label_setVisible(cd.label, false);

        Panel_setLocation(cell, 4.0f, 2.0f);
        if (Panel_add(cd.cellBox, cell))
            TableCell_setCustomViewField(tc, cell);
    } else if (cd.label) {
        Label_setVisible(cd.label, true);
    }

    tableRelayout(table);
}

/**
 * Sorts table rows lexicographically by the specified column.
 * @param table     target TablePanel
 * @param col       0-based column index
 * @param ascending true for ascending order, false for descending
 */
fn TablePanel_sortByColumn(TablePanel *table, u32 col, bool ascending)
{
    if (!table)
        return;

    u32 colCount = TablePanel_colCountField(table);
    u32 rowCount = TablePanel_rowCountField(table);
    if (col >= colCount)
        return;

    TableRow *rows = TablePanel_rowsField(table);
    TableRow *selectedPtr = nullptr;
    i32 sel = TablePanel_selRowField(table);
    if (sel >= 0 && (u32) sel < rowCount)
        selectedPtr = &rows[sel];

    Panel *selectedPanel = selectedPtr ? TableRow_read(selectedPtr).rowPanel : nullptr;

    for (u32 i = 1u; i < rowCount; i++) {
        TableRow key = rows[i];
        string keyText = col < key.cellCap ? key.cells[col].text : "";
        u32 j = i;
        while (j > 0u) {
            string prevText = col < rows[j - 1u].cellCap ? rows[j - 1u].cells[col].text : "";
            i32 cmp = tableCompareText(prevText, keyText);
            bool swap = ascending ? (cmp > 0) : (cmp < 0);
            if (!swap)
                break;

            rows[j] = rows[j - 1u];
            j--;
        }

        rows[j] = key;
    }

    if (selectedPanel) {
        for (u32 r = 0u; r < rowCount; r++) {
            if (rows[r].rowPanel == selectedPanel) {
                TablePanel_setSelRowField(table, (i32) r);
                break;
            }
        }
    }

    TablePanel_setSortFields(table, (i32) col, ascending);
    tableRelayout(table);
}

/**
 * Removes and destroys all rows in the table body while preserving columns.
 * @param table target TablePanel
 */
fn TablePanel_clearRows(TablePanel *table)
{
    ScrollPanel *sp = TablePanel_scrollField(table);
    if (!table || !sp)
        return;

    Panel *content = ScrollPanel_content(sp);
    if (content)
        Panel_clearChildren(content);

    u32 rCount = TablePanel_rowCountField(table);
    TableRow *rows = TablePanel_rowsField(table);
    if (rows) {
        for (u32 r = 0u; r < rCount; r++) {
            if (rows[r].cells) {
                MemoryArena_free(Darling_arena(), rows[r].cells);
                rows[r].cells = nullptr;
                rows[r].cellCap = 0u;
            }

            rows[r].rowPanel = nullptr;
        }
    }

    TablePanel_setRowCountField(table, 0u);
    TablePanel_setSelRowField(table, -1);
    tableRelayout(table);
}

;;GETTER
/**
 * Returns the number of columns in the table.
 * @param table target TablePanel
 * @return column count
 */
u32 TablePanel_columnCount(const TablePanel *table)
{
    return TablePanel_colCountField(table);
}

;;GETTER
/**
 * Returns the number of rows in the table.
 * @param table target TablePanel
 * @return row count
 */
u32 TablePanel_rowCount(const TablePanel *table)
{
    return TablePanel_rowCountField(table);
}

;;GETTER
/**
 * Returns the currently selected row index, or -1 if none.
 * @param table target TablePanel
 * @return selected row index
 */
i32 TablePanel_selectedRow(const TablePanel *table)
{
    return TablePanel_selRowField(table);
}

;;SETTER
/**
 * Sets the selected row index (-1 clears selection) and updates row visuals.
 * @param table target TablePanel
 * @param row   0-based row index or -1
 */
fn TablePanel_setSelectedRow(TablePanel *table, i32 row)
{
    if (!table)
        return;

    i32 rCount = (i32) TablePanel_rowCountField(table);
    if (row < -1 || row >= rCount)
        row = -1;

    TablePanel_setSelRowField(table, row);
    tableSyncRowVisuals(table);
}

;;SETTER
/**
 * Sets the height of body rows in Frame units.
 * @param table  target TablePanel
 * @param height row height (clamped to >= 16.0f)
 */
fn TablePanel_setRowHeight(TablePanel *table, f32 height)
{
    if (!table)
        return;

    TablePanel_setRowHField(table, tableSanitizePos(height, 16.0f));
    tableRelayout(table);
}

;;SETTER
/**
 * Sets the height of the column header bar in Frame units.
 * @param table  target TablePanel
 * @param height header height (clamped to >= 20.0f)
 */
fn TablePanel_setHeaderHeight(TablePanel *table, f32 height)
{
    if (!table)
        return;

    TablePanel_setHdrHField(table, tableSanitizePos(height, 20.0f));
    tableRelayout(table);
}

;;SETTER
/**
 * Enables or disables alternating zebra row striping.
 * @param table   target TablePanel
 * @param striped true for alternating row backgrounds
 */
fn TablePanel_setStriped(TablePanel *table, bool striped)
{
    if (!table)
        return;

    TablePanel_setStripedField(table, striped);
    tableSyncRowVisuals(table);
}

;;SETTER
/**
 * Registers a callback invoked when a body row is selected.
 * @param table    target TablePanel
 * @param cb       callback function pointer
 * @param userdata caller context pointer
 */
fn TablePanel_onRowSelect(TablePanel *table, TableRowSelectFn cb, any userdata)
{
    TablePanel_setOnSelectFields(table, cb, userdata);
}

;;SETTER
/**
 * Registers a callback invoked when a sortable column header is clicked.
 * @param table    target TablePanel
 * @param cb       callback function pointer
 * @param userdata caller context pointer
 */
fn TablePanel_onSort(TablePanel *table, TableSortFn cb, any userdata)
{
    TablePanel_setOnSortFields(table, cb, userdata);
}
