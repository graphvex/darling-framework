/** darling/panel/scroll_panel.c -- clipped viewport ScrollPanel backed by ramon ScrollPhysics. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"
#include "ramon/move/scroll_physics.h"
#include "time/nanotime.h"

#include <math.h>
#include <string.h>

#define SCROLL_DEFAULT_THUMB_THICKNESS 10.0f
#define SCROLL_DEFAULT_THUMB_RADIUS    5.0f
#define SCROLL_DEFAULT_THUMB_INSET     4.0f
#define SCROLL_MIN_THUMB_LENGTH        28.0f
#define SCROLL_CHAIN_LATCH_MS          260u

_Static_assert(offsetof(ScrollPanelData, base) == 0, "ScrollPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ScrollPanel ============================================================================
 * Clipped viewport ScrollPanel inheriting ContentPanel at offset 0. Clipping
 * belongs strictly to the base ScrollPanel viewport Panel, never to internal
 * wrappers, and content is never scaled or distorted. All scroll velocity,
 * inertia damping, rubber-band resistance, 2x active backward return,
 * inertia-into-edge bounce, and critically-damped spring recovery are owned
 * by graphvex/ramon's ScrollPhysics. Horizontal and vertical axes each carry
 * an explicit AUTO, ON, or OFF ScrollAxisPolicy.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScrollPanel (panel/scroll_panel.c)
 * ============================================================================
 * Manages base clipped viewport, unclipped contentHost, mounted user content,
 * rounded scrollthumb Panels, per-axis AUTO/ON/OFF policies, and an owned
 * ramon ScrollPhysics controller.
 *
 * --CONSTRUCTORS-------------------------
 * public   ScrollPanel(...)                     0/1/2-arity viewport constructors
 *
 * --FUNCTIONS----------------------------
 * public   ScrollPanel_destroy                  tears down viewport and ScrollPhysics public   ScrollPanel_setContent               mounts scrollable content inside contentHost
 * public   ScrollPanel_setOffset/scrollBy       sets/nudges scrollable origin via ramon
 * public   ScrollPanel_applyWheel/At            routes wheel delta into ramon with edge latch
 * public   ScrollPanel_resetLatch               clears nested scroll gesture latch
 * public   ScrollPanel_step                     advances ramon ScrollPhysics by dt
 * public   ScrollPanel_revalidate               syncs content size, bounds, and thumbs
 *
 * --GETTERS------------------------------
 * public   ScrollPanel_panel/content            viewport and content Panel handles
 * public   ScrollPanel_physics                  borrowed ramon ScrollPhysics handle
 * public   ScrollPanel_horizontalScroll/verticalScroll  per-axis AUTO/ON/OFF policy
 * public   ScrollPanel_horizontalThumb/verticalThumb    scrollthumb Panel handles
 * public   ScrollPanel_keystone                 active ScrollKeystone preset
 * public   ScrollPanel_velocityX/Y              current ramon velocity
 * public   ScrollPanel_overshootX/Y             current ramon rubber-band overshoot
 *
 * --SETTERS------------------------------
 * public   ScrollPanel_setHorizontalScroll      sets horizontal AUTO/ON/OFF policy
 * public   ScrollPanel_setVerticalScroll        sets vertical AUTO/ON/OFF policy
 * public   ScrollPanel_setKeystone              selects DEADSTOP/BLIT/STRETCH/INERTIA
 * public   ScrollPanel_setScrollFriction        forwards friction to ramon ScrollPhysics public   ScrollPanel_setScrollAcceleration    forwards acceleration to ramon ScrollPhysics public   ScrollPanel_setThumbThickness/Radius/Color/Inset  thumb appearance
 * ============================================================================
 */

;;LAYERS
/**
 * <scrollthumbs (horizontal and vertical)>
 * <children>
 * <panel>
 */

;;GETTER
static Panel ScrollPanel_viewportField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = s.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static ScrollPhysics ScrollPanel_physicsField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return ScrollPhysics_zero();

    return (*d).physics;
}

;;SETTER
static fn ScrollPanel_setPhysicsField(ScrollPanel s, ScrollPhysics phys)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).physics = phys;
}

;;GETTER
static ScrollAxisPolicy ScrollPanel_horizPolicyField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_AXIS_AUTO;

    return (*d).horizontalScroll;
}

;;SETTER
static fn ScrollPanel_setHorizPolicyField(ScrollPanel s, ScrollAxisPolicy p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).horizontalScroll = p;
}

;;GETTER
static ScrollAxisPolicy ScrollPanel_vertPolicyField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_AXIS_AUTO;

    return (*d).verticalScroll;
}

;;SETTER
static fn ScrollPanel_setVertPolicyField(ScrollPanel s, ScrollAxisPolicy p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).verticalScroll = p;
}

;;GETTER
static u64 ScrollPanel_lastActiveMsField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).lastScrollActiveMs;
}

;;GETTER
static i8 ScrollPanel_lastDirXField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0;

    return (*d).lastScrollDirX;
}

;;GETTER
static i8 ScrollPanel_lastDirYField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0;

    return (*d).lastScrollDirY;
}

;;SETTER
static fn ScrollPanel_setLatchFields(ScrollPanel s, u64 ms, i8 dirX, i8 dirY)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).lastScrollActiveMs = ms;
    (*d).lastScrollDirX = dirX;
    (*d).lastScrollDirY = dirY;
}

;;GETTER
static Panel ScrollPanel_contentHostField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).contentHost;
}

;;SETTER
static fn ScrollPanel_setContentHostField(ScrollPanel s, Panel p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).contentHost = p;
}

