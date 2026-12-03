/** darling/panel/split_panel.c -- composable N-pane SplitPanel inheriting ContentPanel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SPLIT_DEFAULT_DIVIDER_THICKNESS 6.0f
#define SPLIT_DEFAULT_MIN_PANE_SIZE     48.0f

_Static_assert(offsetof(SplitPanelData, base) == 0, "SplitPanel must inherit ContentPanel at offset 0");

;;INHERITS(ContentPanel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SplitPanel (darling/panel/split_panel.c)
 * ============================================================================
 * Composable N-pane split container inheriting ContentPanel (and Panel at
 * offset 0). Replaces LayoutPanel string grammars with direct nested
 * SplitPanels along SPLIT_ROW (left-to-right) or SPLIT_COLUMN (top-to-bottom).
 *
 * Sizing & Divider Laws:
 *   - Anchored panes keep their fixed pixel size from top-left and never
 *     shrink on window resize (overflow clips cleanly at SplitPanel bounds).
 *   - Flexible panes share the remaining span proportionally by weight
 *     (default equal 1/N share).
 *   - Dragging divider d transfers delta between the nearest resizable pane
 *     L <= d with room and nearest resizable pane R >= d + 1 with room; any
 *     non-resizable panes between L and R slide rigidly at their exact sizes.
 *   - If either side has zero room, the divider locks cleanly (zero gaps,
 *     never drags through another divider).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SplitPanel (panel/split_panel.c)
 * ============================================================================
 * Manages N ordered child panes, per-pane anchor/resizable/weight/fixedSize
 * properties, and interactive draggable divider handles.
 *
 * --CONSTANTS----------------------------
 * private  const f32 SPLIT_DEFAULT_DIVIDER_THICKNESS default divider bar width
 * private  const f32 SPLIT_DEFAULT_MIN_PANE_SIZE     default min pane extent
 *
 * --CONSTRUCTORS-------------------------
 * public   SplitPanel_0/1/3(...)         0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   SplitPanel_destroy            destroys detached SplitPanel public   SplitPanel_add/setPane/remove pane list mutators
 * public   SplitPanel_layout             solves pane rects and dividers
 * public   SplitPanel_onResolveLayout    top-down layout pass hook
 * private  splitSolveAxisSizes           computes per-pane primary spans
 * private  splitOnDividerDrag            zero-gap nearest-slack drag solver
 *
 * --GETTERS------------------------------
 * public   SplitPanel_panel/contentPanel base Panel and ContentPanel pointers
 * public   SplitPanel_orientation        SPLIT_ROW or SPLIT_COLUMN
 * public   SplitPanel_paneCount/pane     mounted pane count and access
 * public   SplitPanel_isAnchored/fixedSize anchor state and fixed pixel span
 * public   SplitPanel_isResizable        per-pane divider resizable flag
 * public   SplitPanel_dividerRatio       divider position in (0, 1)
 * public   SplitPanel_minPaneSize        minimum pane span
 * public   SplitPanel_dividersEnabled    divider visibility flag
 * public   SplitPanel_dividerThickness   divider handle thickness
 * public   SplitPanel_dividerCount/divider active divider handles
 *
 * --SETTERS------------------------------
 * public   SplitPanel_setOrientation     switches SPLIT_ROW / SPLIT_COLUMN
 * public   SplitPanel_setAnchor          locks pane fixed size on resize
 * public   SplitPanel_setFixedSize       sets explicit anchored pixel size
 * public   SplitPanel_setResizable       toggles divider resize participation
 * public   SplitPanel_setDividerRatio/s  positions dividers in (0, 1)
 * public   SplitPanel_setGap/setPadding  sets sibling gap and outer padding
 * public   SplitPanel_setMinPaneSize     sets minimum pane clamp
 * public   SplitPanel_setDividersEnabled toggles divider handles
 * public   SplitPanel_setDividerThickness/Color styles divider handles
 * ============================================================================
 */

;;GETTER
static ContentPanel SplitPanel_contentMut(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return ContentPanel_zero();

    ContentPanel out = ContentPanel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static ContentPanel SplitPanel_contentConst(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return ContentPanel_zero();

    ContentPanel out = ContentPanel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static Panel SplitPanel_panelMut(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    ContentPanel out = ContentPanel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return ContentPanel_panel(out);
}

;;GETTER
static SplitOrientation SplitPanel_orientationField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return SPLIT_ROW;

    return (*d).orientation;
}

;;SETTER
static fn SplitPanel_setOrientationField(SplitPanel sp, SplitOrientation o)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).orientation = o;
}

;;GETTER
static u32 SplitPanel_paneCountField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).paneCount;
}

;;SETTER
static fn SplitPanel_setPaneCountField(SplitPanel sp, u32 n)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).paneCount = n;
}

;;GETTER
static Panel SplitPanel_paneField(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= (*d).paneCount)
        return Panel_zero();

    return (*d).panes[idx];
}

