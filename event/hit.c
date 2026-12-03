#include "vex.h"
#include "re/type/re_type.h"
#include "event/hit.h"
#include <math.h>
#include <string.h>


;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Hit (event/hit.c)
 * ============================================================================
 * The coordinate resolver: pure math over a flat array of HitNodes. It answers
 * "which node is under this window point, and where is that point in the node's
 * own space and its parent's space?" No scene ownership, no allocation, no
 * callbacks, the caller owns the nodes and reads the Hit back.
 *
 * A node wins when it contains the point, its whole visible chain is visible,
 * and the point survives every clipping ancestor. Ties break by depth, then by
 * z; the walk is guarded against a malformed parent cycle, so a corrupt link
 * degrades to "no hit" rather than hanging.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: Hit (event/hit.c)
 * ============================================================================
 * Coordinate resolution over a caller-owned HitNode array. No owned state.
 *
 * STRUCT FIELDS: none, no owned state (HitNode/Hit live in event/hit.h).
 *
 * PRIVATE HELPERS:
 * ----------------------------------------------------------------------------
 *   node_origin(n, count, i, &ox, &oy)         : accumulated ancestor origin
 *   node_depth(n, count, i)                    : ancestor count (tie-break)
 *   node_visible_chain(n, count, i)            : self + ancestors all visible
 *   node_clip_chain(n, count, i, px, py)       : point inside every clip ancestor
 *
 * FUNCTION REGISTRY (exported by event/hit.h):
 * ----------------------------------------------------------------------------
 * Core Functions:
 *   - Hit_resolve(nodes, count, winX, winY, out)
 * ============================================================================
 */

/** Sums ancestor offsets for node i, stopping at an invalid link or bounded walk. */
static fn node_origin(const HitNode *n, i32 count, i32 i, f32 *ox, f32 *oy) {
    f32 x = 0.0f, y = 0.0f;
    i32 cur = i, guard = 0;
    while (cur >= 0 && cur < count && guard++ <= count) {
        x += n[cur].rect.x;
        y += n[cur].rect.y;
        cur = n[cur].parent;
    }
    *ox = x;
    *oy = y;
}

/**
 * Builds the root-to-node ancestor chain for node idx (bounded against cycles)
 * and returns the chain length.
 * @param n     HitNode array
 * @param count node count
 * @param idx   target node index
 * @param chain output array receiving indices from root down to idx
 * @param cap   maximum entries in chain
 * @return number of nodes written to chain
 */
static i32 nodeBuildChain(const HitNode *n, i32 count, i32 idx, i32 *chain, i32 cap) {
    i32 rev[64];
    i32 len = 0;
    i32 cur = idx;
    i32 guard = 0;
    while (cur >= 0 && cur < count && len < 64 && guard++ <= count) {
        rev[len] = cur;
        len = len + 1;
        cur = n[cur].parent;
    }
    i32 outLen = len < cap ? len : cap;
    for (i32 i = 0; i < outLen; i++)
        chain[i] = rev[len - 1 - i];
    return outLen;
}

/**
 * Returns true when candidate node a is painted above node b in strict
 * painter's order. Compares ancestor chains from the root down: at the lowest
 * common ancestor, the sibling with higher z (or later draw index on ties)
 * wins over the entire subtree of the lower sibling; if one node is an
 * ancestor of the other, the descendant wins.
 * @param n     HitNode array
 * @param count node count
 * @param a     candidate node index
 * @param b     current best node index
 * @return true if a is visually above b
 */
static bool nodeIsAbove(const HitNode *n, i32 count, i32 a, i32 b) {
    if (b < 0)
        return true;
    i32 chainA[64];
    i32 chainB[64];
    i32 lenA = nodeBuildChain(n, count, a, chainA, 64);
    i32 lenB = nodeBuildChain(n, count, b, chainB, 64);
    i32 minLen = lenA < lenB ? lenA : lenB;
    for (i32 k = 0; k < minLen; k++) {
        if (chainA[k] != chainB[k]) {
            i32 la = n[chainA[k]].layer;
            i32 lb = n[chainB[k]].layer;
            if (la != lb)
                return la > lb;
            i32 za = n[chainA[k]].z;
            i32 zb = n[chainB[k]].z;
            if (za != zb)
                return za > zb;
            return chainA[k] > chainB[k];
        }
    }
    return lenA >= lenB;
}

/** Checks visibility from the candidate through its valid ancestors. */
static bool node_visible_chain(const HitNode *n, i32 count, i32 i) {
    i32 cur = i, guard = 0;
    while (cur >= 0 && cur < count && guard++ <= count) {
        if (!n[cur].visible)
            return false;
        cur = n[cur].parent;
    }
    return true;
}

/**
 * Verifies that every clipping ancestor (including self) admits the point
 * across its enabled clip edges.
 * @param n     HitNode array
 * @param count node count
 * @param i     target node index
 * @param px    pointer X in window space
 * @param py    pointer Y in window space
 * @return true when point survives every ancestor clip edge
 */