;;GETTER
static Panel ScrollPanel_contentField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).content;
}

;;SETTER
static fn ScrollPanel_setContentField(ScrollPanel s, Panel p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).content = p;
}

;;GETTER
static Panel ScrollPanel_hThumbField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).hThumb;
}

;;SETTER
static fn ScrollPanel_setHThumbField(ScrollPanel s, Panel p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).hThumb = p;
}

;;GETTER
static Panel ScrollPanel_vThumbField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).vThumb;
}

;;SETTER
static fn ScrollPanel_setVThumbField(ScrollPanel s, Panel p)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).vThumb = p;
}

;;GETTER
static f32 ScrollPanel_viewWField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).viewW;
}

;;GETTER
static f32 ScrollPanel_viewHField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).viewH;
}

;;SETTER
static fn ScrollPanel_setViewFields(ScrollPanel s, f32 w, f32 h)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).viewW = w > 0.0f ? w : 0.0f;
    (*d).viewH = h > 0.0f ? h : 0.0f;
}

;;GETTER
static f32 ScrollPanel_contentWField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentW;
}

;;GETTER
static f32 ScrollPanel_contentHField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentH;
}

;;SETTER
static fn ScrollPanel_setContentSizeFields(ScrollPanel s, f32 w, f32 h)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).contentW = w > 0.0f ? w : 0.0f;
    (*d).contentH = h > 0.0f ? h : 0.0f;
}

;;GETTER
static f32 ScrollPanel_minContentWField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).minContentW;
}

;;GETTER
static f32 ScrollPanel_minContentHField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).minContentH;
}

;;SETTER
static fn ScrollPanel_setMinContentFields(ScrollPanel s, f32 w, f32 h)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).minContentW = w > 0.0f ? w : 0.0f;
    (*d).minContentH = h > 0.0f ? h : 0.0f;
}

;;GETTER
static ScrollKeystone ScrollPanel_keystoneField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_KEYSTONE_DEADSTOP;

    return (*d).keystone;
}

;;SETTER
static fn ScrollPanel_setKeystoneField(ScrollPanel s, ScrollKeystone k)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).keystone = k;
}

;;GETTER
static f32 ScrollPanel_thumbThicknessField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_DEFAULT_THUMB_THICKNESS;

    return (*d).thumbThickness;
}

;;SETTER
static fn ScrollPanel_setThumbThicknessField(ScrollPanel s, f32 t)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).thumbThickness = t > 1.0f ? t : 1.0f;
}

;;GETTER
static f32 ScrollPanel_thumbRadiusField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_DEFAULT_THUMB_RADIUS;

    return (*d).thumbRadius;
}

;;SETTER
static fn ScrollPanel_setThumbRadiusField(ScrollPanel s, f32 r)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).thumbRadius = r >= 0.0f ? r : 0.0f;
}

;;GETTER
static f32 ScrollPanel_thumbInsetField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SCROLL_DEFAULT_THUMB_INSET;

    return (*d).thumbInset;
}

;;SETTER
static fn ScrollPanel_setThumbInsetField(ScrollPanel s, f32 inset)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).thumbInset = inset >= 0.0f ? inset : 0.0f;
}

;;GETTER
static u32 ScrollPanel_thumbColorField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(148u, 174u, 214u, 190u);

    return (*d).thumbColorRGBA;
}

;;SETTER
static fn ScrollPanel_setThumbColorField(ScrollPanel s, u32 rgba)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).thumbColorRGBA = rgba;
}

;;GETTER
static bool ScrollPanel_fitWidthField(ScrollPanel s)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).fitWidth;
}

;;SETTER
static fn ScrollPanel_setFitWidthField(ScrollPanel s, bool v)
{
    ScrollPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).fitWidth = v;
}

static fn scrollSyncPhysicsBounds(ScrollPanel s)
{
    ScrollPhysics phys = ScrollPanel_physicsField(s);
    if (!s.pointer || !phys.pointer)
        return;

    ScrollPhysics_setBounds(phys, ScrollPanel_maxX(s), ScrollPanel_maxY(s));
}