;;SETTER
static fn SplitPanel_setPaneSlotFields(SplitPanel sp, u32 idx, Panel p,
                                       f32 fixedSz, f32 weight, bool anch, bool resiz)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return;

    (*d).panes[idx] = p;
    (*d).fixedSizes[idx] = fixedSz;
    (*d).weights[idx] = weight;
    (*d).anchored[idx] = anch;
    (*d).resizable[idx] = resiz;
}

;;GETTER
static f32 SplitPanel_fixedSizeField(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return 0.0f;

    return (*d).fixedSizes[idx];
}

;;SETTER
static fn SplitPanel_setFixedSizeField(SplitPanel sp, u32 idx, f32 sz)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return;

    (*d).fixedSizes[idx] = sz > 0.0f ? sz : 0.0f;
}

;;GETTER
static f32 SplitPanel_weightField(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return 1.0f;

    return (*d).weights[idx];
}

;;SETTER
static fn SplitPanel_setWeightField(SplitPanel sp, u32 idx, f32 w)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return;

    (*d).weights[idx] = w > 1e-4f ? w : 1e-4f;
}

;;GETTER
static bool SplitPanel_anchoredField(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return false;

    return (*d).anchored[idx];
}

;;SETTER
static fn SplitPanel_setAnchoredField(SplitPanel sp, u32 idx, bool v)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return;

    (*d).anchored[idx] = v;
}

;;GETTER
static bool SplitPanel_resizableField(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return true;

    return (*d).resizable[idx];
}

;;SETTER
static fn SplitPanel_setResizableField(SplitPanel sp, u32 idx, bool v)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return;

    (*d).resizable[idx] = v;
}

;;GETTER
static f32 SplitPanel_gapField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).gap;
}

;;SETTER
static fn SplitPanel_setGapField(SplitPanel sp, f32 g)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).gap = g >= 0.0f ? g : 0.0f;
}

;;GETTER
static f32 SplitPanel_padXField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padX;
}

;;GETTER
static f32 SplitPanel_padYField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padY;
}

;;SETTER
static fn SplitPanel_setPadFields(SplitPanel sp, f32 px, f32 py)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).padX = px >= 0.0f ? px : 0.0f;
    (*d).padY = py >= 0.0f ? py : 0.0f;
}

;;GETTER
static f32 SplitPanel_minPaneField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || (*d).minPaneSize <= 0.0f)
        return SPLIT_DEFAULT_MIN_PANE_SIZE;

    return (*d).minPaneSize;
}

;;SETTER
static fn SplitPanel_setMinPaneField(SplitPanel sp, f32 m)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).minPaneSize = m >= 16.0f ? m : 16.0f;
}

;;GETTER
static bool SplitPanel_dividersEnabledField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dividersEnabled;
}

;;SETTER
static fn SplitPanel_setDividersEnabledField(SplitPanel sp, bool v)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).dividersEnabled = v;
}

;;GETTER
static f32 SplitPanel_dividerThicknessField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return SPLIT_DEFAULT_DIVIDER_THICKNESS;

    return (*d).dividerThickness;
}

;;SETTER
static fn SplitPanel_setDividerThicknessField(SplitPanel sp, f32 t)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).dividerThickness = t > 1.0f ? t : 1.0f;
}

;;GETTER
static u32 SplitPanel_dividerColorField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(68u, 92u, 134u, 150u);

    return (*d).dividerColorRGBA;
}

;;GETTER
static u32 SplitPanel_dividerHoverField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return ColorRGBA_pack(120u, 178u, 255u, 255u);

    return (*d).dividerHoverRGBA;
}

;;SETTER
static fn SplitPanel_setDividerColorsField(SplitPanel sp, u32 normalRGBA, u32 hoverRGBA)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).dividerColorRGBA = normalRGBA;
    (*d).dividerHoverRGBA = hoverRGBA;
}

;;GETTER
static u32 SplitPanel_dividerCountField(SplitPanel sp)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).dividerCount;
}

;;SETTER
static fn SplitPanel_setDividerCountField(SplitPanel sp, u32 n)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED)
        return;

    (*d).dividerCount = n;
}

;;GETTER
static SplitDivider *SplitPanel_dividerMut(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return nullptr;

    return &(*d).dividers[idx];
}

;;GETTER
static const SplitDivider *SplitPanel_dividerConst(SplitPanel sp, u32 idx)
{
    SplitPanelData *d = sp.pointer;
    if (!d || d == FREED || idx >= SPLIT_PANEL_MAX_PANES)
        return nullptr;

    return &(*d).dividers[idx];
}

;;GETTER
static SplitPanel SplitDivider_owner(const SplitDivider *d)
{
    if (!d)
        return SplitPanel_zero();

    return (*d).owner;
}

;;GETTER
static Panel SplitDivider_handle(const SplitDivider *d)
{
    if (!d)
        return Panel_zero();

    return (*d).handle;
}

