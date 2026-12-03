/** darling/input/scroll_bar.c -- interactive ScrollBar inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "input/scroll_bar_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SCROLLBAR_DEFAULT_THICK  14.0f
#define SCROLLBAR_DEFAULT_LENGTH 200.0f
#define SCROLLBAR_INSET          2.0f
#define SCROLLBAR_MIN_THUMB      24.0f

_Static_assert(offsetof(ScrollBarData, base) == 0, "ScrollBar must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Interactive ScrollBar widget inheriting Panel at offset 0. Owns a rounded
 * track base and thumb Panel, supports standalone viewport/content range
 * tracking, and can bind directly to a ScrollPanel for bidirectional tick/drag
 * synchronization.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ScrollBar (input/scroll_bar.c)
 * ============================================================================
 * Track + thumb scrollbar supporting vertical/horizontal axes and ScrollPanel binding.
 *
 * --CONSTANTS----------------------------
 * private  SCROLLBAR_DEFAULT_THICK   default cross-axis thickness (14.0)
 * private  SCROLLBAR_DEFAULT_LENGTH  default primary-axis length (200.0)
 * private  SCROLLBAR_INSET           thumb edge margin (2.0)
 * private  SCROLLBAR_MIN_THUMB       minimum thumb length (24.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base                embedded track Panel at offset 0
 * private  Panel thumb              owns thumb Panel, 1:1
 * private  ScrollBarOrientation orient  vertical or horizontal axis
 * private  ScrollPanel boundScroll  borrows ScrollPanel, 1:1
 * private  f32 viewportSpan          viewport span along axis
 * private  f32 contentSpan           content span along axis
 * private  f32 offset                clamped scroll offset
 * private  bool dragging             active drag state
 * private  f32 dragGrabOffset        pointer grab offset within thumb
 * private  f32 dragScreenX           last drag screen X
 * private  f32 dragScreenY           last drag screen Y
 * private  ScrollBarChangeFn onChangeCb  change callback
 * private  any onChangeUd            change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ScrollBar(...)            0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ScrollBar_destroy         destroys detached ScrollBar public   ScrollBar_bindScrollPanel binds ScrollPanel for bidirectional sync
 *
 * --GETTERS------------------------------
 * public   ScrollBar_panel           returns base Panel pointer
 * public   ScrollBar_thumb           returns thumb Panel public   ScrollBar_orientation     returns SCROLLBAR_VERTICAL/HORIZONTAL
 * public   ScrollBar_boundScrollPanel returns bound ScrollPanel pointer
 * public   ScrollBar_offset          returns current scroll offset
 * public   ScrollBar_maxOffset       returns max scroll offset
 *
 * --SETTERS------------------------------
 * public   ScrollBar_setRange        updates viewport/content spans
 * public   ScrollBar_setOffset       sets clamped scroll offset
 * public   ScrollBar_onChange        registers scroll change callback
 * ============================================================================
 */

;;GETTER
static Panel ScrollBar_baseMut(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sb.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel ScrollBar_thumbField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).thumb;
}

;;SETTER
static fn ScrollBar_setThumbField(ScrollBar sb, Panel thumb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).thumb = thumb;
}

;;GETTER
static ScrollBarOrientation ScrollBar_orientField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return SCROLLBAR_VERTICAL;

    return (*d).orient;
}

;;SETTER
static fn ScrollBar_setOrientField(ScrollBar sb, ScrollBarOrientation orient)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).orient = orient;
}

;;GETTER
static ScrollPanel ScrollBar_boundField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return ScrollPanel_zero();

    return (*d).boundScroll;
}

;;SETTER
static fn ScrollBar_setBoundField(ScrollBar sb, ScrollPanel sp)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).boundScroll = sp;
}

;;GETTER
static f32 ScrollBar_viewportSpanField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).viewportSpan;
}

;;GETTER
static f32 ScrollBar_contentSpanField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentSpan;
}

;;SETTER
static fn ScrollBar_setSpanFields(ScrollBar sb, f32 vpSpan, f32 ctSpan)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).viewportSpan = vpSpan;
    (*d).contentSpan = ctSpan;
}

;;GETTER
static f32 ScrollBar_offsetField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).offset;
}

;;SETTER
static fn ScrollBar_setOffsetField(ScrollBar sb, f32 offset)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).offset = offset;
}

;;GETTER
static bool ScrollBar_draggingField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dragging;
}

;;SETTER
static fn ScrollBar_setDraggingField(ScrollBar sb, bool dragging)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragging = dragging;
}

;;GETTER
static f32 ScrollBar_grabOffsetField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragGrabOffset;
}

