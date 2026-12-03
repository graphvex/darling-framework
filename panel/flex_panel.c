/** darling/panel/flex_panel.c -- row/column flex layout container inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(FlexPanelData, base) == 0, "FlexPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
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
 * public   FlexPanel_destroy       destroys detached FlexPanel * --GETTERS------------------------------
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
static Panel FlexPanel_baseMut(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = f.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel FlexPanel_baseConst(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = f.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static FlexDirection FlexPanel_dirField(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return FLEX_ROW;

    return (*d).direction;
}

;;SETTER
static fn FlexPanel_setDirField(FlexPanel f, FlexDirection d)
{
    FlexPanelData *_d = f.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).direction = d;
}

;;GETTER
static FlexAlign FlexPanel_alignField(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return FLEX_START;

    return (*d).crossAlign;
}

;;SETTER
static fn FlexPanel_setAlignField(FlexPanel f, FlexAlign a)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return;

    (*d).crossAlign = a;
}

;;GETTER
static f32 FlexPanel_gapField(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).gap;
}

;;SETTER
static fn FlexPanel_setGapField(FlexPanel f, f32 g)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return;

    (*d).gap = g;
}

;;GETTER
static f32 FlexPanel_padXField(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padX;
}

;;GETTER
static f32 FlexPanel_padYField(FlexPanel f)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padY;
}

;;SETTER
static fn FlexPanel_setPadFields(FlexPanel f, f32 px, f32 py)
{
    FlexPanelData *d = f.pointer;
    if (!d || d == FREED)
        return;

    (*d).padX = px;
    (*d).padY = py;
}

/**
 * Internal layout dispatch invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param flex         target FlexPanel @param resolvedRect resolved rectangle of the FlexPanel
 */
fn FlexPanel_onResolveLayout(FlexPanel flex, Rect resolvedRect)
{
    (discard) resolvedRect;
    Panel base = FlexPanel_baseMut(flex);
    if (!flex.pointer || !base.pointer)
        return;

    FlexPanel_layout(flex);
}

static FlexPanel FlexPanel_init(FlexDirection direction, f32 width, f32 height)
{
    FlexPanelData *d = (FlexPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(FlexPanelData));
    if (!d)
        return FlexPanel_zero();

    memset(d, 0, sizeof(FlexPanelData));
    FlexPanel f = FlexPanel_zero();
    f.id = TYPE_BYTE_ARRAY;
    f.pointer = d;
    Panel base = FlexPanel_baseMut(f);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, PanelHandler_fromFlex(f))) {
        MemoryArena_free(Darling_arena(), f.pointer);
        return FlexPanel_zero();
    }

    FlexPanel_setDirField(f, direction);
    FlexPanel_setAlignField(f, FLEX_START);
    FlexPanel_setGapField(f, 8.0f);
    FlexPanel_setPadFields(f, 8.0f, 8.0f);
    return f;
}

;;CONSTRUCTOR
FlexPanel FlexPanel_1(FlexDirection direction)
{
    return FlexPanel_init(direction, 0.0f, 0.0f);
}

;;CONSTRUCTOR
FlexPanel FlexPanel_3(FlexDirection direction, f32 width, f32 height)
{
    return FlexPanel_init(direction, width, height);
}