;;GETTER
static u32 SplitDivider_index(const SplitDivider *d)
{
    if (!d)
        return 0u;

    return (*d).dividerIndex;
}

;;GETTER
static bool SplitDivider_active(const SplitDivider *d)
{
    if (!d)
        return false;

    return (*d).active;
}

;;SETTER
static fn SplitDivider_setBinding(SplitDivider *d, SplitPanel owner, Panel handle,
                                  u32 divIdx, bool active)
{
    if (!d)
        return;

    (*d).owner = owner;
    (*d).handle = handle;
    (*d).dividerIndex = divIdx;
    (*d).active = active;
}

;;SETTER
static fn SplitDivider_setActive(SplitDivider *d, bool active)
{
    if (!d)
        return;

    (*d).active = active;
}

static f32 splitPaneMinLimit(SplitPanel sp, u32 idx)
{
    f32 childUis = Panel_effectiveUiScale(SplitPanel_panel(sp));
    f32 lo = SplitPanel_minPaneField(sp) * childUis;
    Panel p = SplitPanel_paneField(sp, idx);
    if (!p.pointer)
        return lo;

    f32 pMin = (SplitPanel_orientationField(sp) == SPLIT_ROW
        ? Panel_minWidth(p)
        : Panel_minHeight(p)) * childUis;
    return pMin > lo ? pMin : lo;
}

static f32 splitPaneMaxLimit(SplitPanel sp, u32 idx, f32 totalPrimary)
{
    f32 childUis = Panel_effectiveUiScale(SplitPanel_panel(sp));
    Panel p = SplitPanel_paneField(sp, idx);
    if (!p.pointer)
        return totalPrimary;

    f32 pMax = (SplitPanel_orientationField(sp) == SPLIT_ROW
        ? Panel_maxWidth(p)
        : Panel_maxHeight(p)) * childUis;
    if (pMax > 0.0f && pMax < totalPrimary)
        return pMax;

    return totalPrimary;
}

static fn splitSolveAxisSizes(SplitPanel sp, f32 totalPrimary, f32 outSizes[SPLIT_PANEL_MAX_PANES])
{
    u32 n = SplitPanel_paneCountField(sp);
    if (n == 0u)
        return;

    f32 childUis = Panel_effectiveUiScale(SplitPanel_panel(sp));
    f32 anchoredSum = 0.0f;
    f32 flexWeightSum = 0.0f;
    u32 flexCount = 0u;
    for (u32 i = 0u; i < n; i++) {
        if (SplitPanel_anchoredField(sp, i)) {
            f32 fsz = SplitPanel_fixedSizeField(sp, i) * childUis;
            outSizes[i] = fsz;
            anchoredSum += fsz;
        } else {
            outSizes[i] = 0.0f;
            flexWeightSum += SplitPanel_weightField(sp, i);
            flexCount = flexCount + 1u;
        }
    }

    if (flexCount == 0u)
        return;

    f32 rem = totalPrimary - anchoredSum;
    if (rem < 0.0f)
        rem = 0.0f;

    f32 denom = flexWeightSum > 1e-4f ? flexWeightSum : (f32) flexCount;
    for (u32 i = 0u; i < n; i++) {
        if (!SplitPanel_anchoredField(sp, i)) {
            f32 w = flexWeightSum > 1e-4f ? SplitPanel_weightField(sp, i) : 1.0f;
            outSizes[i] = rem * (w / denom);
        }
    }
}

static fn splitApplyLayoutRect(SplitPanel sp, f32 hostW, f32 hostH);

