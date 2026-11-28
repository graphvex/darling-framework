#define DARLING_PANEL_IMPL
#include "vex.h"
#include "overlay/toast_stack_internal.h"
#include "overlay/toast_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

_Static_assert(offsetof(ToastStack, base) == 0, "ToastStack must embed Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ToastStack
 * ============================================================================
 * Retained queue and bottom-right layout coordinator for Toast notification
 * cards, embedding Panel at offset 0. Mounts into Frame_overlay(frame) when
 * bound to a Frame and non-empty, or sits directly inside any parent Panel,
 * advancing child Toast timers cleanly through Panel_onTick.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ToastStack (overlay/toast_stack.c)
 * ============================================================================
 * Manages Toast creation, vertical bottom-right stacking, auto-dismiss tick
 * expiration, and clean overlay unmount/teardown.
 *
 * --CONSTANTS----------------------------
 * public   TOAST_STACK_MAX_ITEMS     maximum stacked toasts (16)
 * public   TOAST_STACK_DEFAULT_WIDTH default stack width (340.0f)
 * public   TOAST_STACK_GAP           vertical gap between cards (10.0f)
 * public   TOAST_STACK_MARGIN        bottom-right viewport margin (16.0f)
 *
 * --FIELDS-------------------------------
 * public   Panel base                embedded container Panel at offset 0
 * private  Toast *items[]            owned active Toast pointers
 * private  u32 count                 active toast count
 * private  f32 width                 configured stack width
 * private  f32 gap                   vertical gap between toasts
 * private  f32 margin                viewport margin in Frame_overlay mode
 * private  Frame *hostFrame          borrows Frame, 1:1 when bound
 * private  bool mountedInOverlay     true while pushed into Frame_overlay
 * private  bool clearing             re-entrancy guard during dismiss/clear
 *
 * --CONSTRUCTORS-------------------------
 * public   ToastStack_0()            default-width ToastStack
 * public   ToastStack_1(width)       explicit-width ToastStack
 *
 * --FUNCTIONS----------------------------
 * public   ToastStack_destroy        unmounts and destroys ToastStack
 * public   ToastStack_bindFrame      binds Frame for overlay presentation
 * public   ToastStack_push           pushes a new Toast notification
 * public   ToastStack_dismiss        removes and destroys toast at index
 * public   ToastStack_clear          removes and destroys all active toasts
 * public   ToastStack_onResolveLayout positions stacked Toast cards
 * public   ToastStack_onCleanup      unmounts overlay state before destroy
 * private  toastStackSyncOverlay     mounts/unmounts Frame_overlay by count
 * private  toastStackOnItemDismiss   ToastDismissFn removing clicked toast
 * private  toastStackOverlayOnDismiss OverlayDismissFn syncing unmount state
 * private  toastStackLayoutHook      PanelLayoutFn forwarding layout sync
 * private  toastStackTickHook        PanelTickFn stepping Toast timers
 * private  toastStackCleanupHook     PanelCleanupFn forwarding cleanup
 *
 * --GETTERS------------------------------
 * public   ToastStack_panel          returns base Panel pointer
 * public   ToastStack_count          returns active toast count
 * public   ToastStack_at             returns borrowed Toast at index
 * ============================================================================
 */

;;GETTER
Panel *ToastStack_panel(const ToastStack *ts)
{
    if (!ts)
        return nullptr;

    return (Panel*) &(*ts).base;
}

;;GETTER
u32 ToastStack_count(const ToastStack *ts)
{
    if (!ts)
        return 0u;

    return (*ts).count;
}

;;SETTER
static fn ToastStack_setCountField(ToastStack *ts, u32 count)
{
    if (ts)
        (*ts).count = count;
}

;;GETTER
Toast *ToastStack_at(const ToastStack *ts, u32 index)
{
    if (!ts || index >= (*ts).count)
        return nullptr;

    return (*ts).items[index];
}

;;SETTER
static fn ToastStack_setItemAt(ToastStack *ts, u32 index, Toast *t)
{
    if (ts && index < TOAST_STACK_MAX_ITEMS)
        (*ts).items[index] = t;
}

;;GETTER
static f32 ToastStack_widthField(const ToastStack *ts)
{
    if (!ts)
        return TOAST_STACK_DEFAULT_WIDTH;

    return (*ts).width;
}

;;SETTER
static fn ToastStack_setWidthField(ToastStack *ts, f32 width)
{
    if (ts)
        (*ts).width = width;
}

;;GETTER
static f32 ToastStack_gapField(const ToastStack *ts)
{
    if (!ts)
        return TOAST_STACK_GAP;

    return (*ts).gap;
}

;;SETTER
static fn ToastStack_setGapField(ToastStack *ts, f32 gap)
{
    if (ts)
        (*ts).gap = gap;
}

;;GETTER
static f32 ToastStack_marginField(const ToastStack *ts)
{
    if (!ts)
        return TOAST_STACK_MARGIN;

    return (*ts).margin;
}

;;SETTER
static fn ToastStack_setMarginField(ToastStack *ts, f32 margin)
{
    if (ts)
        (*ts).margin = margin;
}

;;GETTER
static Frame *ToastStack_hostFrameField(const ToastStack *ts)
{
    if (!ts)
        return nullptr;

    return (*ts).hostFrame;
}

;;SETTER
static fn ToastStack_setHostFrameField(ToastStack *ts, Frame *frame)
{
    if (ts)
        (*ts).hostFrame = frame;
}

;;GETTER
static bool ToastStack_mountedField(const ToastStack *ts)
{
    if (!ts)
        return false;

    return (*ts).mountedInOverlay;
}

;;SETTER
static fn ToastStack_setMountedField(ToastStack *ts, bool mounted)
{
    if (ts)
        (*ts).mountedInOverlay = mounted;
}

;;GETTER
static bool ToastStack_clearingField(const ToastStack *ts)
{
    if (!ts)
        return false;

    return (*ts).clearing;
}

;;SETTER
static fn ToastStack_setClearingField(ToastStack *ts, bool clearing)
{
    if (ts)
        (*ts).clearing = clearing;
}

static fn toastStackOverlayOnDismiss(OverlayRoot *root, Panel *content, any userdata)
{
    (discard) root;
    (discard) content;
    ToastStack *ts = (ToastStack*) userdata;
    if (ts)
        ToastStack_setMountedField(ts, false);
}

/**
 * Mounts or unmounts ToastStack in Frame_overlay(frame) based on active count,
 * and positions the stack at the bottom-right corner when overlay-mounted.
 * @param ts toast stack instance
 */
static fn toastStackSyncOverlay(ToastStack *ts)
{
    if (!ts)
        return;

    Panel *base = ToastStack_panel(ts);
    Frame *frame = ToastStack_hostFrameField(ts);
    bool frameLive = frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr;
    u32 count = ToastStack_count(ts);

    if (ToastStack_mountedField(ts) && (!frameLive || count == 0u)) {
        if (frameLive && (Panel_parent)(base)) {
            OverlayRoot *ov = Frame_overlay(frame);
            if (ov)
                (discard) OverlayRoot_removeRaw(ov, base);
        }
        ToastStack_setMountedField(ts, false);
        (Panel_setVisible)(base, false);
        return;
    }

    if (count > 0u && frameLive && !ToastStack_mountedField(ts) && !(Panel_parent)(base)) {
        OverlayRoot *ov = Frame_overlay(frame);
        if (ov && OverlayRoot_pushRaw(ov, base, false, false, 0u, toastStackOverlayOnDismiss, ts)) {
            ToastStack_setMountedField(ts, true);
            (Panel_setVisible)(base, true);
        }
    }

    if (ToastStack_mountedField(ts) && frameLive)
        ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));
}

