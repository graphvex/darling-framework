#ifndef DARLING_PANEL_SCROLL_PANEL_H
#define DARLING_PANEL_SCROLL_PANEL_H

/**
 * darling/panel/scroll_panel.h -- clipped viewport ScrollPanel over darling Panel
 * with all scroll motion, inertia, and elastic spring physics owned by ramon's
 * ScrollPhysics.
 *
 * The base ScrollPanel viewport Panel owns child clipping; the content Panel is
 * offset by -(offset + overshoot) without scaling or distorting children.
 * Panel_setLocation moves the ScrollPanel element itself, while
 * ScrollPanel_setOffset positions the scrollable content origin inside it.
 * Horizontal and vertical axes each support explicit AUTO, ON, and OFF policies.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("ScrollKeystone")

/**
 * Scroll response and edge-behavior keystone policy for ScrollPanel
 * (mapped directly onto ramon's ScrollPhysicsMode).
 *
 * SCROLL_KEYSTONE_DEADSTOP - high-friction zero-inertia stop; halts immediately on stop
 * SCROLL_KEYSTONE_BLIT     - zero-inertia integer-snapped pixel-step blit scrolling
 * SCROLL_KEYSTONE_STRETCH  - elastic rubber-band overscroll at bounds with ramon spring-back
 * SCROLL_KEYSTONE_INERTIA  - smooth momentum glide using ramon friction, hard-clamped
 */
typedef enum ScrollKeystone {
    SCROLL_KEYSTONE_DEADSTOP = 0,
    SCROLL_KEYSTONE_BLIT     = 1,
    SCROLL_KEYSTONE_STRETCH  = 2,
    SCROLL_KEYSTONE_INERTIA  = 3
} ScrollKeystone;

;;CLASSNAME("ScrollAxisPolicy")

/**
 * Per-axis scroll enable policy for horizontal and vertical ScrollPanel axes.
 *
 * SCROLL_AXIS_AUTO - enabled automatically when content exceeds viewport
 * SCROLL_AXIS_ON   - explicitly enabled (allows rubber-band bounce even at bounds)
 * SCROLL_AXIS_OFF  - explicitly disabled (locks offset to 0, hides thumb, bubbles wheel)
 */
typedef enum ScrollAxisPolicy {
    SCROLL_AXIS_AUTO = 0,
    SCROLL_AXIS_ON   = 1,
    SCROLL_AXIS_OFF  = 2
} ScrollAxisPolicy;

;;CLASSNAME("ScrollPanel")

typedef struct ScrollPanel ScrollPanel;
typedef struct ScrollPhysics ScrollPhysics;

ScrollPanel *ScrollPanel_0();
ScrollPanel *ScrollPanel_1(f32 viewSize);
ScrollPanel *ScrollPanel_2(f32 viewW, f32 viewH);
#define ScrollPanel(...) CONSTRUCTOR_DISPATCH(ScrollPanel, __VA_ARGS__)
fn ScrollPanel_destroy(ScrollPanel *scroll);

Panel *ScrollPanel_panel(const ScrollPanel *scroll);
Panel *ScrollPanel_content(const ScrollPanel *scroll);
Panel *ScrollPanel_horizontalThumb(const ScrollPanel *scroll);
Panel *ScrollPanel_verticalThumb(const ScrollPanel *scroll);
bool ScrollPanel_setContent(ScrollPanel *scroll, Panel *content);
#ifndef DARLING_PANEL_IMPL
#define ScrollPanel_setContent(scroll, content) (ScrollPanel_setContent)((scroll), Panel_as(content))
#endif

fn ScrollPanel_setViewportSize(ScrollPanel *scroll, f32 w, f32 h);
fn ScrollPanel_setContentSize(ScrollPanel *scroll, f32 w, f32 h);
fn ScrollPanel_setFitWidth(ScrollPanel *scroll, bool fitWidth);
bool ScrollPanel_fitWidth(const ScrollPanel *scroll);
f32 ScrollPanel_viewportWidth(const ScrollPanel *scroll);
f32 ScrollPanel_viewportHeight(const ScrollPanel *scroll);
f32 ScrollPanel_contentWidth(const ScrollPanel *scroll);
f32 ScrollPanel_contentHeight(const ScrollPanel *scroll);

fn ScrollPanel_setOffset(ScrollPanel *scroll, f32 x, f32 y);
f32 ScrollPanel_getOffsetX(const ScrollPanel *scroll);
f32 ScrollPanel_getOffsetY(const ScrollPanel *scroll);
fn ScrollPanel_scrollBy(ScrollPanel *scroll, f32 dx, f32 dy);
fn ScrollPanel_setHorizontalScroll(ScrollPanel *scroll, ScrollAxisPolicy policy);
ScrollAxisPolicy ScrollPanel_horizontalScroll(const ScrollPanel *scroll);
fn ScrollPanel_setVerticalScroll(ScrollPanel *scroll, ScrollAxisPolicy policy);
ScrollAxisPolicy ScrollPanel_verticalScroll(const ScrollPanel *scroll);
ScrollPhysics *ScrollPanel_physics(const ScrollPanel *scroll);
f32 ScrollPanel_maxX(const ScrollPanel *scroll);
f32 ScrollPanel_maxY(const ScrollPanel *scroll);
bool ScrollPanel_canScrollX(const ScrollPanel *scroll);
bool ScrollPanel_canScrollY(const ScrollPanel *scroll);

/** Keystone policy & scroll physics knobs (friction, acceleration, wheel input, clock step). */
fn ScrollPanel_setKeystone(ScrollPanel *scroll, ScrollKeystone keystone);
ScrollKeystone ScrollPanel_keystone(const ScrollPanel *scroll);
fn ScrollPanel_setScrollFriction(ScrollPanel *scroll, f32 friction);
f32 ScrollPanel_scrollFriction(const ScrollPanel *scroll);
fn ScrollPanel_setScrollAcceleration(ScrollPanel *scroll, f32 acceleration);
f32 ScrollPanel_scrollAcceleration(const ScrollPanel *scroll);
bool ScrollPanel_applyWheel(ScrollPanel *scroll, f32 dx, f32 dy);
bool ScrollPanel_applyWheelAt(ScrollPanel *scroll, f32 dx, f32 dy, u64 nowMs);
fn ScrollPanel_resetLatch(ScrollPanel *scroll);
bool ScrollPanel_step(ScrollPanel *scroll, f32 dtSeconds);
f32 ScrollPanel_velocityX(const ScrollPanel *scroll);
f32 ScrollPanel_velocityY(const ScrollPanel *scroll);
f32 ScrollPanel_overshootX(const ScrollPanel *scroll);
f32 ScrollPanel_overshootY(const ScrollPanel *scroll);

/** Scrollthumb appearance (horizontal and vertical thumbs with rounded corners). */
fn ScrollPanel_setThumbThickness(ScrollPanel *scroll, f32 thickness);
f32 ScrollPanel_thumbThickness(const ScrollPanel *scroll);
fn ScrollPanel_setThumbRadius(ScrollPanel *scroll, f32 radius);
f32 ScrollPanel_thumbRadius(const ScrollPanel *scroll);
fn ScrollPanel_setThumbColor(ScrollPanel *scroll, u32 rgba);
u32 ScrollPanel_thumbColor(const ScrollPanel *scroll);
fn ScrollPanel_setThumbInset(ScrollPanel *scroll, f32 inset);
f32 ScrollPanel_thumbInset(const ScrollPanel *scroll);

fn ScrollPanel_revalidate(ScrollPanel *scroll);

#endif
