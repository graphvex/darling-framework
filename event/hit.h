#ifndef DARLING_EVENT_HIT_H
#define DARLING_EVENT_HIT_H

#include "vex.h"
#include "collage.h" /** R4 borrows collage's Rect shape (no driver handles) */

/**
 * darling R4, event/hit.h
 *
 * RAW EVENTS IN, RESOLVED COORDINATES OUT. Widgets used to each re-derive the
 * pointer's position; instead ONE resolver walks the container tree (top-most
 * child first, honouring clip + visibility) and answers the pointer's position
 * in EVERY coordinate space at once:
 *
 * window (0,0 top-left)  •  root  •  parent container  •  self/local
 *
 * The node model is deliberately tiny (rect + parent index + clip + z) so the
 * math is pure and headless; darling's Container/Panel maps 1:1 onto it
 * (x,y,w,h <- resolved layout rect in parent space).
 */

/**
 * i32 id         - caller identity (Panel id, widget id, ...)
 * i32 parent     - index into the array; -1 = root (rect is window space)
 * Rect rect      - layout rect in PARENT space (native px, Y-down)
 * bool clip      - clips descendants (and itself) to rect on all 4 edges when per-edge flags are unset
 * bool clipLeft  - clip left edge of rect
 * bool clipRight - clip right edge of rect
 * bool clipUp    - clip top edge of rect
 * bool clipDown  - clip bottom edge of rect
 * bool visible   - hidden nodes never hit
 * i32 z          - higher = on top among siblings
 * bool hasInvH   - true when invH holds a screen-to-resolvedRect inverse homography
 * f32 invH[9]    - inverse 3x3 homography mapping screen coords to resolvedRect
 * CornerRadius clipRadius - rounded-corner clip radii when clipping descendants
 * f32 hitSlopLeft/Top/Right/Bottom - interactive hit-test expansion insets
 */
typedef struct HitNode {
    i32 id;
    i32 parent;
    Rect rect;
    bool clip;
    bool clipLeft;
    bool clipRight;
    bool clipUp;
    bool clipDown;
    bool visible;
    i32 z;
    bool hasInvH;
    f32 invH[9];
    CornerRadius clipRadius;
    f32 hitSlopLeft;
    f32 hitSlopTop;
    f32 hitSlopRight;
    f32 hitSlopBottom;
} HitNode;

/**
 * i32 id               - hit node id, -1 = miss
 * i32 index            - hit node index, -1 = miss
 * f32 winX, winY       - pointer vs. window origin (0,0 top-left, native px)
 * f32 parentX, parentY - pointer vs. the hit node's PARENT origin (0,0 top-left)
 * f32 localX, localY   - pointer vs. the hit node's OWN origin (0,0 top-left)
 */
typedef struct Hit {
    i32 id;
    i32 index;
    f32 winX, winY;
    f32 parentX, parentY;
    f32 localX, localY;
} Hit;

/** Resolve a window-space point. Returns true and fills out on a hit. */
bool Hit_resolve(const HitNode *nodes, i32 count, f32 winX, f32 winY, Hit *out);

#endif /** DARLING_EVENT_HIT_H */
