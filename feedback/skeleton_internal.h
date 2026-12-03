#ifndef DARLING_FEEDBACK_SKELETON_INTERNAL_H
#define DARLING_FEEDBACK_SKELETON_INTERNAL_H

#include "feedback/skeleton.h"
#include "panel/panel_element.h"

/**
 * Internal storage for Skeleton embedding Panel at offset 0.
 *
 * Panel base       - embedded clipped placeholder track Panel at offset 0
 * Panel shimmer   - owned gradient highlight bar Panel swept left-to-right
 * u32 baseRGBA     - track background RGBA8 color
 * u32 highlightRGBA - shimmer gradient peak RGBA8 color
 * f32 phase        - normalized sweep phase in [0.0, 1.0)
 * f32 speed        - shimmer sweep speed in cycles per second
 * bool circle      - true for circular/pill corner radius
 * bool animated    - true while shimmer animation runs
 */
struct SkeletonData {
    ContentPanelData base;
    Panel shimmer;
    u32 baseRGBA;
    u32 highlightRGBA;
    f32 phase;
    f32 speed;
    bool circle;
    bool animated;
};

#endif