static fn toastStackOnItemDismiss(Toast *toast, any userdata)
{
    ToastStack *ts = (ToastStack*) userdata;
    if (!ts || !toast || ToastStack_clearingField(ts))
        return;

    u32 count = ToastStack_count(ts);
    for (u32 i = 0u; i < count; i++) {
        if (ToastStack_at(ts, i) == toast) {
            (discard) ToastStack_dismiss(ts, i);
            return;
        }
    }
}

static fn toastStackLayoutHook(Panel *panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    ToastStack *ts = (ToastStack*) userdata;
    if (ts)
        ToastStack_onResolveLayout(ts, resolvedRect);
}

static bool toastStackTickHook(Panel *panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    ToastStack *ts = (ToastStack*) userdata;
    if (!ts)
        return false;

    u32 count = ToastStack_count(ts);
    if (count == 0u)
        return false;

    bool changed = false;
    u32 idx = count;
    while (idx > 0u) {
        idx = idx - 1u;
        if (idx >= ToastStack_count(ts))
            continue;
        Toast *t = ToastStack_at(ts, idx);
        if (t && Toast_step(t, dtSeconds)) {
            if (idx < ToastStack_count(ts) && ToastStack_at(ts, idx) == t)
                (discard) ToastStack_dismiss(ts, idx);
            changed = true;
        }
    }

    if (changed) {
        Frame *frame = ToastStack_hostFrameField(ts);
        if (frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
            Frame_invalidate(frame);
    }

    return changed;
}

static fn toastStackCleanupHook(Panel *panel, any userdata)
{
    (discard) panel;
    ToastStack *ts = (ToastStack*) userdata;
    if (ts)
        ToastStack_onCleanup(ts);
}

;;CONSTRUCTOR
ToastStack *ToastStack_1(f32 width)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : TOAST_STACK_DEFAULT_WIDTH;

    ToastStack *ts = (ToastStack*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ToastStack));
    if (!ts)
        return nullptr;

    memset(ts, 0, sizeof(ToastStack));
    ToastStack_setWidthField(ts, w);
    ToastStack_setGapField(ts, TOAST_STACK_GAP);
    ToastStack_setMarginField(ts, TOAST_STACK_MARGIN);

    Panel *base = ToastStack_panel(ts);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = ts;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) base, w, 0.0f, handler)) {
        MemoryArena_free(Darling_arena(), ts);
        return nullptr;
    }

    (Panel_setBackground)(base, 0u);
    (Panel_setPointerEvents)(base, PANEL_POINTER_NONE);
    (Panel_setClipsChildren)(base, false);
    Panel_setOnLayout(base, toastStackLayoutHook, ts);
    Panel_onTick(base, toastStackTickHook, ts);
    Panel_setOnCleanup(base, toastStackCleanupHook, ts);
    return ts;
}

