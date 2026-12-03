/**
 * panel/panel.c -- canonical base Panel widget over collage RectBatch + TextBatch.
 * Pure geometry, layout, visual styling, filters, blend modes, Figma locks,
 * and typed PanelHandler identity. Pointer/mouse event bindings live in the
 * decoupled MouseEvent registry rather than inside struct PanelData.
 */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"
#include "time/nanotime.h"

#include <string.h>

;;OVERVIEW
/**
 * CLASS: Panel (panel/panel.c)
 * Owns child Panel hierarchy, single-block Panel base inheritance, flat
 * PanelKind layout/tick/destroy dispatch (zero vtables), decoupled MouseEvent
 * adapter registry, ElementFilter lifecycle, and collage rendering.
 */

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Panel (darling/panel/panel.c)
 * ============================================================================
 * Canonical base UI element for darling. Every specialized container
 * (ScrollPanel, FlexPanel, SplitPanel, GridPanel, LayeredPanel, CardPanel,
 * TabPanel) extends Panel via PanelHandler_of(...) C23 _Generic polymorphic
 * dispatch so all Panel_* setters and queries work directly on any panel.
 *
 * Semantic Laws:
 *   - margin  : inner inset that children inside this panel follow.
 *   - padding : outer inset that this panel itself follows inside its parent.
 *   - origin  : where (0, 0) starts on the current parent model.
 *   - anchor  : where this panel sticks itself on the parent.
 *   - pivot   : point on this panel itself referenced for placement/rotation.
 *   - stickiness(left, right, up, down) : per-edge parent attachment booleans.
 *   - clipChildren(left, right, up, down) : per-edge child clipping booleans.
 *   - setZ(z) : collision push-down; if any sibling already holds z, every
 *               sibling with z_i <= z decrements by 1 while z_i > z stays put.
 *   - colors  : u8 (0..255) r, g, b, a; backgroundColor paints the panel,
 *               foregroundColor is the default text color for Labels.
 *   - aspectRatio lock : boolean; setSize overrides both and updates ratio,
 *               while setWidth or setHeight computes the other axis.
 *   - locks   : master locked + lockLocation/Size/Rotation/Scale/AspectRatio.
 *   - filters : ElementFilter  slots for element, backdrop, and child passes.
 *   - events  : MouseEvent_setMouseAdapter decouples pointer events from Panel.
 *
 * Canonical Property & Setter Surface:
 *   Identity & Tree : Panel_setHandler, Panel_setId, Panel_setTag, Panel_add,
 *                     Panel_remove, Panel_clearChildren, Panel_reorderChild
 *   Location        : Panel_setLocation, Panel_setLocationX/Y, Panel_moveBy,
 *                     Panel_setMinLocation, Panel_setMaxLocation,
 *                     Panel_clearLocationBounds
 *   Size            : Panel_setSize, Panel_setWidth, Panel_setHeight,
 *                     Panel_setMinSize/MaxSize, Panel_setMinWidth/MaxWidth,
 *                     Panel_setMinHeight/MaxHeight, Panel_setFillParent
 *   Placement       : Panel_setOrigin, Panel_setAnchor, Panel_setPivot,
 *                     Panel_setStickiness(l, r, u, d), Panel_setMargin,
 *                     Panel_setPadding, Panel_setZ
 *   Transforms      : Panel_setScale, Panel_setMinScale/MaxScale,
 *                     Panel_setUiScale, Panel_setMinUiScale/MaxUiScale,
 *                     Panel_setRotation, Panel_setMinRotation/MaxRotation
 *   Surface         : Panel_setBackgroundColor(r,g,b,a),
 *                     Panel_setForegroundColor(r,g,b,a),
 *                     Panel_setBorderColor(r,g,b,a), Panel_setBorderWidth,
 *                     Panel_setBorderWidths(t,r,b,l),
 *                     Panel_setMinBorderWidth/MaxBorderWidth,
 *                     Panel_setRadius, Panel_setCornerRadius,
 *                     Panel_setMinRadius/MaxRadius, Panel_setShadow,
 *                     Panel_setShadowColor, Panel_clearShadow,
 *                     Panel_setOpacity, Panel_setMinOpacity/MaxOpacity,
 *                     Panel_setBlendMode, Panel_setElementFilter,
 *                     Panel_setBackdropFilter, Panel_setChildFilter
 *   State & Locks   : Panel_setVisibility, Panel_setVisible,
 *                     Panel_setClipChildren(l,r,u,d), Panel_setPointerEvents,
 *                     Panel_setCursor, Panel_setEnabled, Panel_setFocusable,
 *                     Panel_setFocused, Panel_setResizable, Panel_setHitSlop,
 *                     Panel_setLocked, Panel_setLockLocation,
 *                     Panel_setLockSize, Panel_setLockRotation,
 *                     Panel_setLockScale, Panel_setLockAspectRatio
 *   Events          : MouseEvent_setMouseAdapter(container, MouseAdapter),
 *                     Panel_onTextDrag, Panel_onTick, Panel_onLayout
 * ============================================================================
 */

;;LAYERS
/**
 * <border>
 * <badge>
 * <children>
 * <labels>
 * <attached images>
 * <panel>
 * <drop shadow>
 */

/** ---------------------------------------------------------------- Decoupled MouseEvent registry */

static Panel *s_evPanels = nullptr;
static MouseAdapter *s_evAdapters = nullptr;
static PanelTextDragFn *s_evTextDragFns = nullptr;
static any *s_evTextDragUds = nullptr;
static u32 s_evCount = 0u;
static u32 s_evCap = 0u;

static i32 mouseEventFindSlot(Panel panel) {
    if (!panel.pointer)
        return -1;
    for (u32 i = 0u; i < s_evCount; i++) {
        if (s_evPanels[i].pointer == panel.pointer)
            return (i32) i;
    }
    return -1;
}

static i32 mouseEventEnsureSlot(Panel panel) {
    if (!panel.pointer)
        return -1;
    i32 existing = mouseEventFindSlot(panel);
    if (existing >= 0)
        return existing;
    if (s_evCount == s_evCap) {
        u32 nextCap = s_evCap > 0u ? s_evCap * 2u : 32u;
        Panel *pNext = (Panel*) MemoryArena_realloc(
            Darling_arena(), s_evPanels, (bytes) nextCap * sizeof(Panel));
        MouseAdapter *aNext = (MouseAdapter*) MemoryArena_realloc(
            Darling_arena(), s_evAdapters, (bytes) nextCap * sizeof(MouseAdapter));
        PanelTextDragFn *tNext = (PanelTextDragFn*) MemoryArena_realloc(
            Darling_arena(), s_evTextDragFns, (bytes) nextCap * sizeof(PanelTextDragFn));
        any *uNext = (any*) MemoryArena_realloc(
            Darling_arena(), s_evTextDragUds, (bytes) nextCap * sizeof(any));
        if (!pNext || !aNext || !tNext || !uNext)
            return -1;
        s_evPanels = pNext;
        s_evAdapters = aNext;
        s_evTextDragFns = tNext;
        s_evTextDragUds = uNext;
        s_evCap = nextCap;
    }
    u32 idx = s_evCount;
    s_evPanels[idx] = panel;
    s_evAdapters[idx] = MouseAdapter_0();
    s_evTextDragFns[idx] = nullptr;
    s_evTextDragUds[idx] = nullptr;
    s_evCount = idx + 1u;
    return (i32) idx;
}

/**
 * Binds a MouseAdapter to panel in the decoupled MouseEvent registry.
 * @param panel   target Panel  @param adapter MouseAdapter callbacks and userdata
 */
fn MouseEvent_bindAdapter(Panel panel, MouseAdapter adapter) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot >= 0)
        s_evAdapters[slot] = adapter;
}

/**
 * Detaches all MouseEvent and TextDragEvent entries bound to panel.
 * @param panel target Panel being cleared or destroyed
 */
fn MouseEvent_clearPanel(Panel panel) {
    i32 slot = mouseEventFindSlot(panel);
    if (slot < 0)
        return;
    u32 last = s_evCount - 1u;
    if ((u32) slot != last) {
        s_evPanels[slot] = s_evPanels[last];
        s_evAdapters[slot] = s_evAdapters[last];
        s_evTextDragFns[slot] = s_evTextDragFns[last];
        s_evTextDragUds[slot] = s_evTextDragUds[last];
    }
    s_evCount = last;
}

/** ---------------------------------------------------------------- ElementFilter */

;;SETTER
static fn ElementFilter_initDefaults(ElementFilter f) {
    ElementFilterData *_d = f.pointer;
    if (!_d || _d == FREED)
        return;
    memset(_d, 0, sizeof(ElementFilterData));
    (*_d).brightness = 1.0f;
    (*_d).contrast = 1.0f;
    (*_d).saturation = 1.0f;
}

;;CONSTRUCTOR
ElementFilter ElementFilter_0() {
    ElementFilterData *d = (ElementFilterData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ElementFilterData));
    if (!d)
        return ElementFilter_zero();
    ElementFilter f = ElementFilter_zero();
    f.id = TYPE_BYTE_ARRAY;
    f.pointer = d;
    ElementFilter_initDefaults(f);
    return f;
}

;;DECONSTRUCT
fn ElementFilter_destroy(ElementFilter *filter) {
    if (!filter)
        return;
    ElementFilter f = *filter;
    if (f.pointer)
        (discard) Object_free(*filter);
}

;;SETTER
fn ElementFilter_setBlur(ElementFilter filter, f32 radius) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).blurRadius = radius >= 0.0f ? radius : 0.0f;
}
;;SETTER
fn ElementFilter_setBlurMode(ElementFilter filter, PanelBlurMode mode) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).blurMode = mode;
}
;;GETTER
PanelBlurMode ElementFilter_blurMode(ElementFilter filter) {
    ElementFilterData *_d = filter.pointer;
    return (_d && _d != FREED) ? (*_d).blurMode : BLUR_DUAL_KAWASE;
}
;;GETTER
static f32 ElementFilter_blurRadiusField(ElementFilter filter) {
    ElementFilterData *_d = filter.pointer;
    return (_d && _d != FREED) ? (*_d).blurRadius : 0.0f;
}
;;SETTER
fn ElementFilter_setBrightness(ElementFilter filter, f32 value) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).brightness = value >= 0.0f ? value : 0.0f;
}
;;SETTER
fn ElementFilter_setContrast(ElementFilter filter, f32 value) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).contrast = value >= 0.0f ? value : 0.0f;
}
;;SETTER
fn ElementFilter_setSaturation(ElementFilter filter, f32 value) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).saturation = value >= 0.0f ? value : 0.0f;
}
;;SETTER
fn ElementFilter_setGrayscale(ElementFilter filter, f32 amount) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).grayscale = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
}
;;SETTER
fn ElementFilter_setHueRotate(ElementFilter filter, f32 degrees) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).hueRotate = degrees;
}
;;SETTER
fn ElementFilter_setInvert(ElementFilter filter, f32 amount) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).invert = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
}
;;SETTER
fn ElementFilter_setSepia(ElementFilter filter, f32 amount) {
    ElementFilterData *_d = filter.pointer;
    if (_d && _d != FREED)
        (*_d).sepia = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
}

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static PanelHandler Panel_handlerField(Panel p) {
    PanelData *_d = p.pointer;
    PanelHandler empty;
    memset(&empty, 0, sizeof(empty));
    empty.kind = PANEL_KIND_NONE;
    return (_d && _d != FREED) ? (*_d).handler : empty;
}
;;SETTER
static fn Panel_setHandlerField(Panel p, PanelHandler h) {
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).handler = h;
}
;;GETTER
static u32 Panel_idField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).id : 0u;
}
;;SETTER
static fn Panel_setIdField(Panel p, u32 v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).id = v;
}
;;GETTER
static Panel Panel_parentField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).parent : Panel_zero();
}
;;SETTER
static fn Panel_setParentField(Panel p, Panel v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).parent = v;
}
fn ContentPanel_setParentLink(Panel child, Panel parent)
{
    Panel_setParentField(child, parent);
}
;;GETTER
static string Panel_tagField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).tag : nullptr;
}
;;SETTER
static fn Panel_setTagField(Panel p, string v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).tag = v;
}
;;GETTER
static f32 Panel_widthField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).width;
}
;;GETTER
static f32 Panel_heightField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).height;
}
;;SETTER
static fn Panel_setSizeFields(Panel p, f32 w, f32 h)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).width = w;
    (*_d).height = h;
}
;;GETTER
static f32 Panel_currentWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).currentWidth;
}
;;GETTER
static f32 Panel_currentHeightField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).currentHeight;
}
;;SETTER
static fn Panel_setCurrentSizeFields(Panel p, f32 w, f32 h)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).currentWidth = w;
    (*_d).currentHeight = h;
}
;;GETTER
static bool Panel_hasLayoutSizeField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).hasLayoutSize;
}
;;GETTER
static f32 Panel_layoutWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).layoutWidth;
}
;;GETTER
static f32 Panel_layoutHeightField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).layoutHeight;
}
;;SETTER
static fn Panel_setLayoutSizeFields(Panel p, f32 w, f32 h, bool active)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).layoutWidth = w;
    (*_d).layoutHeight = h;
    (*_d).hasLayoutSize = active;
}
;;GETTER
static f32 Panel_aspectRatioField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 1.0f;

    return (*_d).aspectRatio;
}
;;SETTER
static fn Panel_setAspectRatioField(Panel p, f32 r)
{
    PanelData *_d = p.pointer;
    if (p.pointer && r > 0.0f)
        (*_d).aspectRatio = r;
}
;;GETTER
static f32 Panel_locationXField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).locationX;
}
;;GETTER
static f32 Panel_locationYField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).locationY;
}
;;SETTER
static fn Panel_setLocationFields(Panel p, f32 x, f32 y)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).locationX = x;
    (*_d).locationY = y;
}
;;GETTER
static f32 Panel_currentLocationXField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).currentLocationX;
}
;;GETTER
static f32 Panel_currentLocationYField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).currentLocationY;
}
;;SETTER
static fn Panel_setCurrentLocationFields(Panel p, f32 x, f32 y)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).currentLocationX = x;
    (*_d).currentLocationY = y;
}
;;GETTER
static bool Panel_hasLayoutLocationField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).hasLayoutLocation;
}
;;GETTER
static f32 Panel_layoutLocationXField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).layoutLocationX;
}
;;GETTER
static f32 Panel_layoutLocationYField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).layoutLocationY;
}
;;SETTER
static fn Panel_setLayoutLocationFields(Panel p, f32 x, f32 y, bool active)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).layoutLocationX = x;
    (*_d).layoutLocationY = y;
    (*_d).hasLayoutLocation = active;
}
;;GETTER
static f32 Panel_minLocXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minLocX : 0.0f;
}
;;GETTER
static f32 Panel_minLocYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minLocY : 0.0f;
}
;;GETTER
static f32 Panel_maxLocXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxLocX : 0.0f;
}
;;GETTER
static f32 Panel_maxLocYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxLocY : 0.0f;
}
;;GETTER
static bool Panel_hasMinLocField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hasMinLoc : false;
}
;;GETTER
static bool Panel_hasMaxLocField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hasMaxLoc : false;
}
;;SETTER
static fn Panel_setMinLocFields(Panel p, f32 x, f32 y, bool enabled) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).minLocX = x;
    (*_d).minLocY = y;
    (*_d).hasMinLoc = enabled;
}
;;SETTER
static fn Panel_setMaxLocFields(Panel p, f32 x, f32 y, bool enabled) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).maxLocX = x;
    (*_d).maxLocY = y;
    (*_d).hasMaxLoc = enabled;
}
;;GETTER
static PanelAnchor Panel_anchorField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).anchor : PART_TOP_LEFT;
}
;;SETTER
static fn Panel_setAnchorField(Panel p, PanelAnchor a)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).anchor = a;
}
;;GETTER
static PanelAnchor Panel_pivotField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).pivot : PART_TOP_LEFT;
}
;;SETTER
static fn Panel_setPivotField(Panel p, PanelAnchor a)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).pivot = a;
}
;;GETTER
static Rect Panel_resolvedRectField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).resolvedRect : Rect_0();
}
;;SETTER
static fn Panel_setResolvedRectField(Panel p, Rect r)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).resolvedRect = r;
}
;;GETTER
static Rect Panel_renderBoundsField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return Rect_0();

    return (*_d).renderBounds;
}
;;SETTER
static fn Panel_setRenderBoundsField(Panel p, Rect r)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).renderBounds = r;
}
;;GETTER
static Rect Panel_hitRectField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return Rect_0();

    return (*_d).hitRect;
}
;;SETTER
static fn Panel_setHitRectField(Panel p, Rect r)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).hitRect = r;
}
;;GETTER
static mat4f Panel_worldMatrixField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return mat4f_identity();

    return (*_d).worldMatrix;
}
;;GETTER
static CornerRadius Panel_radiusField(Panel p) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return CornerRadius();
    return (*_d).radius;
}
;;SETTER
static fn Panel_setRadiusField(Panel p, f32 r) {
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).radius = CornerRadius(r);
}
;;GETTER
static u32 Panel_backgroundField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).backgroundRGBA : 0u;
}
;;SETTER
static fn Panel_setBackgroundField(Panel p, u32 rgba)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).backgroundRGBA = rgba;
}
;;GETTER
static u32 Panel_foregroundField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).foregroundRGBA : 0xECF3FFFFu;
}
;;SETTER
static fn Panel_setForegroundField(Panel p, u32 rgba)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).foregroundRGBA = rgba;
}
;;GETTER
static u32 Panel_borderColorField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).borderRGBA : 0u;
}
;;GETTER
static f32 Panel_borderWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).borderWidth : 0.0f;
}
;;GETTER
static f32 Panel_minBorderWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minBorderWidth : 0.0f;
}
;;GETTER
static f32 Panel_maxBorderWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxBorderWidth : 0.0f;
}
;;SETTER
static fn Panel_setBorderColorField(Panel p, u32 rgba)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).borderRGBA = rgba;
}
;;SETTER
static fn Panel_setBorderWidthField(Panel p, f32 w)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).borderWidth = w;
}
;;SETTER
static fn Panel_setMinBorderWidthField(Panel p, f32 w)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).minBorderWidth = w > 0.0f ? w : 0.0f;
}
;;SETTER
static fn Panel_setMaxBorderWidthField(Panel p, f32 w)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).maxBorderWidth = w > 0.0f ? w : 0.0f;
}
;;GETTER
static PanelInsets Panel_borderWidthsField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).borderWidths : PanelInsets_0();
}
;;SETTER
static fn Panel_setBorderWidthsField(Panel p, PanelInsets bw)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).borderWidths = bw;
}
;;GETTER
static f32 Panel_shadowOffX(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).shadowOffsetX : 0.0f;
}
;;GETTER
static f32 Panel_shadowOffY(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).shadowOffsetY : 0.0f;
}
;;GETTER
static f32 Panel_shadowBlurField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).shadowBlur : 0.0f;
}
;;GETTER
static u32 Panel_shadowColorField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).shadowRGBA : 0u;
}
;;SETTER
static fn Panel_setShadowFields(Panel p, f32 ox, f32 oy, f32 blur, u32 rgba) {
    PanelData *_d = p.pointer;
    if (_d && _d != FREED) {
        (*_d).shadowOffsetX = ox;
        (*_d).shadowOffsetY = oy;
        (*_d).shadowBlur = blur;
        (*_d).shadowRGBA = rgba;
    }
}
;;SETTER
static fn Panel_setShadowColorField(Panel p, u32 rgba)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).shadowRGBA = rgba;
}
;;GETTER
static bool Panel_hasBadgeField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hasBadge : false;
}
;;GETTER
static f32 Panel_badgeOffX(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).badgeOffsetX : 0.0f;
}
;;GETTER
static f32 Panel_badgeOffY(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).badgeOffsetY : 0.0f;
}
;;GETTER
static f32 Panel_badgeRadiusField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).badgeRadius : 0.0f;
}
;;GETTER
static u32 Panel_badgeFillField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).badgeFillRGBA : 0u;
}
;;GETTER
static u32 Panel_badgeBorderField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).badgeBorderRGBA : 0u;
}
;;SETTER
static fn Panel_setBadgeFields(Panel p, f32 ox, f32 oy, f32 r, u32 fill, u32 border) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).hasBadge = r > 0.0f;
    (*_d).badgeOffsetX = ox;
    (*_d).badgeOffsetY = oy;
    (*_d).badgeRadius = r;
    (*_d).badgeFillRGBA = fill;
    (*_d).badgeBorderRGBA = border;
}
;;GETTER
static u32 Panel_imageCountField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).imageCount : 0u;
}
;;GETTER
static PanelImageSlot Panel_imageAt(Panel p, u32 idx) {
    PanelData *_d = p.pointer;
    PanelImageSlot empty = { 0 };
    return (_d && _d != FREED && idx < (*_d).imageCount) ? (*_d).images[idx] : empty;
}
;;SETTER
static fn Panel_setImageAtField(Panel p, u32 idx, PanelImageSlot slot) {
    PanelData *_d = p.pointer;
    if (p.pointer && idx < PANEL_MAX_IMAGES)
        (*_d).images[idx] = slot;
}
;;SETTER
static fn Panel_setImageCountField(Panel p, u32 n)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).imageCount = n;
}
;;GETTER
static u32 Panel_labelCountField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).labelCount : 0u;
}
;;GETTER
static Label Panel_labelAt(Panel p, u32 idx) {
    PanelData *_d = p.pointer;
    return (_d && _d != FREED && idx < (*_d).labelCount) ? (*_d).labels[idx] : Label_zero();
}
;;SETTER
static fn Panel_setLabelAtField(Panel p, u32 idx, Label l) {
    PanelData *_d = p.pointer;
    if (p.pointer && idx < PANEL_MAX_LABELS)
        (*_d).labels[idx] = l;
}
;;SETTER
static fn Panel_setLabelCountField(Panel p, u32 n)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).labelCount = n;
}
;;GETTER
static bool Panel_visibleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).visible : false;
}
;;SETTER
static fn Panel_setVisibleField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).visible = v;
}
;;GETTER
static bool Panel_clipLeftField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).clipLeft : false;
}
;;GETTER
static bool Panel_clipRightField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).clipRight : false;
}
;;GETTER
static bool Panel_clipUpField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).clipUp : false;
}
;;GETTER
static bool Panel_clipDownField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).clipDown : false;
}
;;SETTER
static fn Panel_setClipEdgesFields(Panel p, bool l, bool r, bool u, bool d) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).clipLeft = l;
    (*_d).clipRight = r;
    (*_d).clipUp = u;
    (*_d).clipDown = d;
}
;;GETTER
static bool Panel_enabledField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).enabled : false;
}
;;SETTER
static fn Panel_setEnabledField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).enabled = v;
}
;;GETTER
static bool Panel_focusableField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).focusable : false;
}
;;SETTER
static fn Panel_setFocusableField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).focusable = v;
}
;;GETTER
static bool Panel_focusedField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).focused : false;
}
;;SETTER
static fn Panel_setFocusedField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).focused = v;
}
;;GETTER
static bool Panel_hideFocusRingField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).hideFocusRing;
}
;;SETTER
static fn Panel_setHideFocusRingField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).hideFocusRing = v;
}
;;GETTER
static bool Panel_resizableField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).resizable;
}
;;SETTER
static fn Panel_setResizableField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).resizable = v;
}
;;GETTER
static ElementResizeMode Panel_resizeAsField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return ELEMENT_RESIZE_SIZE;

    return (*_d).resizeAs;
}
;;SETTER
static fn Panel_setResizeAsField(Panel p, ElementResizeMode mode)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).resizeAs = mode;
}
;;GETTER
static bool Panel_lockedField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).locked : false;
}
;;SETTER
static fn Panel_setLockedField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).locked = v;
}
;;GETTER
static bool Panel_lockLocationField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? ((*_d).locked || (*_d).lockLocation) : false;
}
;;SETTER
static fn Panel_setLockLocationField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).lockLocation = v;
}
;;GETTER
static bool Panel_lockSizeField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? ((*_d).locked || (*_d).lockSize) : false;
}
;;SETTER
static fn Panel_setLockSizeField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).lockSize = v;
}
;;GETTER
static bool Panel_lockRotationField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? ((*_d).locked || (*_d).lockRotation) : false;
}
;;SETTER
static fn Panel_setLockRotationField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).lockRotation = v;
}
;;GETTER
static bool Panel_lockScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? ((*_d).locked || (*_d).lockScale) : false;
}
;;SETTER
static fn Panel_setLockScaleField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).lockScale = v;
}
;;GETTER
static bool Panel_lockAspectRatioField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).lockAspectRatio : false;
}
;;SETTER
static fn Panel_setLockAspectRatioField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).lockAspectRatio = v;
}
;;GETTER
static bool Panel_draggableField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).draggable : false;
}
;;SETTER
static fn Panel_setDraggableField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).draggable = v;
}
;;GETTER
static bool Panel_hoveredField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hovered : false;
}
;;SETTER
static fn Panel_setHoveredField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).hovered = v;
}
;;GETTER
static bool Panel_pressedField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).pressed : false;
}
;;SETTER
static fn Panel_setPressedField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).pressed = v;
}
;;GETTER
static bool Panel_fillParentField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).fillParent : false;
}
;;SETTER
static fn Panel_setFillParentField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).fillParent = v;
}
;;GETTER
static bool Panel_ownedByFrameField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).ownedByFrame : false;
}
;;SETTER
static fn Panel_setOwnedByFrameField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).ownedByFrame = v;
}
;;GETTER
static u32 Panel_hoverBorderColor(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hoverBorderRGBA : 0u;
}
;;GETTER
static f32 Panel_hoverBorderWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hoverBorderWidth : 0.0f;
}
;;GETTER
static f32 Panel_hoverLiftField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hoverLiftY : 0.0f;
}
;;SETTER
static fn Panel_setHoverStyleFields(Panel p, u32 rgba, f32 bw, f32 liftY) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).hoverBorderRGBA = rgba;
    (*_d).hoverBorderWidth = bw;
    (*_d).hoverLiftY = liftY;
}
;;GETTER
static f32 Panel_pressLiftField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).pressLiftY : 0.0f;
}
;;SETTER
static fn Panel_setPressLiftField(Panel p, f32 liftY)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).pressLiftY = liftY;
}
;;GETTER
static PanelTickFn Panel_onTickFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onTickCb : nullptr;
}
;;GETTER
static any Panel_onTickData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onTickUd : nullptr;
}
;;SETTER
static fn Panel_setOnTickFields(Panel p, PanelTickFn cb, any ud) {
    PanelData *_d = p.pointer;
    if (_d && _d != FREED) {
        (*_d).onTickCb = cb;
        (*_d).onTickUd = ud;
    }
}
;;GETTER
static PanelLayoutFn Panel_onLayoutFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onLayoutCb : nullptr;
}
;;GETTER
static any Panel_onLayoutData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onLayoutUd : nullptr;
}
;;SETTER
static fn Panel_setOnLayoutFields(Panel p, PanelLayoutFn cb, any ud) {
    PanelData *_d = p.pointer;
    if (_d && _d != FREED) {
        (*_d).onLayoutCb = cb;
        (*_d).onLayoutUd = ud;
    }
}
;;GETTER
static PanelKeyFn Panel_onKeyFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onKeyCb : nullptr;
}
;;GETTER
static any Panel_onKeyData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onKeyUd : nullptr;
}
;;SETTER
static fn Panel_setOnKeyFields(Panel p, PanelKeyFn cb, any ud)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onKeyCb = cb;
    (*_d).onKeyUd = ud;
}
;;GETTER
static PanelCharFn Panel_onCharFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onCharCb : nullptr;
}
;;GETTER
static any Panel_onCharData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onCharUd : nullptr;
}
;;SETTER
static fn Panel_setOnCharFields(Panel p, PanelCharFn cb, any ud)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onCharCb = cb;
    (*_d).onCharUd = ud;
}
;;GETTER
static PanelFocusFn Panel_onFocusFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onFocusCb : nullptr;
}
;;GETTER
static any Panel_onFocusData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onFocusUd : nullptr;
}
;;SETTER
static fn Panel_setOnFocusFields(Panel p, PanelFocusFn cb, any ud)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onFocusCb = cb;
    (*_d).onFocusUd = ud;
}
;;GETTER
static PanelCleanupFn Panel_onCleanupFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onCleanupCb : nullptr;
}
;;GETTER
static any Panel_onCleanupData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onCleanupUd : nullptr;
}
;;SETTER
static fn Panel_setOnCleanupFields(Panel p, PanelCleanupFn cb, any ud)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onCleanupCb = cb;
    (*_d).onCleanupUd = ud;
}
;;GETTER
static PanelContextMenuFn Panel_onContextMenuFn(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onContextMenuCb : nullptr;
}
;;GETTER
static any Panel_onContextMenuData(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).onContextMenuUd : nullptr;
}
;;SETTER
static fn Panel_setOnContextMenuFields(Panel p, PanelContextMenuFn cb, any ud)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onContextMenuCb = cb;
    (*_d).onContextMenuUd = ud;
}