static fn scrollSyncThumbs(ScrollPanel s)
{
    if (!s.pointer)
        return;

    f32 vw = ScrollPanel_viewWField(s);
    f32 vh = ScrollPanel_viewHField(s);
    f32 cw = ScrollPanel_contentWField(s);
    f32 ch = ScrollPanel_contentHField(s);
    f32 mx = ScrollPanel_maxX(s);
    f32 my = ScrollPanel_maxY(s);
    ScrollAxisPolicy hp = ScrollPanel_horizPolicyField(s);
    ScrollAxisPolicy vpPol = ScrollPanel_vertPolicyField(s);
    bool showX = (hp != SCROLL_AXIS_OFF) && (mx > 0.0f || hp == SCROLL_AXIS_ON) && vw > 0.0f && cw > 0.0f;
    bool showY = (vpPol != SCROLL_AXIS_OFF) && (my > 0.0f || vpPol == SCROLL_AXIS_ON) && vh > 0.0f && ch > 0.0f;

    ScrollPhysicsSnapshot snap = ScrollPhysics_snapshot(ScrollPanel_physicsField(s));
    f32 thick = ScrollPanel_thumbThicknessField(s);
    f32 rad = ScrollPanel_thumbRadiusField(s);
    f32 inset = ScrollPanel_thumbInsetField(s);
    u32 color = ScrollPanel_thumbColorField(s);
    f32 cornerReserve = (showX && showY) ? (thick + inset) : 0.0f;

    Panel hThumb = ScrollPanel_hThumbField(s);
    if (hThumb.pointer) {
        Panel_setVisible(hThumb, showX);
        if (showX) {
            f32 trackLen = vw - inset * 2.0f - cornerReserve;
            if (trackLen < SCROLL_MIN_THUMB_LENGTH)
                trackLen = SCROLL_MIN_THUMB_LENGTH;

            f32 ratioX = cw > vw ? (vw / cw) : 1.0f;
            f32 thumbW = trackLen * ratioX;
            if (fabsf(snap.overshootX) > 1e-3f && vw > 1.0f)
                thumbW = thumbW / (1.0f + fabsf(snap.overshootX) / (vw * 0.6f));

            if (thumbW < SCROLL_MIN_THUMB_LENGTH * 0.55f)
                thumbW = SCROLL_MIN_THUMB_LENGTH * 0.55f;

            if (thumbW > trackLen)
                thumbW = trackLen;

            f32 travel = trackLen - thumbW;
            f32 t = mx > 0.0f ? (snap.offsetX / mx) : 0.0f;
            f32 tx = inset + travel * t;
            f32 ty = vh - thick - inset;
            Panel_setSize(hThumb, thumbW, thick);
            Panel_setLocation(hThumb, tx, ty);
            Panel_setRadius(hThumb, rad);
            Panel_setBackground(hThumb, color);
        }
    }

    Panel vThumb = ScrollPanel_vThumbField(s);
    if (vThumb.pointer) {
        Panel_setVisible(vThumb, showY);
        if (showY) {
            f32 trackLen = vh - inset * 2.0f - cornerReserve;
            if (trackLen < SCROLL_MIN_THUMB_LENGTH)
                trackLen = SCROLL_MIN_THUMB_LENGTH;

            f32 ratioY = ch > vh ? (vh / ch) : 1.0f;
            f32 thumbH = trackLen * ratioY;
            if (fabsf(snap.overshootY) > 1e-3f && vh > 1.0f)
                thumbH = thumbH / (1.0f + fabsf(snap.overshootY) / (vh * 0.6f));

            if (thumbH < SCROLL_MIN_THUMB_LENGTH * 0.55f)
                thumbH = SCROLL_MIN_THUMB_LENGTH * 0.55f;

            if (thumbH > trackLen)
                thumbH = trackLen;

            f32 travel = trackLen - thumbH;
            f32 t = my > 0.0f ? (snap.offsetY / my) : 0.0f;
            f32 tx = vw - thick - inset;
            f32 ty = inset + travel * t;
            Panel_setSize(vThumb, thick, thumbH);
            Panel_setLocation(vThumb, tx, ty);
            Panel_setRadius(vThumb, rad);
            Panel_setBackground(vThumb, color);
        }
    }
}

static fn scrollApplyToPanels(ScrollPanel s)
{
    Panel vp = ScrollPanel_viewportField(s);
    f32 vw = ScrollPanel_viewWField(s);
    f32 vh = ScrollPanel_viewHField(s);
    if (vp.pointer)
        Panel_setClipsChildren(vp, true);

    Panel host = ScrollPanel_contentHostField(s);
    if (host.pointer) {
        Panel_setLayoutSize(host, vw, vh);
        Panel_setLayoutLocation(host, 0.0f, 0.0f);
        Panel_setClipsChildren(host, false);
        Panel_setAnchor(host, PART_TOP_LEFT);
        Panel_setPivot(host, PART_TOP_LEFT);
        Panel_setScale(host, 1.0f, 1.0f);
    }

    ScrollPhysicsSnapshot snap = ScrollPhysics_snapshot(ScrollPanel_physicsField(s));
    Panel content = ScrollPanel_contentField(s);
    if (content.pointer) {
        f32 ox = snap.offsetX + snap.overshootX;
        f32 oy = snap.offsetY + snap.overshootY;
        if (ScrollPanel_keystoneField(s) == SCROLL_KEYSTONE_BLIT) {
            ox = floorf(ox + 0.5f);
            oy = floorf(oy + 0.5f);
        }
        Panel_setAnchor(content, PART_TOP_LEFT);
        Panel_setPivot(content, PART_TOP_LEFT);
        Panel_setLocation(content, -ox, -oy);
    }
    scrollSyncThumbs(s);
}

static fn scrollOnHThumbDrag([[maybe_unused]] Panel panel, f32 dx, [[maybe_unused]] f32 dy, any userdata)
{
    ScrollPanel s = ScrollPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (ScrollPanelData*) userdata;
    if (!s.pointer)
        return;

    f32 mx = ScrollPanel_maxX(s);
    f32 vw = ScrollPanel_viewWField(s);
    f32 cw = ScrollPanel_contentWField(s);
    if (mx <= 0.0f || vw <= 0.0f || cw <= 0.0f) {
        scrollSyncThumbs(s);
        return;
    }

    f32 thick = ScrollPanel_thumbThicknessField(s);
    f32 inset = ScrollPanel_thumbInsetField(s);
    f32 cornerReserve = ScrollPanel_canScrollY(s) ? (thick + inset) : 0.0f;
    f32 trackLen = vw - inset * 2.0f - cornerReserve;
    if (trackLen < SCROLL_MIN_THUMB_LENGTH)
        trackLen = SCROLL_MIN_THUMB_LENGTH;

    f32 thumbW = trackLen * (vw / cw);
    if (thumbW < SCROLL_MIN_THUMB_LENGTH)
        thumbW = SCROLL_MIN_THUMB_LENGTH;

    if (thumbW > trackLen)
        thumbW = trackLen;

    f32 travel = trackLen - thumbW;
    if (travel > 1e-4f)
        ScrollPanel_scrollBy(s, dx * (mx / travel), 0.0f);
    else
        scrollSyncThumbs(s);
}

