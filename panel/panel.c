/** panel/panel.c -- interactive darling Panel widget backed by collage RectBatch + TextBatch. */

#include "vex.h"
#include "panel/panel.h"
#include "nio/darling_memory.h"

#include <string.h>

#define PANEL_MAX_IMAGES 4u
#define PANEL_MAX_LABELS 8u



struct Panel {
    struct Panel *parent;
    struct Panel **children;
    i32 childCount;
    i32 childCap;

    const utf8 *tag;
    f32 width;
    f32 height;
    f32 offsetX;
    f32 offsetY;
    PanelAnchor anchor;
    PanelAnchor pivot;
    Rect resolvedRect;

    CornerRadius radius;
    u32 backgroundRGBA;
    u32 borderRGBA;
    f32 borderWidth;
    f32 shadowOffsetX;
    f32 shadowOffsetY;
    f32 shadowBlur;
    u32 shadowRGBA;

    bool hasBadge;
    f32 badgeOffsetX;
    f32 badgeOffsetY;
    f32 badgeRadius;
    u32 badgeFillRGBA;
    u32 badgeBorderRGBA;

    PanelImageSlot images[PANEL_MAX_IMAGES];
    u32 imageCount;
    Label *labels[PANEL_MAX_LABELS];
    u32 labelCount;

    bool visible;
    bool clipsChildren;
    bool draggable;
    bool hovered;
    bool pressed;
    bool fillParent;
    bool ownedByFrame;

    u32 hoverBorderRGBA;
    f32 hoverBorderWidth;
    f32 hoverLiftY;
    f32 pressLiftY;

    PanelHoverFn onHoverCb;
    any onHoverUd;
    PanelPointerFn onPressCb;
    any onPressUd;
    PanelPointerFn onReleaseCb;
    any onReleaseUd;
    PanelDragFn onDragCb;
    any onDragUd;
    PanelLayoutFn onLayoutCb;
    any onLayoutUd;
};

;;DEFINITION
/**
 * Interactive Panel widget with anchored layout, rounded backgrounds, borders,
 * shadows, badges, attached images, Labels, and pointer event callbacks.
 */

