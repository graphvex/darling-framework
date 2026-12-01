/** darling/panel/scroll_panel.c -- clipped viewport ScrollPanel inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"
#include "time/nanotime.h"

#include <math.h>
#include <string.h>

#define SCROLL_DEFAULT_THUMB_THICKNESS 10.0f
#define SCROLL_DEFAULT_THUMB_RADIUS    5.0f
#define SCROLL_DEFAULT_THUMB_INSET     4.0f
#define SCROLL_MIN_THUMB_LENGTH        28.0f
#define SCROLL_DEADSTOP_FRICTION       100.0f
#define SCROLL_DEFAULT_INERTIA_FRIC    8.0f
#define SCROLL_STRETCH_SPRING          10.0f
#define SCROLL_MAX_OVERSHOOT           110.0f
#define SCROLL_CHAIN_LATCH_MS          260u

_Static_assert(offsetof(ScrollPanel, base) == 0, "ScrollPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Clipped viewport ScrollPanel inheriting Panel at offset 0. Supports bounded
 * horizontal and vertical scroll offsets, rounded interactive scrollthumbs,
 * fit-width/height resize syncing, gesture-latched nested scroll chaining,
 * ScrollKeystone presets (dead-stop, blit, stretch, inertia), and configurable
 * friction/acceleration physics.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScrollPanel (panel/scroll_panel.c)
 * ============================================================================
 * Manages viewport base, contentHost, user content, and horizontal/vertical
 * rounded scrollthumb Panels, clamping scroll offsets to content bounds and
 * driving wheel scroll physics via clock-stepped friction and overshoot.
 *
 * --CONSTRUCTORS-------------------------
 * public   ScrollPanel(...)                 0/1/2-arity viewport constructors
 *
 * --FUNCTIONS----------------------------
 * public   ScrollPanel_setContent           mounts scrollable content inside contentHost
 * public   ScrollPanel_setOffset/scrollBy   clamps offsets and updates thumbs
 * public   ScrollPanel_applyWheel/At        applies wheel delta with edge-latch chaining
 * public   ScrollPanel_resetLatch           clears nested scroll gesture latch
 * public   ScrollPanel_step                 advances inertia and stretch spring-back by dt
 * public   ScrollPanel_revalidate           syncs content size, offsets, and thumbs
 *
 * --GETTERS------------------------------
 * public   ScrollPanel_panel/content        viewport and content Panel handles
 * public   ScrollPanel_horizontalThumb      horizontal scrollthumb Panel
 * public   ScrollPanel_verticalThumb        vertical scrollthumb Panel
 * public   ScrollPanel_keystone             active ScrollKeystone preset
 * public   ScrollPanel_scrollFriction       damping rate getter
 * public   ScrollPanel_scrollAcceleration   wheel acceleration multiplier getter
 * public   ScrollPanel_velocityX/Y          current momentum velocity
 * public   ScrollPanel_overshootX/Y         current elastic overscroll offset
 *
 * --SETTERS------------------------------
 * public   ScrollPanel_setKeystone          selects DEADSTOP/BLIT/STRETCH/INERTIA preset
 * public   ScrollPanel_setScrollFriction    sets exponential friction (>= 100 = zero inertia)
 * public   ScrollPanel_setScrollAcceleration sets wheel impulse multiplier
 * public   ScrollPanel_setThumbThickness    sets horizontal/vertical thumb thickness
 * public   ScrollPanel_setThumbRadius       sets thumb rounded corner radius
 * public   ScrollPanel_setThumbColor        sets thumb RGBA color
 * public   ScrollPanel_setThumbInset        sets thumb edge inset
 * ============================================================================
 */

;;LAYERS
/**
 * <scrollthumbs (horizontal and vertical)>
 * <children>
 * <panel>
 */

;;GETTER
static Panel *ScrollPanel_viewportField(const ScrollPanel *s)
{
    if (!s)
        return nullptr;

    return (Panel*) &(*s).base;
}

;;GETTER
static u64 ScrollPanel_lastActiveMsField(const ScrollPanel *s)
{
    if (!s)
        return 0u;

    return (*s).lastScrollActiveMs;
}

;;GETTER
static i8 ScrollPanel_lastDirXField(const ScrollPanel *s)
{
    if (!s)
        return 0;

    return (*s).lastScrollDirX;
}

;;GETTER
static i8 ScrollPanel_lastDirYField(const ScrollPanel *s)
{
    if (!s)
        return 0;

    return (*s).lastScrollDirY;
}