;;CONSTRUCTOR
ToastStack *ToastStack_0()
{
    return ToastStack_1(TOAST_STACK_DEFAULT_WIDTH);
}

;;DECONSTRUCT
fn ToastStack_destroy(ToastStack *ts)
{
    if (!ts)
        return;

    ToastStack_onCleanup(ts);
    Panel *base = ToastStack_panel(ts);
    if (base && !(Panel_parent)(base) && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(base);
}

fn ToastStack_bindFrame(ToastStack *ts, Frame *frame)
{
    if (!ts)
        return;

    Frame *prev = ToastStack_hostFrameField(ts);
    if (prev != frame && ToastStack_mountedField(ts)) {
        Panel *base = ToastStack_panel(ts);
        if (prev && (Panel_parent)(base) && !Memory_isFreed(prev) && Memory_arenaFor(prev) != nullptr) {
            OverlayRoot *ov = Frame_overlay(prev);
            if (ov)
                (discard) OverlayRoot_removeRaw(ov, base);
        }
        ToastStack_setMountedField(ts, false);
    }

    ToastStack_setHostFrameField(ts, frame);
    toastStackSyncOverlay(ts);
}

Toast *ToastStack_push(ToastStack *ts, string title, string message,
                       ToastVariant variant, f32 durationSec)
{
    if (!ts)
        return nullptr;

    if (ToastStack_count(ts) >= TOAST_STACK_MAX_ITEMS)
        (discard) ToastStack_dismiss(ts, 0u);

    f32 w = ToastStack_widthField(ts);
    Toast *t = Toast_4(title, message, variant, w);
    if (!t)
        return nullptr;

    Toast_setManagedByStack(t, true);
    Toast_setDuration(t, durationSec);
    Toast_onDismiss(t, toastStackOnItemDismiss, ts);

    Panel *base = ToastStack_panel(ts);
    Panel *tp = Toast_panel(t);
    if (!(Panel_add)(base, tp)) {
        Toast_destroy(t);
        return nullptr;
    }

    u32 count = ToastStack_count(ts);
    ToastStack_setItemAt(ts, count, t);
    ToastStack_setCountField(ts, count + 1u);

    (Panel_setVisible)(base, true);
    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));

    Frame *frame = ToastStack_hostFrameField(ts);
    if (frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
        Frame_invalidate(frame);

    return t;
}

