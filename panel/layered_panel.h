#ifndef DARLING_PANEL_LAYERED_PANEL_H
#define DARLING_PANEL_LAYERED_PANEL_H

/**
 * darling/panel/layered_panel.h -- z-ordered overlapping layer container over darling Panel.
 * Stacks child Panels in explicit ascending z-order (higher z renders on top
 * and receives topmost hit-testing), with optional auto-fill sizing per layer.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("LayeredPanel")

/**
 * Single z-ordered child entry inside LayeredPanel.
 *
 * Panel *panel - child layer Panel
 * i32 zIndex   - explicit stacking order (higher draws on top)
 * u32 _pad     - alignment padding
 */
typedef struct LayeredSlot {
    Panel *panel;
    i32 zIndex;
    u32 _pad;
} LayeredSlot;

typedef struct LayeredPanel LayeredPanel;

LayeredPanel *LayeredPanel_0();
LayeredPanel *LayeredPanel_2(f32 width, f32 height);
#define LayeredPanel(...) CONSTRUCTOR_DISPATCH(LayeredPanel, __VA_ARGS__)
fn LayeredPanel_destroy(LayeredPanel *layered);

Panel *LayeredPanel_panel(const LayeredPanel *layered);
bool LayeredPanel_add(LayeredPanel *layered, Panel *layer);
bool LayeredPanel_addLayer(LayeredPanel *layered, Panel *layer, i32 zIndex);
bool LayeredPanel_remove(LayeredPanel *layered, Panel *layer);
bool LayeredPanel_setLayerZ(LayeredPanel *layered, Panel *layer, i32 zIndex);
bool LayeredPanel_bringToFront(LayeredPanel *layered, Panel *layer);
bool LayeredPanel_sendToBack(LayeredPanel *layered, Panel *layer);
#ifndef DARLING_PANEL_IMPL
#define LayeredPanel_add(lp, layer) (LayeredPanel_add)((lp), Panel_as(layer))
#define LayeredPanel_addLayer(lp, layer, z) (LayeredPanel_addLayer)((lp), Panel_as(layer), (z))
#define LayeredPanel_remove(lp, layer) (LayeredPanel_remove)((lp), Panel_as(layer))
#define LayeredPanel_setLayerZ(lp, layer, z) (LayeredPanel_setLayerZ)((lp), Panel_as(layer), (z))
#define LayeredPanel_bringToFront(lp, layer) (LayeredPanel_bringToFront)((lp), Panel_as(layer))
#define LayeredPanel_sendToBack(lp, layer) (LayeredPanel_sendToBack)((lp), Panel_as(layer))
#endif
u32 LayeredPanel_layerCount(const LayeredPanel *layered);
Panel *LayeredPanel_layerAt(const LayeredPanel *layered, u32 index);
i32 LayeredPanel_layerZ(const LayeredPanel *layered, const Panel *layer);

#endif