;;OVERVIEW
/**
 * CLASS: Panel (panel/panel.c)
 * Owns child Panel hierarchy, layout resolution, and collage RectBatch/TextBatch
 * rendering.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static Panel *Panel_parentField(const Panel *p)
{
    return p ? (*p).parent : nullptr;
}
;;SETTER
static fn Panel_setParentField(Panel *p, Panel *v)
{
    if (p)
        (*p).parent = v;
}
;;GETTER
static Panel **Panel_childrenField(const Panel *p)
{
    return p ? (*p).children : nullptr;
}
;;SETTER
static fn Panel_setChildrenField(Panel *p, Panel **v)
{
    if (p)
        (*p).children = v;
}
;;GETTER
static i32 Panel_childCountField(const Panel *p)
{
    return p ? (*p).childCount : 0;
}
;;SETTER
static fn Panel_setChildCountField(Panel *p, i32 v)
{
    if (p)
        (*p).childCount = v;
}
;;GETTER
static i32 Panel_childCapField(const Panel *p)
{
    return p ? (*p).childCap : 0;
}
;;SETTER
static fn Panel_setChildCapField(Panel *p, i32 v)
{
    if (p)
        (*p).childCap = v;
}
;;GETTER
static const utf8 *Panel_tagField(const Panel *p)
{
    return p ? (*p).tag : nullptr;
}
;;SETTER
static fn Panel_setTagField(Panel *p, const utf8 *v)
{
    if (p)
        (*p).tag = v;
}
;;GETTER
static f32 Panel_widthField(const Panel *p)
{
    return p ? (*p).width : 0.0f;
}
;;GETTER
static f32 Panel_heightField(const Panel *p)
{
    return p ? (*p).height : 0.0f;
}
;;SETTER
static fn Panel_setSizeFields(Panel *p, f32 w, f32 h) {
    if (p) {
        (*p).width = w;
        (*p).height = h;
    }
}
;;GETTER
static f32 Panel_offsetXField(const Panel *p)
{
    return p ? (*p).offsetX : 0.0f;
}
;;GETTER
static f32 Panel_offsetYField(const Panel *p)
{
    return p ? (*p).offsetY : 0.0f;
}
;;SETTER
static fn Panel_setOffsetFields(Panel *p, f32 x, f32 y) {
    if (p) {
        (*p).offsetX = x;
        (*p).offsetY = y;
    }
}
;;GETTER
static PanelAnchor Panel_anchorField(const Panel *p)
{
    return p ? (*p).anchor : PART_TOP_LEFT;
}
;;SETTER
static fn Panel_setAnchorField(Panel *p, PanelAnchor a)
{
    if (p)
        (*p).anchor = a;
}
;;GETTER
static PanelAnchor Panel_pivotField(const Panel *p)
{
    return p ? (*p).pivot : PART_TOP_LEFT;
}
;;SETTER
static fn Panel_setPivotField(Panel *p, PanelAnchor a)
{
    if (p)
        (*p).pivot = a;
}
;;GETTER
static Rect Panel_resolvedRectField(const Panel *p)
{
    return p ? (*p).resolvedRect : Rect_0();
}
;;SETTER
static fn Panel_setResolvedRectField(Panel *p, Rect r)
{
    if (p)
        (*p).resolvedRect = r;
}
;;GETTER
static CornerRadius Panel_radiusField(const Panel *p) {
    CornerRadius z = { 0 };
    return p ? (*p).radius : z;
}
;;SETTER
static fn Panel_setRadiusField(Panel *p, f32 r) {
    if (!p)
        return;
    CornerRadius cr = { r, r, r, r, { 0u, 0u, 0u, 0u } };
    (*p).radius = cr;
}
;;GETTER
static u32 Panel_backgroundField(const Panel *p)
{
    return p ? (*p).backgroundRGBA : 0u;
}
;;SETTER
static fn Panel_setBackgroundField(Panel *p, u32 rgba)
{
    if (p)
        (*p).backgroundRGBA = rgba;
}
;;GETTER
static u32 Panel_borderColorField(const Panel *p)
{
    return p ? (*p).borderRGBA : 0u;
}
;;GETTER
static f32 Panel_borderWidthField(const Panel *p)
{
    return p ? (*p).borderWidth : 0.0f;
}
;;SETTER
static fn Panel_setBorderFields(Panel *p, u32 rgba, f32 w) {
    if (p) {
        (*p).borderRGBA = rgba;
        (*p).borderWidth = w;
    }
}
;;GETTER
static f32 Panel_shadowOffX(const Panel *p)
{
    return p ? (*p).shadowOffsetX : 0.0f;
}
;;GETTER
static f32 Panel_shadowOffY(const Panel *p)
{
    return p ? (*p).shadowOffsetY : 0.0f;
}
;;GETTER
static f32 Panel_shadowBlurField(const Panel *p)
{
    return p ? (*p).shadowBlur : 0.0f;
}
;;GETTER
static u32 Panel_shadowColorField(const Panel *p)
{
    return p ? (*p).shadowRGBA : 0u;
}
;;SETTER
static fn Panel_setShadowFields(Panel *p, f32 ox, f32 oy, f32 blur, u32 rgba) {
    if (p) {
        (*p).shadowOffsetX = ox;
        (*p).shadowOffsetY = oy;
        (*p).shadowBlur = blur;
        (*p).shadowRGBA = rgba;
    }
}
;;GETTER
static bool Panel_hasBadgeField(const Panel *p)
{
    return p ? (*p).hasBadge : false;
}
;;GETTER
static f32 Panel_badgeOffX(const Panel *p)
{
    return p ? (*p).badgeOffsetX : 0.0f;
}
;;GETTER
static f32 Panel_badgeOffY(const Panel *p)
{
    return p ? (*p).badgeOffsetY : 0.0f;
}
;;GETTER
static f32 Panel_badgeRadiusField(const Panel *p)
{
    return p ? (*p).badgeRadius : 0.0f;
}
;;GETTER
static u32 Panel_badgeFillField(const Panel *p)
{
    return p ? (*p).badgeFillRGBA : 0u;
}
;;GETTER
static u32 Panel_badgeBorderField(const Panel *p)
{
    return p ? (*p).badgeBorderRGBA : 0u;
}
;;SETTER
static fn Panel_setBadgeFields(Panel *p, f32 ox, f32 oy, f32 r, u32 fill, u32 border) {
    if (!p)
        return;
    (*p).hasBadge = r > 0.0f;
    (*p).badgeOffsetX = ox;
    (*p).badgeOffsetY = oy;
    (*p).badgeRadius = r;
    (*p).badgeFillRGBA = fill;
    (*p).badgeBorderRGBA = border;
}
;;GETTER
static u32 Panel_imageCountField(const Panel *p)
{
    return p ? (*p).imageCount : 0u;
}
;;GETTER
static PanelImageSlot Panel_imageAt(const Panel *p, u32 idx) {
    PanelImageSlot empty = { 0 };
    return (p && idx < (*p).imageCount) ? (*p).images[idx] : empty;
}
;;SETTER
static fn Panel_setImageAtField(Panel *p, u32 idx, PanelImageSlot slot) {
    if (p && idx < PANEL_MAX_IMAGES)
        (*p).images[idx] = slot;
}
;;SETTER
static fn Panel_setImageCountField(Panel *p, u32 n)
{
    if (p)
        (*p).imageCount = n;
}
;;GETTER
static u32 Panel_labelCountField(const Panel *p)
{
    return p ? (*p).labelCount : 0u;
}
;;GETTER
static Label *Panel_labelAt(const Panel *p, u32 idx) {
    return (p && idx < (*p).labelCount) ? (*p).labels[idx] : nullptr;
}
;;SETTER
static fn Panel_setLabelAtField(Panel *p, u32 idx, Label *l) {
    if (p && idx < PANEL_MAX_LABELS)
        (*p).labels[idx] = l;
}
;;SETTER
static fn Panel_setLabelCountField(Panel *p, u32 n)
{
    if (p)
        (*p).labelCount = n;
}
;;GETTER
static bool Panel_visibleField(const Panel *p)
{
    return p ? (*p).visible : false;
}
;;SETTER
static fn Panel_setVisibleField(Panel *p, bool v)
{
    if (p)
        (*p).visible = v;
}
;;GETTER
static bool Panel_clipsField(const Panel *p)
{
    return p ? (*p).clipsChildren : false;
}
;;SETTER
static fn Panel_setClipsField(Panel *p, bool v)
{
    if (p)
        (*p).clipsChildren = v;
}
;;GETTER
static bool Panel_draggableField(const Panel *p)
{
    return p ? (*p).draggable : false;
}
;;SETTER
static fn Panel_setDraggableField(Panel *p, bool v)
{
    if (p)
        (*p).draggable = v;
}
;;GETTER
static bool Panel_hoveredField(const Panel *p)
{
    return p ? (*p).hovered : false;
}
;;SETTER
static fn Panel_setHoveredField(Panel *p, bool v)
{
    if (p)
        (*p).hovered = v;
}
;;GETTER
static bool Panel_pressedField(const Panel *p)
{
    return p ? (*p).pressed : false;
}
;;SETTER
static fn Panel_setPressedField(Panel *p, bool v)
{
    if (p)
        (*p).pressed = v;
}
;;GETTER
static bool Panel_fillParentField(const Panel *p)
{
    return p ? (*p).fillParent : false;
}
;;SETTER
static fn Panel_setFillParentField(Panel *p, bool v)
{
    if (p)
        (*p).fillParent = v;
}
;;GETTER
static bool Panel_ownedByFrameField(const Panel *p)
{
    return p ? (*p).ownedByFrame : false;
}
;;SETTER
static fn Panel_setOwnedByFrameField(Panel *p, bool v)
{
    if (p)
        (*p).ownedByFrame = v;
}
;;GETTER
static u32 Panel_hoverBorderColor(const Panel *p)
{
    return p ? (*p).hoverBorderRGBA : 0u;
}
;;GETTER
static f32 Panel_hoverBorderWidthField(const Panel *p)
{
    return p ? (*p).hoverBorderWidth : 0.0f;
}
;;GETTER
static f32 Panel_hoverLiftField(const Panel *p)
{
    return p ? (*p).hoverLiftY : 0.0f;
}
;;SETTER
static fn Panel_setHoverStyleFields(Panel *p, u32 rgba, f32 bw, f32 liftY) {
    if (!p)
        return;
    (*p).hoverBorderRGBA = rgba;
    (*p).hoverBorderWidth = bw;
    (*p).hoverLiftY = liftY;
}
;;GETTER
static f32 Panel_pressLiftField(const Panel *p)
{
    return p ? (*p).pressLiftY : 0.0f;
}
;;SETTER
static fn Panel_setPressLiftField(Panel *p, f32 liftY)
{
    if (p)
        (*p).pressLiftY = liftY;
}
;;GETTER
static PanelHoverFn Panel_onHoverFn(const Panel *p)
{
    return p ? (*p).onHoverCb : nullptr;
}
;;GETTER
static any Panel_onHoverData(const Panel *p)
{
    return p ? (*p).onHoverUd : nullptr;
}
;;SETTER
static fn Panel_setOnHoverFields(Panel *p, PanelHoverFn cb, any ud) {
    if (p) {
        (*p).onHoverCb = cb;
        (*p).onHoverUd = ud;
    }
}
;;GETTER
static PanelPointerFn Panel_onPressFn(const Panel *p)
{
    return p ? (*p).onPressCb : nullptr;
}
;;GETTER
static any Panel_onPressData(const Panel *p)
{
    return p ? (*p).onPressUd : nullptr;
}
;;SETTER
static fn Panel_setOnPressFields(Panel *p, PanelPointerFn cb, any ud) {
    if (p) {
        (*p).onPressCb = cb;
        (*p).onPressUd = ud;
    }
}
;;GETTER
static PanelPointerFn Panel_onReleaseFn(const Panel *p)
{
    return p ? (*p).onReleaseCb : nullptr;
}
;;GETTER
static any Panel_onReleaseData(const Panel *p)
{
    return p ? (*p).onReleaseUd : nullptr;
}
;;SETTER
static fn Panel_setOnReleaseFields(Panel *p, PanelPointerFn cb, any ud) {
    if (p) {
        (*p).onReleaseCb = cb;
        (*p).onReleaseUd = ud;
    }
}
;;GETTER
static PanelDragFn Panel_onDragFn(const Panel *p)
{
    return p ? (*p).onDragCb : nullptr;
}
;;GETTER
static any Panel_onDragData(const Panel *p)
{
    return p ? (*p).onDragUd : nullptr;
}
;;SETTER
static fn Panel_setOnDragFields(Panel *p, PanelDragFn cb, any ud) {
    if (p) {
        (*p).onDragCb = cb;
        (*p).onDragUd = ud;
    }
}
;;GETTER
static PanelLayoutFn Panel_onLayoutFn(const Panel *p)
{
    return p ? (*p).onLayoutCb : nullptr;
}
;;GETTER
static any Panel_onLayoutData(const Panel *p)
{
    return p ? (*p).onLayoutUd : nullptr;
}
;;SETTER
static fn Panel_setOnLayoutFields(Panel *p, PanelLayoutFn cb, any ud) {
    if (p) {
        (*p).onLayoutCb = cb;
        (*p).onLayoutUd = ud;
    }
}

/** ---------------------------------------------------------------- Lifecycle */