static f32 panelClampVal(f32 v, f32 lo, f32 hi) {
    if (!isfinite(v))
        return lo > 0.0f ? lo : 0.0f;
    if (v < lo)
        v = lo;
    if (hi > 0.0f && v > hi)
        v = hi;
    return v;
}

static f32 panelClampSigned(f32 v, f32 lo, f32 hi) {
    if (!isfinite(v))
        return (lo <= 0.0f && hi >= 0.0f) ? 0.0f : lo;
    if (v < lo)
        v = lo;
    if (v > hi)
        v = hi;
    return v;
}

static u32 panelScaleAlpha(u32 rgba, f32 opacity) {
    if (opacity >= 0.999f)
        return rgba;
    if (opacity <= 0.0f)
        return rgba & 0xFFFFFF00u;
    u32 a = (u32) ((f32) (rgba & 0xFFu) * opacity + 0.5f);
    if (a > 255u)
        a = 255u;
    return (rgba & 0xFFFFFF00u) | a;
}

;;GETTER
static f32 Panel_minWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minWidth : 0.0f;
}
;;GETTER
static f32 Panel_minHeightField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minHeight : 0.0f;
}
;;SETTER
static fn Panel_setMinSizeFields(Panel p, f32 w, f32 h) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).minWidth = w > 0.0f ? w : 0.0f;
    (*_d).minHeight = h > 0.0f ? h : 0.0f;
}
;;GETTER
static f32 Panel_maxWidthField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxWidth : 0.0f;
}
;;GETTER
static f32 Panel_maxHeightField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxHeight : 0.0f;
}
;;SETTER
static fn Panel_setMaxSizeFields(Panel p, f32 w, f32 h) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).maxWidth = w > 0.0f ? w : 0.0f;
    (*_d).maxHeight = h > 0.0f ? h : 0.0f;
}
;;GETTER
static f32 Panel_scaleXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).scaleX : 1.0f;
}
;;GETTER
static f32 Panel_scaleYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).scaleY : 1.0f;
}
;;SETTER
static fn Panel_setScaleFields(Panel p, f32 sx, f32 sy) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).scaleX = sx;
    (*_d).scaleY = sy;
}
;;GETTER
static f32 Panel_minScaleXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minScaleX : 0.0f;
}
;;GETTER
static f32 Panel_minScaleYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minScaleY : 0.0f;
}
;;SETTER
static fn Panel_setMinScaleFields(Panel p, f32 sx, f32 sy) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).minScaleX = sx > 0.0f ? sx : 0.0f;
    (*_d).minScaleY = sy > 0.0f ? sy : 0.0f;
}
;;GETTER
static f32 Panel_maxScaleXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxScaleX : 0.0f;
}
;;GETTER
static f32 Panel_maxScaleYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxScaleY : 0.0f;
}
;;SETTER
static fn Panel_setMaxScaleFields(Panel p, f32 sx, f32 sy) {
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;
    (*_d).maxScaleX = sx > 0.0f ? sx : 0.0f;
    (*_d).maxScaleY = sy > 0.0f ? sy : 0.0f;
}
;;GETTER
static f32 Panel_uiScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).uiScale : 1.0f;
}
;;SETTER
static fn Panel_setUiScaleField(Panel p, f32 s)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).uiScale = s;
}
;;GETTER
static f32 Panel_minUiScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minUiScale : 0.1f;
}
;;SETTER
static fn Panel_setMinUiScaleField(Panel p, f32 s)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).minUiScale = s > 0.0f ? s : 0.1f;
}
;;GETTER
static f32 Panel_maxUiScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxUiScale : 0.0f;
}
;;SETTER
static fn Panel_setMaxUiScaleField(Panel p, f32 s)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).maxUiScale = s > 0.0f ? s : 0.0f;
}
;;GETTER
static f32 Panel_rotationField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).rotation : 0.0f;
}
;;SETTER
static fn Panel_setRotationField(Panel p, f32 deg)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).rotation = deg;
}
;;GETTER
static f32 Panel_rotationXField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).rotationX : 0.0f;
}
;;SETTER
static fn Panel_setRotationXField(Panel p, f32 deg)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).rotationX = deg;
}
;;GETTER
static f32 Panel_rotationYField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).rotationY : 0.0f;
}
;;SETTER
static fn Panel_setRotationYField(Panel p, f32 deg)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).rotationY = deg;
}
;;GETTER
static f32 Panel_perspectiveField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 900.0f;
    return (*_d).perspective > 1.0f ? (*_d).perspective : 900.0f;
}
;;SETTER
static fn Panel_setPerspectiveField(Panel p, f32 d)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).perspective = (isfinite(d) && d >= 10.0f) ? d : 900.0f;
}
;;GETTER
static bool Panel_hasBgGradientField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hasBackgroundGradient : false;
}
;;GETTER
static Gradient Panel_bgGradientField(Panel p)
{
    PanelData *_d = p.pointer;
    Gradient empty;
    memset(&empty, 0, sizeof(Gradient));
    return (_d && _d != FREED) ? (*_d).backgroundGradient : empty;
}
;;SETTER
static fn Panel_setBgGradientField(Panel p, Gradient grad, bool enabled)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).backgroundGradient = grad;
    (*_d).hasBackgroundGradient = enabled;
}
;;GETTER
static f32 Panel_inheritedUiScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 1.0f;

    f32 s = (*_d).inheritedUiScale;
    if (!isfinite(s) || s < 0.05f)
        return 1.0f;

    return s;
}
;;SETTER
static fn Panel_setInheritedUiScaleField(Panel p, f32 s)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).inheritedUiScale = s;
}
;;GETTER
static f32 Panel_resolvedUiScaleField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return 1.0f;

    f32 s = (*_d).resolvedUiScale;
    if (!isfinite(s) || s < 0.05f)
        return 1.0f;

    return s;
}
;;SETTER
static fn Panel_setResolvedUiScaleField(Panel p, f32 s)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).resolvedUiScale = s;
}
;;SETTER
static fn Panel_setWorldTransformFields(Panel p, mat4f wm, const f32 wh[9],
                                        const f32 ih[9], bool hasWt, bool inv)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).worldMatrix = wm;
    for (u32 i = 0u; i < 9u; i++) {
        (*_d).worldHomography[i] = wh[i];
        (*_d).invHomography[i] = ih[i];
    }
    (*_d).hasWorldTransform = hasWt;
    (*_d).homographyInvertible = inv;
}
;;GETTER
static bool Panel_hasWorldTransformField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hasWorldTransform : false;
}
;;GETTER
static bool Panel_homographyInvertibleField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).homographyInvertible : true;
}
;;GETTER
static fn Panel_copyWorldHomographyField(Panel p, f32 outH[9])
{
    PanelData *_d = p.pointer;
    if (!outH)
        return;

    if (!_d || _d == FREED) {
        for (u32 i = 0u; i < 9u; i++)
            outH[i] = (i % 4u == 0u) ? 1.0f : 0.0f;
        return;
    }

    for (u32 i = 0u; i < 9u; i++)
        outH[i] = (*_d).worldHomography[i];
}
;;GETTER
static fn Panel_copyInvHomographyField(Panel p, f32 outH[9])
{
    PanelData *_d = p.pointer;
    if (!outH)
        return;

    if (!_d || _d == FREED) {
        for (u32 i = 0u; i < 9u; i++)
            outH[i] = (i % 4u == 0u) ? 1.0f : 0.0f;
        return;
    }

    for (u32 i = 0u; i < 9u; i++)
        outH[i] = (*_d).invHomography[i];
}
;;GETTER
static f32 Panel_minRotationField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minRotation : -360000.0f;
}
;;SETTER
static fn Panel_setMinRotationField(Panel p, f32 deg)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).minRotation = deg;
}
;;GETTER
static f32 Panel_maxRotationField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxRotation : 360000.0f;
}
;;SETTER
static fn Panel_setMaxRotationField(Panel p, f32 deg)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).maxRotation = deg;
}
;;GETTER
static PanelOrigin Panel_originField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).origin : PART_TOP_LEFT;
}
;;SETTER
static fn Panel_setOriginField(Panel p, PanelOrigin o)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).origin = o;
}
;;GETTER
static u32 Panel_stickyField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).stickyEdges : STICKY_NONE;
}
;;SETTER
static fn Panel_setStickyField(Panel p, u32 edges)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).stickyEdges = edges;
}
;;GETTER
static PanelInsets Panel_marginField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).margin : PanelInsets_0();
}
;;SETTER
static fn Panel_setMarginField(Panel p, PanelInsets m)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).margin = m;
}
;;GETTER
static PanelInsets Panel_paddingField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).padding : PanelInsets_0();
}
;;SETTER
static fn Panel_setPaddingField(Panel p, PanelInsets pad)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).padding = pad;
}
;;GETTER
static PanelInsets Panel_hitSlopField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).hitSlop : PanelInsets_0();
}
;;SETTER
static fn Panel_setHitSlopField(Panel p, PanelInsets hs)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).hitSlop = hs;
}
;;GETTER
static PanelLayer Panel_layerField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return LAYER_MIDDLE;

    return (*_d).layer;
}
;;SETTER
static fn Panel_setLayerField(Panel p, PanelLayer layer)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).layer = layer;
}
;;GETTER
static i32 Panel_zIndexField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).zIndex : 0;
}
;;SETTER
static fn Panel_setZIndexField(Panel p, i32 z)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).zIndex = z;
}
;;GETTER
static bool Panel_overridePlacementField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).overridePlacement;
}
;;SETTER
static fn Panel_setOverridePlacementField(Panel p, bool v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).overridePlacement = v;
}
;;SETTER
static fn Panel_setCornerRadiusField(Panel p, CornerRadius r)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).radius = r;
}
;;GETTER
static f32 Panel_minRadiusField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minRadius : 0.0f;
}
;;SETTER
static fn Panel_setMinRadiusField(Panel p, f32 r)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).minRadius = r > 0.0f ? r : 0.0f;
}
;;GETTER
static f32 Panel_maxRadiusField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxRadius : 0.0f;
}
;;SETTER
static fn Panel_setMaxRadiusField(Panel p, f32 r)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).maxRadius = r > 0.0f ? r : 0.0f;
}
;;GETTER
static f32 Panel_opacityField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).opacity : 1.0f;
}
;;SETTER
static fn Panel_setOpacityField(Panel p, f32 o)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).opacity = o;
}
;;GETTER
static f32 Panel_minOpacityField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).minOpacity : 0.0f;
}
;;SETTER
static fn Panel_setMinOpacityField(Panel p, f32 o)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).minOpacity = panelClampSigned(o, 0.0f, 1.0f);
}
;;GETTER
static f32 Panel_maxOpacityField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).maxOpacity : 1.0f;
}
;;SETTER
static fn Panel_setMaxOpacityField(Panel p, f32 o)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).maxOpacity = panelClampSigned(o, 0.0f, 1.0f);
}
;;GETTER
static PanelBlendMode Panel_blendModeField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).blendMode : BLEND_NORMAL;
}
;;SETTER
static fn Panel_setBlendModeField(Panel p, PanelBlendMode mode)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).blendMode = mode;
}
;;GETTER
static ElementFilter Panel_elementFilterField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).elementFilter : ElementFilter_zero();
}
;;SETTER
static fn Panel_setElementFilterField(Panel p, ElementFilter f)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).elementFilter = f;
}
;;GETTER
static ElementFilter Panel_backdropFilterField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).backdropFilter : ElementFilter_zero();
}
;;SETTER
static fn Panel_setBackdropFilterField(Panel p, ElementFilter f)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).backdropFilter = f;
}
;;GETTER
static ElementFilter Panel_childFilterField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).childFilter : ElementFilter_zero();
}
;;SETTER
static fn Panel_setChildFilterField(Panel p, ElementFilter f)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).childFilter = f;
}
;;GETTER
static PanelVisibility Panel_visibilityField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).visibility : PANEL_VISIBLE;
}
;;SETTER
static fn Panel_setVisibilityField(Panel p, PanelVisibility v)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).visibility = v;
}
;;GETTER
static PanelPointerEvents Panel_pointerEventsField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).pointerEvents : PANEL_POINTER_AUTO;
}
;;SETTER
static fn Panel_setPointerEventsField(Panel p, PanelPointerEvents m)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).pointerEvents = m;
}
;;GETTER
static i32 Panel_cursorField(Panel p)
{
    PanelData *_d = p.pointer;
    return (_d && _d != FREED) ? (*_d).cursorType : 0;
}
;;SETTER
static fn Panel_setCursorField(Panel p, i32 c)
{
    PanelData *_d = p.pointer;
    if (_d && _d != FREED)
        (*_d).cursorType = c;
}

/** ---------------------------------------------------------------- Value Helpers */

PanelInsets PanelInsets_0() {
    PanelInsets i = { 0.0f, 0.0f, 0.0f, 0.0f };
    return i;
}

PanelInsets PanelInsets_1(f32 all) {
    PanelInsets i = { all, all, all, all };
    return i;
}

PanelInsets PanelInsets_4(f32 top, f32 right, f32 bottom, f32 left) {
    PanelInsets i = { top, right, bottom, left };
    return i;
}

MouseAdapter MouseAdapter_0() {
    MouseAdapter a = { 0 };
    return a;
}

MouseAdapter MouseAdapter_6(PanelHoverFn onHovered, PanelPointerFn onPressed,
                            PanelPointerFn onReleased, PanelDragFn onDragged,
                            PanelScrollFn onScrolled, any userdata) {
    MouseAdapter a = { 0 };
    a.onHovered = onHovered;
    a.onPressed = onPressed;
    a.onReleased = onReleased;
    a.onDragged = onDragged;
    a.onScrolled = onScrolled;
    a.userdata = userdata;
    return a;
}

