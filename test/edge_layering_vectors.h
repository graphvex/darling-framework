#ifndef DARLING_TEST_EDGE_LAYERING_VECTORS_H
#define DARLING_TEST_EDGE_LAYERING_VECTORS_H

#include "vex.h"

#define EDGE_LAYERING_PAIRWISE_COUNT 60u

/**
 * Generated t=2 pairwise covering array for preset 'darling-layering'.
 * Full (2+e)^k space: 20160 | 2^k core: 64 | pairwise vectors: 60.
 *
 * u8 elementKindMode      - 0=off_panel, 1=on_leaf_button, 2=scroll_container, 3=input_widget, 4=overlay_widget, 5=media_canvas
 * u8 layerBandMode        - 0=off_middle, 1=on_top4, 2=bottom4, 3=reject_top_maximum_5, 4=reject_underflow_neg5, 5=reject_int_max, 6=reject_int_min
 * u8 zValueMode           - 0=off_0, 1=on_pos_10, 2=neg_10, 3=collision_pushdown, 4=int_min_underflow, 5=int_max_ceiling
 * u8 siblingOrderMode     - 0=off_single, 1=on_chain_6_to_10, 2=cross_layer_iso, 3=over_128_children
 * u8 overlayPrivilegeMode - 0=off_none, 1=on_combobox, 2=menu_context, 3=popover_tooltip, 4=palette_sheet_toast
 * u8 pointerHitMode       - 0=off_none, 1=on_top_layer_wins, 2=same_layer_high_z_wins, 3=overlay_beats_top4
 */
typedef struct EdgeLayeringVector {
    u8 elementKindMode;
    u8 layerBandMode;
    u8 zValueMode;
    u8 siblingOrderMode;
    u8 overlayPrivilegeMode;
    u8 pointerHitMode;
} EdgeLayeringVector;

/**
 * Covering array of 60 t=2 pairwise vectors for preset 'darling-layering'.
 */
static const EdgeLayeringVector g_edgeLayeringPairwise[EDGE_LAYERING_PAIRWISE_COUNT] = {
    { 3, 3, 0, 0, 2, 2 },
    { 2, 1, 4, 2, 4, 1 },
    { 1, 0, 2, 3, 1, 3 },
    { 2, 4, 1, 3, 0, 2 },
    { 0, 5, 5, 0, 1, 1 },
    { 3, 1, 5, 1, 0, 3 },
    { 1, 3, 3, 0, 0, 0 },
    { 0, 0, 1, 1, 3, 1 },
    { 4, 6, 1, 3, 2, 0 },
    { 3, 5, 3, 2, 3, 0 },
    { 3, 2, 2, 3, 4, 1 },
    { 5, 1, 2, 0, 3, 2 },
    { 4, 2, 3, 2, 2, 2 },
    { 4, 5, 0, 2, 0, 3 },
    { 5, 3, 4, 1, 1, 2 },
    { 4, 4, 4, 1, 1, 0 },
    { 4, 4, 3, 0, 4, 3 },
    { 1, 6, 0, 3, 0, 1 },
    { 0, 6, 2, 2, 1, 3 },
    { 2, 0, 0, 0, 2, 3 },
    { 1, 1, 4, 1, 2, 1 },
    { 5, 0, 5, 3, 4, 2 },
    { 1, 2, 0, 1, 4, 0 },
    { 2, 3, 1, 1, 3, 3 },
    { 5, 4, 1, 2, 2, 1 },
    { 4, 6, 5, 0, 3, 1 },
    { 1, 5, 1, 1, 4, 2 },
    { 4, 0, 2, 1, 0, 0 },
    { 2, 6, 3, 1, 1, 1 },
    { 3, 2, 1, 0, 1, 0 },
    { 0, 3, 2, 3, 4, 0 },
    { 0, 4, 4, 0, 4, 3 },
    { 5, 5, 5, 2, 0, 0 },
    { 3, 6, 4, 1, 0, 1 },
    { 2, 4, 5, 1, 3, 0 },
    { 0, 5, 4, 3, 0, 2 },
    { 4, 3, 3, 2, 4, 1 },
    { 0, 6, 3, 3, 2, 2 },
    { 4, 1, 2, 3, 1, 1 },
    { 0, 2, 5, 3, 3, 1 },
    { 0, 1, 0, 2, 3, 0 },
    { 5, 2, 1, 2, 3, 3 },
    { 3, 5, 2, 0, 2, 3 },
    { 1, 6, 5, 2, 3, 2 },
    { 5, 6, 0, 3, 1, 2 },
    { 2, 2, 3, 2, 0, 3 },
    { 3, 4, 0, 0, 1, 2 },
    { 0, 3, 5, 0, 2, 1 },
    { 5, 4, 3, 2, 3, 0 },
    { 1, 0, 4, 2, 2, 3 },
    { 2, 2, 4, 0, 3, 2 },
    { 2, 1, 2, 0, 2, 1 },
    { 2, 6, 1, 1, 4, 3 },
    { 4, 4, 2, 3, 0, 3 },
    { 2, 5, 3, 0, 4, 0 },
    { 3, 0, 0, 0, 2, 0 },
    { 5, 1, 1, 3, 4, 2 },
    { 4, 1, 3, 2, 3, 3 },
    { 1, 4, 0, 0, 2, 0 },
    { 2, 0, 3, 0, 1, 3 }
};

#endif