;;SETTER
static fn ScrollBar_setGrabOffsetField(ScrollBar sb, f32 grabOffset)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragGrabOffset = grabOffset;
}

;;GETTER
static f32 ScrollBar_dragScreenXField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenX;
}

;;GETTER
static f32 ScrollBar_dragScreenYField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenY;
}

;;SETTER
static fn ScrollBar_setDragScreenPos(ScrollBar sb, f32 sx, f32 sy)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragScreenX = sx;
    (*d).dragScreenY = sy;
}

;;GETTER
static ScrollBarChangeFn ScrollBar_onChangeFnField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any ScrollBar_onChangeUdField(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn ScrollBar_setOnChangeFields(ScrollBar sb, ScrollBarChangeFn cb, any userdata)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = userdata;
}

static fn scrollBarComputeThumbMetrics(ScrollBar sb, f32 trackW, f32 trackH,
                                        f32 *outTrackLen, f32 *outThumbLen, f32 *outThumbPos)
{
    ScrollBarOrientation orient = ScrollBar_orientField(sb);
    f32 primary = (orient == SCROLLBAR_HORIZONTAL) ? trackW : trackH;
    f32 trackLen = primary - SCROLLBAR_INSET * 2.0f;
    if (trackLen < 1.0f)
        trackLen = 1.0f;

    f32 vp = ScrollBar_viewportSpanField(sb);
    f32 ct = ScrollBar_contentSpanField(sb);
    f32 maxOff = ScrollBar_maxOffset(sb);

    f32 ratio = (ct > 0.0f && vp > 0.0f) ? (vp / ct) : 1.0f;
    if (ratio > 1.0f)
        ratio = 1.0f;

    f32 thumbLen = trackLen * ratio;
    if (thumbLen < SCROLLBAR_MIN_THUMB)
        thumbLen = SCROLLBAR_MIN_THUMB;

    if (thumbLen > trackLen)
        thumbLen = trackLen;

    f32 travel = trackLen - thumbLen;
    f32 t = maxOff > 0.0f ? (ScrollBar_offsetField(sb) / maxOff) : 0.0f;
    if (t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    *outTrackLen = trackLen;
    *outThumbLen = thumbLen;
    *outThumbPos = SCROLLBAR_INSET + travel * t;
}

static fn scrollBarSyncThumb(ScrollBar sb, f32 trackW, f32 trackH)
{
    Panel thumb = ScrollBar_thumbField(sb);
    if (!thumb.pointer)
        return;

    f32 w = trackW > 0.0f ? trackW : 0.0f;
    f32 h = trackH > 0.0f ? trackH : 0.0f;
    f32 trackLen = 0.0f;
    f32 thumbLen = 0.0f;
    f32 thumbPos = 0.0f;
    scrollBarComputeThumbMetrics(sb, w, h, &trackLen, &thumbLen, &thumbPos);
    (discard) trackLen;

    ScrollBarOrientation orient = ScrollBar_orientField(sb);
    if (orient == SCROLLBAR_HORIZONTAL) {
        f32 th = h - SCROLLBAR_INSET * 2.0f;
        if (th < 4.0f)
            th = 4.0f;

        Panel_setSize(thumb, thumbLen, th);
        Panel_setLocation(thumb, thumbPos, SCROLLBAR_INSET);
        Panel_setRadius(thumb, th * 0.5f);
        return;
    }

    f32 tw = w - SCROLLBAR_INSET * 2.0f;
    if (tw < 4.0f)
        tw = 4.0f;

    Panel_setSize(thumb, tw, thumbLen);
    Panel_setLocation(thumb, SCROLLBAR_INSET, thumbPos);
    Panel_setRadius(thumb, tw * 0.5f);
}

static fn scrollBarSyncCurrent(ScrollBar sb)
{
    Panel p = ScrollBar_panel(sb);
    if (!p.pointer)
        return;

    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    scrollBarSyncThumb(sb, w, h);
}

static bool scrollBarPullFromBound(ScrollBar sb)
{
    ScrollPanel sp = ScrollBar_boundField(sb);
    if (!sp.pointer)
        return false;

    ScrollBarOrientation orient = ScrollBar_orientField(sb);
    f32 nextVp = (orient == SCROLLBAR_HORIZONTAL)
        ? ScrollPanel_viewportWidth(sp)
        : ScrollPanel_viewportHeight(sp);
    f32 nextCt = (orient == SCROLLBAR_HORIZONTAL)
        ? ScrollPanel_contentWidth(sp)
        : ScrollPanel_contentHeight(sp);
    f32 nextOff = (orient == SCROLLBAR_HORIZONTAL)
        ? ScrollPanel_getOffsetX(sp)
        : ScrollPanel_getOffsetY(sp);

    if (!isfinite(nextVp) || nextVp < 0.0f)
        nextVp = 0.0f;

    if (!isfinite(nextCt) || nextCt < 0.0f)
        nextCt = 0.0f;

    f32 maxOff = (nextCt > nextVp) ? (nextCt - nextVp) : 0.0f;
    if (!isfinite(nextOff) || nextOff < 0.0f)
        nextOff = 0.0f;

    if (nextOff > maxOff)
        nextOff = maxOff;

    bool changed = fabsf(nextVp - ScrollBar_viewportSpanField(sb)) > 0.01f ||
                   fabsf(nextCt - ScrollBar_contentSpanField(sb)) > 0.01f ||
                   fabsf(nextOff - ScrollBar_offsetField(sb)) > 0.01f;

    ScrollBar_setSpanFields(sb, nextVp, nextCt);
    ScrollBar_setOffsetField(sb, nextOff);
    if (changed)
        scrollBarSyncCurrent(sb);

    return changed;
}

static fn scrollBarApplyOffset(ScrollBar sb, f32 offset, bool pushToBound, bool fireChange)
{
    if (!sb.pointer)
        return;

    f32 maxOff = ScrollBar_maxOffset(sb);
    f32 next = isfinite(offset) ? offset : 0.0f;
    if (next < 0.0f)
        next = 0.0f;

    if (next > maxOff)
        next = maxOff;

    f32 prev = ScrollBar_offsetField(sb);
    ScrollBar_setOffsetField(sb, next);
    scrollBarSyncCurrent(sb);

    if (pushToBound) {
        ScrollPanel sp = ScrollBar_boundField(sb);
        if (sp.pointer) {
            if (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL)
                ScrollPanel_setOffset(sp, next, ScrollPanel_getOffsetY(sp));
            else
                ScrollPanel_setOffset(sp, ScrollPanel_getOffsetX(sp), next);
        }
    }

    if (fireChange && fabsf(next - prev) > 1e-4f) {
        ScrollBarChangeFn cb = ScrollBar_onChangeFnField(sb);
        if (cb)
            cb(sb, next, ScrollBar_onChangeUdField(sb));
    }
}

static fn scrollBarSetFromLocal(ScrollBar sb, f32 localX, f32 localY)
{
    Panel p = ScrollBar_panel(sb);
    if (!p.pointer)
        return;

    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);

    f32 trackLen = 0.0f;
    f32 thumbLen = 0.0f;
    f32 thumbPos = 0.0f;
    scrollBarComputeThumbMetrics(sb, w, h, &trackLen, &thumbLen, &thumbPos);
    (discard) thumbPos;

    f32 travel = trackLen - thumbLen;
    if (travel <= 1e-4f) {
        scrollBarApplyOffset(sb, 0.0f, true, true);
        return;
    }

    f32 axisCoord = (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL) ? localX : localY;
    f32 desiredStart = axisCoord - ScrollBar_grabOffsetField(sb);
    f32 t = (desiredStart - SCROLLBAR_INSET) / travel;
    if (t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    scrollBarApplyOffset(sb, t * ScrollBar_maxOffset(sb), true, true);
}

static fn scrollBarOnPress(Panel panel, f32 localX, f32 localY, any userdata)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) userdata;
    if (!sb.pointer || !panel.pointer)
        return;

    f32 sx = 0.0f;
    f32 sy = 0.0f;
    if (Panel_projectPoint(panel, localX, localY, &sx, &sy)) {
        ScrollBar_setDragScreenPos(sb, sx, sy);
    } else {
        Rect r = Panel_resolvedRect(panel);
        ScrollBar_setDragScreenPos(sb, r.x + localX, r.y + localY);
    }

    Rect r = Panel_resolvedRect(panel);
    f32 w = r.width > 0.0f ? r.width : Panel_width(panel);
    f32 h = r.height > 0.0f ? r.height : Panel_height(panel);
    f32 trackLen = 0.0f;
    f32 thumbLen = 0.0f;
    f32 thumbPos = 0.0f;
    scrollBarComputeThumbMetrics(sb, w, h, &trackLen, &thumbLen, &thumbPos);
    (discard) trackLen;

    f32 axisCoord = (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL) ? localX : localY;
    if (axisCoord >= thumbPos && axisCoord <= thumbPos + thumbLen) {
        ScrollBar_setGrabOffsetField(sb, axisCoord - thumbPos);
    } else {
        ScrollBar_setGrabOffsetField(sb, thumbLen * 0.5f);
        scrollBarSetFromLocal(sb, localX, localY);
    }

    ScrollBar_setDraggingField(sb, true);
}

