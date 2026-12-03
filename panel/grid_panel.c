/** darling/panel/grid_panel.c -- uniform multi-column 2D grid container inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(GridPanelData, base) == 0, "GridPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Uniform multi-column 2D grid layout container inheriting Panel at offset 0.
 * Places child Panels left-to-right, top-to-bottom across N columns with
 * configurable gaps, padding, and optional fixed row height, reflowing
 * automatically on parent LayoutPanel or Frame resize.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: GridPanel (panel/grid_panel.c)
 * ============================================================================
 * 2D grid container solving uniform cell positions and dimensions for children.
 *
 * --CONSTRUCTORS-------------------------
 * public   GridPanel(...)                 0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   GridPanel_add                  mounts a child Panel and re-lays out
 * public   GridPanel_layout               solves cell rects for all children
 * public   GridPanel_destroy              destroys detached GridPanel * --GETTERS------------------------------
 * public   GridPanel_panel                returns base Panel pointer
 * public   GridPanel_columns              column count getter
 * public   GridPanel_rowHeight            fixed row height getter (0 = auto)
 *
 * --SETTERS------------------------------
 * public   GridPanel_setColumns           sets column count (>= 1)
 * public   GridPanel_setGap               sets horizontal and vertical cell gaps
 * public   GridPanel_setPadding           sets outer X/Y padding
 * public   GridPanel_setRowHeight         sets fixed row height (0 = auto)
 * ============================================================================
 */

;;LAYERS
/**
 * <grid cells (row-major order)>
 * <panel>
 */

;;GETTER
static Panel GridPanel_baseMut(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = g.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel GridPanel_baseConst(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = g.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static u32 GridPanel_columnsField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 1u;

    return (*d).columns;
}

;;SETTER
static fn GridPanel_setColumnsField(GridPanel g, u32 cols)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return;

    (*d).columns = cols > 0u ? cols : 1u;
}

;;GETTER
static f32 GridPanel_gapXField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).gapX;
}

;;GETTER
static f32 GridPanel_gapYField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).gapY;
}

;;SETTER
static fn GridPanel_setGapFields(GridPanel g, f32 gx, f32 gy)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return;

    (*d).gapX = gx > 0.0f ? gx : 0.0f;
    (*d).gapY = gy > 0.0f ? gy : 0.0f;
}

;;GETTER
static f32 GridPanel_padXField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padX;
}

;;GETTER
static f32 GridPanel_padYField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padY;
}

;;SETTER
static fn GridPanel_setPadFields(GridPanel g, f32 px, f32 py)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return;

    (*d).padX = px > 0.0f ? px : 0.0f;
    (*d).padY = py > 0.0f ? py : 0.0f;
}

;;GETTER
static f32 GridPanel_rowHeightField(GridPanel g)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).rowHeight;
}

;;SETTER
static fn GridPanel_setRowHeightField(GridPanel g, f32 rh)
{
    GridPanelData *d = g.pointer;
    if (!d || d == FREED)
        return;

    (*d).rowHeight = rh > 0.0f ? rh : 0.0f;
}

/**
 * Internal layout dispatch invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param grid         target GridPanel @param resolvedRect resolved rectangle of the GridPanel
 */
fn GridPanel_onResolveLayout(GridPanel grid, Rect resolvedRect)
{
    (discard) resolvedRect;
    Panel base = GridPanel_baseMut(grid);
    if (!grid.pointer || !base.pointer)
        return;

    GridPanel_layout(grid);
}

static GridPanel GridPanel_init(u32 columns, f32 width, f32 height)
{
    GridPanelData *d = (GridPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(GridPanelData));
    if (!d)
        return GridPanel_zero();

    memset(d, 0, sizeof(GridPanelData));
    GridPanel g = GridPanel_zero();
    g.id = TYPE_BYTE_ARRAY;
    g.pointer = d;
    Panel base = GridPanel_baseMut(g);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, PanelHandler_fromGrid(g))) {
        MemoryArena_free(Darling_arena(), g.pointer);
        return GridPanel_zero();
    }

    Panel_setBackground(base, ColorRGBA_pack(0u, 0u, 0u, 0u));
    GridPanel_setColumnsField(g, columns);
    GridPanel_setGapFields(g, 12.0f, 12.0f);
    GridPanel_setPadFields(g, 0.0f, 0.0f);
    GridPanel_setRowHeightField(g, 0.0f);
    return g;
}

