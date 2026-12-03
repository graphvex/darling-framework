#ifndef DARLING_OVERLAY_OVERLAY_ROOT_INTERNAL_H
#define DARLING_OVERLAY_OVERLAY_ROOT_INTERNAL_H

#include "overlay/overlay_root.h"
#include "panel/panel_element.h"

/**
 * OverlayRoot storage embedding Panel at offset 0.
 *
 * Panel base             - embedded top-level overlay container Panel OverlayEntry entries[] - stacked overlay entries (bottom to top)
 * u32 count              - active overlay entry count
 */
struct OverlayRootData {
    ContentPanelData base;
    OverlayEntry entries[OVERLAY_MAX_ENTRIES];
    u32 count;
};

#endif