static fn scrollBarOnDrag(Panel panel, f32 dx, f32 dy, any userdata)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) userdata;
    if (!sb.pointer || !panel.pointer)
        return;

    (Panel_moveBy)(panel, -dx, -dy);

    if (!ScrollBar_draggingField(sb)) {
        Rect r = Panel_resolvedRect(panel);
        f32 w = r.width > 0.0f ? r.width : Panel_width(panel);
        f32 h = r.height > 0.0f ? r.height : Panel_height(panel);
        f32 trackLen = 0.0f;
        f32 thumbLen = 0.0f;
        f32 thumbPos = 0.0f;
        scrollBarComputeThumbMetrics(sb, w, h, &trackLen, &thumbLen, &thumbPos);
        (discard) trackLen;

        f32 lx = (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL)
            ? (thumbPos + thumbLen * 0.5f) : (w * 0.5f);
        f32 ly = (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL)
            ? (h * 0.5f) : (thumbPos + thumbLen * 0.5f);
        ScrollBar_setGrabOffsetField(sb, thumbLen * 0.5f);
        f32 sx = 0.0f;
        f32 sy = 0.0f;
        if (Panel_projectPoint(panel, lx, ly, &sx, &sy))
            ScrollBar_setDragScreenPos(sb, sx, sy);
        else
            ScrollBar_setDragScreenPos(sb, lx, ly);

        ScrollBar_setDraggingField(sb, true);
    }

    f32 nextSX = ScrollBar_dragScreenXField(sb) + dx;
    f32 nextSY = ScrollBar_dragScreenYField(sb) + dy;
    ScrollBar_setDragScreenPos(sb, nextSX, nextSY);

    f32 localX = 0.0f;
    f32 localY = 0.0f;
    if (Panel_unprojectPoint(panel, nextSX, nextSY, &localX, &localY))
        scrollBarSetFromLocal(sb, localX, localY);
}