;;CONSTRUCTOR
GridPanel GridPanel_0()
{
    return GridPanel_init(2u, 400.0f, 300.0f);
}

;;CONSTRUCTOR
GridPanel GridPanel_1(u32 columns)
{
    return GridPanel_init(columns, 400.0f, 300.0f);
}

;;CONSTRUCTOR
GridPanel GridPanel_3(u32 columns, f32 width, f32 height)
{
    return GridPanel_init(columns, width, height);
}

;;DECONSTRUCT
fn GridPanel_destroy(GridPanel *grid)
{
    if (!grid)
        return;

    Panel p = GridPanel_baseMut(*grid);
    if (!Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

Panel GridPanel_panel(GridPanel grid)
{
    return (Panel ) GridPanel_baseConst(grid);
}

bool GridPanel_add(GridPanel grid, Panel child)
{
    if (!grid.pointer || !child.pointer)
        return false;

    if (!Panel_add(GridPanel_baseMut(grid), child))
        return false;

    GridPanel_layout(grid);
    return true;
}

bool GridPanel_remove(GridPanel grid, Panel child)
{
    if (!grid.pointer || !child.pointer)
        return false;

    if (!Panel_remove(GridPanel_baseMut(grid), child))
        return false;

    GridPanel_layout(grid);
    return true;
}

fn GridPanel_setColumns(GridPanel grid, u32 columns)
{
    if (!grid.pointer)
        return;

    GridPanel_setColumnsField(grid, columns);
    GridPanel_layout(grid);
}

u32 GridPanel_columns(GridPanel grid)
{
    return GridPanel_columnsField(grid);
}

fn GridPanel_setGap(GridPanel grid, f32 gapX, f32 gapY)
{
    if (!grid.pointer)
        return;

    GridPanel_setGapFields(grid, gapX, gapY);
    GridPanel_layout(grid);
}

fn GridPanel_setPadding(GridPanel grid, f32 padX, f32 padY)
{
    if (!grid.pointer)
        return;

    GridPanel_setPadFields(grid, padX, padY);
    GridPanel_layout(grid);
}

fn GridPanel_setRowHeight(GridPanel grid, f32 rowHeight)
{
    if (!grid.pointer)
        return;

    GridPanel_setRowHeightField(grid, rowHeight);
    GridPanel_layout(grid);
}

f32 GridPanel_rowHeight(GridPanel grid)
{
    return GridPanel_rowHeightField(grid);
}

fn GridPanel_layout(GridPanel grid)
{
    if (!grid.pointer)
        return;

    Panel host = GridPanel_baseMut(grid);
    i32 count = Panel_childCount(host);
    if (count <= 0)
        return;

    f32 childUis = Panel_effectiveUiScale(host);
    u32 cols = GridPanel_columnsField(grid);
    u32 rows = ((u32) count + cols - 1u) / cols;
    f32 px = GridPanel_padXField(grid) * childUis;
    f32 py = GridPanel_padYField(grid) * childUis;
    f32 gx = GridPanel_gapXField(grid) * childUis;
    f32 gy = GridPanel_gapYField(grid) * childUis;

    f32 innerW = Panel_width(host) - px * 2.0f;
    f32 innerH = Panel_height(host) - py * 2.0f;
    f32 totalGapX = cols > 1u ? gx * (f32) (cols - 1u) : 0.0f;
    f32 cellW = (innerW - totalGapX) / (f32) cols;
    if (cellW < 0.0f)
        cellW = 0.0f;

    f32 fixedRh = GridPanel_rowHeightField(grid) * childUis;
    f32 cellH = fixedRh;
    if (cellH <= 0.0f) {
        f32 totalGapY = rows > 1u ? gy * (f32) (rows - 1u) : 0.0f;
        cellH = (innerH - totalGapY) / (f32) rows;
        if (cellH < 0.0f)
            cellH = 0.0f;
    }

    for (i32 i = 0; i < count; i++) {
        u32 col = (u32) i % cols;
        u32 row = (u32) i / cols;
        Panel child = Panel_child(host, i);
        Panel_setFillParent(child, false);
        Panel_setSticky(child, 0u);
        Panel_setAnchor(child, PART_TOP_LEFT);
        Panel_setPivot(child, PART_TOP_LEFT);
        Panel_setLayoutLocation(child, px + (f32) col * (cellW + gx), py + (f32) row * (cellH + gy));
        Panel_setLayoutSize(child, cellW, cellH);
    }
}
