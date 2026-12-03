#ifndef DARLING_OVERLAY_TOAST_STACK_INTERNAL_H
#define DARLING_OVERLAY_TOAST_STACK_INTERNAL_H

#include "overlay/toast_stack.h"
#include "panel/panel_element.h"

/**
 * Internal storage for ToastStack embedding Panel at offset 0.
 *
 * Panel base             - embedded stack container Panel at offset 0
 * Toast items[]         - owned active Toast card array
 * u32 count              - active Toast count
 * f32 width              - configured stack width
 * f32 gap                - vertical gap between stacked Toast cards
 * f32 margin             - bottom-right Frame overlay margin
 * Frame hostFrame       - borrowed Frame when bound for overlay presentation
 * bool mountedInOverlay  - true while mounted in Frame_overlay
 * bool clearing          - re-entrancy guard during dismiss/clear
 */
struct ToastStackData {
    ContentPanelData base;
    Toast items[TOAST_STACK_MAX_ITEMS];
    u32 count;
    f32 width;
    f32 gap;
    f32 margin;
    Frame hostFrame;
    bool mountedInOverlay;
    bool clearing;
};

#endif