static fn scrollOnVThumbDrag([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dx, f32 dy, any userdata)
{
    ScrollPanel s = ScrollPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (ScrollPanelData*) userdata;
    if (!s.pointer)
        return;

    f32 my = ScrollPanel_maxY(s);
    f32 vh = ScrollPanel_viewHField(s);
    f32 ch = ScrollPanel_contentHField(s);
    if (my <= 0.0f || vh <= 0.0f || ch <= 0.0f) {
        scrollSyncThumbs(s);
        return;
    }

    f32 thick = ScrollPanel_thumbThicknessField(s);
    f32 inset = ScrollPanel_thumbInsetField(s);
    f32 cornerReserve = ScrollPanel_canScrollX(s) ? (thick + inset) : 0.0f;
    f32 trackLen = vh - inset * 2.0f - cornerReserve;
    if (trackLen < SCROLL_MIN_THUMB_LENGTH)
        trackLen = SCROLL_MIN_THUMB_LENGTH;

    f32 thumbH = trackLen * (vh / ch);
    if (thumbH < SCROLL_MIN_THUMB_LENGTH)
        thumbH = SCROLL_MIN_THUMB_LENGTH;

    if (thumbH > trackLen)
        thumbH = trackLen;

    f32 travel = trackLen - thumbH;
    if (travel > 1e-4f)
        ScrollPanel_scrollBy(s, 0.0f, dy * (my / travel));
    else
        scrollSyncThumbs(s);
}

static fn scrollOnCleanup([[maybe_unused]] Panel panel, any userdata)
{
    ScrollPanel s = ScrollPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (ScrollPanelData*) userdata;
    if (!s.pointer)
        return;

    ScrollPhysics phys = ScrollPanel_physicsField(s);
    if (phys.pointer) {
        ScrollPhysics_destroy(&phys);
        ScrollPhysics emptyPhys;
        emptyPhys.id = 0;
        emptyPhys.pointer = nullptr;
        ScrollPanel_setPhysicsField(s, emptyPhys);
    }
}

bool ScrollPanel_onTickStep(ScrollPanel scroll, f32 dtSeconds)
{
    return ScrollPanel_step(scroll, dtSeconds);
}

static f32 scrollMeasureContentHeight(Panel content)
{
    if (!content.pointer)
        return 0.0f;

    PanelKind k = Panel_kind(content);
    if (k == PANEL_KIND_FLEX) {
        f32 fh = 0.0f;
        FlexPanel _h = FlexPanel_zero();
        _h.id = TYPE_BYTE_ARRAY;
        _h.pointer = (FlexPanelData*) content.pointer;
        FlexPanel_contentExtent(_h, nullptr, &fh);
        return fh;
    }

    if (k == PANEL_KIND_MARKDOWN || k == PANEL_KIND_LIST || k == PANEL_KIND_COLLAPSE_LIST)
        return Panel_height(content);

    f32 reqH = 0.0f;
    i32 n = Panel_childCount(content);
    for (i32 i = 0; i < n; i++) {
        Panel child = Panel_child(content, i);
        if (!child.pointer || !Panel_isVisible(child) || Panel_overridePlacement(child))
            continue;

        if (Panel_kind(child) == PANEL_KIND_FLEX && Panel_fillsParent(child)) {
            f32 fh = 0.0f;
            FlexPanel _h = FlexPanel_zero();
            _h.id = TYPE_BYTE_ARRAY;
            _h.pointer = (FlexPanelData*) child.pointer;
            FlexPanel_contentExtent(_h, nullptr, &fh);
            if (fh > reqH)
                reqH = fh;
        }
    }
    return reqH;
}

static fn scrollSyncFitBounds(ScrollPanel s)
{
    Panel content = ScrollPanel_contentField(s);
    if (!s.pointer || !content.pointer || !ScrollPanel_fitWidthField(s))
        return;

    f32 vw = ScrollPanel_viewWField(s);
    f32 vh = ScrollPanel_viewHField(s);
    f32 minW = ScrollPanel_minContentWField(s);
    f32 minH = ScrollPanel_minContentHField(s);
    f32 reqH = scrollMeasureContentHeight(content);
    f32 targetW = vw > minW ? vw : minW;
    f32 baseH = vh > minH ? vh : minH;
    f32 targetH = reqH > baseH ? reqH : baseH;
    if (targetW > 0.0f && targetH > 0.0f) {
        Panel_setSize(content, targetW, targetH);
        ScrollPanel_setContentSizeFields(s, targetW, targetH);
    }
}

fn ScrollPanel_onResolveLayout(ScrollPanel s, Rect resolvedRect)
{
    if (!s.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    if (resolvedRect.width == ScrollPanel_viewWField(s) &&
        resolvedRect.height == ScrollPanel_viewHField(s)) {
        return;
    }

    ScrollPanel_setViewFields(s, resolvedRect.width, resolvedRect.height);
    Panel host = ScrollPanel_contentHostField(s);
    if (host.pointer)
        Panel_setLayoutSize(host, resolvedRect.width, resolvedRect.height);

    scrollSyncFitBounds(s);
    scrollSyncPhysicsBounds(s);
    scrollApplyToPanels(s);
}

bool ScrollPanel_onPostResolveLayout(ScrollPanel s)
{
    Panel content = ScrollPanel_contentField(s);
    if (!s.pointer || !content.pointer)
        return false;

    f32 curW = ScrollPanel_contentWField(s);
    f32 curH = ScrollPanel_contentHField(s);
    f32 targetW = curW;
    f32 targetH = curH;

    if (ScrollPanel_fitWidthField(s)) {
        f32 vw = ScrollPanel_viewWField(s);
        f32 vh = ScrollPanel_viewHField(s);
        f32 minW = ScrollPanel_minContentWField(s);
        f32 minH = ScrollPanel_minContentHField(s);
        f32 reqH = scrollMeasureContentHeight(content);
        targetW = vw > minW ? vw : minW;
        f32 baseH = vh > minH ? vh : minH;
        targetH = reqH > baseH ? reqH : baseH;
        if (targetW <= 0.0f || targetH <= 0.0f)
            return false;

        if (fabsf(targetW - curW) <= 0.5f && fabsf(targetH - curH) <= 0.5f)
            return false;

        Panel_setSize(content, targetW, targetH);
        ScrollPanel_setContentSizeFields(s, targetW, targetH);
    } else {
        targetW = Panel_width(content);
        targetH = Panel_height(content);
        if (targetW <= 0.0f || targetH <= 0.0f)
            return false;

        if (fabsf(targetW - curW) <= 0.5f && fabsf(targetH - curH) <= 0.5f)
            return false;

        ScrollPanel_setContentSizeFields(s, targetW, targetH);
    }

    scrollSyncPhysicsBounds(s);
    scrollApplyToPanels(s);
    return true;
}

static ScrollPanel ScrollPanel_init(f32 viewW, f32 viewH)
{
    ScrollPanelData *d = (ScrollPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ScrollPanelData));
    if (!d)
        return ScrollPanel_zero();

    memset(d, 0, sizeof(ScrollPanelData));
    ScrollPanel s = ScrollPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = d;
    Panel vp = ScrollPanel_viewportField(s);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(vp)), viewW, viewH, PanelHandler_fromScroll(s))) {
        MemoryArena_free(Darling_arena(), s.pointer);
        return ScrollPanel_zero();
    }

    ScrollPhysics phys = ScrollPhysics();
    Panel host = Panel(viewW, viewH);
    Panel defaultContent = Panel(viewW, viewH);
    Panel hThumb = Panel(SCROLL_MIN_THUMB_LENGTH, SCROLL_DEFAULT_THUMB_THICKNESS);
    Panel vThumb = Panel(SCROLL_DEFAULT_THUMB_THICKNESS, SCROLL_MIN_THUMB_LENGTH);
    if (!phys.pointer || !host.pointer || !defaultContent.pointer || !hThumb.pointer || !vThumb.pointer) {
        ScrollPhysics_destroy(&phys);
        Panel_destroy(&vThumb);
        Panel_destroy(&hThumb);
        Panel_destroy(&defaultContent);
        Panel_destroy(&host);
        Panel_destroy(&vp);
        return ScrollPanel_zero();
    }

    Panel_setClipsChildren(vp, true);
    Panel_setRadius(vp, 6.0f);
    Panel_setBackground(vp, ColorRGBA_pack(16u, 21u, 33u, 255u));
    Panel_setBorder(vp, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.5f);

    Panel_setBackground(host, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setClipsChildren(host, false);

    Panel_setBackground(defaultContent, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setRadius(defaultContent, 0.0f);
    Panel_setClipsChildren(defaultContent, false);

    Panel_setVisible(hThumb, false);
    Panel_setDraggable(hThumb, true);
    Panel_onDrag(hThumb, scrollOnHThumbDrag, s.pointer);

    Panel_setVisible(vThumb, false);
    Panel_setDraggable(vThumb, true);
    Panel_onDrag(vThumb, scrollOnVThumbDrag, s.pointer);

    if (!Panel_add(host, defaultContent) || !Panel_add(vp, host) ||
        !Panel_add(vp, hThumb) || !Panel_add(vp, vThumb)) {
        ScrollPhysics_destroy(&phys);
        Panel_destroy(&vp);
        return ScrollPanel_zero();
    }

    ScrollPanel_setPhysicsField(s, phys);
    ScrollPanel_setContentHostField(s, host);
    ScrollPanel_setContentField(s, defaultContent);
    ScrollPanel_setContentSizeFields(s, viewW, viewH);
    ScrollPanel_setMinContentFields(s, viewW, viewH);
    ScrollPanel_setHThumbField(s, hThumb);
    ScrollPanel_setVThumbField(s, vThumb);
    ScrollPanel_setViewFields(s, viewW, viewH);
    ScrollPanel_setKeystoneField(s, SCROLL_KEYSTONE_DEADSTOP);
    ScrollPanel_setHorizPolicyField(s, SCROLL_AXIS_AUTO);
    ScrollPanel_setVertPolicyField(s, SCROLL_AXIS_AUTO);
    ScrollPanel_setThumbThicknessField(s, SCROLL_DEFAULT_THUMB_THICKNESS);
    ScrollPanel_setThumbRadiusField(s, SCROLL_DEFAULT_THUMB_RADIUS);
    ScrollPanel_setThumbInsetField(s, SCROLL_DEFAULT_THUMB_INSET);
    ScrollPanel_setThumbColorField(s, ColorRGBA_pack(148u, 174u, 214u, 190u));
    ScrollPanel_setLatchFields(s, 0u, 0, 0);
    Panel_setOnCleanup(vp, scrollOnCleanup, s.pointer);
    return s;
}

;;CONSTRUCTOR
ScrollPanel ScrollPanel_0()
{
    return ScrollPanel_init(300.0f, 200.0f);
}

;;CONSTRUCTOR
ScrollPanel ScrollPanel_1(f32 viewSize)
{
    return ScrollPanel_init(viewSize, viewSize);
}

;;CONSTRUCTOR
ScrollPanel ScrollPanel_2(f32 viewW, f32 viewH)
{
    return ScrollPanel_init(viewW, viewH);
}

;;DECONSTRUCT
fn ScrollPanel_destroy(ScrollPanel *scroll)
{
    if (!scroll)
        return;

    Panel vp = ScrollPanel_viewportField(*scroll);
    if (!Panel_parent(vp).pointer && !Panel_isOwnedByFrame(vp))
        Panel_destroy(&vp);
}

Panel ScrollPanel_panel(ScrollPanel scroll)
{
    return ScrollPanel_viewportField(scroll);
}

Panel ScrollPanel_content(ScrollPanel scroll)
{
    return ScrollPanel_contentField(scroll);
}

Panel ScrollPanel_horizontalThumb(ScrollPanel scroll)
{
    return ScrollPanel_hThumbField(scroll);
}

Panel ScrollPanel_verticalThumb(ScrollPanel scroll)
{
    return ScrollPanel_vThumbField(scroll);
}

ScrollPhysics ScrollPanel_physics(ScrollPanel scroll)
{
    return ScrollPanel_physicsField(scroll);
}

bool ScrollPanel_setContent(ScrollPanel scroll, Panel content)
{
    if (!scroll.pointer || !content.pointer)
        return false;

    Panel host = ScrollPanel_contentHostField(scroll);
    Panel prev = ScrollPanel_contentField(scroll);
    bool changing = (prev.pointer != content.pointer);
    if (prev.pointer && changing) {
        if (ScrollPanel_fitWidthField(scroll)) {
            f32 prevMinW = ScrollPanel_minContentWField(scroll);
            f32 prevMinH = ScrollPanel_minContentHField(scroll);
            if (prevMinW > 0.0f && prevMinH > 0.0f)
                Panel_setSize(prev, prevMinW, prevMinH);
        }
        Panel_setVisible(prev, false);
    }
    if (Panel_parent(content).pointer != host.pointer) {
        if (!Panel_add(host, content))
            return false;
    }

    Panel_setFillParent(content, false);
    Panel_setSticky(content, 0u);
    Panel_setVisible(content, true);
    if (changing) {
        f32 minW = Panel_minWidth(content) > 0.0f ? Panel_minWidth(content) : Panel_width(content);
        f32 minH = Panel_minHeight(content) > 0.0f ? Panel_minHeight(content) : Panel_height(content);
        ScrollPanel_setContentField(scroll, content);
        ScrollPanel_setMinContentFields(scroll, minW, minH);
    }
    if (ScrollPanel_fitWidthField(scroll))
        scrollSyncFitBounds(scroll);
    else
        ScrollPanel_setContentSizeFields(scroll, Panel_width(content), Panel_height(content));

    scrollSyncPhysicsBounds(scroll);
    ScrollPhysics_stop(ScrollPanel_physicsField(scroll));
    ScrollPanel_setOffset(scroll, 0.0f, 0.0f);
    return true;
}

fn ScrollPanel_setViewportSize(ScrollPanel scroll, f32 w, f32 h)
{
    if (!scroll.pointer)
        return;

    Panel vp = ScrollPanel_viewportField(scroll);
    if (vp.pointer)
        Panel_setSize(vp, w, h);

    ScrollPanel_setViewFields(scroll, w, h);
    scrollSyncFitBounds(scroll);
    scrollSyncPhysicsBounds(scroll);
    scrollApplyToPanels(scroll);
}

fn ScrollPanel_setContentSize(ScrollPanel scroll, f32 w, f32 h)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setMinContentFields(scroll, w, h);
    if (ScrollPanel_fitWidthField(scroll)) {
        scrollSyncFitBounds(scroll);
    } else {
        ScrollPanel_setContentSizeFields(scroll, w, h);
        if (ScrollPanel_contentField(scroll).pointer)
            Panel_setSize(ScrollPanel_contentField(scroll), w, h);
    }
    scrollSyncPhysicsBounds(scroll);
    scrollApplyToPanels(scroll);
}

