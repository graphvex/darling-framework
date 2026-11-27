#ifndef DARLING_OVERLAY_TOOLTIP_INTERNAL_H
#define DARLING_OVERLAY_TOOLTIP_INTERNAL_H

#include "overlay/tooltip.h"
#include "label/label.h"

/**
 * Internal storage for Tooltip.
 *
 * Panel *pill                - owned floating pill Panel mounted into OverlayRoot
 * Label *label               - owned text Label inside pill
 * Frame *hostFrame           - borrowed Frame owning OverlayRoot
 * Panel *target              - borrowed target Panel watched for hover
 * utf8 text[]                - NUL-terminated tooltip text buffer
 * f32 delaySec               - hover delay threshold in seconds
 * f32 hoverElapsed           - accumulated hover time in seconds
 * TooltipPlacement placement - preferred placement side
 * bool hovering              - true while target is hovered
 * bool open                  - true while pill is mounted in OverlayRoot
 * bool useTargetHoverHook    - true when Panel_onHover was attached on target
 */
struct Tooltip {
    Panel *pill;
    Label *label;
    Frame *hostFrame;
    Panel *target;
    utf8 text[TOOLTIP_TEXT_CAP];
    f32 delaySec;
    f32 hoverElapsed;
    TooltipPlacement placement;
    bool hovering;
    bool open;
    bool useTargetHoverHook;
};

#endif