bool ToastStack_dismiss(ToastStack *ts, u32 index)
{
    if (!ts)
        return false;

    u32 count = ToastStack_count(ts);
    if (index >= count)
        return false;

    Toast *t = ToastStack_at(ts, index);
    for (u32 i = index; i + 1u < count; i++)
        ToastStack_setItemAt(ts, i, ToastStack_at(ts, i + 1u));

    ToastStack_setItemAt(ts, count - 1u, nullptr);
    ToastStack_setCountField(ts, count - 1u);

    if (t) {
        bool prevClear = ToastStack_clearingField(ts);
        ToastStack_setClearingField(ts, true);
        (discard) (Panel_remove)(ToastStack_panel(ts), Toast_panel(t));
        Toast_destroy(t);
        ToastStack_setClearingField(ts, prevClear);
    }

    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(ToastStack_panel(ts)));

    Frame *frame = ToastStack_hostFrameField(ts);
    if (frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
        Frame_invalidate(frame);

    return true;
}

fn ToastStack_clear(ToastStack *ts)
{
    if (!ts)
        return;

    bool prevClear = ToastStack_clearingField(ts);
    ToastStack_setClearingField(ts, true);

    Panel *base = ToastStack_panel(ts);
    u32 count = ToastStack_count(ts);
    for (u32 i = 0u; i < count; i++) {
        Toast *t = ToastStack_at(ts, i);
        if (t) {
            (discard) (Panel_remove)(base, Toast_panel(t));
            Toast_destroy(t);
        }
        ToastStack_setItemAt(ts, i, nullptr);
    }
    ToastStack_setCountField(ts, 0u);
    ToastStack_setClearingField(ts, prevClear);

    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));
}

fn ToastStack_onResolveLayout(ToastStack *ts, Rect resolvedRect)
{
    if (!ts)
        return;

    Panel *base = ToastStack_panel(ts);
    f32 w = ToastStack_widthField(ts);
    if (!ToastStack_mountedField(ts) && resolvedRect.width > 0.0f)
        w = resolvedRect.width;

    f32 gap = ToastStack_gapField(ts);
    f32 curY = 0.0f;
    u32 count = ToastStack_count(ts);

    for (u32 i = 0u; i < count; i++) {
        Toast *t = ToastStack_at(ts, i);
        if (!t)
            continue;

        Panel *tp = Toast_panel(t);
        f32 th = Panel_height(tp);
        if (th <= 0.0f)
            th = 58.0f;

        (Panel_setLocation)(tp, 0.0f, curY);
        (Panel_setWidth)(tp, w);
        curY += th;
        if (i + 1u < count)
            curY += gap;
    }

    (Panel_setSize)(base, w, curY);

    Frame *frame = ToastStack_hostFrameField(ts);
    if (ToastStack_mountedField(ts) && frame && !Memory_isFreed(frame) &&
        Memory_arenaFor(frame) != nullptr) {
        Rect root = Frame_root(frame);
        f32 margin = ToastStack_marginField(ts);
        f32 sx = root.width > w + margin ? (root.width - w - margin) : 0.0f;
        f32 sy = root.height > curY + margin ? (root.height - curY - margin) : margin;
        (Panel_setLocation)(base, sx, sy);
    }
}

fn ToastStack_onCleanup(ToastStack *ts)
{
    if (!ts)
        return;

    Panel *base = ToastStack_panel(ts);
    Frame *frame = ToastStack_hostFrameField(ts);
    if (ToastStack_mountedField(ts) && base && (Panel_parent)(base) &&
        frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr) {
        OverlayRoot *ov = Frame_overlay(frame);
        if (ov)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    ToastStack_setMountedField(ts, false);
    ToastStack_setHostFrameField(ts, nullptr);
}