static Panel *Panel_init(f32 width, f32 height) {
    Panel *p = (Panel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Panel));
    if (!p)
        return nullptr;
    memset(p, 0, sizeof(Panel));
    Panel_setSizeFields(p, width, height);
    Panel_setAnchorField(p, PART_TOP_LEFT);
    Panel_setPivotField(p, PART_TOP_LEFT);
    Panel_setVisibleField(p, true);
    return p;
}

Panel *Panel_0()
{
    return Panel_init(0.0f, 0.0f);
}
Panel *Panel_2(f32 width, f32 height)
{
    return Panel_init(width, height);
}

;;DECONSTRUCT
fn Panel_destroy(Panel *panel) {
    if (!panel)
        return;
    u32 labelCount = Panel_labelCountField(panel);
    for (u32 i = 0u; i < labelCount; i++) {
        Label_destroy(Panel_labelAt(panel, i));
    }
    i32 n = Panel_childCountField(panel);
    Panel **kids = Panel_childrenField(panel);
    for (i32 i = 0; i < n; i++) {
        Panel_setParentField(kids[i], nullptr);
        Panel_destroy(kids[i]);
    }
    if (kids)
        MemoryArena_free(Darling_arena(), kids);
    MemoryArena_free(Darling_arena(), panel);
}