;;DECONSTRUCT
fn FlexPanel_destroy(FlexPanel *flex)
{
    if (!flex)
        return;

    Panel p = FlexPanel_baseMut(*flex);
    if (!Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

Panel FlexPanel_panel(FlexPanel flex)
{
    return (Panel ) FlexPanel_baseConst(flex);
}

bool FlexPanel_add(FlexPanel flex, Panel child)
{
    if (!flex.pointer || !child.pointer)
        return false;

    if (!Panel_add(FlexPanel_baseMut(flex), child))
        return false;

    FlexPanel_layout(flex);
    return true;
}

bool FlexPanel_remove(FlexPanel flex, Panel child)
{
    if (!flex.pointer || !child.pointer)
        return false;

    if (!Panel_remove(FlexPanel_baseMut(flex), child))
        return false;

    FlexPanel_layout(flex);
    return true;
}

fn FlexPanel_setDirection(FlexPanel flex, FlexDirection direction)
{
    FlexPanel_setDirField(flex, direction);
    FlexPanel_layout(flex);
}

fn FlexPanel_setAlign(FlexPanel flex, FlexAlign crossAlign)
{
    FlexPanel_setAlignField(flex, crossAlign);
    FlexPanel_layout(flex);
}

fn FlexPanel_setGap(FlexPanel flex, f32 gap)
{
    FlexPanel_setGapField(flex, gap);
    FlexPanel_layout(flex);
}

fn FlexPanel_setPadding(FlexPanel flex, f32 padX, f32 padY)
{
    FlexPanel_setPadFields(flex, padX, padY);
    FlexPanel_layout(flex);
}

fn FlexPanel_layout(FlexPanel flex)
{
    Panel p = FlexPanel_baseMut(flex);
    if (!flex.pointer || !p.pointer)
        return;

    f32 childUis = Panel_effectiveUiScale(p);
    f32 padX = FlexPanel_padXField(flex) * childUis;
    f32 padY = FlexPanel_padYField(flex) * childUis;
    f32 gap = FlexPanel_gapField(flex) * childUis;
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
        Panel child = Panel_child(p, i);
        if (!child.pointer || !Panel_isVisible(child) || Panel_overridePlacement(child))
            continue;

        f32 cw = Panel_initialWidth(child) * childUis;
        f32 ch = Panel_initialHeight(child) * childUis;
        Panel_setFillParent(child, false);
        Panel_setSticky(child, 0u);
        Panel_setAnchor(child, PART_TOP_LEFT);
        Panel_setPivot(child, PART_TOP_LEFT);
        if (dir == FLEX_ROW) {
            f32 cy = padY;
            if (align == FLEX_STRETCH && innerH > 0.0f) {
                Panel_setLayoutSize(child, cw, innerH);
                ch = Panel_height(child);
            } else {
                Panel_setLayoutSize(child, cw, ch);
                if (align == FLEX_CENTER && innerH > ch)
                    cy = padY + (innerH - ch) * 0.5f;
                else if (align == FLEX_END && innerH > ch)
                    cy = padY + (innerH - ch);
            }
            Panel_setLayoutLocation(child, cursor, cy);
            cursor += cw + gap;
        } else {
            f32 cx = padX;
            if (align == FLEX_STRETCH && innerW > 0.0f) {
                Panel_setLayoutSize(child, innerW, ch);
                cw = Panel_width(child);
            } else {
                Panel_setLayoutSize(child, cw, ch);
                if (align == FLEX_CENTER && innerW > cw)
                    cx = padX + (innerW - cw) * 0.5f;
                else if (align == FLEX_END && innerW > cw)
                    cx = padX + (innerW - cw);
            }
            Panel_setLayoutLocation(child, cx, cursor);
            cursor += ch + gap;
        }
    }
}

/**
 * Computes the intrinsic content width and height spanned by all visible
 * children inside flex, including padding and inter-item gaps.
 * @param flex target FlexPanel @param outW optional output for measured content width
 * @param outH optional output for measured content height
 */
fn FlexPanel_contentExtent(FlexPanel flex, f32 *outW, f32 *outH)
{
    if (outW)
        *outW = 0.0f;

    if (outH)
        *outH = 0.0f;

    Panel p = FlexPanel_baseConst(flex);
    if (!flex.pointer || !p.pointer)
        return;

    f32 childUis = Panel_effectiveUiScale(p);
    f32 padX = FlexPanel_padXField(flex) * childUis;
    f32 padY = FlexPanel_padYField(flex) * childUis;
    f32 gap = FlexPanel_gapField(flex) * childUis;
    FlexDirection dir = FlexPanel_dirField(flex);
    f32 mainSpan = 0.0f;
    f32 crossMax = 0.0f;
    u32 visCount = 0u;
    i32 n = Panel_childCount(p);
    for (i32 i = 0; i < n; i++) {
        Panel child = Panel_child(p, i);
        if (!child.pointer || !Panel_isVisible(child) || Panel_overridePlacement(child))
            continue;

        f32 cw = Panel_width(child);
        f32 ch = Panel_height(child);
        if (visCount > 0u)
            mainSpan += gap;

        if (dir == FLEX_ROW) {
            mainSpan += cw;
            if (ch > crossMax)
                crossMax = ch;
        } else {
            mainSpan += ch;
            if (cw > crossMax)
                crossMax = cw;
        }
        visCount = visCount + 1u;
    }

    f32 totalW = dir == FLEX_ROW ? (mainSpan + padX * 2.0f) : (crossMax + padX * 2.0f);
    f32 totalH = dir == FLEX_ROW ? (crossMax + padY * 2.0f) : (mainSpan + padY * 2.0f);
    if (outW)
        *outW = totalW;

    if (outH)
        *outH = totalH;
}

/**
 * Re-checks child main-axis positions after subtree layout so dynamic-height
 * children (MarkdownPanel, ListPanel, SectionPanel) push siblings immediately.
 * @param flex target FlexPanel @return true if any child offset changed and needs one child re-resolve pass
 */
bool FlexPanel_onPostResolveLayout(FlexPanel flex)
{
    Panel p = FlexPanel_baseMut(flex);
    if (!flex.pointer || !p.pointer)
        return false;

    f32 childUis = Panel_effectiveUiScale(p);
    f32 padX = FlexPanel_padXField(flex) * childUis;
    f32 padY = FlexPanel_padYField(flex) * childUis;
    f32 gap = FlexPanel_gapField(flex) * childUis;
    FlexDirection dir = FlexPanel_dirField(flex);
    f32 cursor = dir == FLEX_ROW ? padX : padY;
    bool drifted = false;
    i32 n = Panel_childCount(p);
    for (i32 i = 0; i < n; i++) {
        Panel child = Panel_child(p, i);
        if (!child.pointer || !Panel_isVisible(child) || Panel_overridePlacement(child))
            continue;

        f32 expected = cursor;
        f32 actual = dir == FLEX_ROW ? Panel_locationX(child) : Panel_locationY(child);
        if (actual < expected - 0.5f || actual > expected + 0.5f)
            drifted = true;

        cursor += (dir == FLEX_ROW ? Panel_width(child) : Panel_height(child)) + gap;
    }

    if (!drifted)
        return false;

    FlexPanel_layout(flex);
    return true;
}
