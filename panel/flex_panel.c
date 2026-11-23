/** darling/panel/flex_panel.c -- row/column flex layout container over Panel. */

#include "vex.h"
#include "panel/flex_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

struct FlexPanel {
    Panel *panel;
    FlexDirection direction;
    FlexAlign crossAlign;
    f32 gap;
    f32 padX;
    f32 padY;
};

;;DEFINITION
/**
 * Row or column flex layout container over Panel with gap, padding, and
 * cross-axis alignment.
 */

;;OVERVIEW
/**
 * CLASS: FlexPanel (panel/flex_panel.c)
 * Positions visible child Panels sequentially along FLEX_ROW or FLEX_COLUMN.
 */

;;GETTER
static Panel *FlexPanel_panelField(const FlexPanel *f)
{
    return f ? (*f).panel : nullptr;
}
;;SETTER
static fn FlexPanel_setPanelField(FlexPanel *f, Panel *p)
{
    if (f)
        (*f).panel = p;
}
;;GETTER
static FlexDirection FlexPanel_dirField(const FlexPanel *f)
{
    return f ? (*f).direction : FLEX_ROW;
}
;;SETTER
static fn FlexPanel_setDirField(FlexPanel *f, FlexDirection d)
{
    if (f)
        (*f).direction = d;
}
;;GETTER
static FlexAlign FlexPanel_alignField(const FlexPanel *f)
{
    return f ? (*f).crossAlign : FLEX_START;
}
;;SETTER
static fn FlexPanel_setAlignField(FlexPanel *f, FlexAlign a)
{
    if (f)
        (*f).crossAlign = a;
}
;;GETTER
static f32 FlexPanel_gapField(const FlexPanel *f)
{
    return f ? (*f).gap : 0.0f;
}
;;SETTER
static fn FlexPanel_setGapField(FlexPanel *f, f32 g)
{
    if (f)
        (*f).gap = g;
}
;;GETTER
static f32 FlexPanel_padXField(const FlexPanel *f)
{
    return f ? (*f).padX : 0.0f;
}
;;GETTER
static f32 FlexPanel_padYField(const FlexPanel *f)
{
    return f ? (*f).padY : 0.0f;
}
;;SETTER
static fn FlexPanel_setPadFields(FlexPanel *f, f32 px, f32 py) {
    if (!f)
        return;
    (*f).padX = px;
    (*f).padY = py;
}

static FlexPanel *FlexPanel_init(FlexDirection direction, f32 width, f32 height) {
    FlexPanel *f = (FlexPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(FlexPanel));
    if (!f)
        return nullptr;
    memset(f, 0, sizeof(FlexPanel));

    Panel *p = Panel(width, height);
    if (!p) {
        MemoryArena_free(Darling_arena(), f);
        return nullptr;
    }

    FlexPanel_setPanelField(f, p);
    FlexPanel_setDirField(f, direction);
    FlexPanel_setAlignField(f, FLEX_START);
    FlexPanel_setGapField(f, 8.0f);
    FlexPanel_setPadFields(f, 8.0f, 8.0f);
    return f;
}

FlexPanel *FlexPanel_1(FlexDirection direction)
{
    return FlexPanel_init(direction, 0.0f, 0.0f);
}
FlexPanel *FlexPanel_3(FlexDirection direction, f32 width, f32 height)
{
    return FlexPanel_init(direction, width, height);
}

;;DECONSTRUCT
fn FlexPanel_destroy(FlexPanel *flex) {
    if (!flex)
        return;
    Panel *p = FlexPanel_panelField(flex);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p)) {
        Panel_destroy(p);
    }
    MemoryArena_free(Darling_arena(), flex);
}

Panel *FlexPanel_panel(const FlexPanel *flex)
{
    return FlexPanel_panelField(flex);
}

bool FlexPanel_add(FlexPanel *flex, Panel *child) {
    if (!flex || !child)
        return false;
    if (!Panel_add(FlexPanel_panelField(flex), child))
        return false;
    FlexPanel_layout(flex);
    return true;
}

fn FlexPanel_setDirection(FlexPanel *flex, FlexDirection direction) {
    FlexPanel_setDirField(flex, direction);
    FlexPanel_layout(flex);
}

fn FlexPanel_setAlign(FlexPanel *flex, FlexAlign crossAlign) {
    FlexPanel_setAlignField(flex, crossAlign);
    FlexPanel_layout(flex);
}

fn FlexPanel_setGap(FlexPanel *flex, f32 gap) {
    FlexPanel_setGapField(flex, gap);
    FlexPanel_layout(flex);
}

fn FlexPanel_setPadding(FlexPanel *flex, f32 padX, f32 padY) {
    FlexPanel_setPadFields(flex, padX, padY);
    FlexPanel_layout(flex);
}

fn FlexPanel_layout(FlexPanel *flex) {
    Panel *p = FlexPanel_panelField(flex);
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
            if (align == FLEX_CENTER && innerH > ch)
                cy = padY + (innerH - ch) * 0.5f;
            else if (align == FLEX_END && innerH > ch)
                cy = padY + (innerH - ch);
            Panel_setOffset(child, cursor, cy);
            cursor += cw + gap;
        } else {
            f32 cx = padX;
            if (align == FLEX_CENTER && innerW > cw)
                cx = padX + (innerW - cw) * 0.5f;
            else if (align == FLEX_END && innerW > cw)
                cx = padX + (innerW - cw);
            Panel_setOffset(child, cx, cursor);
            cursor += ch + gap;
        }
    }
}