/** ---------------------------------------------------------------- Tree */

bool Panel_add(Panel *parent, Panel *child) {
    if (!parent || !child || parent == child)
        return false;
    i32 n = Panel_childCountField(parent);
    i32 cap = Panel_childCapField(parent);
    if (n == cap) {
        i32 nextCap = cap > 0 ? cap * 2 : 4;
        Panel **grown = (Panel**) MemoryArena_realloc(
            Darling_arena(), Panel_childrenField(parent), (bytes) nextCap * sizeof(Panel*));
        if (!grown)
            return false;
        Panel_setChildrenField(parent, grown);
        Panel_setChildCapField(parent, nextCap);
    }
    Panel_childrenField(parent)[n] = child;
    Panel_setChildCountField(parent, n + 1);
    Panel_setParentField(child, parent);
    return true;
}

i32 Panel_childCount(const Panel *panel)
{
    return Panel_childCountField(panel);
}

Panel *Panel_child(const Panel *panel, i32 index) {
    if (!panel || index < 0 || index >= Panel_childCountField(panel))
        return nullptr;
    return Panel_childrenField(panel)[index];
}

Panel *Panel_parent(const Panel *panel)
{
    return Panel_parentField(panel);
}

/** ---------------------------------------------------------------- Setters & Queries */

