#ifndef DARLING_FEEDBACK_SPINNER_INTERNAL_H
#define DARLING_FEEDBACK_SPINNER_INTERNAL_H

#include "feedback/spinner.h"
#include "panel/panel_element.h"

/**
 * Internal storage for Spinner embedding Panel at offset 0.
 *
 * Panel base       - embedded container Panel at offset 0
 * Panel dots[]    - owned orbital dot child Panels
 * f32 size         - configured spinner dimension in Frame units
 * u32 colorRGBA    - packed RGBA8 dot fill color
 * f32 speed        - rotation frequency in cycles per second
 * f32 phase        - normalized phase in [0.0, 1.0)
 * bool spinning    - true while animation is active
 */
struct SpinnerData {
    ContentPanelData base;
    Panel dots[SPINNER_DOT_COUNT];
    f32 size;
    u32 colorRGBA;
    f32 speed;
    f32 phase;
    bool spinning;
};

#endif
