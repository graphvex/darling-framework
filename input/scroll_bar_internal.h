#ifndef DARLING_INPUT_SCROLL_BAR_INTERNAL_H
#define DARLING_INPUT_SCROLL_BAR_INTERNAL_H

/**
 * darling/input/scroll_bar_internal.h -- internal storage layout for ScrollBar
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "input/scroll_bar.h"
#include "panel/panel_element.h"

/**
 * ScrollBar storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded track Panel
 * Panel *thumb                - owned draggable thumb Panel
 * ScrollBarOrientation orient - vertical or horizontal axis
 * ScrollPanel *boundScroll    - optional borrowed ScrollPanel synced on tick/drag
 * f32 viewportSpan            - visible viewport extent along track axis
 * f32 contentSpan             - total scrollable content extent along track axis
 * f32 offset                  - clamped scroll offset in [0, maxOffset]
 * bool dragging               - true while thumb/track drag is active
 * f32 dragGrabOffset          - pointer grab offset inside thumb along axis
 * f32 dragScreenX             - last pointer screen X during drag
 * f32 dragScreenY             - last pointer screen Y during drag
 * ScrollBarChangeFn onChangeCb - optional scroll offset change callback
 * any onChangeUd              - caller context forwarded to onChangeCb
 */
struct ScrollBar {
    ContentPanel base;
    Panel *thumb;
    ScrollBarOrientation orient;
    ScrollPanel *boundScroll;
    f32 viewportSpan;
    f32 contentSpan;
    f32 offset;
    bool dragging;
    f32 dragGrabOffset;
    f32 dragScreenX;
    f32 dragScreenY;
    ScrollBarChangeFn onChangeCb;
    any onChangeUd;
};

#endif
