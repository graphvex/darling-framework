/** darling/panel/scroll_panel.c -- clipped viewport ScrollPanel over darling Panel. */

#include "vex.h"
#include "panel/scroll_panel.h"
#include "nio/darling_memory.h"

#include <string.h>

struct ScrollPanel {
    Panel *viewport;
    Panel *content;
    f32 viewW;
    f32 viewH;
    f32 contentW;
    f32 contentH;
    f32 offsetX;
    f32 offsetY;
};

;;DEFINITION
/**
 * Clipped viewport ScrollPanel over darling Panel supporting bounded horizontal
 * and vertical scroll offsets.
 */

;;OVERVIEW
/**
 * CLASS: ScrollPanel (panel/scroll_panel.c)
 * Manages viewport and content Panels, clamping scroll offsets to content bounds.
 */

;;GETTER
static Panel *ScrollPanel_viewportField(const ScrollPanel *s)
{
    return s ? (*s).viewport : nullptr;
}
;;SETTER
static fn ScrollPanel_setViewportField(ScrollPanel *s, Panel *p)
{
    if (s)
        (*s).viewport = p;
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

static fn scrollApplyToPanels(ScrollPanel *s) {
    Panel *vp = ScrollPanel_viewportField(s);
    if (vp) {
        Panel_setSize(vp, ScrollPanel_viewWField(s), ScrollPanel_viewHField(s));
        Panel_setClipsChildren(vp, true);
    }
    Panel *content = ScrollPanel_contentField(s);
    if (content) {
        Panel_setAnchor(content, PART_TOP_LEFT);
        Panel_setPivot(content, PART_TOP_LEFT);
        Panel_setOffset(content, -ScrollPanel_offsetXField(s), -ScrollPanel_offsetYField(s));
    }
}

static ScrollPanel *ScrollPanel_init(f32 viewW, f32 viewH) {
    ScrollPanel *s = (ScrollPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ScrollPanel));
    if (!s)
        return nullptr;
    memset(s, 0, sizeof(ScrollPanel));

    Panel *vp = Panel(viewW, viewH);
    if (!vp) {
        MemoryArena_free(Darling_arena(), s);
        return nullptr;
    }
    Panel_setClipsChildren(vp, true);
    Panel_setRadius(vp, 12.0f);
    Panel_setBackground(vp, ColorRGBA_pack(16u, 21u, 33u, 255u));
    Panel_setBorder(vp, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.5f);

    ScrollPanel_setViewportField(s, vp);
    ScrollPanel_setViewFields(s, viewW, viewH);
    return s;
}

ScrollPanel *ScrollPanel_0()
{
    return ScrollPanel_init(300.0f, 200.0f);
}
ScrollPanel *ScrollPanel_1(f32 viewSize)
{
    return ScrollPanel_init(viewSize, viewSize);
}
ScrollPanel *ScrollPanel_2(f32 viewW, f32 viewH)
{
    return ScrollPanel_init(viewW, viewH);
}

;;DECONSTRUCT
fn ScrollPanel_destroy(ScrollPanel *scroll) {
    if (!scroll)
        return;
    Panel *vp = ScrollPanel_viewportField(scroll);
    if (vp && !Panel_parent(vp) && !Panel_isOwnedByFrame(vp)) {
        Panel_destroy(vp);
    }
    MemoryArena_free(Darling_arena(), scroll);
}

Panel *ScrollPanel_panel(const ScrollPanel *scroll)
{
    return ScrollPanel_viewportField(scroll);
}
Panel *ScrollPanel_content(const ScrollPanel *scroll)
{
    return ScrollPanel_contentField(scroll);
}

bool ScrollPanel_setContent(ScrollPanel *scroll, Panel *content) {
    if (!scroll || !content)
        return false;
    Panel *vp = ScrollPanel_viewportField(scroll);
    if (!Panel_add(vp, content))
        return false;
    ScrollPanel_setContentField(scroll, content);
    ScrollPanel_setContentSizeFields(scroll, Panel_width(content), Panel_height(content));
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
    return true;
}

fn ScrollPanel_setViewportSize(ScrollPanel *scroll, f32 w, f32 h) {
    if (!scroll)
        return;
    ScrollPanel_setViewFields(scroll, w, h);
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
}

fn ScrollPanel_setContentSize(ScrollPanel *scroll, f32 w, f32 h) {
    if (!scroll)
        return;
    ScrollPanel_setContentSizeFields(scroll, w, h);
    if (ScrollPanel_contentField(scroll)) {
        Panel_setSize(ScrollPanel_contentField(scroll), w, h);
    }
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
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

fn ScrollPanel_revalidate(ScrollPanel *scroll) {
    if (!scroll)
        return;
    Panel *content = ScrollPanel_contentField(scroll);
    if (content) {
        ScrollPanel_setContentSizeFields(scroll, Panel_width(content), Panel_height(content));
    }
    ScrollPanel_setOffset(scroll, ScrollPanel_offsetXField(scroll), ScrollPanel_offsetYField(scroll));
}
