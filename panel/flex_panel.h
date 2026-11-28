#ifndef DARLING_PANEL_FLEX_PANEL_H
#define DARLING_PANEL_FLEX_PANEL_H

/** darling/panel/flex_panel.h -- row/column flex layout container over darling Panel. */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("FlexDirection")

typedef enum FlexDirection {
    FLEX_ROW    = 0,
    FLEX_COLUMN = 1
} FlexDirection;

;;CLASSNAME("FlexAlign")

typedef enum FlexAlign {
    FLEX_START   = 0,
    FLEX_CENTER  = 1,
    FLEX_END     = 2,
    FLEX_STRETCH = 3
} FlexAlign;

;;CLASSNAME("FlexPanel")

typedef struct FlexPanel FlexPanel;

FlexPanel *FlexPanel_1(FlexDirection direction);
FlexPanel *FlexPanel_3(FlexDirection direction, f32 width, f32 height);
#define FlexPanel(...) CONSTRUCTOR_DISPATCH(FlexPanel, __VA_ARGS__)
fn FlexPanel_destroy(FlexPanel *flex);

Panel *FlexPanel_panel(const FlexPanel *flex);
bool FlexPanel_add(FlexPanel *flex, Panel *child);
bool FlexPanel_remove(FlexPanel *flex, Panel *child);
#ifndef DARLING_PANEL_IMPL
#define FlexPanel_add(flex, child) (FlexPanel_add)((flex), Panel_as(child))
#define FlexPanel_remove(flex, child) (FlexPanel_remove)((flex), Panel_as(child))
#endif

fn FlexPanel_setDirection(FlexPanel *flex, FlexDirection direction);
fn FlexPanel_setAlign(FlexPanel *flex, FlexAlign crossAlign);
fn FlexPanel_setGap(FlexPanel *flex, f32 gap);
fn FlexPanel_setPadding(FlexPanel *flex, f32 padX, f32 padY);
fn FlexPanel_layout(FlexPanel *flex);

#endif
