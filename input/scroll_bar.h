#ifndef DARLING_INPUT_SCROLL_BAR_H
#define DARLING_INPUT_SCROLL_BAR_H

/**
 * darling/input/scroll_bar.h -- standalone and ScrollPanel-bound ScrollBar
 * widget inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"

;;CLASSNAME("ScrollBarOrientation")

/**
 * Axis orientation for a ScrollBar track.
 *
 * SCROLLBAR_VERTICAL   - vertical scroll track
 * SCROLLBAR_HORIZONTAL - horizontal scroll track
 */
typedef enum ScrollBarOrientation {
    SCROLLBAR_VERTICAL   = 0,
    SCROLLBAR_HORIZONTAL = 1
} ScrollBarOrientation;

;;CLASSNAME("ScrollBar")

typedef struct ScrollBar ScrollBar;
typedef fn (*ScrollBarChangeFn)(ScrollBar *bar, f32 offset, any userdata);

ScrollBar *ScrollBar_0();
ScrollBar *ScrollBar_1(ScrollBarOrientation orient);
ScrollBar *ScrollBar_3(ScrollBarOrientation orient, f32 width, f32 height);
#define ScrollBar(...) CONSTRUCTOR_DISPATCH(ScrollBar, __VA_ARGS__)

fn ScrollBar_destroy(ScrollBar *sb);

Panel *ScrollBar_panel(const ScrollBar *sb);
Panel *ScrollBar_thumb(const ScrollBar *sb);
ScrollBarOrientation ScrollBar_orientation(const ScrollBar *sb);

fn ScrollBar_bindScrollPanel(ScrollBar *sb, ScrollPanel *sp);
ScrollPanel *ScrollBar_boundScrollPanel(const ScrollBar *sb);

fn ScrollBar_setRange(ScrollBar *sb, f32 viewportSpan, f32 contentSpan);
fn ScrollBar_setOffset(ScrollBar *sb, f32 offset);
f32 ScrollBar_offset(const ScrollBar *sb);
f32 ScrollBar_maxOffset(const ScrollBar *sb);

fn ScrollBar_onChange(ScrollBar *sb, ScrollBarChangeFn callback, any userdata);

#endif