;;SETTER
static fn ScrollPanel_setLatchFields(ScrollPanel *s, u64 ms, i8 dirX, i8 dirY)
{
    if (!s)
        return;

    (*s).lastScrollActiveMs = ms;
    (*s).lastScrollDirX = dirX;
    (*s).lastScrollDirY = dirY;
}
;;GETTER
static Panel *ScrollPanel_contentHostField(const ScrollPanel *s)
{
    return s ? (*s).contentHost : nullptr;
}
;;SETTER
static fn ScrollPanel_setContentHostField(ScrollPanel *s, Panel *p)
{
    if (s)
        (*s).contentHost = p;
}
;;GETTER
static Panel *ScrollPanel_contentField(const ScrollPanel *s)
{
    return s ? (*s).content : nullptr;
}
;;SETTER
static fn ScrollPanel_setContentField(ScrollPanel *s, Panel *p)
{
    if (s)
        (*s).content = p;
}
;;GETTER
static Panel *ScrollPanel_hThumbField(const ScrollPanel *s)
{
    return s ? (*s).hThumb : nullptr;
}
;;SETTER
static fn ScrollPanel_setHThumbField(ScrollPanel *s, Panel *p)
{
    if (s)
        (*s).hThumb = p;
}
;;GETTER
static Panel *ScrollPanel_vThumbField(const ScrollPanel *s)
{
    return s ? (*s).vThumb : nullptr;
}
;;SETTER
static fn ScrollPanel_setVThumbField(ScrollPanel *s, Panel *p)
{
    if (s)
        (*s).vThumb = p;
}
;;GETTER
static f32 ScrollPanel_viewWField(const ScrollPanel *s)
{
    return s ? (*s).viewW : 0.0f;
}
;;GETTER
static f32 ScrollPanel_viewHField(const ScrollPanel *s)
{
    return s ? (*s).viewH : 0.0f;
}
;;SETTER
static fn ScrollPanel_setViewFields(ScrollPanel *s, f32 w, f32 h) {
    if (!s)
        return;
    (*s).viewW = w > 0.0f ? w : 0.0f;
    (*s).viewH = h > 0.0f ? h : 0.0f;
}
;;GETTER
static f32 ScrollPanel_contentWField(const ScrollPanel *s)
{
    return s ? (*s).contentW : 0.0f;
}
;;GETTER
static f32 ScrollPanel_contentHField(const ScrollPanel *s)
{
    return s ? (*s).contentH : 0.0f;
}
;;SETTER
static fn ScrollPanel_setContentSizeFields(ScrollPanel *s, f32 w, f32 h) {
    if (!s)
        return;
    (*s).contentW = w > 0.0f ? w : 0.0f;
    (*s).contentH = h > 0.0f ? h : 0.0f;
}
;;GETTER
static f32 ScrollPanel_minContentWField(const ScrollPanel *s)
{
    return s ? (*s).minContentW : 0.0f;
}
;;GETTER
static f32 ScrollPanel_minContentHField(const ScrollPanel *s)
{
    return s ? (*s).minContentH : 0.0f;
}
;;SETTER
static fn ScrollPanel_setMinContentFields(ScrollPanel *s, f32 w, f32 h) {
    if (!s)
        return;
    (*s).minContentW = w > 0.0f ? w : 0.0f;
    (*s).minContentH = h > 0.0f ? h : 0.0f;
}
;;GETTER
static f32 ScrollPanel_offsetXField(const ScrollPanel *s)
{
    return s ? (*s).offsetX : 0.0f;
}
;;GETTER
static f32 ScrollPanel_offsetYField(const ScrollPanel *s)
{
    return s ? (*s).offsetY : 0.0f;
}
;;SETTER
static fn ScrollPanel_setOffsetFields(ScrollPanel *s, f32 x, f32 y) {
    if (!s)
        return;
    (*s).offsetX = x;
    (*s).offsetY = y;
}
;;GETTER
static f32 ScrollPanel_velXField(const ScrollPanel *s)
{
    return s ? (*s).velocityX : 0.0f;
}
;;GETTER
static f32 ScrollPanel_velYField(const ScrollPanel *s)
{
    return s ? (*s).velocityY : 0.0f;
}
;;SETTER
static fn ScrollPanel_setVelFields(ScrollPanel *s, f32 vx, f32 vy) {
    if (!s)
        return;
    (*s).velocityX = vx;
    (*s).velocityY = vy;
}
;;GETTER
static f32 ScrollPanel_overshootXField(const ScrollPanel *s)
{
    return s ? (*s).overshootX : 0.0f;
}
;;GETTER
static f32 ScrollPanel_overshootYField(const ScrollPanel *s)
{
    return s ? (*s).overshootY : 0.0f;
}
;;SETTER
static fn ScrollPanel_setOvershootFields(ScrollPanel *s, f32 ox, f32 oy) {
    if (!s)
        return;
    (*s).overshootX = ox;
    (*s).overshootY = oy;
}
;;GETTER
static f32 ScrollPanel_stretchPeakXField(const ScrollPanel *s)
{
    return s ? (*s).stretchPeakX : 0.0f;
}
;;GETTER
static f32 ScrollPanel_stretchPeakYField(const ScrollPanel *s)
{
    return s ? (*s).stretchPeakY : 0.0f;
}
;;GETTER
static f32 ScrollPanel_stretchSettleSecField(const ScrollPanel *s)
{
    return s ? (*s).stretchSettleSec : 0.0f;
}
;;GETTER
static f32 ScrollPanel_stretchRetractSecField(const ScrollPanel *s)
{
    return s ? (*s).stretchRetractSec : 0.0f;
}
;;SETTER
static fn ScrollPanel_setStretchStateFields(ScrollPanel *s, f32 px, f32 py, f32 settleSec, f32 retractSec) {
    if (!s)
        return;
    (*s).stretchPeakX = px;
    (*s).stretchPeakY = py;
    (*s).stretchSettleSec = settleSec > 0.0f ? settleSec : 0.0f;
    (*s).stretchRetractSec = retractSec > 0.0f ? retractSec : 0.0f;
}
;;GETTER
static f32 ScrollPanel_frictionField(const ScrollPanel *s)
{
    return s ? (*s).scrollFriction : SCROLL_DEADSTOP_FRICTION;
}
;;SETTER
static fn ScrollPanel_setFrictionField(ScrollPanel *s, f32 f)
{
    if (s)
        (*s).scrollFriction = f >= 0.0f ? f : 0.0f;
}
;;GETTER
static f32 ScrollPanel_accelField(const ScrollPanel *s)
{
    return s ? (*s).scrollAcceleration : 1.0f;
}
;;SETTER
static fn ScrollPanel_setAccelField(ScrollPanel *s, f32 a)
{
    if (s)
        (*s).scrollAcceleration = a > 0.0f ? a : 0.0f;
}
;;GETTER
static ScrollKeystone ScrollPanel_keystoneField(const ScrollPanel *s)
{
    return s ? (*s).keystone : SCROLL_KEYSTONE_DEADSTOP;
}
;;SETTER
static fn ScrollPanel_setKeystoneField(ScrollPanel *s, ScrollKeystone k)
{
    if (s)
        (*s).keystone = k;
}
;;GETTER
static f32 ScrollPanel_thumbThicknessField(const ScrollPanel *s)
{
    return s ? (*s).thumbThickness : SCROLL_DEFAULT_THUMB_THICKNESS;
}
;;SETTER
static fn ScrollPanel_setThumbThicknessField(ScrollPanel *s, f32 t)
{
    if (s)
        (*s).thumbThickness = t > 1.0f ? t : 1.0f;
}
;;GETTER
static f32 ScrollPanel_thumbRadiusField(const ScrollPanel *s)
{
    return s ? (*s).thumbRadius : SCROLL_DEFAULT_THUMB_RADIUS;
}
;;SETTER
static fn ScrollPanel_setThumbRadiusField(ScrollPanel *s, f32 r)
{
    if (s)
        (*s).thumbRadius = r >= 0.0f ? r : 0.0f;
}
;;GETTER
static f32 ScrollPanel_thumbInsetField(const ScrollPanel *s)
{
    return s ? (*s).thumbInset : SCROLL_DEFAULT_THUMB_INSET;
}
;;SETTER
static fn ScrollPanel_setThumbInsetField(ScrollPanel *s, f32 inset)
{
    if (s)
        (*s).thumbInset = inset >= 0.0f ? inset : 0.0f;
}
;;GETTER
static u32 ScrollPanel_thumbColorField(const ScrollPanel *s)
{
    return s ? (*s).thumbColorRGBA : ColorRGBA_pack(148u, 174u, 214u, 190u);
}
;;SETTER
static fn ScrollPanel_setThumbColorField(ScrollPanel *s, u32 rgba)
{
    if (s)
        (*s).thumbColorRGBA = rgba;
}
;;GETTER
static bool ScrollPanel_fitWidthField(const ScrollPanel *s)
{
    return s ? (*s).fitWidth : false;
}
;;SETTER
static fn ScrollPanel_setFitWidthField(ScrollPanel *s, bool v)
{
    if (s)
        (*s).fitWidth = v;
}

