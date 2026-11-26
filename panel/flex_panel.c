/** darling/panel/flex_panel.c -- row/column flex layout container inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(FlexPanel, base) == 0, "FlexPanel must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * Row or column flex layout container inheriting Panel at offset 0 with gap,
 * padding, and cross-axis alignment.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: FlexPanel (panel/flex_panel.c)
 * ============================================================================
 * Positions visible child Panels sequentially along FLEX_ROW or FLEX_COLUMN.
 *
 * --CONSTRUCTORS-------------------------
 * public   FlexPanel(...)          1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   FlexPanel_add           mounts child Panel and re-lays out
 * public   FlexPanel_layout        reflows children inside current bounds
 * public   FlexPanel_destroy       destroys detached FlexPanel
 *
 * --GETTERS------------------------------
 * public   FlexPanel_panel         returns base Panel pointer
 *
 * --SETTERS------------------------------
 * public   FlexPanel_setDirection  sets FLEX_ROW or FLEX_COLUMN
 * public   FlexPanel_setAlign      sets cross-axis alignment
 * public   FlexPanel_setGap        sets spacing between children
 * public   FlexPanel_setPadding    sets container padding
 * ============================================================================
 */

;;LAYERS
/**
 * <children (row or column flow)>
 * <panel>
 */

;;GETTER
static Panel *FlexPanel_baseMut(FlexPanel *f)
{
    if (!f)
        return nullptr;

    return &(*f).base;
}

;;GETTER
static const Panel *FlexPanel_baseConst(const FlexPanel *f)
{
    if (!f)
        return nullptr;

    return &(*f).base;
}

;;GETTER
static FlexDirection FlexPanel_dirField(const FlexPanel *f)
{
    if (!f)
        return FLEX_ROW;

    return (*f).direction;
}

;;SETTER
static fn FlexPanel_setDirField(FlexPanel *f, FlexDirection d)
{
    if (!f)
        return;

    (*f).direction = d;
}

;;GETTER
static FlexAlign FlexPanel_alignField(const FlexPanel *f)
{
    if (!f)
        return FLEX_START;

    return (*f).crossAlign;
}

;;SETTER
static fn FlexPanel_setAlignField(FlexPanel *f, FlexAlign a)
{
    if (!f)
        return;

    (*f).crossAlign = a;
}

;;GETTER
static f32 FlexPanel_gapField(const FlexPanel *f)
{
    if (!f)
        return 0.0f;

    return (*f).gap;
}

;;SETTER
static fn FlexPanel_setGapField(FlexPanel *f, f32 g)
{
    if (!f)
        return;

    (*f).gap = g;
}

;;GETTER
static f32 FlexPanel_padXField(const FlexPanel *f)
{
    if (!f)
        return 0.0f;

    return (*f).padX;
}

;;GETTER
static f32 FlexPanel_padYField(const FlexPanel *f)
{
    if (!f)
        return 0.0f;

    return (*f).padY;
}

;;SETTER
static fn FlexPanel_setPadFields(FlexPanel *f, f32 px, f32 py)
{
    if (!f)
        return;

    (*f).padX = px;
    (*f).padY = py;
}

/**
 * Internal layout dispatch invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param flex         target FlexPanel
 * @param resolvedRect resolved rectangle of the FlexPanel
 */
fn FlexPanel_onResolveLayout(FlexPanel *flex, Rect resolvedRect)
{
    Panel *base = FlexPanel_baseMut(flex);
    if (!flex || !base)
        return;

    if (resolvedRect.width > 0.0f && resolvedRect.height > 0.0f)
        Panel_setSize(base, resolvedRect.width, resolvedRect.height);

    FlexPanel_layout(flex);
}

static FlexPanel *FlexPanel_init(FlexDirection direction, f32 width, f32 height)
{
    FlexPanel *f = (FlexPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(FlexPanel));
    if (!f)
        return nullptr;

    memset(f, 0, sizeof(FlexPanel));
    Panel *base = FlexPanel_baseMut(f);
    if (!Panel_initBase(base, width, height, PanelHandler_fromFlex(f))) {
        MemoryArena_free(Darling_arena(), f);
        return nullptr;
    }

    FlexPanel_setDirField(f, direction);
    FlexPanel_setAlignField(f, FLEX_START);
    FlexPanel_setGapField(f, 8.0f);
    FlexPanel_setPadFields(f, 8.0f, 8.0f);
    return f;
}