fn ScrollPanel_setFitWidth(ScrollPanel scroll, bool fitWidth)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setFitWidthField(scroll, fitWidth);
    if (fitWidth) {
        scrollSyncFitBounds(scroll);
        scrollSyncPhysicsBounds(scroll);
        scrollApplyToPanels(scroll);
    }
}

bool ScrollPanel_fitWidth(ScrollPanel scroll)
{
    return ScrollPanel_fitWidthField(scroll);
}

f32 ScrollPanel_viewportWidth(ScrollPanel scroll)
{
    return ScrollPanel_viewWField(scroll);
}

f32 ScrollPanel_viewportHeight(ScrollPanel scroll)
{
    return ScrollPanel_viewHField(scroll);
}

f32 ScrollPanel_contentWidth(ScrollPanel scroll)
{
    return ScrollPanel_contentWField(scroll);
}

f32 ScrollPanel_contentHeight(ScrollPanel scroll)
{
    return ScrollPanel_contentHField(scroll);
}

fn ScrollPanel_setHorizontalScroll(ScrollPanel scroll, ScrollAxisPolicy policy)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setHorizPolicyField(scroll, policy);
    scrollSyncPhysicsBounds(scroll);
    if (policy == SCROLL_AXIS_OFF)
        ScrollPhysics_stop(ScrollPanel_physicsField(scroll));

    scrollApplyToPanels(scroll);
}

