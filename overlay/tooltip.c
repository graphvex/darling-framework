#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/tooltip_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define TOOLTIP_PAD_X         10.0f
#define TOOLTIP_PAD_Y         6.0f
#define TOOLTIP_MIN_W         36.0f
#define TOOLTIP_MIN_H         26.0f
#define TOOLTIP_GAP           6.0f
#define TOOLTIP_VIEW_MARGIN   4.0f
#define TOOLTIP_BG_RGBA       0x161B26F2u
#define TOOLTIP_BORDER_RGBA   0x475569FFu
#define TOOLTIP_TEXT_RGBA     0xF1F5F9FFu
#define TOOLTIP_SHADOW_RGBA   0x00000080u

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Tooltip ============================================================================
 * Non-modal hover-hint overlay owned by darling/overlay. Owns a floating pill
 * Panel with a styled text Label and attaches hover/tick listeners to a
 * borrowed target Panel. Mounts into Frame_overlay(frame) after a bounded
 * hover delay (default 0.35s) or immediately via Tooltip_showNow.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Tooltip (overlay/tooltip.c)
 * ============================================================================
 * Hover-triggered floating pill Tooltip positioned near a target Panel inside
 * Frame_overlay with viewport clamping and clean detach teardown.
 *
 * --CONSTANTS----------------------------
 * public   TOOLTIP_TEXT_CAP          maximum tooltip text capacity (256)
 * public   TOOLTIP_DEFAULT_DELAY_SEC default hover delay (0.35s)
 * private  TOOLTIP_GAP               spacing between target and pill (6.0f)
 *
 * --FIELDS-------------------------------
 * private  Panel pill               owns floating pill Panel, 1:1
 * private  Label label              owns caption Label inside pill, 1:1
 * private  Frame hostFrame          borrows host Frame, 1:1 while attached
 * private  Panel target             borrows target Panel, 1:1 while attached
 * private  utf8 text[]               NUL-terminated tooltip text
 * private  f32 delaySec              configured hover delay in seconds
 * private  f32 hoverElapsed          accumulated hover timer in seconds
 * private  TooltipPlacement placement preferred placement side
 * private  bool hovering             true while target is hovered
 * private  bool open                 true while pill is mounted in OverlayRoot private  bool useTargetHoverHook   true when Panel_onHover was attached
 *
 * --CONSTRUCTORS-------------------------
 * public   Tooltip_1(text)           default-delay Tooltip constructor
 * public   Tooltip_2(text, delaySec) explicit-delay Tooltip constructor
 *
 * --FUNCTIONS----------------------------
 * public   Tooltip_destroy           detaches and frees Tooltip and pill
 * public   Tooltip_attach            binds hover/tick watchers to target Panel public   Tooltip_detach            detaches watchers and hides if open
 * public   Tooltip_showNow           immediately mounts pill near target
 * public   Tooltip_hide              unmounts pill from Frame_overlay
 * private  tooltipCopyText           copies string into bounded utf8 buffer
 * private  tooltipSyncSize           sizes pill Panel around text Label private  tooltipComputeAnchorRect  resolves target bounds with layout fallback
 * private  tooltipPositionPill       computes clamped coordinates near target
 * private  tooltipCanHookHover       true when target has no control adapter
 * private  tooltipTargetOnHover      PanelHoverFn starting/resetting hover timer
 * private  tooltipTargetOnTick       PanelTickFn advancing delay timer
 * private  tooltipOverlayOnDismiss   OverlayDismissFn syncing closed state
 *
 * --GETTERS------------------------------
 * public   Tooltip_panel             returns owned pill Panel pointer
 * public   Tooltip_text              returns current tooltip text
 * public   Tooltip_delay             returns hover delay in seconds
 * public   Tooltip_isOpen            returns true while mounted open
 *
 * --SETTERS------------------------------
 * public   Tooltip_setText           updates text and resizes pill
 * public   Tooltip_setDelay          updates hover delay threshold
 * public   Tooltip_setPlacement      updates preferred placement side
 * ============================================================================
 */

;;GETTER
Panel Tooltip_panel(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).pill;
}

;;GETTER
static Label Tooltip_labelField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Tooltip_setLabelField(Tooltip tt, Label label)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).label = label;
}

;;SETTER
static fn Tooltip_setPillField(Tooltip tt, Panel pill)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).pill = pill;
}

