#ifndef DARLING_PANEL_SCROLL_PANEL_H
#define DARLING_PANEL_SCROLL_PANEL_H

/**
 * darling/panel/scroll_panel.h -- clipped viewport ScrollPanel over darling Panel.
 * The viewport Panel clips children; the content Panel is offset by (-offsetX, -offsetY)
 * and end-clamped on every write so shrinking content or viewport never maroons the view.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("ScrollPanel")

typedef struct ScrollPanel ScrollPanel;

ScrollPanel *ScrollPanel_0();
ScrollPanel *ScrollPanel_1(f32 viewSize);
ScrollPanel *ScrollPanel_2(f32 viewW, f32 viewH);
#define ScrollPanel(...) CONSTRUCTOR_DISPATCH(ScrollPanel, __VA_ARGS__)
fn ScrollPanel_destroy(ScrollPanel *scroll);

Panel *ScrollPanel_panel(const ScrollPanel *scroll);
Panel *ScrollPanel_content(const ScrollPanel *scroll);
bool ScrollPanel_setContent(ScrollPanel *scroll, Panel *content);

fn ScrollPanel_setViewportSize(ScrollPanel *scroll, f32 w, f32 h);
fn ScrollPanel_setContentSize(ScrollPanel *scroll, f32 w, f32 h);
f32 ScrollPanel_viewportWidth(const ScrollPanel *scroll);
f32 ScrollPanel_viewportHeight(const ScrollPanel *scroll);
f32 ScrollPanel_contentWidth(const ScrollPanel *scroll);
f32 ScrollPanel_contentHeight(const ScrollPanel *scroll);

fn ScrollPanel_setOffset(ScrollPanel *scroll, f32 x, f32 y);
f32 ScrollPanel_getOffsetX(const ScrollPanel *scroll);
f32 ScrollPanel_getOffsetY(const ScrollPanel *scroll);
fn ScrollPanel_scrollBy(ScrollPanel *scroll, f32 dx, f32 dy);
f32 ScrollPanel_maxX(const ScrollPanel *scroll);
f32 ScrollPanel_maxY(const ScrollPanel *scroll);
bool ScrollPanel_canScrollX(const ScrollPanel *scroll);
bool ScrollPanel_canScrollY(const ScrollPanel *scroll);

fn ScrollPanel_revalidate(ScrollPanel *scroll);

#endif