ScrollAxisPolicy ScrollPanel_horizontalScroll(ScrollPanel scroll)
{
    return ScrollPanel_horizPolicyField(scroll);
}

fn ScrollPanel_setVerticalScroll(ScrollPanel scroll, ScrollAxisPolicy policy)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setVertPolicyField(scroll, policy);
    scrollSyncPhysicsBounds(scroll);
    if (policy == SCROLL_AXIS_OFF)
        ScrollPhysics_stop(ScrollPanel_physicsField(scroll));

    scrollApplyToPanels(scroll);
}

ScrollAxisPolicy ScrollPanel_verticalScroll(ScrollPanel scroll)
{
    return ScrollPanel_vertPolicyField(scroll);
}

f32 ScrollPanel_maxX(ScrollPanel scroll)
{
    if (!scroll.pointer || ScrollPanel_horizPolicyField(scroll) == SCROLL_AXIS_OFF)
        return 0.0f;

    f32 diff = ScrollPanel_contentWField(scroll) - ScrollPanel_viewWField(scroll);
    return diff > 0.0f ? diff : 0.0f;
}

f32 ScrollPanel_maxY(ScrollPanel scroll)
{
    if (!scroll.pointer || ScrollPanel_vertPolicyField(scroll) == SCROLL_AXIS_OFF)
        return 0.0f;

    f32 diff = ScrollPanel_contentHField(scroll) - ScrollPanel_viewHField(scroll);
    return diff > 0.0f ? diff : 0.0f;
}