static fn splitOnDividerDrag([[maybe_unused]] Panel panel, f32 dx, f32 dy, any userdata)
{
    SplitDivider *div = (SplitDivider*) userdata;
    if (!div || !SplitDivider_active(div))
        return;

    SplitPanel sp = SplitDivider_owner(div);
    if (!sp.pointer)
        return;

    u32 n = SplitPanel_paneCountField(sp);
    u32 d = SplitDivider_index(div);
    if (n < 2u || d + 1u >= n)
        return;

    SplitOrientation ori = SplitPanel_orientationField(sp);
    f32 delta = ori == SPLIT_ROW ? dx : dy;
    Panel host = SplitPanel_panelMut(sp);
    Rect rr = Panel_resolvedRect(host);
    f32 hostW = rr.width > 0.0f ? rr.width : Panel_width(host);
    f32 hostH = rr.height > 0.0f ? rr.height : Panel_height(host);
    if (fabsf(delta) < 1e-4f) {
        splitApplyLayoutRect(sp, hostW, hostH);
        return;
    }

    f32 childUis = Panel_effectiveUiScale(host);
    f32 padPrimary = (ori == SPLIT_ROW ? SplitPanel_padXField(sp) : SplitPanel_padYField(sp)) * childUis;
    f32 gap = SplitPanel_gapField(sp) * childUis;
    f32 totalGap = gap * (f32) (n - 1u);
    f32 totalPrimary = (ori == SPLIT_ROW ? hostW : hostH) - padPrimary * 2.0f - totalGap;
    if (totalPrimary <= 0.0f)
        return;

    f32 cur[SPLIT_PANEL_MAX_PANES];
    f32 lo[SPLIT_PANEL_MAX_PANES];
    f32 hi[SPLIT_PANEL_MAX_PANES];
    splitSolveAxisSizes(sp, totalPrimary, cur);
    for (u32 i = 0u; i < n; i++) {
        lo[i] = splitPaneMinLimit(sp, i);
        hi[i] = splitPaneMaxLimit(sp, i, totalPrimary);
        if (hi[i] < lo[i])
            hi[i] = lo[i];
    }

    i32 leftIdx = -1;
    i32 rightIdx = -1;
    f32 move = 0.0f;
    if (delta > 0.0f) {
        for (i32 i = (i32) d; i >= 0; i--) {
            u32 ui = (u32) i;
            if (SplitPanel_resizableField(sp, ui) && cur[ui] < hi[ui] - 1e-3f) {
                leftIdx = i;
                break;
            }
        }
        for (u32 i = d + 1u; i < n; i++) {
            if (SplitPanel_resizableField(sp, i) && cur[i] > lo[i] + 1e-3f) {
                rightIdx = (i32) i;
                break;
            }
        }
        if (leftIdx < 0 || rightIdx < 0) {
            splitApplyLayoutRect(sp, hostW, hostH);
            return;
        }
        f32 leftRoom = hi[(u32) leftIdx] - cur[(u32) leftIdx];
        f32 rightRoom = cur[(u32) rightIdx] - lo[(u32) rightIdx];
        move = delta;
        if (leftRoom < move)
            move = leftRoom;
        if (rightRoom < move)
            move = rightRoom;
        if (move <= 0.0f) {
            splitApplyLayoutRect(sp, hostW, hostH);
            return;
        }
        cur[(u32) leftIdx] += move;
        cur[(u32) rightIdx] -= move;
    } else {
        for (i32 i = (i32) d; i >= 0; i--) {
            u32 ui = (u32) i;
            if (SplitPanel_resizableField(sp, ui) && cur[ui] > lo[ui] + 1e-3f) {
                leftIdx = i;
                break;
            }
        }
        for (u32 i = d + 1u; i < n; i++) {
            if (SplitPanel_resizableField(sp, i) && cur[i] < hi[i] - 1e-3f) {
                rightIdx = (i32) i;
                break;
            }
        }
        if (leftIdx < 0 || rightIdx < 0) {
            splitApplyLayoutRect(sp, hostW, hostH);
            return;
        }
        f32 leftRoom = cur[(u32) leftIdx] - lo[(u32) leftIdx];
        f32 rightRoom = hi[(u32) rightIdx] - cur[(u32) rightIdx];
        move = -delta;
        if (leftRoom < move)
            move = leftRoom;
        if (rightRoom < move)
            move = rightRoom;
        if (move <= 0.0f) {
            splitApplyLayoutRect(sp, hostW, hostH);
            return;
        }
        cur[(u32) leftIdx] -= move;
        cur[(u32) rightIdx] += move;
    }

    f32 flexSum = 0.0f;
    for (u32 i = 0u; i < n; i++) {
        if (SplitPanel_anchoredField(sp, i)) {
            SplitPanel_setFixedSizeField(sp, i, cur[i] / childUis);
        } else {
            flexSum += cur[i];
        }
    }
    if (flexSum > 1e-4f) {
        for (u32 i = 0u; i < n; i++) {
            if (!SplitPanel_anchoredField(sp, i))
                SplitPanel_setWeightField(sp, i, cur[i] / flexSum);
        }
    }
    splitApplyLayoutRect(sp, hostW, hostH);
}

static fn splitResetActiveDividers(SplitPanel sp)
{
    u32 n = SplitPanel_dividerCountField(sp);
    for (u32 i = 0u; i < n; i++) {
        SplitDivider *d = SplitPanel_dividerMut(sp, i);
        SplitDivider_setActive(d, false);
        Panel h = SplitDivider_handle(d);
        if (h.pointer)
            Panel_setVisible(h, false);
    }
}