;;SETTER
fn MouseAdapter_setMouseHovered(MouseAdapter *adapter, PanelHoverFn cb) {
    if (adapter)
        (*adapter).onHovered = cb;
}
;;SETTER
fn MouseAdapter_setMousePressed(MouseAdapter *adapter, PanelPointerFn cb) {
    if (adapter)
        (*adapter).onPressed = cb;
}
;;SETTER
fn MouseAdapter_setMouseReleased(MouseAdapter *adapter, PanelPointerFn cb) {
    if (adapter)
        (*adapter).onReleased = cb;
}
;;SETTER
fn MouseAdapter_setMouseDragged(MouseAdapter *adapter, PanelDragFn cb) {
    if (adapter)
        (*adapter).onDragged = cb;
}
;;SETTER
fn MouseAdapter_setMouseScrolled(MouseAdapter *adapter, PanelScrollFn cb) {
    if (adapter)
        (*adapter).onScrolled = cb;
}
;;SETTER
fn MouseAdapter_setUserdata(MouseAdapter *adapter, any userdata) {
    if (adapter)
        (*adapter).userdata = userdata;
}

bool Panel_initBase(Panel p, f32 width, f32 height, PanelHandler handler)
{
    if (!p.pointer)
        return false;

    memset(p.pointer, 0, sizeof(PanelData));
    Panel_setHandlerField(p, handler);
    Panel_setSizeFields(p, width, height);
    Panel_setCurrentSizeFields(p, width, height);
    if (width > 0.0f && height > 0.0f)
        Panel_setAspectRatioField(p, width / height);
    else
        Panel_setAspectRatioField(p, 1.0f);

    Panel_setScaleFields(p, 1.0f, 1.0f);
    Panel_setUiScaleField(p, 1.0f);
    Panel_setInheritedUiScaleField(p, 1.0f);
    Panel_setResolvedUiScaleField(p, 1.0f);
    Panel_setMinUiScaleField(p, 0.05f);
    Panel_setMaxUiScaleField(p, 16.0f);
    Panel_setResizeAsField(p, ELEMENT_RESIZE_SIZE);
    f32 id3[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
    Panel_setWorldTransformFields(p, mat4f_identity(), id3, id3, false, true);
    Panel_setMinRotationField(p, -360000.0f);
    Panel_setMaxRotationField(p, 360000.0f);
    Panel_setOriginField(p, PART_TOP_LEFT);
    Panel_setAnchorField(p, PART_TOP_LEFT);
    Panel_setPivotField(p, PART_TOP_LEFT);
    Panel_setStickyField(p, STICKY_NONE);
    Panel_setForegroundField(p, ColorRGBA_pack(236u, 243u, 255u, 255u));
    Panel_setOpacityField(p, 1.0f);
    Panel_setMinOpacityField(p, 0.0f);
    Panel_setMaxOpacityField(p, 1.0f);
    Panel_setBlendModeField(p, BLEND_NORMAL);
    Panel_setVisibilityField(p, PANEL_VISIBLE);
    Panel_setPointerEventsField(p, PANEL_POINTER_AUTO);
    Panel_setVisibleField(p, true);
    Panel_setClipEdgesFields(p, true, true, true, true);
    Panel_setEnabledField(p, true);
    return true;
}

static Panel Panel_init(f32 width, f32 height)
{
    ContentPanel cp = ContentPanel_2(width, height);
    if (!cp.pointer)
        return Panel_zero();

    return ContentPanel_panel(cp);
}

;;CONSTRUCTOR
Panel Panel_0()
{
    return Panel_init(0.0f, 0.0f);
}
;;CONSTRUCTOR
Panel Panel_2(f32 width, f32 height)
{
    return Panel_init(width, height);
}

;;DECONSTRUCT
fn Panel_destroy(Panel *panel)
{
    if (!panel)
        return;

    Panel p = *panel;
    if (!p.pointer)
        return;

    PanelCleanupFn cleanupCb = Panel_onCleanupFn(p);
    if (cleanupCb)
        cleanupCb(p, Panel_onCleanupData(p));

    MouseEvent_clearPanel(p);
    if (Panel_isContent(p))
        ContentPanel_destroyChildren(ContentPanel_fromPanel(p));

    u32 labelCount = Panel_labelCountField(p);
    for (u32 i = 0u; i < labelCount; i++) {
        Label lbl = Panel_labelAt(p, i);
        Label_destroy(&lbl);
    }

    switch (Panel_kind(p)) {
        case PANEL_KIND_LAYERED: {
            LayeredPanel sub = LayeredPanel_zero();
            sub.id = p.id;
            sub.pointer = (LayeredPanelData*) p.pointer;
            LayeredPanel_onCleanup(sub);
            break;
        }
        case PANEL_KIND_COMBO_BOX: {
            ComboBox sub = ComboBox_zero();
            sub.id = p.id;
            sub.pointer = (ComboBoxData*) p.pointer;
            ComboBox_onCleanup(sub);
            break;
        }
        case PANEL_KIND_COLLAPSE_LIST: {
            CollapseListPanel sub = CollapseListPanel_zero();
            sub.id = p.id;
            sub.pointer = (CollapseListPanelData*) p.pointer;
            CollapseListPanel_onCleanup(sub);
            break;
        }
        case PANEL_KIND_TABLE: {
            TablePanel sub = TablePanel_zero();
            sub.id = p.id;
            sub.pointer = (TablePanelData*) p.pointer;
            TablePanel_onCleanup(sub);
            break;
        }
        case PANEL_KIND_MARKDOWN: {
            MarkdownPanel sub = MarkdownPanel_zero();
            sub.id = p.id;
            sub.pointer = (MarkdownPanelData*) p.pointer;
            MarkdownPanel_onCleanup(sub);
            break;
        }
        case PANEL_KIND_SVG: {
            SvgPanel sub = SvgPanel_zero();
            sub.id = p.id;
            sub.pointer = (SvgPanelData*) p.pointer;
            SvgPanel_onCleanup(sub);
            break;
        }
        case PANEL_KIND_MENU: {
            Menu sub = Menu_zero();
            sub.id = p.id;
            sub.pointer = (MenuData*) p.pointer;
            Menu_onCleanup(sub);
            break;
        }
        case PANEL_KIND_MENU_BAR: {
            MenuBar sub = MenuBar_zero();
            sub.id = p.id;
            sub.pointer = (MenuBarData*) p.pointer;
            MenuBar_onCleanup(sub);
            break;
        }
        default:
            break;
    }

    (discard) Object_free(*panel);
}

/** ---------------------------------------------------------------- Identity & Tree */

fn Panel_setHandler(Panel panel, PanelHandler handler)
{
    Panel_setHandlerField(panel, handler);
}
PanelHandler Panel_handler(Panel panel)
{
    return Panel_handlerField(panel);
}
PanelKind Panel_kind(Panel panel)
{
    return Panel_handlerField(panel).kind;
}
fn Panel_setId(Panel panel, u32 id)
{
    Panel_setIdField(panel, id);
}
u32 Panel_id(Panel panel)
{
    return Panel_idField(panel);
}

bool Panel_add(Panel parent, Panel child)
{
    if (!parent.pointer || !child.pointer || !Panel_isContent(parent))
        return false;

    return ContentPanel_addPanel(ContentPanel_fromPanel(parent), child);
}

bool Panel_remove(Panel parent, Panel child)
{
    if (!parent.pointer || !child.pointer || !Panel_isContent(parent))
        return false;

    bool removed = ContentPanel_removePanel(ContentPanel_fromPanel(parent), child);
    if (removed)
        Panel_clearLayoutOverrides(child);

    return removed;
}

fn Panel_clearChildren(Panel parent)
{
    if (!parent.pointer || !Panel_isContent(parent))
        return;

    ContentPanel_clearChildren(ContentPanel_fromPanel(parent));
}

bool Panel_reorderChild(Panel parent, Panel child, i32 newIndex)
{
    if (!parent.pointer || !child.pointer || !Panel_isContent(parent))
        return false;

    return ContentPanel_reorderChild(ContentPanel_fromPanel(parent), child, newIndex);
}

i32 Panel_childCount(Panel panel)
{
    if (!panel.pointer || !Panel_isContent(panel))
        return 0;

    return ContentPanel_childCount(ContentPanel_fromPanel(panel));
}

Panel Panel_child(Panel panel, i32 index)
{
    if (!panel.pointer || !Panel_isContent(panel))
        return Panel_zero();

    return ContentPanel_child(ContentPanel_fromPanel(panel), index);
}

Panel Panel_parent(Panel panel)
{
    return Panel_parentField(panel);
}

/** ---------------------------------------------------------------- Setters & Queries */

static fn panelApplyClampedLocation(Panel panel, f32 x, f32 y)
{
    if (!panel.pointer || Panel_lockLocationField(panel))
        return;

    if (!isfinite(x))
        x = 0.0f;

    if (!isfinite(y))
        y = 0.0f;

    if (Panel_hasMinLocField(panel)) {
        if (x < Panel_minLocXField(panel))
            x = Panel_minLocXField(panel);
        if (y < Panel_minLocYField(panel))
            y = Panel_minLocYField(panel);
    }
    if (Panel_hasMaxLocField(panel)) {
        if (x > Panel_maxLocXField(panel))
            x = Panel_maxLocXField(panel);
        if (y > Panel_maxLocYField(panel))
            y = Panel_maxLocYField(panel);
    }
    f32 ownUis = Panel_inheritedUiScaleField(panel);
    Panel_setLocationFields(panel, x, y);
    Panel_setLayoutLocationFields(panel, 0.0f, 0.0f, false);
    Panel_setCurrentLocationFields(panel, x * ownUis, y * ownUis);
}

/**
 * Assigns a container-computed layout size without mutating authored initial size.
 * @param panel  target child Panel  @param width  resolved current width in Frame units
 * @param height resolved current height in Frame units
 */
fn Panel_setLayoutSize(Panel panel, f32 width, f32 height)
{
    if (!panel.pointer)
        return;

    f32 ownUis = Panel_inheritedUiScaleField(panel);
    f32 w = panelClampVal(width, Panel_minWidthField(panel) * ownUis, Panel_maxWidthField(panel) * ownUis);
    f32 h = panelClampVal(height, Panel_minHeightField(panel) * ownUis, Panel_maxHeightField(panel) * ownUis);
    Panel_setLayoutSizeFields(panel, w, h, true);
    Panel_setCurrentSizeFields(panel, w, h);
}

/**
 * Assigns a container-computed layout offset without mutating authored initial location.
 * @param panel target child Panel  @param x     resolved parent-relative X in Frame units
 * @param y     resolved parent-relative Y in Frame units
 */
fn Panel_setLayoutLocation(Panel panel, f32 x, f32 y)
{
    if (!panel.pointer)
        return;

    if (!isfinite(x))
        x = 0.0f;

    if (!isfinite(y))
        y = 0.0f;

    Panel_setLayoutLocationFields(panel, x, y, true);
    Panel_setCurrentLocationFields(panel, x, y);
}

/**
 * Clears any parent-container layout overrides so the Panel reverts to its authored initial metrics.
 * @param panel target Panel
 */
fn Panel_clearLayoutOverrides(Panel panel)
{
    if (!panel.pointer)
        return;

    f32 ownUis = Panel_inheritedUiScaleField(panel);
    Panel_setLayoutSizeFields(panel, 0.0f, 0.0f, false);
    Panel_setLayoutLocationFields(panel, 0.0f, 0.0f, false);
    Panel_setCurrentSizeFields(panel, Panel_widthField(panel) * ownUis, Panel_heightField(panel) * ownUis);
    Panel_setCurrentLocationFields(panel, Panel_locationXField(panel) * ownUis, Panel_locationYField(panel) * ownUis);
}

fn Panel_setSize(Panel panel, f32 width, f32 height)
{
    if (!panel.pointer || Panel_lockSizeField(panel))
        return;

    f32 w = panelClampVal(width, Panel_minWidthField(panel), Panel_maxWidthField(panel));
    f32 h = panelClampVal(height, Panel_minHeightField(panel), Panel_maxHeightField(panel));
    f32 ownUis = Panel_inheritedUiScaleField(panel);
    Panel_setSizeFields(panel, w, h);
    Panel_setLayoutSizeFields(panel, 0.0f, 0.0f, false);
    Panel_setCurrentSizeFields(panel, w * ownUis, h * ownUis);
    if (w > 0.0f && h > 0.0f)
        Panel_setAspectRatioField(panel, w / h);
}

fn Panel_setWidth(Panel panel, f32 width)
{
    if (!panel.pointer || Panel_lockSizeField(panel))
        return;

    f32 w = panelClampVal(width, Panel_minWidthField(panel), Panel_maxWidthField(panel));
    f32 h = Panel_heightField(panel);
    if (Panel_lockAspectRatioField(panel) && Panel_aspectRatioField(panel) > 0.0f)
        h = panelClampVal(w / Panel_aspectRatioField(panel), Panel_minHeightField(panel), Panel_maxHeightField(panel));

    f32 ownUis = Panel_inheritedUiScaleField(panel);
    Panel_setSizeFields(panel, w, h);
    Panel_setLayoutSizeFields(panel, 0.0f, 0.0f, false);
    Panel_setCurrentSizeFields(panel, w * ownUis, h * ownUis);
}

fn Panel_setHeight(Panel panel, f32 height)
{
    if (!panel.pointer || Panel_lockSizeField(panel))
        return;

    f32 h = panelClampVal(height, Panel_minHeightField(panel), Panel_maxHeightField(panel));
    f32 w = Panel_widthField(panel);
    if (Panel_lockAspectRatioField(panel) && Panel_aspectRatioField(panel) > 0.0f)
        w = panelClampVal(h * Panel_aspectRatioField(panel), Panel_minWidthField(panel), Panel_maxWidthField(panel));

    f32 ownUis = Panel_inheritedUiScaleField(panel);
    Panel_setSizeFields(panel, w, h);
    Panel_setLayoutSizeFields(panel, 0.0f, 0.0f, false);
    Panel_setCurrentSizeFields(panel, w * ownUis, h * ownUis);
}

fn Panel_setMinSize(Panel panel, f32 minWidth, f32 minHeight) {
    if (!panel.pointer)
        return;
    Panel_setMinSizeFields(panel, minWidth, minHeight);
    Panel_setSize(panel, Panel_widthField(panel), Panel_heightField(panel));
}
fn Panel_setMaxSize(Panel panel, f32 maxWidth, f32 maxHeight) {
    if (!panel.pointer)
        return;
    Panel_setMaxSizeFields(panel, maxWidth, maxHeight);
    Panel_setSize(panel, Panel_widthField(panel), Panel_heightField(panel));
}
fn Panel_setMinWidth(Panel panel, f32 minWidth)
{
    Panel_setMinSize(panel, minWidth, Panel_minHeightField(panel));
}
fn Panel_setMaxWidth(Panel panel, f32 maxWidth)
{
    Panel_setMaxSize(panel, maxWidth, Panel_maxHeightField(panel));
}
fn Panel_setMinHeight(Panel panel, f32 minHeight)
{
    Panel_setMinSize(panel, Panel_minWidthField(panel), minHeight);
}
fn Panel_setMaxHeight(Panel panel, f32 maxHeight)
{
    Panel_setMaxSize(panel, Panel_maxWidthField(panel), maxHeight);
}

fn Panel_setLocation(Panel panel, f32 x, f32 y)
{
    panelApplyClampedLocation(panel, x, y);
}
fn Panel_setLocationX(Panel panel, f32 x)
{
    panelApplyClampedLocation(panel, x, Panel_locationYField(panel));
}
fn Panel_setLocationY(Panel panel, f32 y)
{
    panelApplyClampedLocation(panel, Panel_locationXField(panel), y);
}
fn Panel_moveBy(Panel panel, f32 dx, f32 dy) {
    if (!panel.pointer)
        return;
    panelApplyClampedLocation(panel, Panel_locationXField(panel) + dx, Panel_locationYField(panel) + dy);
}
fn Panel_setMinLocation(Panel panel, f32 minX, f32 minY) {
    if (!panel.pointer)
        return;
    Panel_setMinLocFields(panel, minX, minY, true);
    panelApplyClampedLocation(panel, Panel_locationXField(panel), Panel_locationYField(panel));
}
fn Panel_setMaxLocation(Panel panel, f32 maxX, f32 maxY) {
    if (!panel.pointer)
        return;
    Panel_setMaxLocFields(panel, maxX, maxY, true);
    panelApplyClampedLocation(panel, Panel_locationXField(panel), Panel_locationYField(panel));
}
fn Panel_clearLocationBounds(Panel panel) {
    if (!panel.pointer)
        return;
    Panel_setMinLocFields(panel, 0.0f, 0.0f, false);
    Panel_setMaxLocFields(panel, 0.0f, 0.0f, false);
}

fn Panel_setOrigin(Panel panel, PanelOrigin origin)
{
    Panel_setOriginField(panel, origin);
}
fn Panel_setAnchor(Panel panel, PanelAnchor anchor)
{
    Panel_setAnchorField(panel, anchor);
}
fn Panel_setPivot(Panel panel, PanelAnchor pivot)
{
    Panel_setPivotField(panel, pivot);
}
fn Panel_setStickiness(Panel panel, bool left, bool right, bool up, bool down) {
    u32 mask = STICKY_NONE;
    if (left)
        mask |= STICKY_LEFT;
    if (right)
        mask |= STICKY_RIGHT;
    if (up)
        mask |= STICKY_TOP;
    if (down)
        mask |= STICKY_BOTTOM;
    Panel_setStickyField(panel, mask);
}
fn Panel_setSticky(Panel panel, u32 stickyEdges)
{
    Panel_setStickyField(panel, stickyEdges);
}

fn (Panel_setScale)(Panel panel, f32 scaleX, f32 scaleY) {
    if (!panel.pointer || Panel_lockScaleField(panel))
        return;
    f32 sx = isfinite(scaleX) ? panelClampSigned(scaleX, -16.0f, 16.0f) : 1.0f;
    f32 sy = isfinite(scaleY) ? panelClampSigned(scaleY, -16.0f, 16.0f) : 1.0f;
    if (Panel_minScaleXField(panel) > 0.0f || Panel_maxScaleXField(panel) > 0.0f)
        sx = panelClampVal(sx, Panel_minScaleXField(panel), Panel_maxScaleXField(panel));
    if (Panel_minScaleYField(panel) > 0.0f || Panel_maxScaleYField(panel) > 0.0f)
        sy = panelClampVal(sy, Panel_minScaleYField(panel), Panel_maxScaleYField(panel));
    Panel_setScaleFields(panel, sx, sy);
}
fn (Panel_setScaleX)(Panel panel, f32 scaleX) {
    if (!panel.pointer)
        return;
    (Panel_setScale)(panel, scaleX, Panel_scaleYField(panel));
}
fn (Panel_setScaleY)(Panel panel, f32 scaleY) {
    if (!panel.pointer)
        return;
    (Panel_setScale)(panel, Panel_scaleXField(panel), scaleY);
}
fn Panel_setMinScale(Panel panel, f32 minScaleX, f32 minScaleY) {
    if (!panel.pointer)
        return;
    Panel_setMinScaleFields(panel, minScaleX, minScaleY);
    (Panel_setScale)(panel, Panel_scaleXField(panel), Panel_scaleYField(panel));
}
fn Panel_setMaxScale(Panel panel, f32 maxScaleX, f32 maxScaleY) {
    if (!panel.pointer)
        return;
    Panel_setMaxScaleFields(panel, maxScaleX, maxScaleY);
    (Panel_setScale)(panel, Panel_scaleXField(panel), Panel_scaleYField(panel));
}
fn (Panel_setUiScale)(Panel panel, f32 uiScale)
{
    if (!panel.pointer || Panel_lockScaleField(panel))
        return;

    f32 lo = Panel_minUiScaleField(panel);
    if (lo < 0.05f)
        lo = 0.05f;

    f32 hi = Panel_maxUiScaleField(panel);
    if (hi <= 0.0f || hi > 16.0f)
        hi = 16.0f;

    f32 s = isfinite(uiScale) ? panelClampVal(uiScale, lo, hi) : 1.0f;
    Panel_setUiScaleField(panel, s);
    f32 eff = panelClampVal(Panel_inheritedUiScaleField(panel) * s, 0.05f, 16.0f);
    Panel_setResolvedUiScaleField(panel, eff);
}
fn Panel_setMinUiScale(Panel panel, f32 minUiScale) {
    if (!panel.pointer)
        return;
    Panel_setMinUiScaleField(panel, minUiScale);
    (Panel_setUiScale)(panel, Panel_uiScaleField(panel));
}
fn Panel_setMaxUiScale(Panel panel, f32 maxUiScale) {
    if (!panel.pointer)
        return;
    Panel_setMaxUiScaleField(panel, maxUiScale);
    (Panel_setUiScale)(panel, Panel_uiScaleField(panel));
}
fn (Panel_setRotation_2)(Panel panel, f32 zDegrees) {
    if (!panel.pointer || Panel_lockRotationField(panel))
        return;
    f32 d = panelClampSigned(zDegrees, Panel_minRotationField(panel), Panel_maxRotationField(panel));
    Panel_setRotationField(panel, d);
}
fn (Panel_setRotation)(Panel panel, f32 degrees) {
    (Panel_setRotation_2)(panel, degrees);
}
fn (Panel_setRotation_4)(Panel panel, f32 xDegrees, f32 yDegrees, f32 zDegrees) {
    if (!panel.pointer || Panel_lockRotationField(panel))
        return;
    f32 lo = Panel_minRotationField(panel);
    f32 hi = Panel_maxRotationField(panel);
    Panel_setRotationXField(panel, panelClampSigned(xDegrees, lo, hi));
    Panel_setRotationYField(panel, panelClampSigned(yDegrees, lo, hi));
    Panel_setRotationField(panel, panelClampSigned(zDegrees, lo, hi));
}
fn (Panel_setRotationX)(Panel panel, f32 degrees) {
    if (!panel.pointer || Panel_lockRotationField(panel))
        return;
    f32 d = panelClampSigned(degrees, Panel_minRotationField(panel), Panel_maxRotationField(panel));
    Panel_setRotationXField(panel, d);
}
fn (Panel_setRotationY)(Panel panel, f32 degrees) {
    if (!panel.pointer || Panel_lockRotationField(panel))
        return;
    f32 d = panelClampSigned(degrees, Panel_minRotationField(panel), Panel_maxRotationField(panel));
    Panel_setRotationYField(panel, d);
}
fn (Panel_setRotationZ)(Panel panel, f32 degrees) {
    (Panel_setRotation_2)(panel, degrees);
}
fn (Panel_setPerspective)(Panel panel, f32 distance) {
    if (!panel.pointer)
        return;
    Panel_setPerspectiveField(panel, distance);
}
fn Panel_setMinRotation(Panel panel, f32 minDegrees) {
    if (!panel.pointer)
        return;
    Panel_setMinRotationField(panel, minDegrees);
    (Panel_setRotation_2)(panel, Panel_rotationField(panel));
}
fn Panel_setMaxRotation(Panel panel, f32 maxDegrees) {
    if (!panel.pointer)
        return;
    Panel_setMaxRotationField(panel, maxDegrees);
    (Panel_setRotation_2)(panel, Panel_rotationField(panel));
}
fn Panel_setMargin(Panel panel, PanelInsets margin)
{
    Panel_setMarginField(panel, margin);
}
fn Panel_setMarginEdges(Panel panel, f32 top, f32 right, f32 bottom, f32 left)
{
    Panel_setMarginField(panel, PanelInsets_4(top, right, bottom, left));
}
fn Panel_setPadding(Panel panel, PanelInsets padding)
{
    Panel_setPaddingField(panel, padding);
}
fn Panel_setPaddingEdges(Panel panel, f32 top, f32 right, f32 bottom, f32 left)
{
    Panel_setPaddingField(panel, PanelInsets_4(top, right, bottom, left));
}

/**
 * Assigns panel's public stacking layer in [LAYER_BOTTOM4, LAYER_TOP4].
 * Rejects out-of-range values (including internal LAYER_TOP_MAXIMUM) with a
 * loud stderr diagnostic and leaves panel's layer unchanged.
 * @param panel target Panel  @param layer desired public PanelLayer
 */
fn Panel_setLayer(Panel panel, PanelLayer layer)
{
    if (!panel.pointer)
        return;

    i32 raw = (i32) layer;
    if (raw < (i32) LAYER_BOTTOM4 || raw > (i32) LAYER_TOP4) {
        fprint(stderr, "[darling] Element_setLayer: REJECTED layer ", raw,
               " -- you cannot place an element here, place it in a different layer instead\n");
        return;
    }

    Panel_setLayerField(panel, layer);
}

/**
 * Internal-only privileged helper promoting an overlay Panel to
 * LAYER_TOP_MAXIMUM strictly above public LAYER_TOP4.
 * @param panel target overlay Panel
 */
fn Panel_setTopMaximumLayer(Panel panel)
{
    if (!panel.pointer)
        return;

    Panel_setLayerField(panel, (PanelLayer) LAYER_TOP_MAXIMUM);
}

/**
 * Returns true when panel currently occupies the internal LAYER_TOP_MAXIMUM
 * stacking layer.
 * @param panel target Panel  @return true if panel is on LAYER_TOP_MAXIMUM
 */
bool Panel_isTopMaximumLayer(Panel panel)
{
    if (!panel.pointer)
        return false;

    return (i32) Panel_layerField(panel) == (i32) LAYER_TOP_MAXIMUM;
}

/**
 * Sets panel's stacking Z index using collision push-down: if any sibling in
 * the same parent and same layer already holds zIndex, every sibling in that
 * layer with z <= zIndex decrements by 1 (clamped at INT32_MIN) while
 * siblings with z > zIndex stay untouched, then panel takes zIndex.
 * @param panel  target Panel  @param zIndex desired signed stacking index
 */
fn Panel_setZ(Panel panel, i32 zIndex)
{
    if (!panel.pointer)
        return;

    PanelLayer myLayer = Panel_layerField(panel);
    Panel parent = Panel_parentField(panel);
    if (parent.pointer) {
        i32 n = Panel_childCount(parent);
        bool collision = false;
        for (i32 i = 0; i < n; i++) {
            Panel sib = Panel_child(parent, i);
            if (sib.pointer && sib.pointer != panel.pointer &&
                Panel_layerField(sib) == myLayer &&
                Panel_zIndexField(sib) == zIndex) {
                collision = true;
                break;
            }
        }
        if (collision) {
            for (i32 i = 0; i < n; i++) {
                Panel sib = Panel_child(parent, i);
                if (sib.pointer && sib.pointer != panel.pointer && Panel_layerField(sib) == myLayer) {
                    i32 sibZ = Panel_zIndexField(sib);
                    if (sibZ <= zIndex) {
                        i32 nextZ = sibZ > INT32_MIN ? (sibZ - 1) : INT32_MIN;
                        Panel_setZIndexField(sib, nextZ);
                    }
                }
            }
        }
    }
    Panel_setZIndexField(panel, zIndex);
}

fn Panel_setZIndex(Panel panel, i32 zIndex)
{
    Panel_setZ(panel, zIndex);
}
fn Panel_setFillParent(Panel panel, bool fill)
{
    Panel_setFillParentField(panel, fill);
}
fn Panel_setOverridePlacement(Panel panel, bool overridePlacement)
{
    Panel_setOverridePlacementField(panel, overridePlacement);
}
fn Panel_setOnLayout(Panel panel, PanelLayoutFn cb, any userdata)
{
    Panel_setOnLayoutFields(panel, cb, userdata);
}
fn Panel_setTag(Panel panel, string tag)
{
    Panel_setTagField(panel, tag);
}

fn Panel_setRadius(Panel panel, f32 radius) {
    if (!panel.pointer)
        return;
    f32 r = panelClampVal(radius, Panel_minRadiusField(panel), Panel_maxRadiusField(panel));
    Panel_setRadiusField(panel, r);
}
fn Panel_setCornerRadius(Panel panel, CornerRadius radius) {
    if (!panel.pointer)
        return;
    f32 lo = Panel_minRadiusField(panel);
    f32 hi = Panel_maxRadiusField(panel);
    CornerRadius c = CornerRadius_4(
        panelClampVal(radius.topLeft, lo, hi),
        panelClampVal(radius.topRight, lo, hi),
        panelClampVal(radius.bottomRight, lo, hi),
        panelClampVal(radius.bottomLeft, lo, hi));
    Panel_setCornerRadiusField(panel, c);
}
fn Panel_setCornerRadii(Panel panel, f32 tl, f32 tr, f32 br, f32 bl)
{
    Panel_setCornerRadius(panel, CornerRadius_4(tl, tr, br, bl));
}
fn Panel_setMinRadius(Panel panel, f32 minRadius) {
    if (!panel.pointer)
        return;
    Panel_setMinRadiusField(panel, minRadius);
    Panel_setCornerRadius(panel, Panel_radiusField(panel));
}
fn Panel_setMaxRadius(Panel panel, f32 maxRadius) {
    if (!panel.pointer)
        return;
    Panel_setMaxRadiusField(panel, maxRadius);
    Panel_setCornerRadius(panel, Panel_radiusField(panel));
}

fn Panel_setBackgroundColor(Panel panel, u8 r, u8 g, u8 b, u8 a)
{
    Panel_setBackgroundField(panel, ColorRGBA_pack(r, g, b, a));
}
fn Panel_setBackground(Panel panel, u32 rgba)
{
    Panel_setBackgroundField(panel, rgba);
}
fn (Panel_setBackgroundGradient)(Panel panel, Gradient grad)
{
    if (!panel.pointer)
        return;

    Panel_setBgGradientField(panel, grad, grad.kind != GRADIENT_NONE && grad.stopCount > 0u);
}
fn (Panel_clearBackgroundGradient)(Panel panel)
{
    if (!panel.pointer)
        return;

    Gradient empty;
    memset(&empty, 0, sizeof(Gradient));
    Panel_setBgGradientField(panel, empty, false);
}
fn Panel_setForegroundColor(Panel panel, u8 r, u8 g, u8 b, u8 a)
{
    Panel_setForegroundField(panel, ColorRGBA_pack(r, g, b, a));
}
fn Panel_setBorderColor(Panel panel, u8 r, u8 g, u8 b, u8 a)
{
    Panel_setBorderColorField(panel, ColorRGBA_pack(r, g, b, a));
}
fn Panel_setBorderWidth(Panel panel, f32 width) {
    if (!panel.pointer)
        return;
    f32 w = panelClampVal(width, Panel_minBorderWidthField(panel), Panel_maxBorderWidthField(panel));
    Panel_setBorderWidthField(panel, w);
    Panel_setBorderWidthsField(panel, PanelInsets_1(w));
}
fn Panel_setBorderWidths(Panel panel, f32 top, f32 right, f32 bottom, f32 left) {
    if (!panel.pointer)
        return;
    f32 lo = Panel_minBorderWidthField(panel);
    f32 hi = Panel_maxBorderWidthField(panel);
    f32 t = panelClampVal(top, lo, hi);
    f32 r = panelClampVal(right, lo, hi);
    f32 b = panelClampVal(bottom, lo, hi);
    f32 l = panelClampVal(left, lo, hi);
    Panel_setBorderWidthsField(panel, PanelInsets_4(t, r, b, l));
    f32 maxW = t > r ? t : r;
    if (b > maxW)
        maxW = b;
    if (l > maxW)
        maxW = l;
    Panel_setBorderWidthField(panel, maxW);
}
fn Panel_setMinBorderWidth(Panel panel, f32 minW) {
    if (!panel.pointer)
        return;
    Panel_setMinBorderWidthField(panel, minW);
    Panel_setBorderWidth(panel, Panel_borderWidthField(panel));
}
fn Panel_setMaxBorderWidth(Panel panel, f32 maxW) {
    if (!panel.pointer)
        return;
    Panel_setMaxBorderWidthField(panel, maxW);
    Panel_setBorderWidth(panel, Panel_borderWidthField(panel));
}
fn Panel_setBorder(Panel panel, u32 rgba, f32 width) {
    if (!panel.pointer)
        return;
    Panel_setBorderColorField(panel, rgba);
    Panel_setBorderWidth(panel, width);
}
fn Panel_setShadow(Panel panel, f32 offsetX, f32 offsetY, f32 blur, u32 rgba) {
    Panel_setShadowFields(panel, offsetX, offsetY, blur, rgba);
}
fn Panel_setShadowColor(Panel panel, u8 r, u8 g, u8 b, u8 a) {
    Panel_setShadowColorField(panel, ColorRGBA_pack(r, g, b, a));
}
fn Panel_clearShadow(Panel panel) {
    Panel_setShadowFields(panel, 0.0f, 0.0f, 0.0f, 0u);
}
fn Panel_setBadge(Panel panel, f32 offsetX, f32 offsetY, f32 radius, u32 fillRGBA, u32 borderRGBA) {
    Panel_setBadgeFields(panel, offsetX, offsetY, radius, fillRGBA, borderRGBA);
}
fn Panel_setOpacity(Panel panel, f32 opacity) {
    if (!panel.pointer)
        return;
    f32 clamped = panelClampSigned(opacity, Panel_minOpacityField(panel), Panel_maxOpacityField(panel));
    Panel_setOpacityField(panel, clamped);
}
fn Panel_setMinOpacity(Panel panel, f32 minOpacity) {
    if (!panel.pointer)
        return;
    Panel_setMinOpacityField(panel, minOpacity);
    Panel_setOpacity(panel, Panel_opacityField(panel));
}
fn Panel_setMaxOpacity(Panel panel, f32 maxOpacity) {
    if (!panel.pointer)
        return;
    Panel_setMaxOpacityField(panel, maxOpacity);
    Panel_setOpacity(panel, Panel_opacityField(panel));
}
fn Panel_setBlendMode(Panel panel, PanelBlendMode mode)
{
    Panel_setBlendModeField(panel, mode);
}
fn Panel_setElementFilter(Panel panel, ElementFilter filter)
{
    Panel_setElementFilterField(panel, filter);
}
fn Panel_setBackdropFilter(Panel panel, ElementFilter filter)
{
    Panel_setBackdropFilterField(panel, filter);
}
fn Panel_setChildFilter(Panel panel, ElementFilter filter)
{
    Panel_setChildFilterField(panel, filter);
}
fn Panel_clearFilters(Panel panel) {
    Panel_setElementFilterField(panel, ElementFilter_zero());
    Panel_setBackdropFilterField(panel, ElementFilter_zero());
    Panel_setChildFilterField(panel, ElementFilter_zero());
}
fn Panel_setVisibility(Panel panel, PanelVisibility visibility) {
    if (!panel.pointer)
        return;
    Panel_setVisibilityField(panel, visibility);
    Panel_setVisibleField(panel, visibility == PANEL_VISIBLE);
}
fn Panel_setVisible(Panel panel, bool visible) {
    if (!panel.pointer)
        return;
    Panel_setVisibleField(panel, visible);
    Panel_setVisibilityField(panel, visible ? PANEL_VISIBLE : PANEL_HIDDEN);
}
fn Panel_setClipChildren(Panel panel, bool left, bool right, bool up, bool down)
{
    Panel_setClipEdgesFields(panel, left, right, up, down);
}
fn Panel_setClipsChildren(Panel panel, bool clips)
{
    Panel_setClipEdgesFields(panel, clips, clips, clips, clips);
}
fn Panel_setPointerEvents(Panel panel, PanelPointerEvents mode)
{
    Panel_setPointerEventsField(panel, mode);
}
fn Panel_setCursor(Panel panel, i32 cursorType)
{
    Panel_setCursorField(panel, cursorType);
}
fn Panel_setEnabled(Panel panel, bool enabled)
{
    Panel_setEnabledField(panel, enabled);
}
fn Panel_setFocusable(Panel panel, bool focusable)
{
    Panel_setFocusableField(panel, focusable);
}
fn Panel_setFocused(Panel panel, bool focused)
{
    Panel_setFocusedField(panel, focused);
}
fn Panel_setFocusRingVisible(Panel panel, bool visible)
{
    Panel_setHideFocusRingField(panel, !visible);
}
fn Panel_setResizable(Panel panel, bool resizable)
{
    Panel_setResizableField(panel, resizable);
}
fn Panel_setResizeAs(Panel panel, ElementResizeMode mode)
{
    if (mode != ELEMENT_RESIZE_SIZE && mode != ELEMENT_RESIZE_SCALE)
        return;

    Panel_setResizeAsField(panel, mode);
}
fn Panel_setHitSlop(Panel panel, f32 top, f32 right, f32 bottom, f32 left)
{
    Panel_setHitSlopField(panel, PanelInsets_4(top, right, bottom, left));
}
fn Panel_setLocked(Panel panel, bool locked)
{
    Panel_setLockedField(panel, locked);
}
fn Panel_setLockLocation(Panel panel, bool locked)
{
    Panel_setLockLocationField(panel, locked);
}
fn Panel_setLockSize(Panel panel, bool locked)
{
    Panel_setLockSizeField(panel, locked);
}
fn Panel_setLockRotation(Panel panel, bool locked)
{
    Panel_setLockRotationField(panel, locked);
}
fn Panel_setLockScale(Panel panel, bool locked)
{
    Panel_setLockScaleField(panel, locked);
}
fn Panel_setLockAspectRatio(Panel panel, bool locked) {
    if (!panel.pointer)
        return;
    if (locked && Panel_widthField(panel) > 0.0f && Panel_heightField(panel) > 0.0f)
        Panel_setAspectRatioField(panel, Panel_widthField(panel) / Panel_heightField(panel));
    Panel_setLockAspectRatioField(panel, locked);
}

bool Panel_addImage(Panel panel, GraphicsImage image, i32 offsetX, i32 offsetY)
{
    u32 idx = Panel_imageCountField(panel);
    if (!panel.pointer || !GraphicsImage_isValid(&image) || idx >= PANEL_MAX_IMAGES)
        return false;

    PanelImageSlot slot;
    memset(&slot, 0, sizeof(PanelImageSlot));
    slot.image = image;
    slot.offsetX = offsetX;
    slot.offsetY = offsetY;
    slot.width = 0.0f;
    slot.height = 0.0f;
    slot.opacity = 1.0f;
    slot.fit = IMAGE_FIT_NATIVE;
    slot.clipRadius = false;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

bool Panel_addImageFitted(Panel panel, GraphicsImage image, f32 x, f32 y,
                          f32 width, f32 height, ImageFitMode fit,
                          f32 opacity, bool clipRadius)
{
    u32 idx = Panel_imageCountField(panel);
    if (!panel.pointer || !GraphicsImage_isValid(&image) || idx >= PANEL_MAX_IMAGES)
        return false;

    PanelImageSlot slot;
    memset(&slot, 0, sizeof(PanelImageSlot));
    slot.image = image;
    slot.imageRef = nullptr;
    slot.offsetX = (i32) x;
    slot.offsetY = (i32) y;
    slot.width = width > 0.0f ? width : 0.0f;
    slot.height = height > 0.0f ? height : 0.0f;
    slot.opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
    slot.fit = fit;
    slot.clipRadius = clipRadius;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

bool Panel_addImageRef(Panel panel, const Image *image, i32 offsetX, i32 offsetY)
{
    u32 idx = Panel_imageCountField(panel);
    if (!panel.pointer || !image || !Image_isValid(image) || idx >= PANEL_MAX_IMAGES)
        return false;

    PanelImageSlot slot;
    memset(&slot, 0, sizeof(PanelImageSlot));
    slot.imageRef = image;
    slot.offsetX = offsetX;
    slot.offsetY = offsetY;
    slot.width = 0.0f;
    slot.height = 0.0f;
    slot.opacity = 1.0f;
    slot.fit = IMAGE_FIT_NATIVE;
    slot.clipRadius = false;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

bool Panel_addImageRefFitted(Panel panel, const Image *image, f32 x, f32 y,
                             f32 width, f32 height, ImageFitMode fit,
                             f32 opacity, bool clipRadius)
{
    u32 idx = Panel_imageCountField(panel);
    if (!panel.pointer || !image || !Image_isValid(image) || idx >= PANEL_MAX_IMAGES)
        return false;

    PanelImageSlot slot;
    memset(&slot, 0, sizeof(PanelImageSlot));
    slot.imageRef = image;
    slot.offsetX = (i32) x;
    slot.offsetY = (i32) y;
    slot.width = width > 0.0f ? width : 0.0f;
    slot.height = height > 0.0f ? height : 0.0f;
    slot.opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
    slot.fit = fit;
    slot.clipRadius = clipRadius;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

bool Panel_addAnimatedImage(Panel panel, AnimatedImage anim, f32 x, f32 y,
                            f32 width, f32 height, ImageFitMode fit,
                            f32 opacity, bool clipRadius)
{
    u32 idx = Panel_imageCountField(panel);
    if (!panel.pointer || !anim.pointer || AnimatedImage_frameCount(anim) == 0u || idx >= PANEL_MAX_IMAGES)
        return false;

    PanelImageSlot slot;
    memset(&slot, 0, sizeof(PanelImageSlot));
    slot.image = AnimatedImage_frame(anim, 0u);
    slot.anim = anim;
    slot.animFrame = 0u;
    slot.animElapsedMs = 0.0f;
    slot.offsetX = (i32) x;
    slot.offsetY = (i32) y;
    slot.width = width > 0.0f ? width : 0.0f;
    slot.height = height > 0.0f ? height : 0.0f;
    slot.opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
    slot.fit = fit;
    slot.clipRadius = clipRadius;
    Panel_setImageAtField(panel, idx, slot);
    Panel_setImageCountField(panel, idx + 1u);
    return true;
}

bool Panel_subtreeNeedsOffscreen(Panel panel)
{
    if (!panel.pointer || !Panel_isVisible(panel))
        return false;

    if (Panel_blendModeField(panel) != BLEND_NORMAL ||
        Panel_elementFilterField(panel).pointer != nullptr ||
        Panel_backdropFilterField(panel).pointer != nullptr ||
        Panel_childFilterField(panel).pointer != nullptr) {
        return true;
    }

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        if (Panel_subtreeNeedsOffscreen(Panel_child(panel, i)))
            return true;
    }

    return false;
}

fn Panel_clearImages(Panel panel)
{
    Panel_setImageCountField(panel, 0u);
}

bool Panel_addLabel(Panel panel, Label label) {
    u32 idx = Panel_labelCountField(panel);
    if (!panel.pointer || !label.pointer || idx >= PANEL_MAX_LABELS)
        return false;
    Panel_setLabelAtField(panel, idx, label);
    Panel_setLabelCountField(panel, idx + 1u);
    return true;
}

u32 Panel_labelCount(Panel panel)
{
    return Panel_labelCountField(panel);
}

Label Panel_label(Panel panel, u32 index)
{
    return Panel_labelAt(panel, index);
}

fn Panel_setHoverStyle(Panel panel, u32 borderRGBA, f32 borderWidth, f32 liftY) {
    Panel_setHoverStyleFields(panel, borderRGBA, borderWidth, liftY);
}
fn Panel_setPressLift(Panel panel, f32 liftY)
{
    Panel_setPressLiftField(panel, liftY);
}
fn Panel_setDraggable(Panel panel, bool draggable)
{
    Panel_setDraggableField(panel, draggable);
}
fn Panel_setHovered(Panel panel, bool hovered)
{
    Panel_setHoveredField(panel, hovered);
}
fn Panel_setPressed(Panel panel, bool pressed)
{
    Panel_setPressedField(panel, pressed);
}
fn Panel_setMouseEvent(Panel panel, MouseAdapter adapter)
{
    MouseEvent_bindAdapter(panel, adapter);
}
fn Panel_onHover(Panel panel, PanelHoverFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evAdapters[slot].onHovered = cb;
    if (userdata)
        s_evAdapters[slot].userdata = userdata;
}
fn Panel_onPress(Panel panel, PanelPointerFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evAdapters[slot].onPressed = cb;
    if (userdata)
        s_evAdapters[slot].userdata = userdata;
}
fn Panel_onRelease(Panel panel, PanelPointerFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evAdapters[slot].onReleased = cb;
    if (userdata)
        s_evAdapters[slot].userdata = userdata;
}
fn Panel_onDrag(Panel panel, PanelDragFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evAdapters[slot].onDragged = cb;
    if (userdata)
        s_evAdapters[slot].userdata = userdata;
}
fn Panel_onScroll(Panel panel, PanelScrollFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evAdapters[slot].onScrolled = cb;
    if (userdata)
        s_evAdapters[slot].userdata = userdata;
}
fn Panel_onTick(Panel panel, PanelTickFn cb, any userdata)
{
    Panel_setOnTickFields(panel, cb, userdata);
}
fn Panel_onTextDrag(Panel panel, PanelTextDragFn cb, any userdata) {
    i32 slot = mouseEventEnsureSlot(panel);
    if (slot < 0)
        return;
    s_evTextDragFns[slot] = cb;
    s_evTextDragUds[slot] = userdata;
}
fn Panel_setOnKey(Panel panel, PanelKeyFn cb, any userdata)
{
    Panel_setOnKeyFields(panel, cb, userdata);
}
fn Panel_setOnChar(Panel panel, PanelCharFn cb, any userdata)
{
    Panel_setOnCharFields(panel, cb, userdata);
}
fn Panel_setOnFocus(Panel panel, PanelFocusFn cb, any userdata)
{
    Panel_setOnFocusFields(panel, cb, userdata);
}
fn Panel_setOnCleanup(Panel panel, PanelCleanupFn cb, any userdata)
{
    Panel_setOnCleanupFields(panel, cb, userdata);
}
fn Panel_setOnContextMenu(Panel panel, PanelContextMenuFn cb, any userdata)
{
    Panel_setOnContextMenuFields(panel, cb, userdata);
}
bool Panel_dispatchKey(Panel panel, i32 keyCode, u32 modifiers, bool isRepeat)
{
    if (!panel.pointer || !Panel_enabledField(panel))
        return false;

    PanelKeyFn cb = Panel_onKeyFn(panel);
    if (!cb)
        return false;

    return cb(panel, keyCode, modifiers, isRepeat, Panel_onKeyData(panel));
}
bool Panel_dispatchChar(Panel panel, u32 codepoint)
{
    if (!panel.pointer || !Panel_enabledField(panel))
        return false;

    PanelCharFn cb = Panel_onCharFn(panel);
    if (!cb)
        return false;

    return cb(panel, codepoint, Panel_onCharData(panel));
}
fn Panel_dispatchFocus(Panel panel, bool focused)
{
    if (!panel.pointer)
        return;

    PanelFocusFn cb = Panel_onFocusFn(panel);
    if (cb)
        cb(panel, focused, Panel_onFocusData(panel));
}
bool Panel_dispatchContextMenu(Panel panel, f32 x, f32 y)
{
    if (!panel.pointer || !Panel_enabledField(panel))
        return false;

    PanelContextMenuFn cb = Panel_onContextMenuFn(panel);
    if (!cb)
        return false;

    cb(panel, x, y, Panel_onContextMenuData(panel));
    return true;
}

f32 Panel_width(Panel panel)
{
    return Panel_currentWidthField(panel);
}
f32 Panel_height(Panel panel)
{
    return Panel_currentHeightField(panel);
}
f32 Panel_initialWidth(Panel panel)
{
    return Panel_widthField(panel);
}
f32 Panel_initialHeight(Panel panel)
{
    return Panel_heightField(panel);
}
f32 Panel_minWidth(Panel panel)
{
    return Panel_minWidthField(panel);
}
f32 Panel_minHeight(Panel panel)
{
    return Panel_minHeightField(panel);
}
f32 Panel_maxWidth(Panel panel)
{
    return Panel_maxWidthField(panel);
}
f32 Panel_maxHeight(Panel panel)
{
    return Panel_maxHeightField(panel);
}
f32 Panel_locationX(Panel panel)
{
    return Panel_currentLocationXField(panel);
}
f32 Panel_locationY(Panel panel)
{
    return Panel_currentLocationYField(panel);
}
f32 Panel_initialLocationX(Panel panel)
{
    return Panel_locationXField(panel);
}
f32 Panel_initialLocationY(Panel panel)
{
    return Panel_locationYField(panel);
}
f32 Panel_minLocationX(Panel panel)
{
    return Panel_minLocXField(panel);
}
f32 Panel_minLocationY(Panel panel)
{
    return Panel_minLocYField(panel);
}
f32 Panel_maxLocationX(Panel panel)
{
    return Panel_maxLocXField(panel);
}
f32 Panel_maxLocationY(Panel panel)
{
    return Panel_maxLocYField(panel);
}
f32 Panel_scaleX(Panel panel)
{
    return Panel_scaleXField(panel);
}
f32 Panel_scaleY(Panel panel)
{
    return Panel_scaleYField(panel);
}
f32 Panel_rotationX(Panel panel)
{
    return Panel_rotationXField(panel);
}
f32 Panel_rotationY(Panel panel)
{
    return Panel_rotationYField(panel);
}
f32 Panel_rotationZ(Panel panel)
{
    return Panel_rotationField(panel);
}
f32 Panel_perspective(Panel panel)
{
    return Panel_perspectiveField(panel);
}
f32 Panel_minScaleX(Panel panel)
{
    return Panel_minScaleXField(panel);
}
f32 Panel_minScaleY(Panel panel)
{
    return Panel_minScaleYField(panel);
}
f32 Panel_maxScaleX(Panel panel)
{
    return Panel_maxScaleXField(panel);
}
f32 Panel_maxScaleY(Panel panel)
{
    return Panel_maxScaleYField(panel);
}
f32 Panel_uiScale(Panel panel)
{
    return Panel_uiScaleField(panel);
}
f32 Panel_minUiScale(Panel panel)
{
    return Panel_minUiScaleField(panel);
}
f32 Panel_maxUiScale(Panel panel)
{
    return Panel_maxUiScaleField(panel);
}
f32 Panel_rotation(Panel panel)
{
    return Panel_rotationField(panel);
}
f32 Panel_minRotation(Panel panel)
{
    return Panel_minRotationField(panel);
}
f32 Panel_maxRotation(Panel panel)
{
    return Panel_maxRotationField(panel);
}
f32 Panel_radius(Panel panel)
{
    return Panel_radiusField(panel).topLeft;
}
CornerRadius Panel_cornerRadius(Panel panel)
{
    return Panel_radiusField(panel);
}
f32 Panel_minRadius(Panel panel)
{
    return Panel_minRadiusField(panel);
}
f32 Panel_maxRadius(Panel panel)
{
    return Panel_maxRadiusField(panel);
}
u32 Panel_backgroundColor(Panel panel)
{
    return Panel_backgroundField(panel);
}
u32 Panel_foregroundColor(Panel panel)
{
    return Panel_foregroundField(panel);
}
u32 Panel_borderColor(Panel panel)
{
    return Panel_borderColorField(panel);
}
f32 Panel_borderWidth(Panel panel)
{
    return Panel_borderWidthField(panel);
}
PanelInsets Panel_borderWidths(Panel panel)
{
    return Panel_borderWidthsField(panel);
}
PanelInsets Panel_margin(Panel panel)
{
    return Panel_marginField(panel);
}
PanelInsets Panel_padding(Panel panel)
{
    return Panel_paddingField(panel);
}
PanelInsets Panel_hitSlop(Panel panel)
{
    return Panel_hitSlopField(panel);
}
PanelOrigin Panel_origin(Panel panel)
{
    return Panel_originField(panel);
}
PanelAnchor Panel_anchor(Panel panel)
{
    return Panel_anchorField(panel);
}
PanelAnchor Panel_pivot(Panel panel)
{
    return Panel_pivotField(panel);
}
u32 Panel_sticky(Panel panel)
{
    return Panel_stickyField(panel);
}
bool Panel_isStickyLeft(Panel panel)
{
    return (Panel_stickyField(panel) & STICKY_LEFT) != 0u;
}
bool Panel_isStickyRight(Panel panel)
{
    return (Panel_stickyField(panel) & STICKY_RIGHT) != 0u;
}
bool Panel_isStickyUp(Panel panel)
{
    return (Panel_stickyField(panel) & STICKY_TOP) != 0u;
}
bool Panel_isStickyDown(Panel panel)
{
    return (Panel_stickyField(panel) & STICKY_BOTTOM) != 0u;
}
PanelLayer Panel_layer(Panel panel)
{
    return Panel_layerField(panel);
}
i32 Panel_z(Panel panel)
{
    return Panel_zIndexField(panel);
}
i32 Panel_zIndex(Panel panel)
{
    return Panel_zIndexField(panel);
}
bool Panel_overridePlacement(Panel panel)
{
    return Panel_overridePlacementField(panel);
}
f32 Panel_opacity(Panel panel)
{
    return Panel_opacityField(panel);
}
f32 Panel_minOpacity(Panel panel)
{
    return Panel_minOpacityField(panel);
}
f32 Panel_maxOpacity(Panel panel)
{
    return Panel_maxOpacityField(panel);
}
PanelBlendMode Panel_blendMode(Panel panel)
{
    return Panel_blendModeField(panel);
}
ElementFilter Panel_elementFilter(Panel panel)
{
    return Panel_elementFilterField(panel);
}
ElementFilter Panel_backdropFilter(Panel panel)
{
    return Panel_backdropFilterField(panel);
}
ElementFilter Panel_childFilter(Panel panel)
{
    return Panel_childFilterField(panel);
}
PanelVisibility Panel_visibility(Panel panel)
{
    return Panel_visibilityField(panel);
}
PanelPointerEvents Panel_pointerEvents(Panel panel)
{
    return Panel_pointerEventsField(panel);
}
i32 Panel_cursor(Panel panel)
{
    return Panel_cursorField(panel);
}
string Panel_tag(Panel panel)
{
    return Panel_tagField(panel);
}
bool Panel_isVisible(Panel panel)
{
    return Panel_visibleField(panel) && Panel_visibilityField(panel) == PANEL_VISIBLE;
}
bool Panel_clipsChildren(Panel panel) {
    return Panel_clipLeftField(panel) || Panel_clipRightField(panel) ||
           Panel_clipUpField(panel) || Panel_clipDownField(panel);
}
bool Panel_isClipLeft(Panel panel)
{
    return Panel_clipLeftField(panel);
}
bool Panel_isClipRight(Panel panel)
{
    return Panel_clipRightField(panel);
}
bool Panel_isClipUp(Panel panel)
{
    return Panel_clipUpField(panel);
}
bool Panel_isClipDown(Panel panel)
{
    return Panel_clipDownField(panel);
}
bool Panel_isEnabled(Panel panel)
{
    return Panel_enabledField(panel);
}
bool Panel_isFocusable(Panel panel)
{
    return Panel_focusableField(panel);
}
bool Panel_isFocused(Panel panel)
{
    return Panel_focusedField(panel);
}
bool Panel_focusRingVisible(Panel panel)
{
    if (!panel.pointer)
        return false;

    return !Panel_hideFocusRingField(panel);
}
bool Panel_isResizable(Panel panel)
{
    return Panel_resizableField(panel);
}
ElementResizeMode Panel_resizeAs(Panel panel)
{
    return Panel_resizeAsField(panel);
}
bool Panel_isLocked(Panel panel)
{
    return Panel_lockedField(panel);
}
bool Panel_isLocationLocked(Panel panel)
{
    return Panel_lockLocationField(panel);
}
bool Panel_isSizeLocked(Panel panel)
{
    return Panel_lockSizeField(panel);
}
bool Panel_isRotationLocked(Panel panel)
{
    return Panel_lockRotationField(panel);
}
bool Panel_isScaleLocked(Panel panel)
{
    return Panel_lockScaleField(panel);
}
bool Panel_isAspectRatioLocked(Panel panel)
{
    return Panel_lockAspectRatioField(panel);
}
bool Panel_isHovered(Panel panel)
{
    return Panel_hoveredField(panel);
}
bool Panel_isPressed(Panel panel)
{
    return Panel_pressedField(panel);
}
bool Panel_isDraggable(Panel panel)
{
    return Panel_draggableField(panel) && !Panel_lockLocationField(panel);
}
bool Panel_fillsParent(Panel panel)
{
    return Panel_fillParentField(panel);
}
bool Panel_isOwnedByFrame(Panel panel)
{
    return Panel_ownedByFrameField(panel);
}
fn Panel_setOwnedByFrame(Panel panel, bool owned)
{
    Panel_setOwnedByFrameField(panel, owned);
}
Rect Panel_resolvedRect(Panel panel)
{
    return Panel_resolvedRectField(panel);
}

f32 Panel_inheritedUiScale(Panel panel)
{
    return Panel_inheritedUiScaleField(panel);
}

f32 Panel_effectiveUiScale(Panel panel)
{
    return Panel_resolvedUiScaleField(panel);
}

bool Panel_hasTransform(Panel panel)
{
    return Panel_hasWorldTransformField(panel);
}

bool Panel_homographyInvertible(Panel panel)
{
    return Panel_homographyInvertibleField(panel);
}

bool Panel_copyInvHomography(Panel panel, f32 outInvH[9])
{
    if (!panel.pointer || !outInvH || !Panel_homographyInvertibleField(panel))
        return false;

    Panel_copyInvHomographyField(panel, outInvH);
    return true;
}

bool Panel_projectPoint(Panel panel, f32 localX, f32 localY, f32 *outX, f32 *outY)
{
    if (!panel.pointer || !outX || !outY)
        return false;

    Rect r = Panel_resolvedRectField(panel);
    f32 lx = r.x + localX;
    f32 ly = r.y + localY;
    if (!Panel_hasWorldTransformField(panel)) {
        *outX = lx;
        *outY = ly;
        return true;
    }

    f32 h[9];
    Panel_copyWorldHomographyField(panel, h);
    f32 hx = h[0] * lx + h[1] * ly + h[2];
    f32 hy = h[3] * lx + h[4] * ly + h[5];
    f32 hw = h[6] * lx + h[7] * ly + h[8];
    if (hw > -1e-5f && hw < 1e-5f)
        return false;

    *outX = hx / hw;
    *outY = hy / hw;
    return true;
}

bool Panel_unprojectPoint(Panel panel, f32 screenX, f32 screenY, f32 *outLocalX, f32 *outLocalY)
{
    if (!panel.pointer || !outLocalX || !outLocalY)
        return false;

    Rect r = Panel_resolvedRectField(panel);
    if (!Panel_hasWorldTransformField(panel)) {
        *outLocalX = screenX - r.x;
        *outLocalY = screenY - r.y;
        return true;
    }
    if (!Panel_homographyInvertibleField(panel))
        return false;

    f32 inv[9];
    Panel_copyInvHomographyField(panel, inv);
    f32 hx = inv[0] * screenX + inv[1] * screenY + inv[2];
    f32 hy = inv[3] * screenX + inv[4] * screenY + inv[5];
    f32 hw = inv[6] * screenX + inv[7] * screenY + inv[8];
    if (hw > -1e-5f && hw < 1e-5f)
        return false;

    *outLocalX = (hx / hw) - r.x;
    *outLocalY = (hy / hw) - r.y;
    return true;
}

Rect Panel_screenBounds(Panel panel)
{
    if (!panel.pointer)
        return Rect_0();

    Rect r = Panel_resolvedRectField(panel);
    if (!Panel_hasWorldTransformField(panel))
        return r;

    f32 cx[4];
    f32 cy[4];
    cx[0] = 0.0f;
    cy[0] = 0.0f;
    cx[1] = r.width;
    cy[1] = 0.0f;
    cx[2] = r.width;
    cy[2] = r.height;
    cx[3] = 0.0f;
    cy[3] = r.height;

    f32 minX = 1e9f;
    f32 minY = 1e9f;
    f32 maxX = -1e9f;
    f32 maxY = -1e9f;
    u32 valid = 0u;
    for (u32 i = 0u; i < 4u; i++) {
        f32 px = 0.0f;
        f32 py = 0.0f;
        if (!Panel_projectPoint(panel, cx[i], cy[i], &px, &py))
            continue;
        if (px < minX)
            minX = px;
        if (py < minY)
            minY = py;
        if (px > maxX)
            maxX = px;
        if (py > maxY)
            maxY = py;
        valid = valid + 1u;
    }
    if (valid == 0u)
        return Rect_0();

    return Rect_4(minX, minY, maxX - minX, maxY - minY);
}

/**
 * Returns the Panel's absolute visual render envelope in Frame space,
 * including its composed mat4f transform, drop shadow, filter blur, and badge.
 * Never used for pointer hit-testing.
 * @param panel target Panel  @return absolute visual render bounds
 */
Rect Panel_renderBounds(Panel panel)
{
    return Panel_renderBoundsField(panel);
}

/**
 * Returns the Panel's interactive hit-test rectangle in local layout space
 * (resolvedRect expanded only by hitSlop, excluding shadow/blur/filter).
 * @param panel target Panel  @return interactive hit-test rectangle
 */
Rect Panel_hitRect(Panel panel)
{
    return Panel_hitRectField(panel);
}

/**
 * Returns the single composed world mat4f transform for this Panel.
 * @param panel target Panel  @return 4x4 world transform matrix in Frame units
 */
mat4f Panel_worldMatrix(Panel panel)
{
    return Panel_worldMatrixField(panel);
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

static bool panelInvertH3(const f32 h[9], f32 inv[9])
{
    d64 h0 = (d64) h[0];
    d64 h1 = (d64) h[1];
    d64 h2 = (d64) h[2];
    d64 h3 = (d64) h[3];
    d64 h4 = (d64) h[4];
    d64 h5 = (d64) h[5];
    d64 h6 = (d64) h[6];
    d64 h7 = (d64) h[7];
    d64 h8 = (d64) h[8];

    d64 c00 = h4 * h8 - h5 * h7;
    d64 c01 = h5 * h6 - h3 * h8;
    d64 c02 = h3 * h7 - h4 * h6;
    d64 det = h0 * c00 + h1 * c01 + h2 * c02;
    d64 col0 = sqrt(h0 * h0 + h3 * h3 + h6 * h6);
    d64 col1 = sqrt(h1 * h1 + h4 * h4 + h7 * h7);
    d64 scaleFloor = col0 * col1 * 1e-4;
    d64 minDet = scaleFloor > 1e-7 ? scaleFloor : 1e-7;
    if (!isfinite(det) || fabs(det) < minDet)
        return false;

    d64 invDet = 1.0 / det;
    inv[0] = (f32) (c00 * invDet);
    inv[1] = (f32) ((h2 * h7 - h1 * h8) * invDet);
    inv[2] = (f32) ((h1 * h5 - h2 * h4) * invDet);
    inv[3] = (f32) (c01 * invDet);
    inv[4] = (f32) ((h0 * h8 - h2 * h6) * invDet);
    inv[5] = (f32) ((h2 * h3 - h0 * h5) * invDet);
    inv[6] = (f32) (c02 * invDet);
    inv[7] = (f32) ((h1 * h6 - h0 * h7) * invDet);
    inv[8] = (f32) ((h0 * h4 - h1 * h3) * invDet);

    for (u32 i = 0u; i < 9u; i++) {
        if (!isfinite(inv[i]))
            return false;
    }

    d64 r00 = (d64) inv[0] * h0 + (d64) inv[1] * h3 + (d64) inv[2] * h6;
    d64 r11 = (d64) inv[3] * h1 + (d64) inv[4] * h4 + (d64) inv[5] * h7;
    d64 r22 = (d64) inv[6] * h2 + (d64) inv[7] * h5 + (d64) inv[8] * h8;
    if (fabs(r00 - 1.0) > 1e-2 || fabs(r11 - 1.0) > 1e-2 || fabs(r22 - 1.0) > 1e-2)
        return false;

    return true;
}

static mat4f panelMat4MakeLocal(f32 pivX, f32 pivY, f32 sx, f32 sy,
                                f32 rxRad, f32 ryRad, f32 rzRad)
{
    f32 cx = cosf(rxRad);
    f32 sxr = sinf(rxRad);
    f32 cy = cosf(ryRad);
    f32 syr = sinf(ryRad);
    f32 cz = cosf(rzRad);
    f32 sz = sinf(rzRad);

    f32 r00 = cy * cz * sx;
    f32 r01 = (sxr * syr * cz - cx * sz) * sy;
    f32 r10 = cy * sz * sx;
    f32 r11 = (sxr * syr * sz + cx * cz) * sy;
    f32 r20 = -syr * sx;
    f32 r21 = sxr * cy * sy;

    mat4f m = mat4f_identity();
    mat4f_setAt(&m, 0u, 0u, r00);
    mat4f_setAt(&m, 0u, 1u, r01);
    mat4f_setAt(&m, 0u, 2u, cx * syr * cz + sxr * sz);
    mat4f_setAt(&m, 0u, 3u, pivX - r00 * pivX - r01 * pivY);

    mat4f_setAt(&m, 1u, 0u, r10);
    mat4f_setAt(&m, 1u, 1u, r11);
    mat4f_setAt(&m, 1u, 2u, cx * syr * sz - sxr * cz);
    mat4f_setAt(&m, 1u, 3u, pivY - r10 * pivX - r11 * pivY);

    mat4f_setAt(&m, 2u, 0u, r20);
    mat4f_setAt(&m, 2u, 1u, r21);
    mat4f_setAt(&m, 2u, 2u, cx * cy);
    mat4f_setAt(&m, 2u, 3u, -r20 * pivX - r21 * pivY);

    return m;
}

static fn panelExtractHomography(const mat4f *w, bool has3D, f32 ox, f32 oy, f32 persp,
                                   f32 outH[9])
{
    f32 w00 = mat4f_at(w, 0u, 0u);
    f32 w01 = mat4f_at(w, 0u, 1u);
    f32 w03 = mat4f_at(w, 0u, 3u);
    f32 w10 = mat4f_at(w, 1u, 0u);
    f32 w11 = mat4f_at(w, 1u, 1u);
    f32 w13 = mat4f_at(w, 1u, 3u);
    if (!has3D) {
        outH[0] = w00;
        outH[1] = w01;
        outH[2] = w03;
        outH[3] = w10;
        outH[4] = w11;
        outH[5] = w13;
        outH[6] = 0.0f;
        outH[7] = 0.0f;
        outH[8] = 1.0f;
        return;
    }

    f32 w20 = mat4f_at(w, 2u, 0u);
    f32 w21 = mat4f_at(w, 2u, 1u);
    f32 w23 = mat4f_at(w, 2u, 3u);
    f32 invP = 1.0f / (persp >= 10.0f ? persp : 900.0f);
    outH[0] = w00 - (ox * invP) * w20;
    outH[1] = w01 - (ox * invP) * w21;
    outH[2] = w03 - (ox * invP) * w23;
    outH[3] = w10 - (oy * invP) * w20;
    outH[4] = w11 - (oy * invP) * w21;
    outH[5] = w13 - (oy * invP) * w23;
    outH[6] = -invP * w20;
    outH[7] = -invP * w21;
    outH[8] = 1.0f - invP * w23;
}

static fn panelResolveLayoutTree(Panel panel, Rect parentRect, f32 parentUiScale,
                                 const mat4f *parentWorldMat, bool parentHasTransform,
                                 bool parentHas3D, f32 perspOx, f32 perspOy, f32 activePersp,
                                 bool hasScrollViewport, Rect scrollViewportRect,
                                 const mat4f *scrollViewportMat, bool scrollViewportHasTransform,
                                 u32 postSyncDepth)
{
    if (!panel.pointer)
        return;

    if (Panel_overridePlacementField(panel) && hasScrollViewport) {
        parentRect = scrollViewportRect;
        if (scrollViewportMat) {
            parentWorldMat = scrollViewportMat;
            parentHasTransform = scrollViewportHasTransform;
        }
    }

    f32 ownUis = panelClampVal(parentUiScale, 0.05f, 16.0f);
    f32 localUis = Panel_uiScaleField(panel);
    f32 childUis = panelClampVal(ownUis * localUis, 0.05f, 16.0f);
    Panel_setInheritedUiScaleField(panel, ownUis);
    Panel_setResolvedUiScaleField(panel, childUis);

    if (Panel_visibilityField(panel) == PANEL_COLLAPSED) {
        f32 id3[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
        Panel_setResolvedRectField(panel, Rect_4(parentRect.x, parentRect.y, 0.0f, 0.0f));
        Panel_setCurrentSizeFields(panel, 0.0f, 0.0f);
        Panel_setCurrentLocationFields(panel, 0.0f, 0.0f);
        Panel_setWorldTransformFields(panel, *parentWorldMat, id3, id3, parentHasTransform, true);
        return;
    }

    PanelInsets pad = Panel_paddingField(panel);
    f32 padL = pad.left * ownUis;
    f32 padR = pad.right * ownUis;
    f32 padT = pad.top * ownUis;
    f32 padB = pad.bottom * ownUis;

    u32 st = Panel_stickyField(panel);
    f32 w = Panel_widthField(panel) * ownUis;
    f32 h = Panel_heightField(panel) * ownUis;
    f32 ox = Panel_locationXField(panel) * ownUis;
    f32 oy = Panel_locationYField(panel) * ownUis;

    if (Panel_hasLayoutSizeField(panel)) {
        w = Panel_layoutWidthField(panel);
        h = Panel_layoutHeightField(panel);
    } else if (Panel_fillParentField(panel)) {
        f32 fw = parentRect.width - padL - padR;
        f32 fh = parentRect.height - padT - padB;
        w = fw > 0.0f ? fw : 0.0f;
        h = fh > 0.0f ? fh : 0.0f;
    }

    if (Panel_hasLayoutLocationField(panel)) {
        ox = Panel_layoutLocationXField(panel);
        oy = Panel_layoutLocationYField(panel);
    } else if (Panel_fillParentField(panel)) {
        ox = 0.0f;
        oy = 0.0f;
    }

    if ((st & STICKY_HORIZONTAL) == STICKY_HORIZONTAL) {
        f32 sw = parentRect.width - padL - padR;
        w = sw > 0.0f ? sw : 0.0f;
    }
    if ((st & STICKY_VERTICAL) == STICKY_VERTICAL) {
        f32 sh = parentRect.height - padT - padB;
        h = sh > 0.0f ? sh : 0.0f;
    }
    w = panelClampVal(w, Panel_minWidthField(panel) * ownUis, Panel_maxWidthField(panel) * ownUis);
    h = panelClampVal(h, Panel_minHeightField(panel) * ownUis, Panel_maxHeightField(panel) * ownUis);

    PanelAnchor refAnchor = Panel_anchorField(panel);
    if (refAnchor == PART_TOP_LEFT && Panel_originField(panel) != PART_TOP_LEFT)
        refAnchor = Panel_originField(panel);

    f32 ax = parentRect.x + parentRect.width * anchorFactorX(refAnchor);
    f32 ay = parentRect.y + parentRect.height * anchorFactorY(refAnchor);
    f32 px = w * anchorFactorX(Panel_pivotField(panel));
    f32 py = h * anchorFactorY(Panel_pivotField(panel));
    f32 rawLift = Panel_pressedField(panel) ? Panel_pressLiftField(panel)
                : (Panel_hoveredField(panel) ? Panel_hoverLiftField(panel) : 0.0f);
    f32 liftY = rawLift * ownUis;

    f32 rx = ax - px + ox + padL;
    f32 ry = ay - py + oy + padT + liftY;
    if ((st & STICKY_HORIZONTAL) == STICKY_HORIZONTAL) {
        rx = parentRect.x + padL;
    } else if ((st & STICKY_LEFT) != 0u) {
        rx = parentRect.x + padL + ox;
    } else if ((st & STICKY_RIGHT) != 0u) {
        rx = parentRect.x + parentRect.width - padR - w + ox;
    }
    if ((st & STICKY_VERTICAL) == STICKY_VERTICAL) {
        ry = parentRect.y + padT + liftY;
    } else if ((st & STICKY_TOP) != 0u) {
        ry = parentRect.y + padT + oy + liftY;
    } else if ((st & STICKY_BOTTOM) != 0u) {
        ry = parentRect.y + parentRect.height - padB - h + oy + liftY;
    }

    Rect r = Rect_4(rx, ry, w, h);
    Panel_setResolvedRectField(panel, r);
    Panel_setCurrentSizeFields(panel, w, h);
    Panel_setCurrentLocationFields(panel, rx - parentRect.x, ry - parentRect.y);

    f32 sx = Panel_scaleXField(panel);
    f32 sy = Panel_scaleYField(panel);
    f32 degToRad = 3.1415926535f / 180.0f;
    f32 rxRad = Panel_rotationXField(panel) * degToRad;
    f32 ryRad = Panel_rotationYField(panel) * degToRad;
    f32 rzRad = Panel_rotationField(panel) * degToRad;
    bool hasLocalRot3D = fabsf(rxRad) > 1e-5f || fabsf(ryRad) > 1e-5f;
    bool hasLocal = hasLocalRot3D || fabsf(rzRad) > 1e-5f ||
                    fabsf(sx - 1.0f) > 1e-5f || fabsf(sy - 1.0f) > 1e-5f;
    bool hasWt = parentHasTransform || hasLocal;

    f32 pivX = r.x + r.width * anchorFactorX(Panel_pivotField(panel));
    f32 pivY = r.y + r.height * anchorFactorY(Panel_pivotField(panel));
    mat4f worldMat = *parentWorldMat;
    if (hasLocal) {
        mat4f localMat = panelMat4MakeLocal(pivX, pivY, sx, sy, rxRad, ryRad, rzRad);
        worldMat = mat4f_multiply(*parentWorldMat, localMat);
    }

    bool use3D = parentHas3D || hasLocalRot3D;
    f32 useOx = parentHas3D ? perspOx : pivX;
    f32 useOy = parentHas3D ? perspOy : pivY;
    f32 usePersp = parentHas3D ? activePersp : Panel_perspectiveField(panel);

    f32 wh[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
    f32 ih[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
    bool invOk = true;
    if (hasWt) {
        panelExtractHomography(&worldMat, use3D, useOx, useOy, usePersp, wh);
        invOk = panelInvertH3(wh, ih);
    }
    Panel_setWorldTransformFields(panel, worldMat, wh, ih, hasWt, invOk);
    PanelInsets hs = Panel_hitSlopField(panel);
    Panel_setHitRectField(panel, Rect_4(r.x - hs.left * ownUis, r.y - hs.top * ownUis,
                                        r.width + (hs.left + hs.right) * ownUis,
                                        r.height + (hs.top + hs.bottom) * ownUis));
    Rect visualRect = hasWt ? Panel_screenBounds(panel) : r;
    f32 vPadX = 0.0f;
    f32 vPadY = 0.0f;
    if (Panel_shadowBlurField(panel) > 0.0f) {
        f32 shBlur = (Panel_shadowBlurField(panel) + 4.0f) * ownUis * 1.5f;
        vPadX = shBlur + fabsf(Panel_shadowOffX(panel) * ownUis);
        vPadY = shBlur + fabsf(Panel_shadowOffY(panel) * ownUis);
    }
    ElementFilter ef = Panel_elementFilterField(panel);
    f32 efBlur = ElementFilter_blurRadiusField(ef);
    if (efBlur > 0.0f) {
        f32 fb = ceilf(efBlur * ownUis) + 4.0f;
        if (fb > vPadX)
            vPadX = fb;
        if (fb > vPadY)
            vPadY = fb;
    }
    if (Panel_hasBadgeField(panel)) {
        f32 br = Panel_badgeRadiusField(panel) * ownUis + 2.0f * ownUis;
        if (br > vPadX)
            vPadX = br;
        if (br > vPadY)
            vPadY = br;
    }
    Panel_setRenderBoundsField(panel, Rect_4(visualRect.x - vPadX, visualRect.y - vPadY,
                                             visualRect.width + vPadX * 2.0f,
                                             visualRect.height + vPadY * 2.0f));

    switch (Panel_kind(panel)) {
        case PANEL_KIND_SPLIT: {
            SplitPanel sub = SplitPanel_zero();
            sub.id = panel.id;
            sub.pointer = (SplitPanelData*) panel.pointer;
            SplitPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_SCROLL: {
            ScrollPanel sub = ScrollPanel_zero();
            sub.id = panel.id;
            sub.pointer = (ScrollPanelData*) panel.pointer;
            ScrollPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_FLEX: {
            FlexPanel sub = FlexPanel_zero();
            sub.id = panel.id;
            sub.pointer = (FlexPanelData*) panel.pointer;
            FlexPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_GRID: {
            GridPanel sub = GridPanel_zero();
            sub.id = panel.id;
            sub.pointer = (GridPanelData*) panel.pointer;
            GridPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_TAB: {
            TabPanel sub = TabPanel_zero();
            sub.id = panel.id;
            sub.pointer = (TabPanelData*) panel.pointer;
            TabPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_CARD: {
            CardPanel sub = CardPanel_zero();
            sub.id = panel.id;
            sub.pointer = (CardPanelData*) panel.pointer;
            CardPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_BUTTON: {
            Button sub = Button_zero();
            sub.id = panel.id;
            sub.pointer = (ButtonData*) panel.pointer;
            Button_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_OVERLAY: {
            OverlayRoot sub = OverlayRoot_zero();
            sub.id = panel.id;
            sub.pointer = (OverlayRootData*) panel.pointer;
            OverlayRoot_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_PROGRESS_BAR: {
            ProgressBar sub = ProgressBar_zero();
            sub.id = panel.id;
            sub.pointer = (ProgressBarData*) panel.pointer;
            ProgressBar_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_SLIDER: {
            Slider sub = Slider_zero();
            sub.id = panel.id;
            sub.pointer = (SliderData*) panel.pointer;
            Slider_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_COMBO_BOX: {
            ComboBox sub = ComboBox_zero();
            sub.id = panel.id;
            sub.pointer = (ComboBoxData*) panel.pointer;
            ComboBox_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_LIST: {
            ListPanel sub = ListPanel_zero();
            sub.id = panel.id;
            sub.pointer = (ListPanelData*) panel.pointer;
            ListPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_COLLAPSE_LIST: {
            CollapseListPanel sub = CollapseListPanel_zero();
            sub.id = panel.id;
            sub.pointer = (CollapseListPanelData*) panel.pointer;
            CollapseListPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_TABLE: {
            TablePanel sub = TablePanel_zero();
            sub.id = panel.id;
            sub.pointer = (TablePanelData*) panel.pointer;
            TablePanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_MARKDOWN: {
            MarkdownPanel sub = MarkdownPanel_zero();
            sub.id = panel.id;
            sub.pointer = (MarkdownPanelData*) panel.pointer;
            MarkdownPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_SVG: {
            SvgPanel sub = SvgPanel_zero();
            sub.id = panel.id;
            sub.pointer = (SvgPanelData*) panel.pointer;
            SvgPanel_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_MENU: {
            Menu sub = Menu_zero();
            sub.id = panel.id;
            sub.pointer = (MenuData*) panel.pointer;
            Menu_onResolveLayout(sub, r);
            break;
        }
        case PANEL_KIND_MENU_BAR: {
            MenuBar sub = MenuBar_zero();
            sub.id = panel.id;
            sub.pointer = (MenuBarData*) panel.pointer;
            MenuBar_onResolveLayout(sub, r);
            break;
        }
        default:
            break;
    }

    PanelLayoutFn layoutCb = Panel_onLayoutFn(panel);
    if (layoutCb)
        layoutCb(panel, r, Panel_onLayoutData(panel));

    PanelInsets mar = Panel_marginField(panel);
    f32 mL = mar.left * childUis;
    f32 mR = mar.right * childUis;
    f32 mT = mar.top * childUis;
    f32 mB = mar.bottom * childUis;
    f32 cw = r.width - mL - mR;
    f32 ch = r.height - mT - mB;
    Rect childRect = Rect_4(r.x + mL, r.y + mT,
                            cw > 0.0f ? cw : 0.0f, ch > 0.0f ? ch : 0.0f);
    bool nextHasScroll = hasScrollViewport;
    Rect nextScrollRect = scrollViewportRect;
    const mat4f *nextScrollMat = scrollViewportMat;
    bool nextScrollHasWt = scrollViewportHasTransform;
    if (Panel_kind(panel) == PANEL_KIND_SCROLL) {
        nextHasScroll = true;
        nextScrollRect = r;
        nextScrollMat = &worldMat;
        nextScrollHasWt = hasWt;
    }
    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        panelResolveLayoutTree(Panel_child(panel, i), childRect, childUis,
                               &worldMat, hasWt, use3D, useOx, useOy, usePersp,
                               nextHasScroll, nextScrollRect, nextScrollMat, nextScrollHasWt,
                               postSyncDepth);
    }

    if (postSyncDepth > 0u) {
        bool needsResync = false;
        PanelKind k = Panel_kind(panel);
        if (k == PANEL_KIND_FLEX) {
            FlexPanel sub = FlexPanel_zero();
            sub.id = panel.id;
            sub.pointer = (FlexPanelData*) panel.pointer;
            needsResync = FlexPanel_onPostResolveLayout(sub);
        } else if (k == PANEL_KIND_SCROLL) {
            ScrollPanel sub = ScrollPanel_zero();
            sub.id = panel.id;
            sub.pointer = (ScrollPanelData*) panel.pointer;
            needsResync = ScrollPanel_onPostResolveLayout(sub);
        }

        if (needsResync) {
            i32 n2 = Panel_childCount(panel);
            for (i32 i = 0; i < n2; i++) {
                panelResolveLayoutTree(Panel_child(panel, i), childRect, childUis,
                                       &worldMat, hasWt, use3D, useOx, useOy, usePersp,
                                       nextHasScroll, nextScrollRect, nextScrollMat, nextScrollHasWt,
                                       postSyncDepth - 1u);
            }
        }
    }
}

fn Panel_resolveLayout(Panel panel, Rect parentRect)
{
    if (!panel.pointer)
        return;

    mat4f id = mat4f_identity();
    panelResolveLayoutTree(panel, parentRect, 1.0f, &id, false, false, 0.0f, 0.0f, 900.0f,
                           false, Rect_0(), nullptr, false, 2u);
}

;;GETTER
static CompositorFilterParams panelFilterToParams(ElementFilter f, f32 scale)
{
    ElementFilterData *_d = f.pointer;
    CompositorFilterParams p;
    memset(&p, 0, sizeof(CompositorFilterParams));
    p.brightness = 1.0f;
    p.contrast = 1.0f;
    p.saturation = 1.0f;
    if (!_d || _d == FREED)
        return p;

    f32 s = scale > 0.0f ? scale : 1.0f;
    p.blurRadius = (*_d).blurRadius * s;
    p.brightness = (*_d).brightness;
    p.contrast = (*_d).contrast;
    p.saturation = (*_d).saturation;
    p.grayscale = (*_d).grayscale;
    p.hueRotate = (*_d).hueRotate;
    p.invert = (*_d).invert;
    p.sepia = (*_d).sepia;
    p.blurMode = (u32) (*_d).blurMode;
    return p;
}

static bool panelSubtreeHasOverridePlacement(Panel panel)
{
    if (!panel.pointer || !Panel_isVisible(panel))
        return false;

    if (Panel_overridePlacementField(panel))
        return true;

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        if (panelSubtreeHasOverridePlacement(Panel_child(panel, i)))
            return true;
    }
    return false;
}

static bool panelRenderScaledAt(Panel panel, RectBatch batch, TextBatch textBatch,
                                Graphics g, ImageArena assetArena, ImageArena frameArena,
                                Image *target, Rect clip, CollageClip roundedClip,
                                bool hasScrollClip, Rect scrollClip, CollageClip scrollRoundedClip,
                                f32 scale, f32 shiftX, f32 shiftY, f32 inheritedOpacity,
                                bool skipSelfLayer);

static bool panelRenderChildrenSorted(Panel panel, RectBatch batch, TextBatch textBatch,
                                      Graphics g, ImageArena assetArena, ImageArena frameArena,
                                      Image *target, Rect innerClip, CollageClip innerRoundedClip,
                                      bool hasScrollClip, Rect scrollClip, CollageClip scrollRoundedClip,
                                      f32 baseScale, f32 shiftX, f32 shiftY, f32 inheritedOpacity)
{
    i32 n = Panel_childCount(panel);
    if (n > 1) {
        i32 stackOrder[128];
        i32 *order = stackOrder;
        bool heapOrder = false;
        if (n > 128) {
            order = (i32*) MemoryArena_alloc(Darling_arena(), 0, (bytes) n * sizeof(i32));
            if (order)
                heapOrder = true;
        }
        if (order) {
            for (i32 i = 0; i < n; i++)
                order[i] = i;

            for (i32 i = 1; i < n; i++) {
                i32 key = order[i];
                Panel keyP = Panel_child(panel, key);
                i32 keyL = (i32) Panel_layerField(keyP);
                i32 keyZ = Panel_zIndexField(keyP);
                i32 j = i - 1;
                while (j >= 0) {
                    Panel curP = Panel_child(panel, order[j]);
                    i32 curL = (i32) Panel_layerField(curP);
                    i32 curZ = Panel_zIndexField(curP);
                    if (curL < keyL || (curL == keyL && curZ <= keyZ))
                        break;

                    order[j + 1] = order[j];
                    j = j - 1;
                }
                order[j + 1] = key;
            }
            bool ok = true;
            for (i32 i = 0; i < n; i++) {
                if (!panelRenderScaledAt(Panel_child(panel, order[i]), batch, textBatch, g,
                                         assetArena, frameArena, target, innerClip, innerRoundedClip,
                                         hasScrollClip, scrollClip, scrollRoundedClip,
                                         baseScale, shiftX, shiftY, inheritedOpacity, false)) {
                    ok = false;
                    break;
                }
            }
            if (heapOrder)
                (discard) MemoryArena_free(Darling_arena(), order);

            return ok;
        }
    }

    for (i32 i = 0; i < n; i++) {
        if (!panelRenderScaledAt(Panel_child(panel, i), batch, textBatch, g,
                                 assetArena, frameArena, target, innerClip, innerRoundedClip,
                                 hasScrollClip, scrollClip, scrollRoundedClip,
                                 baseScale, shiftX, shiftY, inheritedOpacity, false)) {
            return false;
        }
    }
    return true;
}

static bool panelHomographyEquals(const f32 a[9], const f32 b[9])
{
    for (u32 i = 0u; i < 9u; i++) {
        if (fabsf(a[i] - b[i]) > 1e-4f)
            return false;
    }
    return true;
}

static CornerRadius panelCombineClipRadii(Rect a, CornerRadius ra, Rect b, CornerRadius rb, Rect inter)
{
    f32 eps = 0.5f;
    f32 aR = a.x + a.width;
    f32 aB = a.y + a.height;
    f32 bR = b.x + b.width;
    f32 bB = b.y + b.height;
    f32 iR = inter.x + inter.width;
    f32 iB = inter.y + inter.height;

    f32 tlA = (fabsf(inter.x - a.x) <= eps && fabsf(inter.y - a.y) <= eps) ? ra.topLeft : 0.0f;
    f32 tlB = (fabsf(inter.x - b.x) <= eps && fabsf(inter.y - b.y) <= eps) ? rb.topLeft : 0.0f;
    f32 trA = (fabsf(iR - aR) <= eps && fabsf(inter.y - a.y) <= eps) ? ra.topRight : 0.0f;
    f32 trB = (fabsf(iR - bR) <= eps && fabsf(inter.y - b.y) <= eps) ? rb.topRight : 0.0f;
    f32 brA = (fabsf(iR - aR) <= eps && fabsf(iB - aB) <= eps) ? ra.bottomRight : 0.0f;
    f32 brB = (fabsf(iR - bR) <= eps && fabsf(iB - bB) <= eps) ? rb.bottomRight : 0.0f;
    f32 blA = (fabsf(inter.x - a.x) <= eps && fabsf(iB - aB) <= eps) ? ra.bottomLeft : 0.0f;
    f32 blB = (fabsf(inter.x - b.x) <= eps && fabsf(iB - bB) <= eps) ? rb.bottomLeft : 0.0f;

    return CornerRadius_4(
        tlA > tlB ? tlA : tlB,
        trA > trB ? trA : trB,
        brA > brB ? brA : brB,
        blA > blB ? blA : blB);
}

static fn panelMakePixelHomography(Panel panel, f32 baseScale, f32 shiftX, f32 shiftY,
                                     f32 extraDiv, f32 outH[9])
{
    f32 wh[9];
    Panel_copyWorldHomographyField(panel, wh);
    f32 d = baseScale * (extraDiv > 1e-4f ? extraDiv : 1.0f);
    outH[0] = (baseScale * wh[0] + shiftX * wh[6]) / d;
    outH[1] = (baseScale * wh[1] + shiftX * wh[7]) / d;
    outH[2] = baseScale * wh[2] + shiftX * wh[8];
    outH[3] = (baseScale * wh[3] + shiftY * wh[6]) / d;
    outH[4] = (baseScale * wh[4] + shiftY * wh[7]) / d;
    outH[5] = baseScale * wh[5] + shiftY * wh[8];
    outH[6] = wh[6] / d;
    outH[7] = wh[7] / d;
    outH[8] = wh[8];
}

static bool panelRenderScaledAt(Panel panel, RectBatch batch, TextBatch textBatch,
                                Graphics g, ImageArena assetArena, ImageArena frameArena,
                                Image *target, Rect clip, CollageClip roundedClip,
                                bool hasScrollClip, Rect scrollClip, CollageClip scrollRoundedClip,
                                f32 scale, f32 shiftX, f32 shiftY, f32 inheritedOpacity,
                                bool skipSelfLayer)
{
    if (!panel.pointer || !Panel_isVisible(panel))
        return true;

    if (Panel_overridePlacementField(panel) && hasScrollClip) {
        clip = scrollClip;
        roundedClip = scrollRoundedClip;
    }

    f32 op = Panel_opacityField(panel) * inheritedOpacity;
    if (op <= 0.0f)
        return true;

    Rect r = Panel_resolvedRectField(panel);
    if (r.width <= 0.0f || r.height <= 0.0f)
        return true;

    f32 baseScale = scale > 0.0f ? scale : 1.0f;
    f32 ownUis = Panel_inheritedUiScaleField(panel);
    f32 childUis = Panel_resolvedUiScaleField(panel);
    f32 ownScale = baseScale * ownUis;
    f32 s = baseScale * childUis;
    bool hasWt = Panel_hasWorldTransformField(panel);
    if (hasWt && !Panel_homographyInvertibleField(panel))
        return true;

    f32 hPx[9];
    f32 hLbl[9];
    if (hasWt) {
        panelMakePixelHomography(panel, baseScale, shiftX, shiftY, 1.0f, hPx);
        panelMakePixelHomography(panel, baseScale, shiftX, shiftY, 1.0f, hLbl);
    }

    Rect sr = hasWt
        ? Rect_4(r.x * baseScale, r.y * baseScale, r.width * baseScale, r.height * baseScale)
        : Rect_4(r.x * baseScale + shiftX, r.y * baseScale + shiftY,
                 r.width * baseScale, r.height * baseScale);
    Rect sb = hasWt ? Panel_screenBounds(panel) : r;
    Rect sbPx = Rect_4(sb.x * baseScale + shiftX, sb.y * baseScale + shiftY,
                       sb.width * baseScale, sb.height * baseScale);
    bool hasClip = clip.width > 0.0f && clip.height > 0.0f;
    bool cL = Panel_clipLeftField(panel);
    bool cR = Panel_clipRightField(panel);
    bool cU = Panel_clipUpField(panel);
    bool cD = Panel_clipDownField(panel);
    bool anyClip = cL || cR || cU || cD;
    f32 geomScale = ownScale;
    bool selfCulled = false;
    if (hasClip) {
        f32 padOut = Panel_shadowBlurField(panel) > 0.0f
            ? (Panel_shadowBlurField(panel) + 4.0f) * geomScale * 1.5f
            : 0.0f;
        f32 shOffX = fabsf(Panel_shadowOffX(panel) * geomScale);
        f32 shOffY = fabsf(Panel_shadowOffY(panel) * geomScale);
        f32 padX = padOut + shOffX;
        f32 padY = padOut + shOffY;
        if (Panel_hasBadgeField(panel)) {
            f32 br = Panel_badgeRadiusField(panel) * geomScale + 2.0f * geomScale;
            if (br > padX)
                padX = br;
            if (br > padY)
                padY = br;
        }
        f32 ox0 = sbPx.x - padX;
        f32 oy0 = sbPx.y - padY;
        f32 ox1 = sbPx.x + sbPx.width + padX;
        f32 oy1 = sbPx.y + sbPx.height + padY;
        if (ox1 <= clip.x || ox0 >= clip.x + clip.width ||
            oy1 <= clip.y || oy0 >= clip.y + clip.height) {
            selfCulled = true;
            if (anyClip &&
                (sbPx.x + sbPx.width <= clip.x || sbPx.x >= clip.x + clip.width ||
                 sbPx.y + sbPx.height <= clip.y || sbPx.y >= clip.y + clip.height)) {
                if (!hasScrollClip || !panelSubtreeHasOverridePlacement(panel))
                    return true;
            }
        }
    }
    f32 lblBaseX = hasWt ? (r.x / childUis) : (r.x * baseScale + shiftX) / s;
    f32 lblBaseY = hasWt ? (r.y / childUis) : (r.y * baseScale + shiftY) / s;
    CornerRadius cr = Panel_radiusField(panel);
    cr.topLeft *= geomScale;
    cr.topRight *= geomScale;
    cr.bottomRight *= geomScale;
    cr.bottomLeft *= geomScale;

    ElementFilter elemF = Panel_elementFilterField(panel);
    ElementFilter backdropF = Panel_backdropFilterField(panel);
    ElementFilter childF = Panel_childFilterField(panel);
    PanelBlendMode blendMode = Panel_blendModeField(panel);
    bool needsOwnLayer = !skipSelfLayer && (elemF.pointer != nullptr || blendMode != BLEND_NORMAL);

    if (needsOwnLayer) {
        GraphicsImage *dstGi = Image_asGraphics(target);
        if (!dstGi)
            return false;

        if (backdropF.pointer) {
            CompositorFilterParams bp = panelFilterToParams(backdropF, geomScale);
            if (!Compositor_applyBackdropFilter(g, frameArena, dstGi, sbPx, cr, clip, bp))
                return false;
        }

        CompositorFilterParams ep = panelFilterToParams(elemF, geomScale);
        f32 padF = ceilf(ep.blurRadius) + 4.0f;
        f32 shBlur = Panel_shadowBlurField(panel) * geomScale;
        f32 shOffX = fabsf(Panel_shadowOffX(panel) * geomScale);
        f32 shOffY = fabsf(Panel_shadowOffY(panel) * geomScale);
        f32 shPad = ceilf(shBlur * 1.5f + (shOffX > shOffY ? shOffX : shOffY));
        if (shPad > padF)
            padF = shPad;
        i32 pad = (i32) padF;
        i32 tw = (i32) Image_width(target);
        i32 th = (i32) Image_height(target);
        i32 bx0 = (i32) floorf(sbPx.x) - pad;
        i32 by0 = (i32) floorf(sbPx.y) - pad;
        i32 bx1 = (i32) ceilf(sbPx.x + sbPx.width) + pad;
        i32 by1 = (i32) ceilf(sbPx.y + sbPx.height) + pad;
        if (clip.width > 0.0f && clip.height > 0.0f) {
            i32 cx0 = (i32) floorf(clip.x) - pad;
            i32 cy0 = (i32) floorf(clip.y) - pad;
            i32 cx1 = (i32) ceilf(clip.x + clip.width) + pad;
            i32 cy1 = (i32) ceilf(clip.y + clip.height) + pad;
            if (bx0 < cx0)
                bx0 = cx0;
            if (by0 < cy0)
                by0 = cy0;
            if (bx1 > cx1)
                bx1 = cx1;
            if (by1 > cy1)
                by1 = cy1;
        }
        if (bx0 < 0)
            bx0 = 0;
        if (by0 < 0)
            by0 = 0;
        if (bx1 > tw)
            bx1 = tw;
        if (by1 > th)
            by1 = th;
        if (bx1 <= bx0 || by1 <= by0)
            return true;

        GraphicsImage layerImg = GraphicsImage(
            g, frameArena, (u32) (bx1 - bx0), (u32) (by1 - by0), PIXEL_FORMAT_RGBA8_UNORM);
        if (!GraphicsImage_isValid(&layerImg))
            return false;

        Image *layerTarget = GraphicsImage_image(&layerImg);
        Graphics_setTarget(g, layerTarget);
        if (!Graphics_clear(g, 0u)) {
            Graphics_setTarget(g, target);
            return false;
        }

        bool ok = panelRenderScaledAt(panel, batch, textBatch, g, assetArena, frameArena,
                                      layerTarget, Rect_0(), CollageClip_0(),
                                      false, Rect_0(), CollageClip_0(), baseScale,
                                      shiftX - (f32) bx0, shiftY - (f32) by0,
                                      inheritedOpacity, true);
        Graphics_setTarget(g, target);
        if (!ok)
            return false;

        return Compositor_compositeLayer(g, frameArena, dstGi, &layerImg,
                                         bx0, by0, Rect_0(), CornerRadius_0(),
                                         clip, (u32) blendMode, ep);
    }

    bool hovered = Panel_hoveredField(panel);
    u32 rawBorder = (hovered && Panel_hoverBorderColor(panel) != 0u)
        ? Panel_hoverBorderColor(panel)
        : Panel_borderColorField(panel);
    u32 borderRGBA = panelScaleAlpha(rawBorder, op);
    PanelInsets bw = Panel_borderWidthsField(panel);
    f32 bTop = bw.top * geomScale;
    f32 bRight = bw.right * geomScale;
    f32 bBottom = bw.bottom * geomScale;
    f32 bLeft = bw.left * geomScale;
    if (hovered && Panel_hoverBorderWidthField(panel) > 0.0f) {
        f32 hw = Panel_hoverBorderWidthField(panel) * geomScale;
        bTop = hw;
        bRight = hw;
        bBottom = hw;
        bLeft = hw;
    }

    u32 imgCount = Panel_imageCountField(panel);
    u32 bgRGBA = panelScaleAlpha(Panel_backgroundField(panel), op);
    bool hasBgGrad = Panel_hasBgGradientField(panel);
    Gradient bgGrad = Panel_bgGradientField(panel);
    u32 shadowRGBA = panelScaleAlpha(Panel_shadowColorField(panel), op);
    bool hasFill = (bgRGBA & 0xFFu) != 0u || hasBgGrad;
    bool hasBorder = (borderRGBA & 0xFFu) != 0u &&
                     (bTop > 0.0f || bRight > 0.0f || bBottom > 0.0f || bLeft > 0.0f);

    if (!selfCulled && Panel_shadowBlurField(panel) > 0.0f && (shadowRGBA & 0xFFu) != 0u) {
        RectBatch_reset(batch);
        RectBatch_setClip(batch, roundedClip);
        Rect sh = Rect_4(sr.x + Panel_shadowOffX(panel) * geomScale,
                         sr.y + Panel_shadowOffY(panel) * geomScale,
                         sr.width, sr.height);
        f32 sblur = (Panel_shadowBlurField(panel) + (hovered ? 4.0f : 0.0f)) * geomScale;
        bool pushed = hasWt
            ? RectBatch_pushShadowMatrix(batch, sh, cr, shadowRGBA, sblur, hPx, clip)
            : RectBatch_pushShadow(batch, sh, cr, shadowRGBA, sblur, clip);
        if (!pushed)
            return false;
        if (!RectBatch_render(batch, g, frameArena, target))
            return false;
    }

    if (!selfCulled && !skipSelfLayer && backdropF.pointer) {
        GraphicsImage *dstGi = Image_asGraphics(target);
        if (!dstGi)
            return false;

        CompositorFilterParams bp = panelFilterToParams(backdropF, s);
        if (!Compositor_applyBackdropFilter(g, frameArena, dstGi, sbPx, cr, clip, bp))
            return false;
    }

    if (!selfCulled && hasFill) {
        RectBatch_reset(batch);
        RectBatch_setClip(batch, roundedClip);
        const Gradient *gp = hasBgGrad ? &bgGrad : nullptr;
        bool pushed = (hasWt || hasBgGrad)
            ? RectBatch_pushRectMatrix(batch, sr, cr, bgRGBA, gp, 0u,
                                       0.0f, 0.0f, 0.0f, 0.0f,
                                       hasWt ? hPx : nullptr, clip)
            : RectBatch_pushRect(batch, sr, cr, bgRGBA, 0u, 0.0f, clip);
        if (!pushed)
            return false;
        if (!RectBatch_render(batch, g, frameArena, target))
            return false;
    }
    Rect innerClip = clip;
    if (anyClip) {
        f32 x0 = hasClip ? clip.x : 0.0f;
        f32 y0 = hasClip ? clip.y : 0.0f;
        f32 x1 = hasClip ? (clip.x + clip.width) : (f32) Image_width(target);
        f32 y1 = hasClip ? (clip.y + clip.height) : (f32) Image_height(target);
        if (cL && sbPx.x > x0)
            x0 = sbPx.x;
        if (cU && sbPx.y > y0)
            y0 = sbPx.y;
        if (cR && (sbPx.x + sbPx.width) < x1)
            x1 = sbPx.x + sbPx.width;
        if (cD && (sbPx.y + sbPx.height) < y1)
            y1 = sbPx.y + sbPx.height;
        innerClip = Rect_4(x0, y0, x1 > x0 ? x1 - x0 : 0.0f, y1 > y0 ? y1 - y0 : 0.0f);
    }
    bool hasInnerClip = innerClip.width > 0.0f && innerClip.height > 0.0f;
    bool innerEmpty = anyClip && !hasInnerClip;
    CollageClip innerRoundedClip = roundedClip;
    if (cL && cR && cU && cD) {
        bool hasSelfRadii = cr.topLeft > 0.0f || cr.topRight > 0.0f ||
                            cr.bottomRight > 0.0f || cr.bottomLeft > 0.0f;
        bool parentMatrix = (roundedClip.flags & COLLAGE_CLIP_MATRIX) != 0u;
        bool parentRounded = (roundedClip.flags & COLLAGE_CLIP_ROUNDED) != 0u;
        if (hasWt) {
            f32 invHPx[9];
            if (panelInvertH3(hPx, invHPx)) {
                if (parentMatrix) {
                    if (panelHomographyEquals(roundedClip.invH, invHPx)) {
                        Rect inter = Rect_intersect(roundedClip.bounds, sr);
                        if (inter.width <= 0.0f || inter.height <= 0.0f) {
                            innerEmpty = true;
                        } else {
                            CornerRadius interCr = panelCombineClipRadii(
                                roundedClip.bounds, roundedClip.radius, sr, cr, inter);
                            innerRoundedClip = CollageClip_oriented(inter, interCr, invHPx);
                        }
                    }
                } else {
                    innerRoundedClip = CollageClip_oriented(sr, cr, invHPx);
                }
            }
        } else if (hasSelfRadii) {
            if (parentRounded && !parentMatrix) {
                Rect inter = Rect_intersect(roundedClip.bounds, sbPx);
                if (inter.width <= 0.0f || inter.height <= 0.0f) {
                    innerEmpty = true;
                } else {
                    CornerRadius interCr = panelCombineClipRadii(
                        roundedClip.bounds, roundedClip.radius, sbPx, cr, inter);
                    innerRoundedClip = CollageClip_rounded(inter, interCr);
                }
            } else if (!parentMatrix) {
                innerRoundedClip = CollageClip_rounded(sbPx, cr);
            }
        }
    }

    if (!innerEmpty) {
        GraphicsImage *dstGi = Image_asGraphics(target);
        for (u32 i = 0u; i < imgCount; i++) {
            PanelImageSlot slot = Panel_imageAt(panel, i);
            const Image *srcImg = slot.imageRef ? slot.imageRef : GraphicsImage_imageConst(&slot.image);
            if (!Image_isValid(srcImg))
                continue;

            bool fastCopy = dstGi != nullptr &&
                            Image_isGraphics(srcImg) &&
                            Image_format(target) == Image_format(srcImg) &&
                            slot.fit == IMAGE_FIT_NATIVE &&
                            slot.width <= 0.0f &&
                            slot.height <= 0.0f &&
                            !slot.clipRadius &&
                            slot.opacity >= 0.999f &&
                            op >= 0.999f &&
                            !hasWt &&
                            (innerRoundedClip.flags & (COLLAGE_CLIP_ROUNDED | COLLAGE_CLIP_MATRIX)) == 0u;
            if (fastCopy) {
                if (hasInnerClip) {
                    Graphics_setScissor(g, (i32) innerClip.x, (i32) innerClip.y,
                                        (i32) (innerClip.x + innerClip.width),
                                        (i32) (innerClip.y + innerClip.height));
                }
                i32 dx = (i32) (sr.x + (f32) slot.offsetX * s);
                i32 dy = (i32) (sr.y + (f32) slot.offsetY * s);
                bool ok = Graphics_copyTo(g, dstGi, dx, dy, srcImg);
                if (hasInnerClip)
                    Graphics_resetScissor(g);
                if (!ok)
                    return false;
            } else {
                f32 imgW = slot.width > 0.0f
                    ? slot.width * s
                    : (slot.fit == IMAGE_FIT_NATIVE ? (f32) Image_width(srcImg) : sr.width);
                f32 imgH = slot.height > 0.0f
                    ? slot.height * s
                    : (slot.fit == IMAGE_FIT_NATIVE ? (f32) Image_height(srcImg) : sr.height);
                Rect imgRect = Rect_4(sr.x + (f32) slot.offsetX * s,
                                      sr.y + (f32) slot.offsetY * s,
                                      imgW, imgH);
                CornerRadius imgCr = slot.clipRadius ? cr : CornerRadius_0();
                bool imgOk = Compositor_drawImageClipped(g, frameArena, target, srcImg, imgRect, imgCr,
                                                         slot.opacity * op, hasWt ? hPx : nullptr,
                                                         innerClip, innerRoundedClip, (u32) slot.fit);
                if (!imgOk)
                    return false;
            }
        }

        if (textBatch.pointer) {
            u32 labelCount = Panel_labelCountField(panel);
            RectBatch_reset(batch);
            RectBatch_setClip(batch, innerRoundedClip);
            for (u32 i = 0u; i < labelCount; i++) {
                Label lbl = Panel_labelAt(panel, i);
                if (!lbl.pointer || !Label_isVisible(lbl) || !Label_isHighlightable(lbl))
                    continue;
                TextAtlas atlas = Label_resolveAtlas(lbl, g, assetArena, s);
                if (!atlas.pointer)
                    continue;
                if (!Label_pushHighlightsMatrix(lbl, batch, atlas, lblBaseX, lblBaseY, s, op,
                                                hasWt ? hLbl : nullptr, innerClip)) {
                    return false;
                }
            }
            if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
                return false;

            TextAtlas activeAtlas;
            memset(&activeAtlas, 0, sizeof(activeAtlas));
            TextBatch_reset(textBatch);
            TextBatch_setClip(textBatch, innerRoundedClip);
            for (u32 i = 0u; i < labelCount; i++) {
                Label lbl = Panel_labelAt(panel, i);
                if (!lbl.pointer || !Label_isVisible(lbl))
                    continue;
                TextAtlas atlas = Label_resolveAtlas(lbl, g, assetArena, s);
                if (!atlas.pointer)
                    continue;
                if (activeAtlas.pointer && atlas.pointer != activeAtlas.pointer) {
                    if (TextBatch_count(textBatch) > 0u &&
                        !TextBatch_render(textBatch, activeAtlas, g, frameArena, target)) {
                        return false;
                    }
                    TextBatch_reset(textBatch);
                    TextBatch_setClip(textBatch, innerRoundedClip);
                }
                activeAtlas = atlas;
                bool lblOk = hasWt
                    ? Label_pushScaledMatrix(lbl, textBatch, atlas, lblBaseX, lblBaseY, s, op, hLbl, innerClip)
                    : Label_pushScaledTransform(lbl, textBatch, atlas, lblBaseX, lblBaseY, s, op,
                                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, innerClip);
                if (!lblOk)
                    return false;
            }
            if (activeAtlas.pointer && TextBatch_count(textBatch) > 0u &&
                !TextBatch_render(textBatch, activeAtlas, g, frameArena, target)) {
                return false;
            }

            RectBatch_reset(batch);
            RectBatch_setClip(batch, innerRoundedClip);
            for (u32 i = 0u; i < labelCount; i++) {
                Label lbl = Panel_labelAt(panel, i);
                if (!lbl.pointer || !Label_isVisible(lbl))
                    continue;
                if (!Label_isUnderlined(lbl) && Label_mnemonicIndex(lbl) < 0)
                    continue;
                TextAtlas atlas = Label_resolveAtlas(lbl, g, assetArena, s);
                if (!atlas.pointer)
                    continue;
                if (!Label_pushDecorationsMatrix(lbl, batch, atlas, lblBaseX, lblBaseY, s, op,
                                                 hasWt ? hLbl : nullptr, innerClip)) {
                    return false;
                }
            }
            if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
                return false;
        }

        bool nextHasScrollClip = hasScrollClip;
        Rect nextScrollClip = scrollClip;
        CollageClip nextScrollRoundedClip = scrollRoundedClip;
        if (Panel_kind(panel) == PANEL_KIND_SCROLL) {
            nextHasScrollClip = true;
            nextScrollClip = innerClip;
            nextScrollRoundedClip = innerRoundedClip;
        }

        i32 n = Panel_childCount(panel);
        if (childF.pointer && n > 0) {
            if (!dstGi)
                return false;

            CompositorFilterParams cp = panelFilterToParams(childF, s);
            i32 cpad = (i32) ceilf(cp.blurRadius) + 2;
            i32 tw = (i32) Image_width(target);
            i32 th = (i32) Image_height(target);
            i32 cx0 = (i32) floorf(sr.x) - cpad;
            i32 cy0 = (i32) floorf(sr.y) - cpad;
            i32 cx1 = (i32) ceilf(sr.x + sr.width) + cpad;
            i32 cy1 = (i32) ceilf(sr.y + sr.height) + cpad;
            if (cx0 < 0)
                cx0 = 0;
            if (cy0 < 0)
                cy0 = 0;
            if (cx1 > tw)
                cx1 = tw;
            if (cy1 > th)
                cy1 = th;
            if (cx1 > cx0 && cy1 > cy0) {
                GraphicsImage childImg = GraphicsImage(
                    g, frameArena, (u32) (cx1 - cx0), (u32) (cy1 - cy0), PIXEL_FORMAT_RGBA8_UNORM);
                if (!GraphicsImage_isValid(&childImg))
                    return false;

                Image *childTarget = GraphicsImage_image(&childImg);
                Graphics_setTarget(g, childTarget);
                if (!Graphics_clear(g, 0u)) {
                    Graphics_setTarget(g, target);
                    return false;
                }

                bool ok = panelRenderChildrenSorted(panel, batch, textBatch, g, assetArena, frameArena,
                                                    childTarget, Rect_0(), CollageClip_0(),
                                                    false, Rect_0(), CollageClip_0(), baseScale,
                                                    shiftX - (f32) cx0, shiftY - (f32) cy0, op);
                Graphics_setTarget(g, target);
                if (!ok)
                    return false;

                if (!Compositor_compositeLayer(g, frameArena, dstGi, &childImg,
                                               cx0, cy0, sr, cr, innerClip,
                                               (u32) BLEND_NORMAL, cp)) {
                    return false;
                }
            }
        } else if (n > 0) {
            if (!panelRenderChildrenSorted(panel, batch, textBatch, g, assetArena, frameArena,
                                           target, innerClip, innerRoundedClip,
                                           nextHasScrollClip, nextScrollClip, nextScrollRoundedClip,
                                           baseScale, shiftX, shiftY, op)) {
                return false;
            }
        }
    } else if (hasScrollClip && panelSubtreeHasOverridePlacement(panel)) {
        i32 n = Panel_childCount(panel);
        if (n > 0) {
            if (!panelRenderChildrenSorted(panel, batch, textBatch, g, assetArena, frameArena,
                                           target, innerClip, innerRoundedClip,
                                           hasScrollClip, scrollClip, scrollRoundedClip,
                                           baseScale, shiftX, shiftY, op)) {
                return false;
            }
        }
    }

    bool resizeBlocked = Panel_resizeAsField(panel) == ELEMENT_RESIZE_SCALE
        ? Panel_lockScaleField(panel)
        : Panel_lockSizeField(panel);
    bool showGrip = Panel_resizableField(panel) && !resizeBlocked;
    bool needTopPass = !selfCulled && (hasBorder || Panel_hasBadgeField(panel) || showGrip);
    if (needTopPass) {
        RectBatch_reset(batch);
        RectBatch_setClip(batch, roundedClip);
        if (Panel_hasBadgeField(panel)) {
            f32 brad = Panel_badgeRadiusField(panel) * geomScale;
            Rect bRect = Rect_4(sr.x + Panel_badgeOffX(panel) * geomScale - brad,
                                sr.y + Panel_badgeOffY(panel) * geomScale - brad,
                                brad * 2.0f, brad * 2.0f);
            CornerRadius bCr = CornerRadius(brad);
            u32 bFill = panelScaleAlpha(Panel_badgeFillField(panel), op);
            u32 bBord = panelScaleAlpha(Panel_badgeBorderField(panel), op);
            f32 bStroke = 1.0f * geomScale;
            bool bOk = hasWt
                ? RectBatch_pushRectMatrix(batch, bRect, bCr, bFill, nullptr, bBord,
                                           bStroke, bStroke, bStroke, bStroke, hPx, clip)
                : RectBatch_pushRect(batch, bRect, bCr, bFill, bBord, bStroke, clip);
            if (!bOk)
                return false;
        }
        if (hasBorder) {
            bool pushed = hasWt
                ? RectBatch_pushRectMatrix(batch, sr, cr, 0u, nullptr, borderRGBA,
                                           bTop, bRight, bBottom, bLeft, hPx, clip)
                : RectBatch_pushRectBorderEdges(batch, sr, cr, 0u, borderRGBA,
                                                bTop, bRight, bBottom, bLeft,
                                                0.0f, 0.0f, 0.0f, clip);
            if (!pushed)
                return false;
        }
        if (showGrip && sr.width >= 24.0f * geomScale && sr.height >= 24.0f * geomScale) {
            u32 gripColor = panelScaleAlpha(ColorRGBA_pack(140u, 185u, 245u, hovered ? 235u : 155u), op);
            f32 gx = sr.x + sr.width - 14.0f * geomScale;
            f32 gy = sr.y + sr.height - 14.0f * geomScale;
            Rect gBarH = Rect_4(gx + 2.0f * geomScale, gy + 9.0f * geomScale, 9.0f * geomScale, 2.0f * geomScale);
            Rect gBarV = Rect_4(gx + 9.0f * geomScale, gy + 2.0f * geomScale, 2.0f * geomScale, 9.0f * geomScale);
            Rect gDot = Rect_4(gx + 5.0f * geomScale, gy + 5.0f * geomScale, 2.5f * geomScale, 2.5f * geomScale);
            CornerRadius gCr = CornerRadius(1.0f * geomScale);
            const f32 *gh = hasWt ? hPx : nullptr;
            if (!RectBatch_pushRectMatrix(batch, gBarH, gCr, gripColor, nullptr, 0u, 0.0f, 0.0f, 0.0f, 0.0f, gh, clip) ||
                !RectBatch_pushRectMatrix(batch, gBarV, gCr, gripColor, nullptr, 0u, 0.0f, 0.0f, 0.0f, 0.0f, gh, clip) ||
                !RectBatch_pushRectMatrix(batch, gDot, gCr, gripColor, nullptr, 0u, 0.0f, 0.0f, 0.0f, 0.0f, gh, clip)) {
                return false;
            }
        }
        if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
            return false;
    }
    return true;
}

bool Panel_renderScaled(Panel panel, RectBatch batch, TextBatch textBatch,
                        Graphics g, ImageArena assetArena, ImageArena frameArena,
                        Image *target, Rect clip, f32 scale)
{
    return panelRenderScaledAt(panel, batch, textBatch, g, assetArena, frameArena,
                               target, clip, CollageClip_0(), false, Rect_0(), CollageClip_0(),
                               scale, 0.0f, 0.0f, 1.0f, false);
}

bool Panel_render(Panel panel, RectBatch batch, TextBatch textBatch,
                  Graphics g, ImageArena arena, Image *target, Rect clip) {
    return Panel_renderScaled(panel, batch, textBatch, g, arena, arena, target, clip, 1.0f);
}

/**
 * Renders wireframe debug outlines for panel and its visible subtree:
 * cyan for resolved layout bounds, lime for expanded hitRect bounds, amber
 * for each Label bounding box, and magenta for each individual glyph stamp.
 * @param panel      root Panel of the subtree
 * @param batch      reusable RectBatch  @param g          active Graphics context
 * @param assetArena ImageArena for resolving Label TextAtlases
 * @param frameArena per-frame ImageArena for batch rendering
 * @param target     destination Image
 * @param clip       clip rectangle in target pixels
 * @param scale      backing pixel scale
 * @return true on success
 */
bool Panel_renderWireframeScaled(Panel panel, RectBatch batch, Graphics g,
                                 ImageArena assetArena, ImageArena frameArena,
                                 Image *target, Rect clip, f32 scale)
{
    if (!panel.pointer || !batch.pointer || !g.pointer || !target || !Panel_isVisible(panel))
        return true;

    Rect r = Panel_resolvedRectField(panel);
    if (r.width <= 0.0f || r.height <= 0.0f)
        return true;

    f32 baseScale = scale > 0.0f ? scale : 1.0f;
    f32 childUis = Panel_resolvedUiScaleField(panel);
    f32 s = baseScale * childUis;
    bool hasWt = Panel_hasWorldTransformField(panel);
    if (hasWt && !Panel_homographyInvertibleField(panel))
        return true;

    f32 hPx[9];
    if (hasWt)
        panelMakePixelHomography(panel, baseScale, 0.0f, 0.0f, 1.0f, hPx);

    Rect sr = Rect_4(r.x * baseScale, r.y * baseScale, r.width * baseScale, r.height * baseScale);
    Rect hr = Panel_hitRectField(panel);
    Rect hsr = Rect_4(hr.x * baseScale, hr.y * baseScale, hr.width * baseScale, hr.height * baseScale);
    CornerRadius flat = CornerRadius(0.0f);
    f32 stroke = baseScale > 1.0f ? baseScale : 1.0f;

    RectBatch_reset(batch);
    RectBatch_setClip(batch, CollageClip_0());
    u32 layoutColor = ColorRGBA_pack(56u, 189u, 248u, 200u);
    bool pushed = hasWt
        ? RectBatch_pushRectMatrix(batch, sr, flat, 0u, nullptr, layoutColor,
                                   stroke, stroke, stroke, stroke, hPx, clip)
        : RectBatch_pushRect(batch, sr, flat, 0u, layoutColor, stroke, clip);
    if (!pushed)
        return false;

    bool hitDiffers = fabsf(hr.x - r.x) > 0.25f || fabsf(hr.y - r.y) > 0.25f ||
                      fabsf(hr.width - r.width) > 0.25f || fabsf(hr.height - r.height) > 0.25f;
    if (hitDiffers && hsr.width > 0.0f && hsr.height > 0.0f) {
        u32 hitColor = ColorRGBA_pack(74u, 222u, 128u, 220u);
        bool hOk = hasWt
            ? RectBatch_pushRectMatrix(batch, hsr, flat, 0u, nullptr, hitColor,
                                       stroke, stroke, stroke, stroke, hPx, clip)
            : RectBatch_pushRect(batch, hsr, flat, 0u, hitColor, stroke, clip);
        if (!hOk)
            return false;
    }

    if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
        return false;

    f32 lblBaseX = hasWt ? (r.x / childUis) : (r.x * baseScale) / s;
    f32 lblBaseY = hasWt ? (r.y / childUis) : (r.y * baseScale) / s;
    u32 labelCount = Panel_labelCountField(panel);
    for (u32 i = 0u; i < labelCount; i++) {
        Label lbl = Panel_labelAt(panel, i);
        if (!lbl.pointer || !Label_isVisible(lbl))
            continue;

        TextAtlas atlas = Label_resolveAtlas(lbl, g, assetArena, s);
        RectBatch_reset(batch);
        RectBatch_setClip(batch, CollageClip_0());
        if (!Label_pushWireframe(lbl, batch, atlas, lblBaseX, lblBaseY, s,
                                 hasWt ? hPx : nullptr, clip)) {
            return false;
        }
        if (RectBatch_count(batch) > 0u && !RectBatch_render(batch, g, frameArena, target))
            return false;
    }

    Rect childClip = clip;
    bool cL = Panel_clipLeftField(panel);
    bool cR = Panel_clipRightField(panel);
    bool cU = Panel_clipUpField(panel);
    bool cD = Panel_clipDownField(panel);
    if (cL || cR || cU || cD) {
        Rect sb = hasWt ? Panel_screenBounds(panel) : r;
        Rect sbPx = Rect_4(sb.x * baseScale, sb.y * baseScale, sb.width * baseScale, sb.height * baseScale);
        bool hasClip = clip.width > 0.0f && clip.height > 0.0f;
        f32 x0 = hasClip ? clip.x : 0.0f;
        f32 y0 = hasClip ? clip.y : 0.0f;
        f32 x1 = hasClip ? (clip.x + clip.width) : (f32) Image_width(target);
        f32 y1 = hasClip ? (clip.y + clip.height) : (f32) Image_height(target);
        if (cL && sbPx.x > x0)
            x0 = sbPx.x;
        if (cU && sbPx.y > y0)
            y0 = sbPx.y;
        if (cR && (sbPx.x + sbPx.width) < x1)
            x1 = sbPx.x + sbPx.width;
        if (cD && (sbPx.y + sbPx.height) < y1)
            y1 = sbPx.y + sbPx.height;
        childClip = Rect_4(x0, y0, x1 > x0 ? x1 - x0 : 0.0f, y1 > y0 ? y1 - y0 : 0.0f);
        if (childClip.width <= 0.0f || childClip.height <= 0.0f)
            return true;
    }

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        if (!Panel_renderWireframeScaled(Panel_child(panel, i), batch, g, assetArena, frameArena,
                                         target, childClip, baseScale)) {
            return false;
        }
    }

    return true;
}

/** ---------------------------------------------------------------- Decoupled Event Dispatch */

fn Panel_fireHover(Panel panel, bool hovered) {
    if (!panel.pointer || !Panel_enabledField(panel))
        return;
    i32 slot = mouseEventFindSlot(panel);
    if (slot >= 0 && s_evAdapters[slot].onHovered)
        s_evAdapters[slot].onHovered(panel, hovered, s_evAdapters[slot].userdata);
}

fn Panel_firePress(Panel panel, f32 localX, f32 localY) {
    if (!panel.pointer || !Panel_enabledField(panel))
        return;
    i32 slot = mouseEventFindSlot(panel);
    if (slot >= 0 && s_evAdapters[slot].onPressed)
        s_evAdapters[slot].onPressed(panel, localX, localY, s_evAdapters[slot].userdata);
}

fn Panel_fireRelease(Panel panel, f32 localX, f32 localY) {
    if (!panel.pointer || !Panel_enabledField(panel))
        return;
    i32 slot = mouseEventFindSlot(panel);
    if (slot >= 0 && s_evAdapters[slot].onReleased)
        s_evAdapters[slot].onReleased(panel, localX, localY, s_evAdapters[slot].userdata);
}

fn Panel_fireDrag(Panel panel, f32 dx, f32 dy) {
    if (!panel.pointer || !Panel_enabledField(panel))
        return;
    i32 slot = mouseEventFindSlot(panel);
    if (slot >= 0 && s_evAdapters[slot].onDragged)
        s_evAdapters[slot].onDragged(panel, dx, dy, s_evAdapters[slot].userdata);
}

bool Panel_fireScrollAt(Panel panel, f32 dx, f32 dy, u64 nowMs)
{
    if (!panel.pointer || !Panel_enabledField(panel))
        return false;

    if (Panel_kind(panel) == PANEL_KIND_SCROLL) {
        ScrollPanel sub = ScrollPanel_zero();
        sub.id = panel.id;
        sub.pointer = (ScrollPanelData*) panel.pointer;
        return ScrollPanel_applyWheelAt(sub, dx, dy, nowMs);
    }

    i32 slot = mouseEventFindSlot(panel);
    if (slot < 0 || !s_evAdapters[slot].onScrolled)
        return false;

    return s_evAdapters[slot].onScrolled(panel, dx, dy, s_evAdapters[slot].userdata);
}

bool Panel_fireScroll(Panel panel, f32 dx, f32 dy)
{
    u64 nowMs = NanoTime_now() / 1000000ull;
    return Panel_fireScrollAt(panel, dx, dy, nowMs > 0u ? nowMs : 1u);
}

fn Panel_resetScrollLatches(Panel panel)
{
    if (!panel.pointer)
        return;

    if (Panel_kind(panel) == PANEL_KIND_SCROLL) {
        ScrollPanel sub = ScrollPanel_zero();
        sub.id = panel.id;
        sub.pointer = (ScrollPanelData*) panel.pointer;
        ScrollPanel_resetLatch(sub);
    }

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++)
        Panel_resetScrollLatches(Panel_child(panel, i));
}

fn Panel_fireTextDrag(Panel panel, const TextDragEvent *event) {
    if (!panel.pointer || !event || !Panel_enabledField(panel))
        return;
    i32 slot = mouseEventFindSlot(panel);
    if (slot >= 0 && s_evTextDragFns[slot])
        s_evTextDragFns[slot](panel, event, s_evTextDragUds[slot]);
}

bool Panel_tickTree(Panel panel, f32 dtSeconds) {
    if (!panel.pointer || !Panel_isVisible(panel) || !isfinite(dtSeconds) || dtSeconds <= 0.0f)
        return false;

    bool active = false;
    if (Panel_kind(panel) == PANEL_KIND_SCROLL) {
        ScrollPanel sub = ScrollPanel_zero();
        sub.id = panel.id;
        sub.pointer = (ScrollPanelData*) panel.pointer;
        if (ScrollPanel_onTickStep(sub, dtSeconds))
            active = true;
    } else if (Panel_kind(panel) == PANEL_KIND_PROGRESS_BAR ||
               Panel_kind(panel) == PANEL_KIND_SLIDER) {
        ProgressBar sub = ProgressBar_zero();
        sub.id = panel.id;
        sub.pointer = (ProgressBarData*) panel.pointer;
        if (ProgressBar_onTickStep(sub, dtSeconds))
            active = true;
    }

    PanelTickFn cb = Panel_onTickFn(panel);
    if (cb && cb(panel, dtSeconds, Panel_onTickData(panel)))
        active = true;

    if (Panel_isVisible(panel)) {
        u32 animImgCount = Panel_imageCountField(panel);
        for (u32 i = 0u; i < animImgCount; i++) {
            PanelImageSlot slot = Panel_imageAt(panel, i);
            if (!slot.anim.pointer || AnimatedImage_frameCount(slot.anim) <= 1u)
                continue;

            active = true;
            slot.animElapsedMs += dtSeconds * 1000.0f;
            u32 count = AnimatedImage_frameCount(slot.anim);
            u32 delay = AnimatedImage_frameDelayMs(slot.anim, slot.animFrame);
            if (delay == 0u)
                delay = 100u;

            while (slot.animElapsedMs >= (f32) delay) {
                slot.animElapsedMs -= (f32) delay;
                slot.animFrame = (slot.animFrame + 1u) % count;
                delay = AnimatedImage_frameDelayMs(slot.anim, slot.animFrame);
                if (delay == 0u)
                    delay = 100u;

                slot.image = AnimatedImage_frame(slot.anim, slot.animFrame);
            }
            Panel_setImageAtField(panel, i, slot);
        }
    }

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        if (Panel_tickTree(Panel_child(panel, i), dtSeconds))
            active = true;
    }

    return active;
}

/**
 * Recursively synchronizes reactive-bound Labels across the panel subtree.
 * Re-syncs Button auto-sizing and caption centering when a Button's caption
 * updates from a reactive variable.
 * @param panel root Panel of the subtree
 * @return true if any Label in the subtree updated
 */
bool Panel_syncReactiveTree(Panel panel)
{
    if (!panel.pointer)
        return false;

    bool changed = false;
    u32 lc = Panel_labelCountField(panel);
    for (u32 i = 0u; i < lc; i++) {
        if (Label_syncReactive(Panel_labelAt(panel, i)))
            changed = true;
    }

    if (changed && Panel_kind(panel) == PANEL_KIND_BUTTON) {
        Button sub = Button_zero();
        sub.id = panel.id;
        sub.pointer = (ButtonData*) panel.pointer;
        Button_syncReactiveLayout(sub);
    }

    if (Panel_kind(panel) == PANEL_KIND_SLIDER) {
        Slider sub = Slider_zero();
        sub.id = panel.id;
        sub.pointer = (SliderData*) panel.pointer;
        if (Slider_syncReactive(sub))
            changed = true;
    } else if (Panel_kind(panel) == PANEL_KIND_PROGRESS_BAR) {
        ProgressBar sub = ProgressBar_zero();
        sub.id = panel.id;
        sub.pointer = (ProgressBarData*) panel.pointer;
        if (ProgressBar_syncReactive(sub))
            changed = true;
    }

    i32 n = Panel_childCount(panel);
    for (i32 i = 0; i < n; i++) {
        if (Panel_syncReactiveTree(Panel_child(panel, i)))
            changed = true;
    }

    return changed;
}