static bool hitUnproject(HitNode node, f32 wx, f32 wy, f32 *outLx, f32 *outLy)
{
    if (!node.hasInvH) {
        *outLx = wx;
        *outLy = wy;
        return true;
    }

    f32 hx = node.invH[0] * wx + node.invH[1] * wy + node.invH[2];
    f32 hy = node.invH[3] * wx + node.invH[4] * wy + node.invH[5];
    f32 hw = node.invH[6] * wx + node.invH[7] * wy + node.invH[8];
    if (hw > -1e-5f && hw < 1e-5f)
        return false;

    *outLx = hx / hw;
    *outLy = hy / hw;
    return true;
}

static bool node_clip_chain(const HitNode *n, i32 count, i32 i, f32 px, f32 py)
{
    i32 cur = i;
    i32 guard = 0;
    while (cur >= 0 && cur < count && guard++ <= count) {
        bool anyEdge = n[cur].clipLeft || n[cur].clipRight || n[cur].clipUp || n[cur].clipDown;
        bool cL = anyEdge ? n[cur].clipLeft : n[cur].clip;
        bool cR = anyEdge ? n[cur].clipRight : n[cur].clip;
        bool cU = anyEdge ? n[cur].clipUp : n[cur].clip;
        bool cD = anyEdge ? n[cur].clipDown : n[cur].clip;
        if (cL || cR || cU || cD) {
            f32 ox = 0.0f;
            f32 oy = 0.0f;
            node_origin(n, count, cur, &ox, &oy);
            f32 lx = px;
            f32 ly = py;
            if (!hitUnproject(n[cur], px, py, &lx, &ly))
                return false;
            const Rect r = n[cur].rect;
            if (cL && lx < ox)
                return false;
            if (cR && lx >= ox + r.width)
                return false;
            if (cU && ly < oy)
                return false;
            if (cD && ly >= oy + r.height)
                return false;
            CornerRadius cr = n[cur].clipRadius;
            if (cL && cR && cU && cD &&
                (cr.topLeft > 0.0f || cr.topRight > 0.0f ||
                 cr.bottomRight > 0.0f || cr.bottomLeft > 0.0f)) {
                f32 hx = r.width * 0.5f;
                f32 hy = r.height * 0.5f;
                f32 pxLocal = lx - (ox + hx);
                f32 pyLocal = ly - (oy + hy);
                f32 rad = (pxLocal > 0.0f)
                    ? ((pyLocal > 0.0f) ? cr.bottomRight : cr.topRight)
                    : ((pyLocal > 0.0f) ? cr.bottomLeft : cr.topLeft);
                f32 maxR = hx < hy ? hx : hy;
                if (rad > maxR)
                    rad = maxR;
                if (rad > 0.0f) {
                    f32 qx = fabsf(pxLocal) - hx + rad;
                    f32 qy = fabsf(pyLocal) - hy + rad;
                    f32 mx = qx > 0.0f ? qx : 0.0f;
                    f32 my = qy > 0.0f ? qy : 0.0f;
                    f32 inside = qx > qy ? qx : qy;
                    if (inside > 0.0f)
                        inside = 0.0f;
                    if (inside + sqrtf(mx * mx + my * my) - rad > 0.0f)
                        return false;
                }
            }
        }
        cur = n[cur].parent;
    }
    return true;
}

;;SETTER
static fn Hit_setId(Hit *h, i32 id)
{
    (*h).id = id;
}
;;SETTER
static fn Hit_setIndex(Hit *h, i32 idx)
{
    (*h).index = idx;
}
;;SETTER
static fn Hit_setWinX(Hit *h, f32 x)
{
    (*h).winX = x;
}
;;SETTER
static fn Hit_setWinY(Hit *h, f32 y)
{
    (*h).winY = y;
}
;;SETTER
static fn Hit_setParentX(Hit *h, f32 x)
{
    (*h).parentX = x;
}
;;SETTER
static fn Hit_setParentY(Hit *h, f32 y)
{
    (*h).parentY = y;
}
;;SETTER
static fn Hit_setLocalX(Hit *h, f32 x)
{
    (*h).localX = x;
}
;;SETTER
static fn Hit_setLocalY(Hit *h, f32 y)
{
    (*h).localY = y;
}