fn Panel_setSize(Panel *panel, f32 width, f32 height)
{
    Panel_setSizeFields(panel, width, height);
}
fn Panel_setOffset(Panel *panel, f32 x, f32 y)
{
    Panel_setOffsetFields(panel, x, y);
}
fn Panel_moveBy(Panel *panel, f32 dx, f32 dy) {
    if (!panel)
        return;
    Panel_setOffsetFields(panel, Panel_offsetXField(panel) + dx, Panel_offsetYField(panel) + dy);
}
fn Panel_setAnchor(Panel *panel, PanelAnchor anchor)
{
    Panel_setAnchorField(panel, anchor);
}
fn Panel_setPivot(Panel *panel, PanelAnchor pivot)
{
    Panel_setPivotField(panel, pivot);
}
fn Panel_setFillParent(Panel *panel, bool fill)
{
    Panel_setFillParentField(panel, fill);
}
fn Panel_setOnLayout(Panel *panel, PanelLayoutFn cb, any userdata)
{
    Panel_setOnLayoutFields(panel, cb, userdata);
}
fn Panel_setTag(Panel *panel, const utf8 *tag)
{
    Panel_setTagField(panel, tag);
}

fn Panel_setRadius(Panel *panel, f32 radius)
{
    Panel_setRadiusField(panel, radius);
}
fn Panel_setBackground(Panel *panel, u32 rgba)
{
    Panel_setBackgroundField(panel, rgba);
}
fn Panel_setBorder(Panel *panel, u32 rgba, f32 width)
{
    Panel_setBorderFields(panel, rgba, width);
}
fn Panel_setShadow(Panel *panel, f32 offsetX, f32 offsetY, f32 blur, u32 rgba) {
    Panel_setShadowFields(panel, offsetX, offsetY, blur, rgba);
}
fn Panel_setBadge(Panel *panel, f32 offsetX, f32 offsetY, f32 radius, u32 fillRGBA, u32 borderRGBA) {
    Panel_setBadgeFields(panel, offsetX, offsetY, radius, fillRGBA, borderRGBA);
}
fn Panel_setVisible(Panel *panel, bool visible)
{
    Panel_setVisibleField(panel, visible);
}
fn Panel_setClipsChildren(Panel *panel, bool clips)
{
    Panel_setClipsField(panel, clips);
}