bool ScrollPanel_canScrollX(ScrollPanel scroll)
{
    if (!scroll.pointer)
        return false;

    ScrollAxisPolicy p = ScrollPanel_horizPolicyField(scroll);
    if (p == SCROLL_AXIS_OFF)
        return false;

    if (p == SCROLL_AXIS_ON)
        return true;

    return ScrollPanel_maxX(scroll) > 0.0f;
}

bool ScrollPanel_canScrollY(ScrollPanel scroll)
{
    if (!scroll.pointer)
        return false;

    ScrollAxisPolicy p = ScrollPanel_vertPolicyField(scroll);
    if (p == SCROLL_AXIS_OFF)
        return false;

    if (p == SCROLL_AXIS_ON)
        return true;

    return ScrollPanel_maxY(scroll) > 0.0f;
}

fn ScrollPanel_setOffset(ScrollPanel scroll, f32 x, f32 y)
{
    if (!scroll.pointer)
        return;

    scrollSyncPhysicsBounds(scroll);
    ScrollPhysics_setOffset(ScrollPanel_physicsField(scroll), x, y);
    scrollApplyToPanels(scroll);
}

f32 ScrollPanel_getOffsetX(ScrollPanel scroll)
{
    return ScrollPhysics_offsetX(ScrollPanel_physicsField(scroll));
}

f32 ScrollPanel_getOffsetY(ScrollPanel scroll)
{
    return ScrollPhysics_offsetY(ScrollPanel_physicsField(scroll));
}

fn ScrollPanel_scrollBy(ScrollPanel scroll, f32 dx, f32 dy)
{
    if (!scroll.pointer)
        return;

    ScrollPhysicsSnapshot snap = ScrollPhysics_snapshot(ScrollPanel_physicsField(scroll));
    ScrollPanel_setOffset(scroll, snap.offsetX + dx, snap.offsetY + dy);
}

fn ScrollPanel_setKeystone(ScrollPanel scroll, ScrollKeystone keystone)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setKeystoneField(scroll, keystone);
    ScrollPhysics_setMode(ScrollPanel_physicsField(scroll), (ScrollPhysicsMode) keystone);
    scrollApplyToPanels(scroll);
}

ScrollKeystone ScrollPanel_keystone(ScrollPanel scroll)
{
    return ScrollPanel_keystoneField(scroll);
}

fn ScrollPanel_setScrollFriction(ScrollPanel scroll, f32 friction)
{
    if (!scroll.pointer)
        return;

    ScrollPhysics_setFriction(ScrollPanel_physicsField(scroll), friction);
}

f32 ScrollPanel_scrollFriction(ScrollPanel scroll)
{
    return ScrollPhysics_friction(ScrollPanel_physicsField(scroll));
}

fn ScrollPanel_setScrollAcceleration(ScrollPanel scroll, f32 acceleration)
{
    if (!scroll.pointer)
        return;

    ScrollPhysics_setAcceleration(ScrollPanel_physicsField(scroll), acceleration);
}

f32 ScrollPanel_scrollAcceleration(ScrollPanel scroll)
{
    return ScrollPhysics_acceleration(ScrollPanel_physicsField(scroll));
}

fn ScrollPanel_resetLatch(ScrollPanel scroll)
{
    ScrollPanel_setLatchFields(scroll, 0u, 0, 0);
}