static fn splitPlaceDivider(SplitPanel sp, u32 divIdx, f32 x, f32 y, f32 w, f32 h)
{
    if (!sp.pointer || !SplitPanel_dividersEnabledField(sp) || divIdx >= SPLIT_PANEL_MAX_PANES)
        return;

    Panel host = SplitPanel_panelMut(sp);
    SplitDivider *div = SplitPanel_dividerMut(sp, divIdx);
    Panel handle = SplitDivider_handle(div);
    if (!handle.pointer) {
        handle = Panel(w, h);
        if (!handle.pointer || !ContentPanel_addPanel(SplitPanel_contentMut(sp), handle)) {
            Panel_destroy(&handle);
            return;
        }
        Panel_setDraggable(handle, true);
        Panel_onDrag(handle, splitOnDividerDrag, div);
        if (divIdx >= SplitPanel_dividerCountField(sp))
            SplitPanel_setDividerCountField(sp, divIdx + 1u);
    }

    SplitDivider_setBinding(div, sp, handle, divIdx, true);
    Panel_setAnchor(handle, PART_TOP_LEFT);
    Panel_setPivot(handle, PART_TOP_LEFT);
    Panel_setLayoutLocation(handle, x, y);
    Panel_setLayoutSize(handle, w, h);
    Panel_setRadius(handle, 0.0f);
    Panel_setBackground(handle, SplitPanel_dividerColorField(sp));
    Panel_setHoverStyle(handle, SplitPanel_dividerHoverField(sp), 1.5f, 0.0f);
    Panel_setVisible(handle, true);
    ContentPanel_reorderChild(SplitPanel_contentMut(sp), handle, Panel_childCount(host) - 1);
}

static fn splitApplyLayoutRect(SplitPanel sp, f32 hostW, f32 hostH)
{
    if (!sp.pointer)
        return;

    splitResetActiveDividers(sp);
    u32 n = SplitPanel_paneCountField(sp);
    if (n == 0u)
        return;

    f32 childUis = Panel_effectiveUiScale(SplitPanel_panelMut(sp));
    f32 px = SplitPanel_padXField(sp) * childUis;
    f32 py = SplitPanel_padYField(sp) * childUis;
    f32 innerW = hostW - px * 2.0f;
    f32 innerH = hostH - py * 2.0f;
    if (innerW < 0.0f)
        innerW = 0.0f;
    if (innerH < 0.0f)
        innerH = 0.0f;

    SplitOrientation ori = SplitPanel_orientationField(sp);
    f32 gap = SplitPanel_gapField(sp) * childUis;
    f32 totalGap = n > 1u ? gap * (f32) (n - 1u) : 0.0f;
    f32 totalPrimary = (ori == SPLIT_ROW ? innerW : innerH) - totalGap;
    if (totalPrimary < 0.0f)
        totalPrimary = 0.0f;

    f32 sizes[SPLIT_PANEL_MAX_PANES];
    splitSolveAxisSizes(sp, totalPrimary, sizes);

    f32 scaledDivThick = SplitPanel_dividerThicknessField(sp) * childUis;
    f32 barThick = gap > scaledDivThick ? gap : scaledDivThick;
    f32 cursor = ori == SPLIT_ROW ? px : py;
    for (u32 i = 0u; i < n; i++) {
        Panel pane = SplitPanel_paneField(sp, i);
        if (pane.pointer) {
            Panel_setFillParent(pane, false);
            Panel_setSticky(pane, 0u);
            Panel_setAnchor(pane, PART_TOP_LEFT);
            Panel_setPivot(pane, PART_TOP_LEFT);
            if (ori == SPLIT_ROW) {
                Panel_setLayoutLocation(pane, cursor, py);
                Panel_setLayoutSize(pane, sizes[i], innerH);
            } else {
                Panel_setLayoutLocation(pane, px, cursor);
                Panel_setLayoutSize(pane, innerW, sizes[i]);
            }
        }
        if (i + 1u < n) {
            if (ori == SPLIT_ROW && innerH > 0.0f) {
                f32 seamX = cursor + sizes[i] + gap * 0.5f - barThick * 0.5f;
                splitPlaceDivider(sp, i, seamX, py, barThick, innerH);
            } else if (ori == SPLIT_COLUMN && innerW > 0.0f) {
                f32 seamY = cursor + sizes[i] + gap * 0.5f - barThick * 0.5f;
                splitPlaceDivider(sp, i, px, seamY, innerW, barThick);
            }
        }
        cursor += sizes[i] + gap;
    }
}

fn SplitPanel_onResolveLayout(SplitPanel split, Rect resolvedRect)
{
    if (!split.pointer)
        return;

    f32 w = resolvedRect.width > 0.0f ? resolvedRect.width : Panel_width(SplitPanel_panelMut(split));
    f32 h = resolvedRect.height > 0.0f ? resolvedRect.height : Panel_height(SplitPanel_panelMut(split));
    splitApplyLayoutRect(split, w, h);
}

