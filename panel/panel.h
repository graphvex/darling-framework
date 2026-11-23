#ifndef DARLING_PANEL_H
#define DARLING_PANEL_H

/**
 * darling/panel/panel.h -- interactive Panel widget over collage RectBatch.
 *
 * Boundary:
 * darling owns Panel state, anchored layout, hitboxes, events, and dragging.
 * collage owns pure GPU rendering (RectBatch, CompositorScope_render, Presenter).
 */

#include "vex.h"
#include "collage.h"
#include "label/label.h"

;;CLASSNAME("PanelAnchor")

typedef enum PanelAnchor {
    PART_TOP_LEFT     = 0,
    PART_TOP          = 1,
    PART_TOP_RIGHT    = 2,
    PART_LEFT         = 3,
    PART_CENTER       = 4,
    PART_RIGHT        = 5,
    PART_BOTTOM_LEFT  = 6,
    PART_BOTTOM       = 7,
    PART_BOTTOM_RIGHT = 8
} PanelAnchor;

;;CLASSNAME("Panel")

/**
 * Attached collage GraphicsImage surface and panel-local offset.
 *
 * GraphicsImage image - image handle to copy
 * i32 offsetX - horizontal offset in logical pixels
 * i32 offsetY - vertical offset in logical pixels
 */
typedef struct PanelImageSlot {
    GraphicsImage image;
    i32 offsetX;
    i32 offsetY;
} PanelImageSlot;

typedef struct Panel Panel;

typedef fn (*PanelHoverFn)(Panel *panel, bool hovered, any userdata);
typedef fn (*PanelPointerFn)(Panel *panel, f32 localX, f32 localY, any userdata);
typedef fn (*PanelDragFn)(Panel *panel, f32 dx, f32 dy, any userdata);
typedef fn (*PanelLayoutFn)(Panel *panel, Rect resolvedRect, any userdata);

Panel *Panel_0();
Panel *Panel_2(f32 width, f32 height);
#define PANEL_CHOOSER(_0, _1, _2, NAME, ...) NAME
#define Panel(...) PANEL_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, Panel_2, Panel_0, Panel_0)(__VA_ARGS__)
fn Panel_destroy(Panel *panel);

/** Tree hierarchy */
bool Panel_add(Panel *parent, Panel *child);
i32 Panel_childCount(const Panel *panel);
Panel *Panel_child(const Panel *panel, i32 index);
Panel *Panel_parent(const Panel *panel);

/** Geometry & anchored layout (native physical pixels, top-left origin) */
fn Panel_setSize(Panel *panel, f32 width, f32 height);
fn Panel_setOffset(Panel *panel, f32 x, f32 y);
fn Panel_moveBy(Panel *panel, f32 dx, f32 dy);
fn Panel_setAnchor(Panel *panel, PanelAnchor anchor);
fn Panel_setPivot(Panel *panel, PanelAnchor pivot);
fn Panel_setFillParent(Panel *panel, bool fill);
fn Panel_setOnLayout(Panel *panel, PanelLayoutFn cb, any userdata);
fn Panel_setTag(Panel *panel, const utf8 *tag);

/** Visual styling (rendered by collage RectBatch) */
fn Panel_setRadius(Panel *panel, f32 radius);
fn Panel_setBackground(Panel *panel, u32 rgba);
fn Panel_setBorder(Panel *panel, u32 rgba, f32 width);
fn Panel_setShadow(Panel *panel, f32 offsetX, f32 offsetY, f32 blur, u32 rgba);
fn Panel_setBadge(Panel *panel, f32 offsetX, f32 offsetY, f32 radius, u32 fillRGBA, u32 borderRGBA);
fn Panel_setVisible(Panel *panel, bool visible);
fn Panel_setClipsChildren(Panel *panel, bool clips);

/** Attached collage GraphicsImage surfaces and darling Labels (placed relative to panel origin) */
bool Panel_addImage(Panel *panel, GraphicsImage image, i32 offsetX, i32 offsetY);
fn Panel_clearImages(Panel *panel);
bool Panel_addLabel(Panel *panel, Label *label);
u32 Panel_labelCount(const Panel *panel);
Label *Panel_label(const Panel *panel, u32 index);

/** Interactive state & feedback (owned by darling, driven by Frame pointer hit-testing) */
fn Panel_setHoverStyle(Panel *panel, u32 borderRGBA, f32 borderWidth, f32 liftY);
fn Panel_setPressLift(Panel *panel, f32 liftY);
fn Panel_setDraggable(Panel *panel, bool draggable);
fn Panel_setHovered(Panel *panel, bool hovered);
fn Panel_setPressed(Panel *panel, bool pressed);
fn Panel_onHover(Panel *panel, PanelHoverFn cb, any userdata);
fn Panel_onPress(Panel *panel, PanelPointerFn cb, any userdata);
fn Panel_onRelease(Panel *panel, PanelPointerFn cb, any userdata);
fn Panel_onDrag(Panel *panel, PanelDragFn cb, any userdata);

/** Queries (null-safe) */
f32 Panel_width(const Panel *panel);
f32 Panel_height(const Panel *panel);
f32 Panel_offsetX(const Panel *panel);
f32 Panel_offsetY(const Panel *panel);
f32 Panel_radius(const Panel *panel);
PanelAnchor Panel_anchor(const Panel *panel);
PanelAnchor Panel_pivot(const Panel *panel);
const utf8 *Panel_tag(const Panel *panel);
bool Panel_isVisible(const Panel *panel);
bool Panel_clipsChildren(const Panel *panel);
bool Panel_isHovered(const Panel *panel);
bool Panel_isPressed(const Panel *panel);
bool Panel_isDraggable(const Panel *panel);
bool Panel_fillsParent(const Panel *panel);
bool Panel_isOwnedByFrame(const Panel *panel);
fn Panel_setOwnedByFrame(Panel *panel, bool owned);
Rect Panel_resolvedRect(const Panel *panel);

/**
 * Layout resolution (single source of truth for both Hit_resolve and rendering)
 * and collage rendering handoff.
 */
fn Panel_resolveLayout(Panel *panel, Rect parentRect);
bool Panel_renderScaled(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                        Graphics *g, VideoArena *assetArena, VideoArena *frameArena,
                        GraphicsImage *target, Rect clip, f32 scale);
bool Panel_render(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                  Graphics *g, VideoArena *arena, GraphicsImage *target, Rect clip);

/** Event firing hooks called by darling/frame pointer dispatcher. */
fn Panel_fireHover(Panel *panel, bool hovered);
fn Panel_firePress(Panel *panel, f32 localX, f32 localY);
fn Panel_fireRelease(Panel *panel, f32 localX, f32 localY);
fn Panel_fireDrag(Panel *panel, f32 dx, f32 dy);

#endif