bool Panel_addImage(Panel *panel, GraphicsImage image, i32 offsetX, i32 offsetY) {
    u32 idx = Panel_imageCountField(panel);
    if (!panel || !GraphicsImage_isValid(&image) || idx >= PANEL_MAX_IMAGES)
        return false;
    PanelImageSlot slot = { 0 };
    slot.image = image;
    slot.offsetX = offsetX;
    slot.offsetY = offsetY;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

fn Panel_clearImages(Panel *panel)
{
    Panel_setImageCountField(panel, 0u);
}

bool Panel_addLabel(Panel *panel, Label *label) {
    u32 idx = Panel_labelCountField(panel);
    if (!panel || !label || idx >= PANEL_MAX_LABELS)
        return false;
    Panel_setLabelAtField(panel, idx, label);
    Panel_setLabelCountField(panel, idx + 1u);
    return true;
}

u32 Panel_labelCount(const Panel *panel)
{
    return Panel_labelCountField(panel);
}

Label *Panel_label(const Panel *panel, u32 index)
{
    return Panel_labelAt(panel, index);
}

fn Panel_setHoverStyle(Panel *panel, u32 borderRGBA, f32 borderWidth, f32 liftY) {
    Panel_setHoverStyleFields(panel, borderRGBA, borderWidth, liftY);
}
fn Panel_setPressLift(Panel *panel, f32 liftY)
{
    Panel_setPressLiftField(panel, liftY);
}
fn Panel_setDraggable(Panel *panel, bool draggable)
{
    Panel_setDraggableField(panel, draggable);
}
fn Panel_setHovered(Panel *panel, bool hovered)
{
    Panel_setHoveredField(panel, hovered);
}
fn Panel_setPressed(Panel *panel, bool pressed)
{
    Panel_setPressedField(panel, pressed);
}
fn Panel_onHover(Panel *panel, PanelHoverFn cb, any userdata)
{
    Panel_setOnHoverFields(panel, cb, userdata);
}
fn Panel_onPress(Panel *panel, PanelPointerFn cb, any userdata)
{
    Panel_setOnPressFields(panel, cb, userdata);
}
fn Panel_onRelease(Panel *panel, PanelPointerFn cb, any userdata)
{
    Panel_setOnReleaseFields(panel, cb, userdata);
}
fn Panel_onDrag(Panel *panel, PanelDragFn cb, any userdata)
{
    Panel_setOnDragFields(panel, cb, userdata);
}

f32 Panel_width(const Panel *panel)
{
    return Panel_widthField(panel);
}
f32 Panel_height(const Panel *panel)
{
    return Panel_heightField(panel);
}
f32 Panel_offsetX(const Panel *panel)
{
    return Panel_offsetXField(panel);
}
f32 Panel_offsetY(const Panel *panel)
{
    return Panel_offsetYField(panel);
}
f32 Panel_radius(const Panel *panel)
{
    return Panel_radiusField(panel).topLeft;
}
PanelAnchor Panel_anchor(const Panel *panel)
{
    return Panel_anchorField(panel);
}
PanelAnchor Panel_pivot(const Panel *panel)
{
    return Panel_pivotField(panel);
}
const utf8 *Panel_tag(const Panel *panel)
{
    return Panel_tagField(panel);
}
bool Panel_isVisible(const Panel *panel)
{
    return Panel_visibleField(panel);
}
bool Panel_clipsChildren(const Panel *panel)
{
    return Panel_clipsField(panel);
}
bool Panel_isHovered(const Panel *panel)
{
    return Panel_hoveredField(panel);
}
bool Panel_isPressed(const Panel *panel)
{
    return Panel_pressedField(panel);
}
bool Panel_isDraggable(const Panel *panel)
{
    return Panel_draggableField(panel);
}
bool Panel_fillsParent(const Panel *panel)
{
    return Panel_fillParentField(panel);
}
bool Panel_isOwnedByFrame(const Panel *panel)
{
    return Panel_ownedByFrameField(panel);
}
fn Panel_setOwnedByFrame(Panel *panel, bool owned)
{
    Panel_setOwnedByFrameField(panel, owned);
}
Rect Panel_resolvedRect(const Panel *panel)
{
    return Panel_resolvedRectField(panel);
}

/** ---------------------------------------------------------------- Layout & Render */

static f32 anchorFactorX(PanelAnchor a) {
    if (a == PART_TOP || a == PART_CENTER || a == PART_BOTTOM)
        return 0.5f;
    if (a == PART_TOP_RIGHT || a == PART_RIGHT || a == PART_BOTTOM_RIGHT)
        return 1.0f;
    return 0.0f;
}

static f32 anchorFactorY(PanelAnchor a) {
    if (a == PART_LEFT || a == PART_CENTER || a == PART_RIGHT)
        return 0.5f;
    if (a == PART_BOTTOM_LEFT || a == PART_BOTTOM || a == PART_BOTTOM_RIGHT)
        return 1.0f;
    return 0.0f;
}

fn Panel_resolveLayout(Panel *panel, Rect parentRect) {
    if (!panel)
        return;
    if (Panel_fillParentField(panel)) {
        Panel_setSizeFields(panel, parentRect.width, parentRect.height);
        Panel_setOffsetFields(panel, 0.0f, 0.0f);
    }
    f32 w = Panel_widthField(panel);
    f32 h = Panel_heightField(panel);
    f32 ax = parentRect.x + parentRect.width * anchorFactorX(Panel_anchorField(panel));
    f32 ay = parentRect.y + parentRect.height * anchorFactorY(Panel_anchorField(panel));
    f32 px = w * anchorFactorX(Panel_pivotField(panel));
    f32 py = h * anchorFactorY(Panel_pivotField(panel));
    f32 liftY = Panel_pressedField(panel) ? Panel_pressLiftField(panel)
              : (Panel_hoveredField(panel) ? Panel_hoverLiftField(panel) : 0.0f);
    Rect r = Rect_4(ax - px + Panel_offsetXField(panel),
                    ay - py + Panel_offsetYField(panel) + liftY,
                    w, h);
    Panel_setResolvedRectField(panel, r);

    PanelLayoutFn layoutCb = Panel_onLayoutFn(panel);
    if (layoutCb) {
        layoutCb(panel, r, Panel_onLayoutData(panel));
    }

    i32 n = Panel_childCountField(panel);
    for (i32 i = 0; i < n; i++) {
        Panel_resolveLayout(Panel_child(panel, i), r);
    }
}

bool Panel_renderScaled(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                        Graphics *g, VideoArena *assetArena, VideoArena *frameArena,
                        GraphicsImage *target, Rect clip, f32 scale) {
    if (!panel || !Panel_visibleField(panel))
        return true;
    Rect r = Panel_resolvedRectField(panel);
    if (r.width <= 0.0f || r.height <= 0.0f)
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    Rect sr = Rect_4(r.x * s, r.y * s, r.width * s, r.height * s);
    CornerRadius cr = Panel_radiusField(panel);
    cr.topLeft *= s;
    cr.topRight *= s;
    cr.bottomRight *= s;
    cr.bottomLeft *= s;

    bool hovered = Panel_hoveredField(panel);
    u32 borderRGBA = (hovered && Panel_hoverBorderColor(panel) != 0u)
        ? Panel_hoverBorderColor(panel)
        : Panel_borderColorField(panel);
    f32 borderW = ((hovered && Panel_hoverBorderWidthField(panel) > 0.0f)
        ? Panel_hoverBorderWidthField(panel)
        : Panel_borderWidthField(panel)) * s;

    u32 imgCount = Panel_imageCountField(panel);
    bool mergeBorder = (imgCount == 0u);
    u32 bgRGBA = Panel_backgroundField(panel);
    bool hasFill = (bgRGBA & 0xFFu) != 0u;
    bool hasBorder = borderW > 0.0f && (borderRGBA & 0xFFu) != 0u;

    RectBatch_reset(batch);
    if (Panel_shadowBlurField(panel) > 0.0f && (Panel_shadowColorField(panel) & 0xFFu) != 0u) {
        Rect sh = Rect_4(sr.x + Panel_shadowOffX(panel) * s, sr.y + Panel_shadowOffY(panel) * s,
                         sr.width, sr.height);
        f32 sblur = (Panel_shadowBlurField(panel) + (hovered ? 4.0f : 0.0f)) * s;
        if (!RectBatch_pushShadow(batch, sh, cr, Panel_shadowColorField(panel), sblur, clip))
            return false;
    }
    if (hasFill || (mergeBorder && hasBorder)) {
        u32 passBorder = mergeBorder ? borderRGBA : 0u;
        f32 passBorderW = mergeBorder ? borderW : 0.0f;
        if (!RectBatch_pushRect(batch, sr, cr, bgRGBA, passBorder, passBorderW, clip))
            return false;
    }
    if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
        return false;

    bool hasClip = clip.width > 0.0f && clip.height > 0.0f;
    if (imgCount > 0u && hasClip) {
        Graphics_setScissor(g, (i32) clip.x, (i32) clip.y,
                            (i32) (clip.x + clip.width), (i32) (clip.y + clip.height));
    }
    for (u32 i = 0u; i < imgCount; i++) {
        PanelImageSlot slot = Panel_imageAt(panel, i);
        i32 dx = (i32) (sr.x + (f32) slot.offsetX * s);
        i32 dy = (i32) (sr.y + (f32) slot.offsetY * s);
        if (!Graphics_copyTo(g, target, dx, dy, &slot.image)) {
            if (hasClip)
                Graphics_resetScissor(g);
            return false;
        }
    }
    if (imgCount > 0u && hasClip) {
        Graphics_resetScissor(g);
    }

    if (textBatch) {
        u32 labelCount = Panel_labelCountField(panel);
        const TextAtlas *activeAtlas = nullptr;
        TextBatch_reset(textBatch);
        for (u32 i = 0u; i < labelCount; i++) {
            Label *lbl = Panel_labelAt(panel, i);
            if (!lbl || !Label_isVisible(lbl))
                continue;
            const TextAtlas *atlas = Label_resolveAtlas(lbl, g, assetArena, s);
            if (!atlas)
                continue;
            if (activeAtlas && atlas != activeAtlas) {
                if (TextBatch_count(textBatch) > 0u &&
                    !TextBatch_render(textBatch, activeAtlas, g, frameArena, target))
                    return false;
                TextBatch_reset(textBatch);
            }
            activeAtlas = atlas;
            if (!Label_pushScaled(lbl, textBatch, atlas, r.x, r.y, s, clip))
                return false;
        }
        if (activeAtlas && TextBatch_count(textBatch) > 0u &&
            !TextBatch_render(textBatch, activeAtlas, g, frameArena, target))
            return false;
    }

    bool needPostRect = (!mergeBorder && hasBorder) || Panel_hasBadgeField(panel);
    if (needPostRect) {
        RectBatch_reset(batch);
        if (!mergeBorder && hasBorder) {
            if (!RectBatch_pushRect(batch, sr, cr, 0u, borderRGBA, borderW, clip))
                return false;
        }
        if (Panel_hasBadgeField(panel)) {
            if (!RectBatch_pushCircle(batch,
                                      sr.x + Panel_badgeOffX(panel) * s,
                                      sr.y + Panel_badgeOffY(panel) * s,
                                      Panel_badgeRadiusField(panel) * s,
                                      Panel_badgeFillField(panel),
                                      Panel_badgeBorderField(panel),
                                      1.0f * s, clip))
                return false;
        }
        if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
            return false;
    }

    Rect childClip = clip;
    if (Panel_clipsField(panel)) {
        if (hasClip) {
            f32 x0 = sr.x > clip.x ? sr.x : clip.x;
            f32 y0 = sr.y > clip.y ? sr.y : clip.y;
            f32 x1 = (sr.x + sr.width) < (clip.x + clip.width) ? (sr.x + sr.width) : (clip.x + clip.width);
            f32 y1 = (sr.y + sr.height) < (clip.y + clip.height) ? (sr.y + sr.height) : (clip.y + clip.height);
            childClip = Rect_4(x0, y0, x1 > x0 ? x1 - x0 : 0.0f, y1 > y0 ? y1 - y0 : 0.0f);
        } else {
            childClip = sr;
        }
    }
    i32 n = Panel_childCountField(panel);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderScaled(Panel_child(panel, i), batch, textBatch, g,
                                assetArena, frameArena, target, childClip, s))
            return false;
    }
    return true;
}

bool Panel_render(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                  Graphics *g, VideoArena *arena, GraphicsImage *target, Rect clip) {
    return Panel_renderScaled(panel, batch, textBatch, g, arena, arena, target, clip, 1.0f);
}

/** ---------------------------------------------------------------- Event firing */

fn Panel_fireHover(Panel *panel, bool hovered) {
    PanelHoverFn cb = Panel_onHoverFn(panel);
    if (cb)
        cb(panel, hovered, Panel_onHoverData(panel));
}

fn Panel_firePress(Panel *panel, f32 localX, f32 localY) {
    PanelPointerFn cb = Panel_onPressFn(panel);
    if (cb)
        cb(panel, localX, localY, Panel_onPressData(panel));
}

fn Panel_fireRelease(Panel *panel, f32 localX, f32 localY) {
    PanelPointerFn cb = Panel_onReleaseFn(panel);
    if (cb)
        cb(panel, localX, localY, Panel_onReleaseData(panel));
}

fn Panel_fireDrag(Panel *panel, f32 dx, f32 dy) {
    PanelDragFn cb = Panel_onDragFn(panel);
    if (cb)
        cb(panel, dx, dy, Panel_onDragData(panel));
}