static SplitPanel SplitPanel_init(SplitOrientation orientation, f32 width, f32 height)
{
    SplitPanelData *d = (SplitPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SplitPanelData));
    if (!d)
        return SplitPanel_zero();

    memset(d, 0, sizeof(SplitPanelData));
    SplitPanel sp = SplitPanel_zero();
    sp.id = TYPE_BYTE_ARRAY;
    sp.pointer = d;
    if (!ContentPanel_initBase(SplitPanel_contentMut(sp), width, height, PanelHandler_fromSplit(sp))) {
        MemoryArena_free(Darling_arena(), sp.pointer);
        return SplitPanel_zero();
    }

    Panel host = SplitPanel_panelMut(sp);
    Panel_setClipsChildren(host, true);
    SplitPanel_setOrientationField(sp, orientation);
    SplitPanel_setGapField(sp, 0.0f);
    SplitPanel_setPadFields(sp, 0.0f, 0.0f);
    SplitPanel_setMinPaneField(sp, SPLIT_DEFAULT_MIN_PANE_SIZE);
    SplitPanel_setDividersEnabledField(sp, true);
    SplitPanel_setDividerThicknessField(sp, SPLIT_DEFAULT_DIVIDER_THICKNESS);
    SplitPanel_setDividerColorsField(sp,
                                     ColorRGBA_pack(68u, 92u, 134u, 150u),
                                     ColorRGBA_pack(120u, 178u, 255u, 255u));
    return sp;
}

;;CONSTRUCTOR
SplitPanel SplitPanel_0()
{
    return SplitPanel_init(SPLIT_ROW, 0.0f, 0.0f);
}

;;CONSTRUCTOR
SplitPanel SplitPanel_1(SplitOrientation orientation)
{
    return SplitPanel_init(orientation, 0.0f, 0.0f);
}

;;CONSTRUCTOR
SplitPanel SplitPanel_3(SplitOrientation orientation, f32 width, f32 height)
{
    return SplitPanel_init(orientation, width, height);
}

;;DECONSTRUCT
fn SplitPanel_destroy(SplitPanel *split)
{
    if (!split)
        return;

    Panel host = SplitPanel_panelMut(*split);
    if (!Panel_parent(host).pointer && !Panel_isOwnedByFrame(host))
        Panel_destroy(&host);
}

Panel SplitPanel_panel(SplitPanel split)
{
    return (Panel ) ContentPanel_panel(SplitPanel_contentConst(split));
}

ContentPanel SplitPanel_contentPanel(SplitPanel split)
{
    return (ContentPanel ) SplitPanel_contentConst(split);
}

fn SplitPanel_setOrientation(SplitPanel split, SplitOrientation orientation)
{
    if (!split.pointer)
        return;

    SplitPanel_setOrientationField(split, orientation);
    SplitPanel_layout(split);
}

SplitOrientation SplitPanel_orientation(SplitPanel split)
{
    return SplitPanel_orientationField(split);
}

bool SplitPanel_addPanel(SplitPanel split, Panel child)
{
    if (!split.pointer || !child.pointer)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    if (n >= SPLIT_PANEL_MAX_PANES)
        return false;

    Panel host = SplitPanel_panelMut(split);
    if (Panel_parent(child).pointer != host.pointer) {
        if (!ContentPanel_addPanel(SplitPanel_contentMut(split), child))
            return false;
    }

    f32 initSz = SplitPanel_orientationField(split) == SPLIT_ROW
        ? Panel_width(child)
        : Panel_height(child);
    if (initSz <= 0.0f)
        initSz = SplitPanel_minPaneField(split);

    SplitPanel_setPaneSlotFields(split, n, child, initSz, 1.0f, false, true);
    SplitPanel_setPaneCountField(split, n + 1u);
    Panel_setVisible(child, true);
    SplitPanel_layout(split);
    return true;
}

bool SplitPanel_setPanePanel(SplitPanel split, u32 index, Panel child)
{
    if (!split.pointer || !child.pointer)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    if (index == n)
        return SplitPanel_addPanel(split, child);

    if (index > n || index >= SPLIT_PANEL_MAX_PANES)
        return false;

    Panel host = SplitPanel_panelMut(split);
    Panel old = SplitPanel_paneField(split, index);
    if (old.pointer && old.pointer != child.pointer)
        Panel_setVisible(old, false);

    if (Panel_parent(child).pointer != host.pointer) {
        if (!ContentPanel_addPanel(SplitPanel_contentMut(split), child))
            return false;
    }

    f32 fixedSz = SplitPanel_fixedSizeField(split, index);
    if (fixedSz <= 0.0f) {
        fixedSz = SplitPanel_orientationField(split) == SPLIT_ROW
            ? Panel_width(child)
            : Panel_height(child);
    }
    SplitPanel_setPaneSlotFields(split, index, child, fixedSz,
                                 SplitPanel_weightField(split, index),
                                 SplitPanel_anchoredField(split, index),
                                 SplitPanel_resizableField(split, index));
    Panel_setVisible(child, true);
    SplitPanel_layout(split);
    return true;
}