static fn scrollBarOnRelease([[maybe_unused]] Panel panel,
                             [[maybe_unused]] f32 localX,
                             [[maybe_unused]] f32 localY,
                             any userdata)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) userdata;
    if (!sb.pointer)
        return;

    ScrollBar_setDraggingField(sb, false);
}

static bool scrollBarOnScroll([[maybe_unused]] Panel panel, f32 dx, f32 dy, any userdata)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) userdata;
    if (!sb.pointer)
        return false;

    f32 delta = (ScrollBar_orientField(sb) == SCROLLBAR_HORIZONTAL)
        ? (dx != 0.0f ? -dx : -dy)
        : -dy;
    if (!isfinite(delta) || delta == 0.0f)
        return false;

    scrollBarApplyOffset(sb, ScrollBar_offsetField(sb) + delta * 24.0f, true, true);
    return true;
}

static bool scrollBarOnTick([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dtSeconds, any userdata)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) userdata;
    if (!sb.pointer || ScrollBar_draggingField(sb))
        return false;

    return scrollBarPullFromBound(sb);
}

static fn scrollBarOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = (ScrollBarData*) ud;
    if (!sb.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    (discard) scrollBarPullFromBound(sb);
    scrollBarSyncThumb(sb, resolvedRect.width, resolvedRect.height);
}