/** Resolves the topmost eligible node and returns its window, parent, and local coordinates. */
bool Hit_resolve(const HitNode *nodes, i32 count, f32 winX, f32 winY, Hit *out) {
    if (!nodes || count <= 0 || !out)
        return false;
    Hit_setId(out, -1);
    Hit_setIndex(out, -1);
    Hit_setWinX(out, winX);
    Hit_setWinY(out, winY);
    Hit_setParentX(out, winX);
    Hit_setParentY(out, winY);
    Hit_setLocalX(out, 0.0f);
    Hit_setLocalY(out, 0.0f);

    i32 best = -1;
    f32 bestLx = winX;
    f32 bestLy = winY;
    for (i32 i = 0; i < count; i++) {
        if (!nodes[i].visible || nodes[i].pointerNone)
            continue;
        f32 ox, oy;
        node_origin(nodes, count, i, &ox, &oy);
        f32 lx = winX;
        f32 ly = winY;
        if (!hitUnproject(nodes[i], winX, winY, &lx, &ly))
            continue;
        const Rect r = nodes[i].rect;
        f32 hx0 = ox - nodes[i].hitSlopLeft;
        f32 hy0 = oy - nodes[i].hitSlopTop;
        f32 hx1 = ox + r.width + nodes[i].hitSlopRight;
        f32 hy1 = oy + r.height + nodes[i].hitSlopBottom;
        if (!(lx >= hx0 && lx < hx1 && ly >= hy0 && ly < hy1))
            continue;
        if (!node_visible_chain(nodes, count, i))
            continue;
        if (!node_clip_chain(nodes, count, i, winX, winY))
            continue;
        if (nodeIsAbove(nodes, count, i, best)) {
            best = i;
            bestLx = lx;
            bestLy = ly;
        }
    }
    if (best < 0)
        return false;

    f32 sox, soy, pox = 0.0f, poy = 0.0f;
    node_origin(nodes, count, best, &sox, &soy);
    i32 parent = nodes[best].parent;
    if (parent >= 0 && parent < count) {
        node_origin(nodes, count, parent, &pox, &poy);
    } else {
        pox = bestLx;
        poy = bestLy;
    }
    i32 root = best, guard = 0;
    while (nodes[root].parent >= 0 && nodes[root].parent < count && guard++ <= count)
        root = nodes[root].parent;

    Hit_setId(out, nodes[best].id);
    Hit_setIndex(out, best);
    Hit_setParentX(out, best == root ? bestLx : bestLx - pox);
    Hit_setParentY(out, best == root ? bestLy : bestLy - poy);
    Hit_setLocalX(out, bestLx - sox);
    Hit_setLocalY(out, bestLy - soy);
    return true;
}
;;CONSTRUCTOR
HitNode HitNode_0()
{
    HitNode node;
    memset(&node, 0, sizeof(HitNode));
    node.id = -1;
    node.parent = -1;
    return node;
}

;;CONSTRUCTOR
HitNode HitNode_3(i32 id, i32 parent, Rect rect)
{
    HitNode node = HitNode_0();
    node.id = id;
    node.parent = parent;
    node.rect = rect;
    return node;
}

;;SETTER
fn HitNode_setClip(HitNode *node, bool clip)
{
    if (node)
        (*node).clip = clip;
}

;;SETTER
fn HitNode_setClipEdges(HitNode *node, bool left, bool right, bool up, bool down)
{
    if (!node)
        return;

    (*node).clipLeft = left;
    (*node).clipRight = right;
    (*node).clipUp = up;
    (*node).clipDown = down;
}

;;SETTER
fn HitNode_setVisible(HitNode *node, bool visible)
{
    if (node)
        (*node).visible = visible;
}

;;SETTER
fn HitNode_setPointerNone(HitNode *node, bool pointerNone)
{
    if (node)
        (*node).pointerNone = pointerNone;
}

;;SETTER
fn HitNode_setLayer(HitNode *node, i32 layer)
{
    if (node)
        (*node).layer = layer;
}

;;SETTER
fn HitNode_setZ(HitNode *node, i32 z)
{
    if (node)
        (*node).z = z;
}

;;SETTER
fn HitNode_setClipRadius(HitNode *node, CornerRadius radius)
{
    if (node)
        (*node).clipRadius = radius;
}

;;SETTER
fn HitNode_setHitSlop(HitNode *node, f32 left, f32 top, f32 right, f32 bottom)
{
    if (!node)
        return;

    (*node).hitSlopLeft = left;
    (*node).hitSlopTop = top;
    (*node).hitSlopRight = right;
    (*node).hitSlopBottom = bottom;
}

;;SETTER
fn HitNode_setInvHomography(HitNode *node, const f32 invH[9])
{
    if (!node || !invH)
        return;

    for (u32 i = 0u; i < 9u; i++)
        (*node).invH[i] = invH[i];

    (*node).hasInvH = true;
}

;;CONSTRUCTOR
Hit Hit_0()
{
    Hit h;
    memset(&h, 0, sizeof(Hit));
    h.id = -1;
    h.index = -1;
    return h;
}

;;GETTER
i32 Hit_id(const Hit *hit)
{
    return hit ? (*hit).id : -1;
}

;;GETTER
i32 Hit_index(const Hit *hit)
{
    return hit ? (*hit).index : -1;
}

;;GETTER
f32 Hit_localX(const Hit *hit)
{
    return hit ? (*hit).localX : 0.0f;
}

;;GETTER
f32 Hit_localY(const Hit *hit)
{
    return hit ? (*hit).localY : 0.0f;
}