;;GETTER
static Frame Tooltip_hostFrameField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn Tooltip_setHostFrameField(Tooltip tt, Frame frame)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static Panel Tooltip_targetField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).target;
}

;;SETTER
static fn Tooltip_setTargetField(Tooltip tt, Panel target)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).target = target;
}

;;GETTER
string Tooltip_text(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).text;
}

;;GETTER
static utf8 *Tooltip_textBufMut(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).text;
}

static fn tooltipCopyText(Tooltip tt, string text)
{
    utf8 *buf = Tooltip_textBufMut(tt);
    if (!buf)
        return;

    memset(buf, 0, TOOLTIP_TEXT_CAP);
    if (!text)
        return;

    bytes len = strlen(text);
    if (len >= TOOLTIP_TEXT_CAP)
        len = TOOLTIP_TEXT_CAP - 1u;

    memcpy(buf, text, len);
    buf[len] = 0;
}

;;GETTER
f32 Tooltip_delay(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return TOOLTIP_DEFAULT_DELAY_SEC;

    return (*d).delaySec;
}

;;SETTER
static fn Tooltip_setDelayField(Tooltip tt, f32 delaySec)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).delaySec = delaySec;
}

;;GETTER
static f32 Tooltip_hoverElapsedField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).hoverElapsed;
}

;;SETTER
static fn Tooltip_setHoverElapsedField(Tooltip tt, f32 elapsed)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).hoverElapsed = elapsed;
}

;;GETTER
static TooltipPlacement Tooltip_placementField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return TOOLTIP_TOP;

    return (*d).placement;
}

;;SETTER
static fn Tooltip_setPlacementField(Tooltip tt, TooltipPlacement placement)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).placement = placement;
}

;;GETTER
static bool Tooltip_hoveringField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hovering;
}

;;SETTER
static fn Tooltip_setHoveringField(Tooltip tt, bool hovering)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).hovering = hovering;
}

;;GETTER
bool Tooltip_isOpen(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).open;
}

;;SETTER
static fn Tooltip_setOpenField(Tooltip tt, bool open)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).open = open;
}

;;GETTER
static bool Tooltip_useHoverHookField(Tooltip tt)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).useTargetHoverHook;
}

;;SETTER
static fn Tooltip_setUseHoverHookField(Tooltip tt, bool useHook)
{
    TooltipData *d = tt.pointer;
    if (d && d != FREED)
        (*d).useTargetHoverHook = useHook;
}

/**
 * Resizes the floating pill Panel to fit the current tooltip text Label.
 * @param tt tooltip instance
 */
static fn tooltipSyncSize(Tooltip tt)
{
    Panel pill = Tooltip_panel(tt);
    Label lbl = Tooltip_labelField(tt);
    if (!pill.pointer || !lbl.pointer)
        return;

    f32 lw = Label_width(lbl);
    f32 lh = Label_height(lbl);
    if (lw <= 0.0f) {
        bytes len = strlen(Tooltip_text(tt));
        lw = (f32) len * 7.2f;
    }

    if (lh <= 0.0f)
        lh = 16.0f;

    f32 pw = lw + TOOLTIP_PAD_X * 2.0f;
    f32 ph = lh + TOOLTIP_PAD_Y * 2.0f;
    if (pw < TOOLTIP_MIN_W)
        pw = TOOLTIP_MIN_W;

    if (ph < TOOLTIP_MIN_H)
        ph = TOOLTIP_MIN_H;

    Panel_setSize(pill, pw, ph);
    Label_setOffset(lbl, (pw - lw) * 0.5f, (ph - lh) * 0.5f);
}

/**
 * Resolves the target Panel bounding rectangle in Frame space with fallback.
 * @param target target Panel @return resolved or logical Rect bounds
 */
static Rect tooltipComputeAnchorRect(Panel target)
{
    if (!target.pointer)
        return Rect_0();

    Rect r = Panel_resolvedRect(target);
    if (r.width > 0.0f && r.height > 0.0f)
        return r;

    r = Panel_screenBounds(target);
    if (r.width > 0.0f && r.height > 0.0f)
        return r;

    return Rect_4(Panel_locationX(target), Panel_locationY(target),
                  Panel_width(target), Panel_height(target));
}