bool SplitPanel_removeAt(SplitPanel split, u32 index)
{
    if (!split.pointer)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    if (index >= n)
        return false;

    Panel pane = SplitPanel_paneField(split, index);
    if (pane.pointer)
        (discard) ContentPanel_removePanel(SplitPanel_contentMut(split), pane);

    for (u32 i = index; i + 1u < n; i++) {
        SplitPanel_setPaneSlotFields(split, i,
                                     SplitPanel_paneField(split, i + 1u),
                                     SplitPanel_fixedSizeField(split, i + 1u),
                                     SplitPanel_weightField(split, i + 1u),
                                     SplitPanel_anchoredField(split, i + 1u),
                                     SplitPanel_resizableField(split, i + 1u));
    }
    SplitPanel_setPaneSlotFields(split, n - 1u, Panel_zero(), 0.0f, 1.0f, false, true);
    SplitPanel_setPaneCountField(split, n - 1u);
    SplitPanel_layout(split);
    return true;
}

bool SplitPanel_removePanel(SplitPanel split, Panel child)
{
    if (!split.pointer || !child.pointer)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    for (u32 i = 0u; i < n; i++) {
        if (SplitPanel_paneField(split, i).pointer == child.pointer)
            return SplitPanel_removeAt(split, i);
    }
    return false;
}

u32 SplitPanel_paneCount(SplitPanel split)
{
    return SplitPanel_paneCountField(split);
}

Panel SplitPanel_pane(SplitPanel split, u32 index)
{
    return SplitPanel_paneField(split, index);
}

bool SplitPanel_setAnchor(SplitPanel split, u32 index, bool anchored)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split))
        return false;

    SplitPanel_setAnchoredField(split, index, anchored);
    if (anchored && SplitPanel_fixedSizeField(split, index) <= 0.0f) {
        Panel p = SplitPanel_paneField(split, index);
        f32 sz = SplitPanel_orientationField(split) == SPLIT_ROW
            ? Panel_width(p)
            : Panel_height(p);
        if (sz <= 0.0f)
            sz = SplitPanel_minPaneField(split);
        SplitPanel_setFixedSizeField(split, index, sz);
    }
    SplitPanel_layout(split);
    return true;
}

bool SplitPanel_isAnchored(SplitPanel split, u32 index)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split))
        return false;

    return SplitPanel_anchoredField(split, index);
}

bool SplitPanel_setFixedSize(SplitPanel split, u32 index, f32 sizePx)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split) || sizePx <= 0.0f)
        return false;

    SplitPanel_setFixedSizeField(split, index, sizePx);
    SplitPanel_layout(split);
    return true;
}

f32 SplitPanel_fixedSize(SplitPanel split, u32 index)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split))
        return 0.0f;

    return SplitPanel_fixedSizeField(split, index);
}

bool SplitPanel_setResizable(SplitPanel split, u32 index, bool resizable)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split))
        return false;

    SplitPanel_setResizableField(split, index, resizable);
    return true;
}

bool SplitPanel_isResizable(SplitPanel split, u32 index)
{
    if (!split.pointer || index >= SplitPanel_paneCountField(split))
        return false;

    return SplitPanel_resizableField(split, index);
}

bool SplitPanel_setDividerRatios(SplitPanel split, const f32 *ratios, u32 count)
{
    if (!split.pointer || !ratios || count == 0u)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    u32 flexIndices[SPLIT_PANEL_MAX_PANES];
    u32 flexCount = 0u;
    for (u32 i = 0u; i < n; i++) {
        if (!SplitPanel_anchoredField(split, i)) {
            flexIndices[flexCount] = i;
            flexCount = flexCount + 1u;
        }
    }
    if (flexCount < 2u || count + 1u != flexCount)
        return false;

    f32 prev = 0.0f;
    for (u32 i = 0u; i < count; i++) {
        f32 r = ratios[i];
        if (!isfinite(r) || r <= prev || r >= 1.0f)
            return false;

        SplitPanel_setWeightField(split, flexIndices[i], r - prev);
        prev = r;
    }
    SplitPanel_setWeightField(split, flexIndices[count], 1.0f - prev);
    SplitPanel_layout(split);
    return true;
}

bool SplitPanel_setDividerRatio(SplitPanel split, u32 dividerIndex, f32 ratio)
{
    if (!split.pointer || !isfinite(ratio) || ratio <= 0.01f || ratio >= 0.99f)
        return false;

    u32 n = SplitPanel_paneCountField(split);
    u32 flexIndices[SPLIT_PANEL_MAX_PANES];
    u32 flexCount = 0u;
    for (u32 i = 0u; i < n; i++) {
        if (!SplitPanel_anchoredField(split, i)) {
            flexIndices[flexCount] = i;
            flexCount = flexCount + 1u;
        }
    }
    if (flexCount < 2u || dividerIndex + 1u >= flexCount)
        return false;

    f32 totalW = 0.0f;
    for (u32 i = 0u; i < flexCount; i++)
        totalW += SplitPanel_weightField(split, flexIndices[i]);

    if (totalW <= 1e-4f)
        totalW = 1.0f;

    f32 stops[SPLIT_PANEL_MAX_PANES];
    f32 acc = 0.0f;
    for (u32 i = 0u; i + 1u < flexCount; i++) {
        acc += SplitPanel_weightField(split, flexIndices[i]) / totalW;
        stops[i] = acc;
    }
    f32 lo = dividerIndex > 0u ? (stops[dividerIndex - 1u] + 0.02f) : 0.02f;
    f32 hi = (dividerIndex + 2u < flexCount) ? (stops[dividerIndex + 1u] - 0.02f) : 0.98f;
    if (ratio < lo)
        ratio = lo;
    if (ratio > hi)
        ratio = hi;

    stops[dividerIndex] = ratio;
    return SplitPanel_setDividerRatios(split, stops, flexCount - 1u);
}