bool ScrollPanel_applyWheelAt(ScrollPanel scroll, f32 dx, f32 dy, u64 nowMs)
{
    if (!scroll.pointer)
        return false;

    ScrollPhysics phys = ScrollPanel_physicsField(scroll);
    if (!phys.pointer)
        return false;

    bool canX = ScrollPanel_canScrollX(scroll);
    bool canY = ScrollPanel_canScrollY(scroll);
    if (!canX && !canY)
        return false;

    f32 accel = ScrollPhysics_acceleration(phys);
    f32 stepX = canX ? (-dx * accel) : 0.0f;
    f32 stepY = canY ? (-dy * accel) : 0.0f;
    if (stepX == 0.0f && stepY == 0.0f)
        return false;

    scrollSyncPhysicsBounds(scroll);
    ScrollPhysicsSnapshot snap = ScrollPhysics_snapshot(phys);
    ScrollKeystone k = ScrollPanel_keystoneField(scroll);
    f32 mx = ScrollPanel_maxX(scroll);
    f32 my = ScrollPanel_maxY(scroll);
    bool moveX = canX && ((stepX < 0.0f && snap.offsetX > 0.0f) ||
                          (stepX > 0.0f && snap.offsetX < mx) ||
                          fabsf(snap.overshootX) > 1e-3f);
    bool moveY = canY && ((stepY < 0.0f && snap.offsetY > 0.0f) ||
                          (stepY > 0.0f && snap.offsetY < my) ||
                          fabsf(snap.overshootY) > 1e-3f);
    i8 dirX = stepX > 0.0f ? 1 : (stepX < 0.0f ? -1 : 0);
    i8 dirY = stepY > 0.0f ? 1 : (stepY < 0.0f ? -1 : 0);
    u64 stamp = nowMs > 0u ? nowMs : 1u;

    if (!moveX && !moveY && k != SCROLL_KEYSTONE_STRETCH) {
        u64 lastMs = ScrollPanel_lastActiveMsField(scroll);
        bool recent = (lastMs > 0u) && (stamp >= lastMs) && ((stamp - lastMs) <= SCROLL_CHAIN_LATCH_MS);
        bool sameX = (dirX != 0) && (dirX == ScrollPanel_lastDirXField(scroll));
        bool sameY = (dirY != 0) && (dirY == ScrollPanel_lastDirYField(scroll));
        if (recent && (sameX || sameY)) {
            i8 nextX = sameX ? dirX : ScrollPanel_lastDirXField(scroll);
            i8 nextY = sameY ? dirY : ScrollPanel_lastDirYField(scroll);
            ScrollPanel_setLatchFields(scroll, stamp, nextX, nextY);
            ScrollPhysics_clearVelocity(phys);
            return true;
        }
        return false;
    }

    if (moveX || moveY) {
        i8 nextX = moveX ? dirX : ScrollPanel_lastDirXField(scroll);
        i8 nextY = moveY ? dirY : ScrollPanel_lastDirYField(scroll);
        ScrollPanel_setLatchFields(scroll, stamp, nextX, nextY);
    }

    ScrollPhysics_applyStep(phys, stepX, stepY, canX, canY);
    scrollApplyToPanels(scroll);
    return true;
}

bool ScrollPanel_applyWheel(ScrollPanel scroll, f32 dx, f32 dy)
{
    u64 nowMs = NanoTime_now() / 1000000ull;
    return ScrollPanel_applyWheelAt(scroll, dx, dy, nowMs > 0u ? nowMs : 1u);
}

bool ScrollPanel_step(ScrollPanel scroll, f32 dtSeconds)
{
    if (!scroll.pointer || dtSeconds <= 0.0f)
        return false;

    ScrollPhysics phys = ScrollPanel_physicsField(scroll);
    if (!phys.pointer)
        return false;

    scrollSyncPhysicsBounds(scroll);
    bool active = ScrollPhysics_step(phys, dtSeconds);
    scrollApplyToPanels(scroll);
    return active;
}

f32 ScrollPanel_velocityX(ScrollPanel scroll)
{
    return ScrollPhysics_velocityX(ScrollPanel_physicsField(scroll));
}

f32 ScrollPanel_velocityY(ScrollPanel scroll)
{
    return ScrollPhysics_velocityY(ScrollPanel_physicsField(scroll));
}

f32 ScrollPanel_overshootX(ScrollPanel scroll)
{
    return ScrollPhysics_overshootX(ScrollPanel_physicsField(scroll));
}

f32 ScrollPanel_overshootY(ScrollPanel scroll)
{
    return ScrollPhysics_overshootY(ScrollPanel_physicsField(scroll));
}

fn ScrollPanel_setThumbThickness(ScrollPanel scroll, f32 thickness)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setThumbThicknessField(scroll, thickness);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbThickness(ScrollPanel scroll)
{
    return ScrollPanel_thumbThicknessField(scroll);
}

fn ScrollPanel_setThumbRadius(ScrollPanel scroll, f32 radius)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setThumbRadiusField(scroll, radius);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbRadius(ScrollPanel scroll)
{
    return ScrollPanel_thumbRadiusField(scroll);
}

fn ScrollPanel_setThumbColor(ScrollPanel scroll, u32 rgba)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setThumbColorField(scroll, rgba);
    scrollSyncThumbs(scroll);
}

u32 ScrollPanel_thumbColor(ScrollPanel scroll)
{
    return ScrollPanel_thumbColorField(scroll);
}

fn ScrollPanel_setThumbInset(ScrollPanel scroll, f32 inset)
{
    if (!scroll.pointer)
        return;

    ScrollPanel_setThumbInsetField(scroll, inset);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbInset(ScrollPanel scroll)
{
    return ScrollPanel_thumbInsetField(scroll);
}

fn ScrollPanel_revalidate(ScrollPanel scroll)
{
    if (!scroll.pointer)
        return;

    Panel content = ScrollPanel_contentField(scroll);
    if (content.pointer) {
        if (ScrollPanel_fitWidthField(scroll))
            scrollSyncFitBounds(scroll);
        else
            ScrollPanel_setContentSizeFields(scroll, Panel_width(content), Panel_height(content));
    }
    scrollSyncPhysicsBounds(scroll);
    scrollApplyToPanels(scroll);
}