;;CONSTRUCTOR
FlexPanel *FlexPanel_1(FlexDirection direction)
{
    return FlexPanel_init(direction, 0.0f, 0.0f);
}

;;CONSTRUCTOR
FlexPanel *FlexPanel_3(FlexDirection direction, f32 width, f32 height)
{
    return FlexPanel_init(direction, width, height);
}

;;DECONSTRUCT
fn FlexPanel_destroy(FlexPanel *flex)
{
    if (!flex)
        return;

    Panel *p = FlexPanel_baseMut(flex);
    if (!Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

Panel *FlexPanel_panel(const FlexPanel *flex)
{
    return (Panel*) FlexPanel_baseConst(flex);
}

bool FlexPanel_add(FlexPanel *flex, Panel *child)
{
    if (!flex || !child)
        return false;

    if (!Panel_add(FlexPanel_baseMut(flex), child))
        return false;

    FlexPanel_layout(flex);
    return true;
}

fn FlexPanel_setDirection(FlexPanel *flex, FlexDirection direction)
{
    FlexPanel_setDirField(flex, direction);
    FlexPanel_layout(flex);
}

fn FlexPanel_setAlign(FlexPanel *flex, FlexAlign crossAlign)
{
    FlexPanel_setAlignField(flex, crossAlign);
    FlexPanel_layout(flex);
}

fn FlexPanel_setGap(FlexPanel *flex, f32 gap)
{
    FlexPanel_setGapField(flex, gap);
    FlexPanel_layout(flex);
}

fn FlexPanel_setPadding(FlexPanel *flex, f32 padX, f32 padY)
{
    FlexPanel_setPadFields(flex, padX, padY);
    FlexPanel_layout(flex);
}

fn FlexPanel_layout(FlexPanel *flex)
{
    Panel *p = FlexPanel_baseMut(flex);
    if (!flex || !p)
        return;

    f32 padX = FlexPanel_padXField(flex);
    f32 padY = FlexPanel_padYField(flex);
    f32 gap = FlexPanel_gapField(flex);
    FlexDirection dir = FlexPanel_dirField(flex);
    FlexAlign align = FlexPanel_alignField(flex);
    f32 innerW = Panel_width(p) - padX * 2.0f;
    f32 innerH = Panel_height(p) - padY * 2.0f;
    if (innerW < 0.0f)
        innerW = 0.0f;

    if (innerH < 0.0f)
        innerH = 0.0f;

    f32 cursor = dir == FLEX_ROW ? padX : padY;
    i32 n = Panel_childCount(p);
    for (i32 i = 0; i < n; i++) {
        Panel *child = Panel_child(p, i);
        if (!child || !Panel_isVisible(child))
            continue;

        f32 cw = Panel_width(child);
        f32 ch = Panel_height(child);
        Panel_setAnchor(child, PART_TOP_LEFT);
        Panel_setPivot(child, PART_TOP_LEFT);
        if (dir == FLEX_ROW) {
            f32 cy = padY;
            if (align == FLEX_STRETCH && innerH > 0.0f) {
                Panel_setSize(child, cw, innerH);
                ch = Panel_height(child);
            } else if (align == FLEX_CENTER && innerH > ch) {
                cy = padY + (innerH - ch) * 0.5f;
            } else if (align == FLEX_END && innerH > ch) {
                cy = padY + (innerH - ch);
            }
            Panel_setOffset(child, cursor, cy);
            cursor += cw + gap;
        } else {
            f32 cx = padX;
            if (align == FLEX_STRETCH && innerW > 0.0f) {
                Panel_setSize(child, innerW, ch);
                cw = Panel_width(child);
            } else if (align == FLEX_CENTER && innerW > cw) {
                cx = padX + (innerW - cw) * 0.5f;
            } else if (align == FLEX_END && innerW > cw) {
                cx = padX + (innerW - cw);
            }
            Panel_setOffset(child, cx, cursor);
            cursor += ch + gap;
        }
    }
}