/**
 * Positions and clamps the Tooltip pill near target within Frame bounds.
 * @param tt tooltip instance
 */
static fn tooltipPositionPill(Tooltip tt)
{
    Frame frame = Tooltip_hostFrameField(tt);
    Panel target = Tooltip_targetField(tt);
    Panel pill = Tooltip_panel(tt);
    if (!frame.pointer || !target.pointer || !pill.pointer)
        return;

    Rect root = Frame_root(frame);
    Rect ar = tooltipComputeAnchorRect(target);
    f32 pw = Panel_width(pill);
    f32 ph = Panel_height(pill);
    TooltipPlacement place = Tooltip_placementField(tt);

    f32 x = ar.x + (ar.width - pw) * 0.5f;
    f32 y = ar.y - ph - TOOLTIP_GAP;
    if (place == TOOLTIP_BOTTOM) {
        y = ar.y + ar.height + TOOLTIP_GAP;
        if (root.height > 0.0f && y + ph > root.height - TOOLTIP_VIEW_MARGIN &&
            ar.y - ph - TOOLTIP_GAP >= TOOLTIP_VIEW_MARGIN) {
            y = ar.y - ph - TOOLTIP_GAP;
        }
    } else if (place == TOOLTIP_LEFT) {
        x = ar.x - pw - TOOLTIP_GAP;
        y = ar.y + (ar.height - ph) * 0.5f;
    } else if (place == TOOLTIP_RIGHT) {
        x = ar.x + ar.width + TOOLTIP_GAP;
        y = ar.y + (ar.height - ph) * 0.5f;
    } else {
        if (y < TOOLTIP_VIEW_MARGIN &&
            (root.height <= 0.0f || ar.y + ar.height + TOOLTIP_GAP + ph <= root.height - TOOLTIP_VIEW_MARGIN)) {
            y = ar.y + ar.height + TOOLTIP_GAP;
        }
    }

    if (root.width > pw + TOOLTIP_VIEW_MARGIN * 2.0f) {
        if (x < TOOLTIP_VIEW_MARGIN)
            x = TOOLTIP_VIEW_MARGIN;

        if (x + pw > root.width - TOOLTIP_VIEW_MARGIN)
            x = root.width - pw - TOOLTIP_VIEW_MARGIN;
    } else if (root.width > 0.0f) {
        x = 0.0f;
    }

    if (root.height > ph + TOOLTIP_VIEW_MARGIN * 2.0f) {
        if (y < TOOLTIP_VIEW_MARGIN)
            y = TOOLTIP_VIEW_MARGIN;

        if (y + ph > root.height - TOOLTIP_VIEW_MARGIN)
            y = root.height - ph - TOOLTIP_VIEW_MARGIN;
    } else if (root.height > 0.0f) {
        y = 0.0f;
    }

    Panel_setLocation(pill, x, y);
}

/**
 * Checks whether attaching Panel_onHover directly is safe without clobbering
 * an existing control's MouseAdapter userdata.
 * @param target candidate target Panel @return true for container/base panels, false for built-in interactive controls
 */
static bool tooltipCanHookHover(Panel target)
{
    if (!target.pointer)
        return false;

    PanelKind k = Panel_kind(target);
    if (k == PANEL_KIND_BUTTON || k == PANEL_KIND_SLIDER ||
        k == PANEL_KIND_COMBO_BOX || k == PANEL_KIND_LIST ||
        k == PANEL_KIND_COLLAPSE_LIST || k == PANEL_KIND_TABLE ||
        k == PANEL_KIND_TAB || k == PANEL_KIND_SCROLL) {
        return false;
    }

    return true;
}

static fn tooltipTargetOnHover(Panel panel, bool hovered, any userdata)
{
    (discard) panel;
    Tooltip tt = Tooltip_zero();
    tt.id = TYPE_BYTE_ARRAY;
    tt.pointer = (TooltipData*) userdata;
    if (!tt.pointer)
        return;

    Tooltip_setHoveringField(tt, hovered);
    Tooltip_setHoverElapsedField(tt, 0.0f);
    if (!hovered)
        Tooltip_hide(tt);
}