f32 SplitPanel_dividerRatio(SplitPanel split, u32 dividerIndex)
{
    if (!split.pointer)
        return 0.5f;

    u32 n = SplitPanel_paneCountField(split);
    u32 flexIndices[SPLIT_PANEL_MAX_PANES];
    u32 flexCount = 0u;
    for (u32 i = 0u; i < n; i++) {
        if (!SplitPanel_anchoredField(split, i)) {
            flexIndices[flexCount] = i;
            flexCount = flexCount + 1u;
        }
    }
    if (flexCount < 2u || dividerIndex + 1u >= flexCount)
        return 0.5f;

    f32 totalW = 0.0f;
    for (u32 i = 0u; i < flexCount; i++)
        totalW += SplitPanel_weightField(split, flexIndices[i]);

    if (totalW <= 1e-4f)
        return 0.5f;

    f32 acc = 0.0f;
    for (u32 i = 0u; i <= dividerIndex; i++)
        acc += SplitPanel_weightField(split, flexIndices[i]) / totalW;

    return acc;
}

fn SplitPanel_setGap(SplitPanel split, f32 gap)
{
    if (!split.pointer)
        return;

    SplitPanel_setGapField(split, gap);
    SplitPanel_layout(split);
}

fn SplitPanel_setPadding(SplitPanel split, f32 padX, f32 padY)
{
    if (!split.pointer)
        return;

    SplitPanel_setPadFields(split, padX, padY);
    SplitPanel_layout(split);
}

fn SplitPanel_setMinPaneSize(SplitPanel split, f32 minSize)
{
    if (!split.pointer)
        return;

    SplitPanel_setMinPaneField(split, minSize);
    SplitPanel_layout(split);
}

f32 SplitPanel_minPaneSize(SplitPanel split)
{
    return SplitPanel_minPaneField(split);
}

fn SplitPanel_setDividersEnabled(SplitPanel split, bool enabled)
{
    if (!split.pointer)
        return;

    SplitPanel_setDividersEnabledField(split, enabled);
    SplitPanel_layout(split);
}

bool SplitPanel_dividersEnabled(SplitPanel split)
{
    return SplitPanel_dividersEnabledField(split);
}

fn SplitPanel_setDividerThickness(SplitPanel split, f32 thickness)
{
    if (!split.pointer)
        return;

    SplitPanel_setDividerThicknessField(split, thickness);
    SplitPanel_layout(split);
}

f32 SplitPanel_dividerThickness(SplitPanel split)
{
    return SplitPanel_dividerThicknessField(split);
}

fn SplitPanel_setDividerColor(SplitPanel split, u32 normalRGBA, u32 hoverRGBA)
{
    if (!split.pointer)
        return;

    SplitPanel_setDividerColorsField(split, normalRGBA, hoverRGBA);
    SplitPanel_layout(split);
}

u32 SplitPanel_dividerCount(SplitPanel split)
{
    if (!split.pointer)
        return 0u;

    u32 total = SplitPanel_dividerCountField(split);
    u32 active = 0u;
    for (u32 i = 0u; i < total; i++) {
        if (SplitDivider_active(SplitPanel_dividerConst(split, i)))
            active = active + 1u;
    }
    return active;
}

Panel SplitPanel_divider(SplitPanel split, u32 index)
{
    if (!split.pointer)
        return Panel_zero();

    u32 total = SplitPanel_dividerCountField(split);
    u32 seen = 0u;
    for (u32 i = 0u; i < total; i++) {
        const SplitDivider *d = SplitPanel_dividerConst(split, i);
        if (!SplitDivider_active(d))
            continue;
        if (seen == index)
            return SplitDivider_handle(d);
        seen = seen + 1u;
    }
    return Panel_zero();
}

fn SplitPanel_layout(SplitPanel split)
{
    if (!split.pointer)
        return;

    Panel host = SplitPanel_panelMut(split);
    Rect rr = Panel_resolvedRect(host);
    f32 w = rr.width > 0.0f ? rr.width : Panel_width(host);
    f32 h = rr.height > 0.0f ? rr.height : Panel_height(host);
    splitApplyLayoutRect(split, w, h);
}
