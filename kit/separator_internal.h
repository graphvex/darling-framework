#ifndef DARLING_KIT_SEPARATOR_INTERNAL_H
#define DARLING_KIT_SEPARATOR_INTERNAL_H

/**
 * darling/kit/separator_internal.h -- internal storage layout for Separator inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/separator.h"

/**
 * Separator storage inheriting Panel at offset 0.
 *
 * Panel base       - embedded hairline divider Panel bool vertical    - false for horizontal rule, true for vertical divider
 * f32 length       - length along major axis in Frame units
 * f32 thickness    - thickness along minor axis in Frame units (default 1.0)
 * u32 colorRGBA    - explicit RGBA8 override (0 uses Theme BORDER color)
 */
struct SeparatorData {
    ContentPanelData base;
    bool vertical;
    f32 length;
    f32 thickness;
    u32 colorRGBA;
};

#endif