static bool tooltipTargetOnTick(Panel panel, f32 dtSeconds, any userdata)
{
    Tooltip tt = Tooltip_zero();
    tt.id = TYPE_BYTE_ARRAY;
    tt.pointer = (TooltipData*) userdata;
    if (!tt.pointer || !panel.pointer)
        return false;

    bool hovered = Panel_isHovered(panel);
    if (!hovered) {
        Tooltip_setHoveringField(tt, false);
        Tooltip_setHoverElapsedField(tt, 0.0f);
        if (Tooltip_isOpen(tt)) {
            Tooltip_hide(tt);
            return true;
        }
        return false;
    }

    if (!Tooltip_hoveringField(tt)) {
        Tooltip_setHoveringField(tt, true);
        Tooltip_setHoverElapsedField(tt, 0.0f);
    }

    if (Tooltip_isOpen(tt))
        return false;

    f32 stepDt = (isfinite(dtSeconds) && dtSeconds > 0.0f) ? dtSeconds : 0.0f;
    f32 elapsed = Tooltip_hoverElapsedField(tt) + stepDt;
    Tooltip_setHoverElapsedField(tt, elapsed);

    if (elapsed >= Tooltip_delay(tt)) {
        Tooltip_showNow(tt);
        return true;
    }

    return true;
}

static fn tooltipOverlayOnDismiss(OverlayRoot root, Panel content, any userdata)
{
    (discard) root;
    (discard) content;
    Tooltip tt = Tooltip_zero();
    tt.id = TYPE_BYTE_ARRAY;
    tt.pointer = (TooltipData*) userdata;
    if (!tt.pointer)
        return;

    Tooltip_setOpenField(tt, false);
    Tooltip_setHoverElapsedField(tt, 0.0f);
    Panel pill = Tooltip_panel(tt);
    if (pill.pointer)
        Panel_setVisible(pill, false);
}

;;CONSTRUCTOR
Tooltip Tooltip_2(string text, f32 delaySec)
{
    TooltipData *d = (TooltipData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(TooltipData));
    if (!d)
        return Tooltip_zero();

    memset(d, 0, sizeof(TooltipData));
    Tooltip tt = Tooltip_zero();
    tt.id = TYPE_BYTE_ARRAY;
    tt.pointer = d;
    f32 delay = (isfinite(delaySec) && delaySec >= 0.0f) ? delaySec : TOOLTIP_DEFAULT_DELAY_SEC;
    Tooltip_setDelayField(tt, delay);
    Tooltip_setPlacementField(tt, TOOLTIP_TOP);
    tooltipCopyText(tt, text ? text : "");

    Panel pill = Panel(TOOLTIP_MIN_W, TOOLTIP_MIN_H);
    Label lbl = Label(Tooltip_text(tt), TOOLTIP_TEXT_RGBA);
    if (!pill.pointer || !lbl.pointer || !Panel_addLabel(pill, lbl)) {
        Label_destroy(&lbl);
        Panel_destroy(&pill);
        MemoryArena_free(Darling_arena(), tt.pointer);
        return Tooltip_zero();
    }

    Label_setFontSize(lbl, 12.0f);
    Panel_setBackground(pill, TOOLTIP_BG_RGBA);
    Panel_setBorder(pill, TOOLTIP_BORDER_RGBA, 1.0f);
    Panel_setRadius(pill, 8.0f);
    Panel_setShadow(pill, 0.0f, 4.0f, 12.0f, TOOLTIP_SHADOW_RGBA);
    Panel_setPointerEvents(pill, PANEL_POINTER_NONE);
    Panel_setVisible(pill, false);

    Tooltip_setPillField(tt, pill);
    Tooltip_setLabelField(tt, lbl);
    tooltipSyncSize(tt);
    return tt;
}

;;CONSTRUCTOR
Tooltip Tooltip_1(string text)
{
    return Tooltip_2(text, TOOLTIP_DEFAULT_DELAY_SEC);
}

;;DECONSTRUCT
fn Tooltip_destroy(Tooltip *tt)
{
    if (!tt)
        return;
    Tooltip _h = *tt;
    if (!_h.pointer)
        return;

    Tooltip_detach(*tt);
    Panel pill = Tooltip_panel(*tt);
    if (pill.pointer) {
        if (!Panel_parent(pill).pointer && !Panel_isOwnedByFrame(pill))
            Panel_destroy(&pill);
        Tooltip_setPillField(*tt, Panel_zero());
    }

    Tooltip_setLabelField(*tt, Label_zero());
    (discard) Object_free(*tt);
}