static ScrollBar ScrollBar_init(ScrollBarOrientation orient, f32 width, f32 height)
{
    ScrollBarData *d = (ScrollBarData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ScrollBarData));
    if (!d)
        return ScrollBar_zero();

    memset(d, 0, sizeof(ScrollBarData));
    ScrollBar sb = ScrollBar_zero();
    sb.id = TYPE_BYTE_ARRAY;
    sb.pointer = d;
    ScrollBarOrientation safeOrient = (orient == SCROLLBAR_HORIZONTAL)
        ? SCROLLBAR_HORIZONTAL : SCROLLBAR_VERTICAL;
    f32 defW = (safeOrient == SCROLLBAR_HORIZONTAL) ? SCROLLBAR_DEFAULT_LENGTH : SCROLLBAR_DEFAULT_THICK;
    f32 defH = (safeOrient == SCROLLBAR_HORIZONTAL) ? SCROLLBAR_DEFAULT_THICK : SCROLLBAR_DEFAULT_LENGTH;
    f32 w = width > 0.0f ? width : defW;
    f32 h = height > 0.0f ? height : defH;

    Panel p = ScrollBar_baseMut(sb);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), sb.pointer);
        return ScrollBar_zero();
    }

    Panel thumb = Panel(SCROLLBAR_MIN_THUMB, SCROLLBAR_DEFAULT_THICK - SCROLLBAR_INSET * 2.0f);
    if (!thumb.pointer) {
        Panel_destroy(&p);
        return ScrollBar_zero();
    }

    Panel_setBackground(p, ColorRGBA_pack(19u, 25u, 38u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(50u, 64u, 94u, 255u), 1.0f);
    Panel_setRadius(p, 7.0f);
    Panel_setClipsChildren(p, true);
    Panel_setDraggable(p, true);

    Panel_setBackground(thumb, ColorRGBA_pack(118u, 146u, 192u, 220u));
    Panel_setPointerEvents(thumb, PANEL_POINTER_NONE);

    if (!Panel_add(p, thumb)) {
        Panel_destroy(&thumb);
        Panel_destroy(&p);
        return ScrollBar_zero();
    }

    ScrollBar_setThumbField(sb, thumb);
    ScrollBar_setOrientField(sb, safeOrient);
    ScrollBar_setSpanFields(sb, 100.0f, 100.0f);
    ScrollBar_setOffsetField(sb, 0.0f);

    Panel_onPress(p, scrollBarOnPress, sb.pointer);
    Panel_onDrag(p, scrollBarOnDrag, sb.pointer);
    Panel_onRelease(p, scrollBarOnRelease, sb.pointer);
    Panel_onScroll(p, scrollBarOnScroll, sb.pointer);
    Panel_onTick(p, scrollBarOnTick, sb.pointer);
    Panel_setOnLayout(p, scrollBarOnLayout, sb.pointer);

    scrollBarSyncThumb(sb, w, h);
    return sb;
}

;;CONSTRUCTOR
ScrollBar ScrollBar_0()
{
    return ScrollBar_init(SCROLLBAR_VERTICAL, SCROLLBAR_DEFAULT_THICK, SCROLLBAR_DEFAULT_LENGTH);
}

;;CONSTRUCTOR
ScrollBar ScrollBar_1(ScrollBarOrientation orient)
{
    return ScrollBar_init(orient, 0.0f, 0.0f);
}

;;CONSTRUCTOR
ScrollBar ScrollBar_3(ScrollBarOrientation orient, f32 width, f32 height)
{
    return ScrollBar_init(orient, width, height);
}

;;DECONSTRUCT
fn ScrollBar_destroy(ScrollBar *sb)
{
    if (!sb)
        return;

    Panel p = ScrollBar_panel(*sb);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel ScrollBar_panel(ScrollBar sb)
{
    ScrollBarData *d = sb.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sb.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

Panel ScrollBar_thumb(ScrollBar sb)
{
    return ScrollBar_thumbField(sb);
}

ScrollBarOrientation ScrollBar_orientation(ScrollBar sb)
{
    return ScrollBar_orientField(sb);
}

fn ScrollBar_bindScrollPanel(ScrollBar sb, ScrollPanel sp)
{
    if (!sb.pointer)
        return;

    ScrollBar_setBoundField(sb, sp);
    (discard) scrollBarPullFromBound(sb);
    scrollBarSyncCurrent(sb);
}

ScrollPanel ScrollBar_boundScrollPanel(ScrollBar sb)
{
    return ScrollBar_boundField(sb);
}

fn ScrollBar_setRange(ScrollBar sb, f32 viewportSpan, f32 contentSpan)
{
    if (!sb.pointer)
        return;

    f32 vp = (isfinite(viewportSpan) && viewportSpan > 0.0f) ? viewportSpan : 0.0f;
    f32 ct = (isfinite(contentSpan) && contentSpan > 0.0f) ? contentSpan : 0.0f;
    ScrollBar_setSpanFields(sb, vp, ct);
    scrollBarApplyOffset(sb, ScrollBar_offsetField(sb), false, false);
}

fn ScrollBar_setOffset(ScrollBar sb, f32 offset)
{
    scrollBarApplyOffset(sb, offset, true, false);
}

f32 ScrollBar_offset(ScrollBar sb)
{
    return ScrollBar_offsetField(sb);
}

f32 ScrollBar_maxOffset(ScrollBar sb)
{
    if (!sb.pointer)
        return 0.0f;

    f32 diff = ScrollBar_contentSpanField(sb) - ScrollBar_viewportSpanField(sb);
    return diff > 0.0f ? diff : 0.0f;
}

fn ScrollBar_onChange(ScrollBar sb, ScrollBarChangeFn callback, any userdata)
{
    ScrollBar_setOnChangeFields(sb, callback, userdata);
}