/**
 * Updates horizontal and vertical scrollthumb visibility, size, corner radius,
 * color, and track-clamped positions relative to the current viewport and offsets.
 * @param s target ScrollPanel
 */
static fn scrollSyncThumbs(ScrollPanel *s) {
    if (!s)
        return;
    f32 vw = ScrollPanel_viewWField(s);
    f32 vh = ScrollPanel_viewHField(s);
    f32 cw = ScrollPanel_contentWField(s);
    f32 ch = ScrollPanel_contentHField(s);
    f32 mx = ScrollPanel_maxX(s);
    f32 my = ScrollPanel_maxY(s);
    bool showX = mx > 0.0f && vw > 0.0f && cw > 0.0f;
    bool showY = my > 0.0f && vh > 0.0f && ch > 0.0f;

    f32 thick = ScrollPanel_thumbThicknessField(s);
    f32 rad = ScrollPanel_thumbRadiusField(s);
    f32 inset = ScrollPanel_thumbInsetField(s);
    u32 color = ScrollPanel_thumbColorField(s);
    f32 cornerReserve = (showX && showY) ? (thick + inset) : 0.0f;

    Panel *hThumb = ScrollPanel_hThumbField(s);
    if (hThumb) {
        Panel_setVisible(hThumb, showX);
        if (showX) {
            f32 trackLen = vw - inset * 2.0f - cornerReserve;
            if (trackLen < SCROLL_MIN_THUMB_LENGTH)
                trackLen = SCROLL_MIN_THUMB_LENGTH;
            f32 thumbW = trackLen * (vw / cw);
            if (thumbW < SCROLL_MIN_THUMB_LENGTH)
                thumbW = SCROLL_MIN_THUMB_LENGTH;
            if (thumbW > trackLen)
                thumbW = trackLen;
            f32 travel = trackLen - thumbW;
            f32 t = mx > 0.0f ? (ScrollPanel_offsetXField(s) / mx) : 0.0f;
            f32 tx = inset + travel * t;
            f32 ty = vh - thick - inset;
            Panel_setSize(hThumb, thumbW, thick);
            Panel_setLocation(hThumb, tx, ty);
            Panel_setRadius(hThumb, rad);
            Panel_setBackground(hThumb, color);
        }
    }

    Panel *vThumb = ScrollPanel_vThumbField(s);
    if (vThumb) {
        Panel_setVisible(vThumb, showY);
        if (showY) {
            f32 trackLen = vh - inset * 2.0f - cornerReserve;
            if (trackLen < SCROLL_MIN_THUMB_LENGTH)
                trackLen = SCROLL_MIN_THUMB_LENGTH;
            f32 thumbH = trackLen * (vh / ch);
            if (thumbH < SCROLL_MIN_THUMB_LENGTH)
                thumbH = SCROLL_MIN_THUMB_LENGTH;
            if (thumbH > trackLen)
                thumbH = trackLen;
            f32 travel = trackLen - thumbH;
            f32 t = my > 0.0f ? (ScrollPanel_offsetYField(s) / my) : 0.0f;
            f32 tx = vw - thick - inset;
            f32 ty = inset + travel * t;
            Panel_setSize(vThumb, thick, thumbH);
            Panel_setLocation(vThumb, tx, ty);
            Panel_setRadius(vThumb, rad);
            Panel_setBackground(vThumb, color);
        }
    }
}

/**
 * Applies viewport bounds, content offset (including stretch overshoot or blit
 * integer snapping), and scrollthumb geometry to owned Panels.
 * @param s target ScrollPanel
 */