fn Tooltip_attach(Tooltip tt, Frame frame, Panel target)
{
    if (!tt.pointer)
        return;

    Tooltip_detach(tt);
    if (!frame.pointer || !target.pointer)
        return;

    Tooltip_setHostFrameField(tt, frame);
    Tooltip_setTargetField(tt, target);
    Tooltip_setHoverElapsedField(tt, 0.0f);
    Tooltip_setHoveringField(tt, Panel_isHovered(target));

    bool hookHover = tooltipCanHookHover(target);
    Tooltip_setUseHoverHookField(tt, hookHover);
    if (hookHover)
        Panel_onHover(target, tooltipTargetOnHover, tt.pointer);

    Panel_onTick(target, tooltipTargetOnTick, tt.pointer);
}

fn Tooltip_detach(Tooltip tt)
{
    if (!tt.pointer)
        return;

    Tooltip_hide(tt);
    Panel target = Tooltip_targetField(tt);
    if (target.pointer && !Memory_isFreed(target.pointer) && Memory_arenaFor(target.pointer) != nullptr) {
        Panel_onTick(target, nullptr, nullptr);
        if (Tooltip_useHoverHookField(tt))
            Panel_onHover(target, nullptr, nullptr);
    }

    Tooltip_setUseHoverHookField(tt, false);
    Tooltip_setTargetField(tt, Panel_zero());
    Tooltip_setHostFrameField(tt, Frame_zero());
    Tooltip_setHoveringField(tt, false);
    Tooltip_setHoverElapsedField(tt, 0.0f);
}

fn Tooltip_showNow(Tooltip tt)
{
    if (!tt.pointer)
        return;

    Frame frame = Tooltip_hostFrameField(tt);
    Panel target = Tooltip_targetField(tt);
    Panel pill = Tooltip_panel(tt);
    if (!frame.pointer || !target.pointer || !pill.pointer)
        return;

    if (Memory_isFreed(frame.pointer) || !Memory_arenaFor(frame.pointer) ||
        Memory_isFreed(target.pointer) || !Memory_arenaFor(target.pointer)) {
        return;
    }

    OverlayRoot ov = Frame_overlay(frame);
    if (!ov.pointer)
        return;

    tooltipSyncSize(tt);
    tooltipPositionPill(tt);
    Panel_setVisible(pill, true);
    if (!OverlayRoot_pushRaw(ov, pill, false, false, 0u, tooltipOverlayOnDismiss, tt.pointer))
        return;

    OverlayRoot_setEntryOwner(ov, pill, target);
    Tooltip_setOpenField(tt, true);
    Frame_invalidate(frame);
}

fn Tooltip_hide(Tooltip tt)
{
    if (!tt.pointer)
        return;

    Panel pill = Tooltip_panel(tt);
    Frame frame = Tooltip_hostFrameField(tt);
    bool frameLive = frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr;
    if (pill.pointer && Panel_parent(pill).pointer && frameLive) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            (discard) OverlayRoot_removeRaw(ov, pill);
    }

    if (pill.pointer)
        Panel_setVisible(pill, false);

    Tooltip_setOpenField(tt, false);
    Tooltip_setHoverElapsedField(tt, 0.0f);
    if (frameLive)
        Frame_invalidate(frame);
}

;;SETTER
fn Tooltip_setText(Tooltip tt, string text)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return;

    tooltipCopyText(tt, text ? text : "");
    Label lbl = Tooltip_labelField(tt);
    if (lbl.pointer)
        Label_setText(lbl, Tooltip_text(tt));

    tooltipSyncSize(tt);
    if (Tooltip_isOpen(tt))
        tooltipPositionPill(tt);
}

;;SETTER
fn Tooltip_setDelay(Tooltip tt, f32 delaySec)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return;

    f32 clamped = (isfinite(delaySec) && delaySec >= 0.0f) ? delaySec : TOOLTIP_DEFAULT_DELAY_SEC;
    Tooltip_setDelayField(tt, clamped);
}

;;SETTER
fn Tooltip_setPlacement(Tooltip tt, TooltipPlacement placement)
{
    TooltipData *d = tt.pointer;
    if (!d || d == FREED)
        return;

    Tooltip_setPlacementField(tt, placement);
    if (Tooltip_isOpen(tt))
        tooltipPositionPill(tt);
}
