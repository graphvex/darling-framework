#ifndef DARLING_OVERLAY_POPOVER_INTERNAL_H
#define DARLING_OVERLAY_POPOVER_INTERNAL_H

#include "overlay/popover.h"
#include "panel/panel_element.h"

/**
 * Popover storage embedding Panel at offset 0.
 *
 * Panel base            - embedded overlay card Panel at offset 0
 * Panel *content        - child content Panel mounted inside base
 * Frame *hostFrame      - borrowed Frame while open in OverlayRoot
 * Panel *previousFocus  - borrowed Panel focused prior to opening
 * f32 width             - configured width in Frame units
 * f32 height            - configured height in Frame units
 * f32 gap               - anchor offset gap in Frame units
 * bool open             - true while mounted in OverlayRoot
 * bool closing          - re-entrancy guard during close
 * PopoverCloseFn onCloseCb - optional close callback
 * any onCloseUd         - caller userdata passed to onCloseCb
 */
struct Popover {
    ContentPanel base;
    Panel *content;
    Frame *hostFrame;
    Panel *previousFocus;
    f32 width;
    f32 height;
    f32 gap;
    bool open;
    bool closing;
    PopoverCloseFn onCloseCb;
    any onCloseUd;
};

#endif