static fn scrollApplyToPanels(ScrollPanel *s) {
    Panel *vp = ScrollPanel_viewportField(s);
    f32 vw = ScrollPanel_viewWField(s);
    f32 vh = ScrollPanel_viewHField(s);
    if (vp)
        Panel_setClipsChildren(vp, true);

    Panel *host = ScrollPanel_contentHostField(s);
    if (host) {
        Panel_setLayoutSize(host, vw, vh);
        Panel_setLayoutLocation(host, 0.0f, 0.0f);
        Panel_setClipsChildren(host, true);
    }
    Panel *content = ScrollPanel_contentField(s);
    if (content) {
        f32 ox = ScrollPanel_offsetXField(s) + ScrollPanel_overshootXField(s);
        f32 oy = ScrollPanel_offsetYField(s) + ScrollPanel_overshootYField(s);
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

/**
 * Converts horizontal scrollthumb drag delta into content scroll offset and
 * snaps the thumb back onto its clamped track position.
 * @param panel    dragged horizontal thumb Panel
 * @param dx       horizontal pointer drag delta in Frame units
 * @param dy       vertical pointer drag delta (ignored)
 * @param userdata owning ScrollPanel pointer
 */
static fn scrollOnHThumbDrag([[maybe_unused]] Panel *panel, f32 dx, [[maybe_unused]] f32 dy, any userdata) {
    ScrollPanel *s = (ScrollPanel*) userdata;
    if (!s)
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

/**
 * Converts vertical scrollthumb drag delta into content scroll offset and
 * snaps the thumb back onto its clamped track position.
 * @param panel    dragged vertical thumb Panel
 * @param dx       horizontal pointer drag delta (ignored)
 * @param dy       vertical pointer drag delta in Frame units
 * @param userdata owning ScrollPanel pointer
 */
static fn scrollOnVThumbDrag([[maybe_unused]] Panel *panel, [[maybe_unused]] f32 dx, f32 dy, any userdata) {
    ScrollPanel *s = (ScrollPanel*) userdata;
    if (!s)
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

/**
 * Internal tick step invoked by Panel_tickTree via flat PanelKind switch.
 * @param scroll    target ScrollPanel
 * @param dtSeconds elapsed clock seconds
 * @return true while inertia or stretch spring-back remains active
 */
bool ScrollPanel_onTickStep(ScrollPanel *scroll, f32 dtSeconds)
{
    return ScrollPanel_step(scroll, dtSeconds);
}

/**
 * Synchronizes content dimensions against the viewport when fitWidth is active:
 * expands content to fill wide or tall viewports (no bottom/right gap) while
 * keeping at least minContentW x minContentH so narrowing activates scrolling.
 * @param s target ScrollPanel
 */
static f32 scrollMeasureContentHeight(const Panel *content);

static fn scrollSyncFitBounds(ScrollPanel *s)
{
    Panel *content = ScrollPanel_contentField(s);
    if (!s || !content || !ScrollPanel_fitWidthField(s))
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

/**
 * Internal layout sync invoked by Panel_resolveLayout via flat PanelKind switch.
 * @param s            target ScrollPanel
 * @param resolvedRect resolved viewport rectangle
 */
fn ScrollPanel_onResolveLayout(ScrollPanel *s, Rect resolvedRect)
{
    if (!s || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    if (resolvedRect.width == ScrollPanel_viewWField(s) &&
        resolvedRect.height == ScrollPanel_viewHField(s)) {
        return;
    }

    ScrollPanel_setViewFields(s, resolvedRect.width, resolvedRect.height);
    Panel *host = ScrollPanel_contentHostField(s);
    if (host)
        Panel_setLayoutSize(host, resolvedRect.width, resolvedRect.height);

    scrollSyncFitBounds(s);
    f32 x = ScrollPanel_offsetXField(s);
    f32 y = ScrollPanel_offsetYField(s);
    f32 mx = ScrollPanel_maxX(s);
    f32 my = ScrollPanel_maxY(s);
    if (x > mx)
        x = mx;

    if (y > my)
        y = my;

    ScrollPanel_setOffsetFields(s, x, y);
    scrollApplyToPanels(s);
}

static f32 scrollMeasureContentHeight(const Panel *content)
{
    if (!content)
        return 0.0f;

    PanelKind k = Panel_kind(content);
    if (k == PANEL_KIND_FLEX) {
        f32 fh = 0.0f;
        FlexPanel_contentExtent((const FlexPanel*) content, nullptr, &fh);
        return fh;
    }

    if (k == PANEL_KIND_MARKDOWN || k == PANEL_KIND_LIST || k == PANEL_KIND_COLLAPSE_LIST)
        return Panel_height(content);

    f32 reqH = 0.0f;
    i32 n = Panel_childCount(content);
    for (i32 i = 0; i < n; i++) {
        Panel *child = Panel_child(content, i);
        if (!child || !Panel_isVisible(child))
            continue;

        if (Panel_kind(child) == PANEL_KIND_FLEX && Panel_fillsParent(child)) {
            f32 fh = 0.0f;
            FlexPanel_contentExtent((const FlexPanel*) child, nullptr, &fh);
            if (fh > reqH)
                reqH = fh;
        }
    }
    return reqH;
}

/**
 * Reconciles ScrollPanel content bounds and scrollthumbs after child layout so
 * dynamic reflowing content (MarkdownPanel, wrapped ListPanel, expanding trees)
 * updates scroll range on the same frame without clipping or bottom gaps.
 * @param s target ScrollPanel
 * @return true if content bounds changed and children need one re-resolve pass
 */
bool ScrollPanel_onPostResolveLayout(ScrollPanel *s)
{
    Panel *content = ScrollPanel_contentField(s);
    if (!s || !content)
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

    f32 x = ScrollPanel_offsetXField(s);
    f32 y = ScrollPanel_offsetYField(s);
    f32 mx = ScrollPanel_maxX(s);
    f32 my = ScrollPanel_maxY(s);
    if (x > mx)
        x = mx;

    if (y > my)
        y = my;

    ScrollPanel_setOffsetFields(s, x, y);
    scrollApplyToPanels(s);
    return true;
}

/**
 * Initializes a ScrollPanel inheriting Panel at offset 0 with clipped viewport,
 * inner contentHost, interactive rounded scrollthumbs, and dead-stop default.
 * @param viewW initial viewport width
 * @param viewH initial viewport height
 * @return newly allocated ScrollPanel or nullptr
 */
static ScrollPanel *ScrollPanel_init(f32 viewW, f32 viewH)
{
    ScrollPanel *s = (ScrollPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ScrollPanel));
    if (!s)
        return nullptr;

    memset(s, 0, sizeof(ScrollPanel));
    Panel *vp = ScrollPanel_viewportField(s);
    if (!ContentPanel_initBase((ContentPanel*) vp, viewW, viewH, PanelHandler_fromScroll(s))) {
        MemoryArena_free(Darling_arena(), s);
        return nullptr;
    }

    Panel *host = Panel(viewW, viewH);
    Panel *defaultContent = Panel(viewW, viewH);
    Panel *hThumb = Panel(SCROLL_MIN_THUMB_LENGTH, SCROLL_DEFAULT_THUMB_THICKNESS);
    Panel *vThumb = Panel(SCROLL_DEFAULT_THUMB_THICKNESS, SCROLL_MIN_THUMB_LENGTH);
    if (!host || !defaultContent || !hThumb || !vThumb) {
        Panel_destroy(vThumb);
        Panel_destroy(hThumb);
        Panel_destroy(defaultContent);
        Panel_destroy(host);
        Panel_destroy(vp);
        return nullptr;
    }

    Panel_setClipsChildren(vp, true);
    Panel_setRadius(vp, 6.0f);
    Panel_setBackground(vp, ColorRGBA_pack(16u, 21u, 33u, 255u));
    Panel_setBorder(vp, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.5f);

    Panel_setBackground(host, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setClipsChildren(host, true);

    Panel_setBackground(defaultContent, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setRadius(defaultContent, 0.0f);
    Panel_setClipsChildren(defaultContent, false);

    Panel_setVisible(hThumb, false);
    Panel_setDraggable(hThumb, true);
    Panel_onDrag(hThumb, scrollOnHThumbDrag, s);

    Panel_setVisible(vThumb, false);
    Panel_setDraggable(vThumb, true);
    Panel_onDrag(vThumb, scrollOnVThumbDrag, s);

    if (!Panel_add(host, defaultContent) || !Panel_add(vp, host) ||
        !Panel_add(vp, hThumb) || !Panel_add(vp, vThumb)) {
        Panel_destroy(vp);
        return nullptr;
    }

    ScrollPanel_setContentHostField(s, host);
    ScrollPanel_setContentField(s, defaultContent);
    ScrollPanel_setContentSizeFields(s, viewW, viewH);
    ScrollPanel_setMinContentFields(s, viewW, viewH);
    ScrollPanel_setHThumbField(s, hThumb);
    ScrollPanel_setVThumbField(s, vThumb);
    ScrollPanel_setViewFields(s, viewW, viewH);
    ScrollPanel_setKeystoneField(s, SCROLL_KEYSTONE_DEADSTOP);
    ScrollPanel_setFrictionField(s, SCROLL_DEADSTOP_FRICTION);
    ScrollPanel_setAccelField(s, 1.0f);
    ScrollPanel_setThumbThicknessField(s, SCROLL_DEFAULT_THUMB_THICKNESS);
    ScrollPanel_setThumbRadiusField(s, SCROLL_DEFAULT_THUMB_RADIUS);
    ScrollPanel_setThumbInsetField(s, SCROLL_DEFAULT_THUMB_INSET);
    ScrollPanel_setThumbColorField(s, ColorRGBA_pack(148u, 174u, 214u, 190u));
    ScrollPanel_setLatchFields(s, 0u, 0, 0);
    return s;
}

;;CONSTRUCTOR
ScrollPanel *ScrollPanel_0()
{
    return ScrollPanel_init(300.0f, 200.0f);
}

;;CONSTRUCTOR
ScrollPanel *ScrollPanel_1(f32 viewSize)
{
    return ScrollPanel_init(viewSize, viewSize);
}

;;CONSTRUCTOR
ScrollPanel *ScrollPanel_2(f32 viewW, f32 viewH)
{
    return ScrollPanel_init(viewW, viewH);
}

;;DECONSTRUCT
fn ScrollPanel_destroy(ScrollPanel *scroll)
{
    if (!scroll)
        return;

    Panel *vp = ScrollPanel_viewportField(scroll);
    if (!Panel_parent(vp) && !Panel_isOwnedByFrame(vp))
        Panel_destroy(vp);
}

Panel *ScrollPanel_panel(const ScrollPanel *scroll)
{
    return ScrollPanel_viewportField(scroll);
}

Panel *ScrollPanel_content(const ScrollPanel *scroll)
{
    return ScrollPanel_contentField(scroll);
}

Panel *ScrollPanel_horizontalThumb(const ScrollPanel *scroll)
{
    return ScrollPanel_hThumbField(scroll);
}

Panel *ScrollPanel_verticalThumb(const ScrollPanel *scroll)
{
    return ScrollPanel_vThumbField(scroll);
}

/**
 * Mounts a scrollable content Panel inside the ScrollPanel's contentHost so
 * scrollthumbs always remain rendered on top of content children.
 * @param scroll  target ScrollPanel
 * @param content content Panel to scroll
 * @return true on success, false on null arguments or Panel_add failure
 */
bool ScrollPanel_setContent(ScrollPanel *scroll, Panel *content) {
    if (!scroll || !content)
        return false;
    Panel *host = ScrollPanel_contentHostField(scroll);
    Panel *prev = ScrollPanel_contentField(scroll);
    bool changing = (prev != content);
    if (prev && changing) {
        if (ScrollPanel_fitWidthField(scroll)) {
            f32 prevMinW = ScrollPanel_minContentWField(scroll);
            f32 prevMinH = ScrollPanel_minContentHField(scroll);
            if (prevMinW > 0.0f && prevMinH > 0.0f)
                Panel_setSize(prev, prevMinW, prevMinH);
        }
        Panel_setVisible(prev, false);
    }
    if (Panel_parent(content) != host) {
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
    ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
    ScrollPanel_setOvershootFields(scroll, 0.0f, 0.0f);
    ScrollPanel_setStretchStateFields(scroll, 0.0f, 0.0f, 0.0f, 0.0f);
    ScrollPanel_setOffset(scroll, 0.0f, 0.0f);
    return true;
}

fn ScrollPanel_setViewportSize(ScrollPanel *scroll, f32 w, f32 h) {
    if (!scroll)
        return;
    Panel *vp = ScrollPanel_viewportField(scroll);
    if (vp)
        Panel_setSize(vp, w, h);
    ScrollPanel_setViewFields(scroll, w, h);
    scrollSyncFitBounds(scroll);
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
}

fn ScrollPanel_setContentSize(ScrollPanel *scroll, f32 w, f32 h) {
    if (!scroll)
        return;
    ScrollPanel_setMinContentFields(scroll, w, h);
    if (ScrollPanel_fitWidthField(scroll)) {
        scrollSyncFitBounds(scroll);
    } else {
        ScrollPanel_setContentSizeFields(scroll, w, h);
        if (ScrollPanel_contentField(scroll))
            Panel_setSize(ScrollPanel_contentField(scroll), w, h);
    }
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
}

/**
 * Configures whether the ScrollPanel expands its mounted content Panel to
 * fill the viewport (while preserving natural minContentW/minContentH so
 * narrowing the viewport automatically enables horizontal/vertical scroll).
 * @param scroll   target ScrollPanel
 * @param fitWidth true to expand content to at least the viewport bounds
 */
fn ScrollPanel_setFitWidth(ScrollPanel *scroll, bool fitWidth) {
    if (!scroll)
        return;
    ScrollPanel_setFitWidthField(scroll, fitWidth);
    if (fitWidth) {
        scrollSyncFitBounds(scroll);
        ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
    }
}

bool ScrollPanel_fitWidth(const ScrollPanel *scroll)
{
    return ScrollPanel_fitWidthField(scroll);
}

f32 ScrollPanel_viewportWidth(const ScrollPanel *scroll)
{
    return ScrollPanel_viewWField(scroll);
}

f32 ScrollPanel_viewportHeight(const ScrollPanel *scroll)
{
    return ScrollPanel_viewHField(scroll);
}

f32 ScrollPanel_contentWidth(const ScrollPanel *scroll)
{
    return ScrollPanel_contentWField(scroll);
}

f32 ScrollPanel_contentHeight(const ScrollPanel *scroll)
{
    return ScrollPanel_contentHField(scroll);
}

f32 ScrollPanel_maxX(const ScrollPanel *scroll) {
    if (!scroll)
        return 0.0f;
    f32 diff = ScrollPanel_contentWField(scroll) - ScrollPanel_viewWField(scroll);
    return diff > 0.0f ? diff : 0.0f;
}

f32 ScrollPanel_maxY(const ScrollPanel *scroll) {
    if (!scroll)
        return 0.0f;
    f32 diff = ScrollPanel_contentHField(scroll) - ScrollPanel_viewHField(scroll);
    return diff > 0.0f ? diff : 0.0f;
}

bool ScrollPanel_canScrollX(const ScrollPanel *scroll)
{
    return ScrollPanel_maxX(scroll) > 0.0f;
}

bool ScrollPanel_canScrollY(const ScrollPanel *scroll)
{
    return ScrollPanel_maxY(scroll) > 0.0f;
}

fn ScrollPanel_setOffset(ScrollPanel *scroll, f32 x, f32 y) {
    if (!scroll)
        return;
    f32 mx = ScrollPanel_maxX(scroll);
    f32 my = ScrollPanel_maxY(scroll);
    if (x < 0.0f)
        x = 0.0f;
    if (x > mx)
        x = mx;
    if (y < 0.0f)
        y = 0.0f;
    if (y > my)
        y = my;
    if (ScrollPanel_keystoneField(scroll) == SCROLL_KEYSTONE_BLIT) {
        x = floorf(x + 0.5f);
        y = floorf(y + 0.5f);
    }
    ScrollPanel_setOffsetFields(scroll, x, y);
    scrollApplyToPanels(scroll);
}

f32 ScrollPanel_getOffsetX(const ScrollPanel *scroll)
{
    return ScrollPanel_offsetXField(scroll);
}

f32 ScrollPanel_getOffsetY(const ScrollPanel *scroll)
{
    return ScrollPanel_offsetYField(scroll);
}

fn ScrollPanel_scrollBy(ScrollPanel *scroll, f32 dx, f32 dy) {
    if (!scroll)
        return;
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll) + dx,
                          ScrollPanel_offsetYField(scroll) + dy);
}

/**
 * Selects a ScrollKeystone response preset and configures matching default
 * friction and overshoot state. Callers may further customize friction or
 * acceleration afterward via ScrollPanel_setScrollFriction / setScrollAcceleration.
 * @param scroll   target ScrollPanel
 * @param keystone DEADSTOP, BLIT, STRETCH, or INERTIA
 */
fn ScrollPanel_setKeystone(ScrollPanel *scroll, ScrollKeystone keystone) {
    if (!scroll)
        return;
    ScrollPanel_setKeystoneField(scroll, keystone);
    if (keystone == SCROLL_KEYSTONE_DEADSTOP || keystone == SCROLL_KEYSTONE_BLIT) {
        ScrollPanel_setFrictionField(scroll, SCROLL_DEADSTOP_FRICTION);
        ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
        ScrollPanel_setOvershootFields(scroll, 0.0f, 0.0f);
    } else if (ScrollPanel_frictionField(scroll) >= SCROLL_DEADSTOP_FRICTION) {
        ScrollPanel_setFrictionField(scroll, SCROLL_DEFAULT_INERTIA_FRIC);
    }
    scrollApplyToPanels(scroll);
}

ScrollKeystone ScrollPanel_keystone(const ScrollPanel *scroll)
{
    return ScrollPanel_keystoneField(scroll);
}

/**
 * Sets exponential scroll friction (higher stops faster; >= 100 behaves as
 * zero-inertia dead-stop so motion ends the moment wheel input stops).
 * @param scroll   target ScrollPanel
 * @param friction non-negative friction coefficient
 */
fn ScrollPanel_setScrollFriction(ScrollPanel *scroll, f32 friction) {
    if (!scroll)
        return;
    ScrollPanel_setFrictionField(scroll, friction);
    if (friction >= SCROLL_DEADSTOP_FRICTION)
        ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
}

f32 ScrollPanel_scrollFriction(const ScrollPanel *scroll)
{
    return ScrollPanel_frictionField(scroll);
}

/**
 * Sets the multiplier applied to incoming wheel/trackpad scroll deltas.
 * @param scroll       target ScrollPanel
 * @param acceleration positive scroll acceleration multiplier (default 1.0)
 */
fn ScrollPanel_setScrollAcceleration(ScrollPanel *scroll, f32 acceleration) {
    ScrollPanel_setAccelField(scroll, acceleration);
}

f32 ScrollPanel_scrollAcceleration(const ScrollPanel *scroll)
{
    return ScrollPanel_accelField(scroll);
}

/**
 * Clears the nested-scroll gesture edge latch so a subsequent wheel event
 * starting at a boundary immediately hands off to an ancestor ScrollPanel.
 * @param scroll target ScrollPanel
 */
fn ScrollPanel_resetLatch(ScrollPanel *scroll)
{
    ScrollPanel_setLatchFields(scroll, 0u, 0, 0);
}

/**
 * Applies a wheel or trackpad scroll delta at timestamp nowMs with nested
 * edge-latch chaining: if this ScrollPanel was actively moving in the same
 * direction within SCROLL_CHAIN_LATCH_MS and hits its edge mid-gesture, it
 * swallows the remaining tail instead of jerking an ancestor ScrollPanel.
 * Only a fresh gesture starting while already resting at the edge bubbles up.
 * @param scroll target ScrollPanel
 * @param dx     horizontal scroll delta
 * @param dy     vertical scroll delta
 * @param nowMs  monotonic clock timestamp in milliseconds
 * @return true if this ScrollPanel consumed the scroll delta
 */
bool ScrollPanel_applyWheelAt(ScrollPanel *scroll, f32 dx, f32 dy, u64 nowMs)
{
    if (!scroll)
        return false;

    bool canX = ScrollPanel_canScrollX(scroll);
    bool canY = ScrollPanel_canScrollY(scroll);
    if (!canX && !canY)
        return false;

    f32 accel = ScrollPanel_accelField(scroll);
    f32 stepX = canX ? (-dx * accel) : 0.0f;
    f32 stepY = canY ? (-dy * accel) : 0.0f;
    ScrollKeystone k = ScrollPanel_keystoneField(scroll);
    f32 fric = ScrollPanel_frictionField(scroll);

    f32 curX = ScrollPanel_offsetXField(scroll);
    f32 curY = ScrollPanel_offsetYField(scroll);
    f32 mx = ScrollPanel_maxX(scroll);
    f32 my = ScrollPanel_maxY(scroll);
    bool moveX = canX && ((stepX < 0.0f && curX > 0.0f) || (stepX > 0.0f && curX < mx));
    bool moveY = canY && ((stepY < 0.0f && curY > 0.0f) || (stepY > 0.0f && curY < my));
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
            ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
            return true;
        }
        return false;
    }

    if (moveX || moveY) {
        i8 nextX = moveX ? dirX : ScrollPanel_lastDirXField(scroll);
        i8 nextY = moveY ? dirY : ScrollPanel_lastDirYField(scroll);
        ScrollPanel_setLatchFields(scroll, stamp, nextX, nextY);
    }

    f32 rawX = curX + stepX;
    f32 rawY = curY + stepY;

    f32 overX = ScrollPanel_overshootXField(scroll);
    f32 overY = ScrollPanel_overshootYField(scroll);
    bool stretching = false;
    if (k == SCROLL_KEYSTONE_STRETCH) {
        if (overX < 0.0f && stepX > 0.0f) {
            overX += stepX;
            if (overX >= 0.0f) {
                rawX = curX + overX;
                overX = 0.0f;
            } else {
                rawX = curX;
                stretching = true;
            }
        } else if (overX > 0.0f && stepX < 0.0f) {
            overX += stepX;
            if (overX <= 0.0f) {
                rawX = curX + overX;
                overX = 0.0f;
            } else {
                rawX = curX;
                stretching = true;
            }
        } else if (rawX < 0.0f) {
            f32 deltaOver = curX > 0.0f ? rawX : stepX;
            f32 resist = 1.0f - (fabsf(overX) / SCROLL_MAX_OVERSHOOT);
            if (resist < 0.12f)
                resist = 0.12f;
            overX += deltaOver * 0.55f * resist;
            stretching = true;
        } else if (rawX > mx) {
            f32 deltaOver = curX < mx ? (rawX - mx) : stepX;
            f32 resist = 1.0f - (fabsf(overX) / SCROLL_MAX_OVERSHOOT);
            if (resist < 0.12f)
                resist = 0.12f;
            overX += deltaOver * 0.55f * resist;
            stretching = true;
        } else {
            overX = 0.0f;
        }

        if (overY < 0.0f && stepY > 0.0f) {
            overY += stepY;
            if (overY >= 0.0f) {
                rawY = curY + overY;
                overY = 0.0f;
            } else {
                rawY = curY;
                stretching = true;
            }
        } else if (overY > 0.0f && stepY < 0.0f) {
            overY += stepY;
            if (overY <= 0.0f) {
                rawY = curY + overY;
                overY = 0.0f;
            } else {
                rawY = curY;
                stretching = true;
            }
        } else if (rawY < 0.0f) {
            f32 deltaOver = curY > 0.0f ? rawY : stepY;
            f32 resist = 1.0f - (fabsf(overY) / SCROLL_MAX_OVERSHOOT);
            if (resist < 0.12f)
                resist = 0.12f;
            overY += deltaOver * 0.55f * resist;
            stretching = true;
        } else if (rawY > my) {
            f32 deltaOver = curY < my ? (rawY - my) : stepY;
            f32 resist = 1.0f - (fabsf(overY) / SCROLL_MAX_OVERSHOOT);
            if (resist < 0.12f)
                resist = 0.12f;
            overY += deltaOver * 0.55f * resist;
            stretching = true;
        } else {
            overY = 0.0f;
        }

        if (overX < -SCROLL_MAX_OVERSHOOT)
            overX = -SCROLL_MAX_OVERSHOOT;
        if (overX > SCROLL_MAX_OVERSHOOT)
            overX = SCROLL_MAX_OVERSHOOT;
        if (overY < -SCROLL_MAX_OVERSHOOT)
            overY = -SCROLL_MAX_OVERSHOOT;
        if (overY > SCROLL_MAX_OVERSHOOT)
            overY = SCROLL_MAX_OVERSHOOT;

        if (fabsf(overX) >= 0.5f || fabsf(overY) >= 0.5f) {
            ScrollPanel_setStretchStateFields(scroll, overX, overY, 0.065f, 0.0f);
        } else {
            overX = 0.0f;
            overY = 0.0f;
            ScrollPanel_setStretchStateFields(scroll, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    } else {
        overX = 0.0f;
        overY = 0.0f;
        ScrollPanel_setStretchStateFields(scroll, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    ScrollPanel_setOvershootFields(scroll, overX, overY);

    if (stretching || k == SCROLL_KEYSTONE_DEADSTOP || k == SCROLL_KEYSTONE_BLIT || fric >= SCROLL_DEADSTOP_FRICTION) {
        ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
    } else {
        ScrollPanel_setVelFields(scroll, stepX * 16.0f, stepY * 16.0f);
    }

    ScrollPanel_setOffset(scroll, rawX, rawY);
    return true;
}

bool ScrollPanel_applyWheel(ScrollPanel *scroll, f32 dx, f32 dy)
{
    u64 nowMs = NanoTime_now() / 1000000ull;
    return ScrollPanel_applyWheelAt(scroll, dx, dy, nowMs > 0u ? nowMs : 1u);
}

/**
 * Advances inertia velocity and analytical on-demand stretch spring-back.
 * Returns true while motion or overshoot remains active.
 * @param scroll    target ScrollPanel
 * @param dtSeconds elapsed wall-clock seconds (> 0)
 * @return true if the ScrollPanel moved and needs another frame, false at rest
 */
bool ScrollPanel_step(ScrollPanel *scroll, f32 dtSeconds) {
    if (!scroll || dtSeconds <= 0.0f)
        return false;
    f32 vx = ScrollPanel_velXField(scroll);
    f32 vy = ScrollPanel_velYField(scroll);
    f32 ox = ScrollPanel_overshootXField(scroll);
    f32 oy = ScrollPanel_overshootYField(scroll);
    bool hasStretch = fabsf(ox) >= 0.5f || fabsf(oy) >= 0.5f;
    if (!hasStretch && fabsf(vx) < 0.05f && fabsf(vy) < 0.05f) {
        ScrollPanel_setVelFields(scroll, 0.0f, 0.0f);
        ScrollPanel_setOvershootFields(scroll, 0.0f, 0.0f);
        ScrollPanel_setStretchStateFields(scroll, 0.0f, 0.0f, 0.0f, 0.0f);
        return false;
    }

    f32 fric = ScrollPanel_frictionField(scroll);
    f32 decay = expf(-fric * dtSeconds);
    f32 nextX = ScrollPanel_offsetXField(scroll) + vx * dtSeconds;
    f32 nextY = ScrollPanel_offsetYField(scroll) + vy * dtSeconds;
    vx *= decay;
    vy *= decay;
    if (fabsf(vx) < 0.05f)
        vx = 0.0f;
    if (fabsf(vy) < 0.05f)
        vy = 0.0f;

    if (hasStretch) {
        f32 peakX = ScrollPanel_stretchPeakXField(scroll);
        f32 peakY = ScrollPanel_stretchPeakYField(scroll);
        f32 settle = ScrollPanel_stretchSettleSecField(scroll);
        f32 retract = ScrollPanel_stretchRetractSecField(scroll);
        if (settle > 0.0f) {
            settle -= dtSeconds;
            if (settle < 0.0f)
                settle = 0.0f;
            ox = peakX;
            oy = peakY;
        } else {
            retract += dtSeconds;
            f32 spring = expf(-SCROLL_STRETCH_SPRING * retract);
            ox = peakX * spring;
            oy = peakY * spring;
            if (fabsf(ox) < 0.5f)
                ox = 0.0f;
            if (fabsf(oy) < 0.5f)
                oy = 0.0f;
        }
        ScrollPanel_setStretchStateFields(scroll, peakX, peakY, settle, retract);
    } else {
        ox = 0.0f;
        oy = 0.0f;
        ScrollPanel_setStretchStateFields(scroll, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    ScrollPanel_setVelFields(scroll, vx, vy);
    ScrollPanel_setOvershootFields(scroll, ox, oy);
    ScrollPanel_setOffset(scroll, nextX, nextY);
    return true;
}

f32 ScrollPanel_velocityX(const ScrollPanel *scroll)
{
    return ScrollPanel_velXField(scroll);
}

f32 ScrollPanel_velocityY(const ScrollPanel *scroll)
{
    return ScrollPanel_velYField(scroll);
}

f32 ScrollPanel_overshootX(const ScrollPanel *scroll)
{
    return ScrollPanel_overshootXField(scroll);
}

f32 ScrollPanel_overshootY(const ScrollPanel *scroll)
{
    return ScrollPanel_overshootYField(scroll);
}

/**
 * Sets the thickness of both horizontal and vertical scrollthumbs.
 * @param scroll    target ScrollPanel
 * @param thickness thumb thickness in pixels (clamped to >= 1.0)
 */
fn ScrollPanel_setThumbThickness(ScrollPanel *scroll, f32 thickness) {
    if (!scroll)
        return;
    ScrollPanel_setThumbThicknessField(scroll, thickness);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbThickness(const ScrollPanel *scroll)
{
    return ScrollPanel_thumbThicknessField(scroll);
}

/**
 * Sets the corner radius of both horizontal and vertical scrollthumbs.
 * @param scroll target ScrollPanel
 * @param radius corner radius in pixels
 */
fn ScrollPanel_setThumbRadius(ScrollPanel *scroll, f32 radius) {
    if (!scroll)
        return;
    ScrollPanel_setThumbRadiusField(scroll, radius);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbRadius(const ScrollPanel *scroll)
{
    return ScrollPanel_thumbRadiusField(scroll);
}

/**
 * Sets the RGBA8 fill color for both horizontal and vertical scrollthumbs.
 * @param scroll target ScrollPanel
 * @param rgba   packed RGBA8 color
 */
fn ScrollPanel_setThumbColor(ScrollPanel *scroll, u32 rgba) {
    if (!scroll)
        return;
    ScrollPanel_setThumbColorField(scroll, rgba);
    scrollSyncThumbs(scroll);
}

u32 ScrollPanel_thumbColor(const ScrollPanel *scroll)
{
    return ScrollPanel_thumbColorField(scroll);
}

/**
 * Sets the edge inset margin for both horizontal and vertical scrollthumbs.
 * @param scroll target ScrollPanel
 * @param inset  margin in pixels from the viewport edges
 */
fn ScrollPanel_setThumbInset(ScrollPanel *scroll, f32 inset) {
    if (!scroll)
        return;
    ScrollPanel_setThumbInsetField(scroll, inset);
    scrollSyncThumbs(scroll);
}

f32 ScrollPanel_thumbInset(const ScrollPanel *scroll)
{
    return ScrollPanel_thumbInsetField(scroll);
}

fn ScrollPanel_revalidate(ScrollPanel *scroll) {
    if (!scroll)
        return;
    Panel *content = ScrollPanel_contentField(scroll);
    if (content) {
        if (ScrollPanel_fitWidthField(scroll))
            scrollSyncFitBounds(scroll);
        else
            ScrollPanel_setContentSizeFields(scroll, Panel_width(content), Panel_height(content));
    }
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
}
