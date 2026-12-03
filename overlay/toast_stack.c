#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/toast_stack_internal.h"
#include "overlay/toast_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

_Static_assert(offsetof(ToastStackData, base) == 0, "ToastStack must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ToastStack ============================================================================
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
 * private  Toast items[]            owned active Toast pointers
 * private  u32 count                 active toast count
 * private  f32 width                 configured stack width
 * private  f32 gap                   vertical gap between toasts
 * private  f32 margin                viewport margin in Frame_overlay mode
 * private  Frame hostFrame          borrows Frame, 1:1 when bound
 * private  bool mountedInOverlay     true while pushed into Frame_overlay
 * private  bool clearing             re-entrancy guard during dismiss/clear
 *
 * --CONSTRUCTORS-------------------------
 * public   ToastStack_0()            default-width ToastStack public   ToastStack_1(width)       explicit-width ToastStack * --FUNCTIONS----------------------------
 * public   ToastStack_destroy        unmounts and destroys ToastStack public   ToastStack_bindFrame      binds Frame for overlay presentation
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
Panel ToastStack_panel(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ts.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
u32 ToastStack_count(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}

;;SETTER
static fn ToastStack_setCountField(ToastStack ts, u32 count)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).count = count;
}

;;GETTER
Toast ToastStack_at(ToastStack ts, u32 index)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED || index >= (*d).count)
        return Toast_zero();

    return (*d).items[index];
}

;;SETTER
static fn ToastStack_setItemAt(ToastStack ts, u32 index, Toast t)
{
    ToastStackData *d = ts.pointer;
    if (ts.pointer && index < TOAST_STACK_MAX_ITEMS)
        (*d).items[index] = t;
}

;;GETTER
static f32 ToastStack_widthField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return TOAST_STACK_DEFAULT_WIDTH;

    return (*d).width;
}

;;SETTER
static fn ToastStack_setWidthField(ToastStack ts, f32 width)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).width = width;
}

;;GETTER
static f32 ToastStack_gapField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return TOAST_STACK_GAP;

    return (*d).gap;
}

;;SETTER
static fn ToastStack_setGapField(ToastStack ts, f32 gap)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).gap = gap;
}

;;GETTER
static f32 ToastStack_marginField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return TOAST_STACK_MARGIN;

    return (*d).margin;
}

;;SETTER
static fn ToastStack_setMarginField(ToastStack ts, f32 margin)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).margin = margin;
}

;;GETTER
static Frame ToastStack_hostFrameField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn ToastStack_setHostFrameField(ToastStack ts, Frame frame)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static bool ToastStack_mountedField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).mountedInOverlay;
}

;;SETTER
static fn ToastStack_setMountedField(ToastStack ts, bool mounted)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).mountedInOverlay = mounted;
}

;;GETTER
static bool ToastStack_clearingField(ToastStack ts)
{
    ToastStackData *d = ts.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).clearing;
}

;;SETTER
static fn ToastStack_setClearingField(ToastStack ts, bool clearing)
{
    ToastStackData *d = ts.pointer;
    if (d && d != FREED)
        (*d).clearing = clearing;
}

static fn toastStackOverlayOnDismiss(OverlayRoot root, Panel content, any userdata)
{
    (discard) root;
    (discard) content;
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = (ToastStackData*) userdata;
    if (ts.pointer)
        ToastStack_setMountedField(ts, false);
}

/**
 * Mounts or unmounts ToastStack in Frame_overlay(frame) based on active count,
 * and positions the stack at the bottom-right corner when overlay-mounted.
 * @param ts toast stack instance
 */
static fn toastStackSyncOverlay(ToastStack ts)
{
    if (!ts.pointer)
        return;

    Panel base = ToastStack_panel(ts);
    Frame frame = ToastStack_hostFrameField(ts);
    bool frameLive = frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr;
    u32 count = ToastStack_count(ts);

    if (ToastStack_mountedField(ts) && (!frameLive || count == 0u)) {
        if (frameLive && (Panel_parent)(base).pointer) {
            OverlayRoot ov = Frame_overlay(frame);
            if (ov.pointer)
                (discard) OverlayRoot_removeRaw(ov, base);
        }
        ToastStack_setMountedField(ts, false);
        (Panel_setVisible)(base, false);
        return;
    }

    if (count > 0u && frameLive && !ToastStack_mountedField(ts) && !(Panel_parent)(base).pointer) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer && OverlayRoot_pushRaw(ov, base, false, false, 0u, toastStackOverlayOnDismiss, ts.pointer)) {
            ToastStack_setMountedField(ts, true);
            (Panel_setVisible)(base, true);
        }
    }

    if (ToastStack_mountedField(ts) && frameLive)
        ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));
}

static fn toastStackOnItemDismiss(Toast toast, any userdata)
{
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = (ToastStackData*) userdata;
    if (!ts.pointer || !toast.pointer || ToastStack_clearingField(ts))
        return;

    u32 count = ToastStack_count(ts);
    for (u32 i = 0u; i < count; i++) {
        if (ToastStack_at(ts, i).pointer == toast.pointer) {
            (discard) ToastStack_dismiss(ts, i);
            return;
        }
    }
}

static fn toastStackLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = (ToastStackData*) userdata;
    if (ts.pointer)
        ToastStack_onResolveLayout(ts, resolvedRect);
}

static bool toastStackTickHook(Panel panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = (ToastStackData*) userdata;
    if (!ts.pointer)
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
        Toast t = ToastStack_at(ts, idx);
        if (t.pointer && Toast_step(t, dtSeconds)) {
            if (idx < ToastStack_count(ts) && ToastStack_at(ts, idx).pointer == t.pointer)
                (discard) ToastStack_dismiss(ts, idx);
            changed = true;
        }
    }

    if (changed) {
        Frame frame = ToastStack_hostFrameField(ts);
        if (frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr)
            Frame_invalidate(frame);
    }

    return changed;
}

static fn toastStackCleanupHook(Panel panel, any userdata)
{
    (discard) panel;
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = (ToastStackData*) userdata;
    if (ts.pointer)
        ToastStack_onCleanup(ts);
}

;;CONSTRUCTOR
ToastStack ToastStack_1(f32 width)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : TOAST_STACK_DEFAULT_WIDTH;

    ToastStackData *d = (ToastStackData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ToastStackData));
    if (!d)
        return ToastStack_zero();

    memset(d, 0, sizeof(ToastStackData));
    ToastStack ts = ToastStack_zero();
    ts.id = TYPE_BYTE_ARRAY;
    ts.pointer = d;
    ToastStack_setWidthField(ts, w);
    ToastStack_setGapField(ts, TOAST_STACK_GAP);
    ToastStack_setMarginField(ts, TOAST_STACK_MARGIN);

    Panel base = ToastStack_panel(ts);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = ts.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, 0.0f, handler)) {
        MemoryArena_free(Darling_arena(), ts.pointer);
        return ToastStack_zero();
    }

    (Panel_setBackground)(base, 0u);
    (Panel_setPointerEvents)(base, PANEL_POINTER_NONE);
    (Panel_setClipsChildren)(base, false);
    Panel_setOnLayout(base, toastStackLayoutHook, ts.pointer);
    Panel_onTick(base, toastStackTickHook, ts.pointer);
    Panel_setOnCleanup(base, toastStackCleanupHook, ts.pointer);
    return ts;
}

;;CONSTRUCTOR
ToastStack ToastStack_0()
{
    return ToastStack_1(TOAST_STACK_DEFAULT_WIDTH);
}

;;DECONSTRUCT
fn ToastStack_destroy(ToastStack *ts)
{
    if (!ts)
        return;

    ToastStack_onCleanup(*ts);
    Panel base = ToastStack_panel(*ts);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

fn ToastStack_bindFrame(ToastStack ts, Frame frame)
{
    if (!ts.pointer)
        return;

    Frame prev = ToastStack_hostFrameField(ts);
    if (prev.pointer != frame.pointer && ToastStack_mountedField(ts)) {
        Panel base = ToastStack_panel(ts);
        if (prev.pointer && (Panel_parent)(base).pointer && !Memory_isFreed(prev.pointer) && Memory_arenaFor(prev.pointer) != nullptr) {
            OverlayRoot ov = Frame_overlay(prev);
            if (ov.pointer)
                (discard) OverlayRoot_removeRaw(ov, base);
        }
        ToastStack_setMountedField(ts, false);
    }

    ToastStack_setHostFrameField(ts, frame);
    toastStackSyncOverlay(ts);
}

Toast ToastStack_push(ToastStack ts, string title, string message,
                       ToastVariant variant, f32 durationSec)
{
    if (!ts.pointer)
        return Toast_zero();

    if (ToastStack_count(ts) >= TOAST_STACK_MAX_ITEMS)
        (discard) ToastStack_dismiss(ts, 0u);

    f32 w = ToastStack_widthField(ts);
    Toast t = Toast_4(title, message, variant, w);
    if (!t.pointer)
        return Toast_zero();

    Toast_setManagedByStack(t, true);
    Toast_setDuration(t, durationSec);
    Toast_onDismiss(t, toastStackOnItemDismiss, ts.pointer);

    Panel base = ToastStack_panel(ts);
    Panel tp = Toast_panel(t);
    if (!(Panel_add)(base, tp)) {
        Toast_destroy(&t);
        return Toast_zero();
    }

    u32 count = ToastStack_count(ts);
    ToastStack_setItemAt(ts, count, t);
    ToastStack_setCountField(ts, count + 1u);

    (Panel_setVisible)(base, true);
    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));

    Frame frame = ToastStack_hostFrameField(ts);
    if (frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr)
        Frame_invalidate(frame);

    return t;
}

bool ToastStack_dismiss(ToastStack ts, u32 index)
{
    if (!ts.pointer)
        return false;

    u32 count = ToastStack_count(ts);
    if (index >= count)
        return false;

    Toast t = ToastStack_at(ts, index);
    for (u32 i = index; i + 1u < count; i++)
        ToastStack_setItemAt(ts, i, ToastStack_at(ts, i + 1u));

    ToastStack_setItemAt(ts, count - 1u, Toast_zero());
    ToastStack_setCountField(ts, count - 1u);

    if (t.pointer) {
        bool prevClear = ToastStack_clearingField(ts);
        ToastStack_setClearingField(ts, true);
        (discard) (Panel_remove)(ToastStack_panel(ts), Toast_panel(t));
        Toast_destroy(&t);
        ToastStack_setClearingField(ts, prevClear);
    }

    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(ToastStack_panel(ts)));

    Frame frame = ToastStack_hostFrameField(ts);
    if (frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr)
        Frame_invalidate(frame);

    return true;
}

fn ToastStack_clear(ToastStack ts)
{
    if (!ts.pointer)
        return;

    bool prevClear = ToastStack_clearingField(ts);
    ToastStack_setClearingField(ts, true);

    Panel base = ToastStack_panel(ts);
    u32 count = ToastStack_count(ts);
    for (u32 i = 0u; i < count; i++) {
        Toast t = ToastStack_at(ts, i);
        if (t.pointer) {
            (discard) (Panel_remove)(base, Toast_panel(t));
            Toast_destroy(&t);
        }
        ToastStack_setItemAt(ts, i, Toast_zero());
    }
    ToastStack_setCountField(ts, 0u);
    ToastStack_setClearingField(ts, prevClear);

    toastStackSyncOverlay(ts);
    ToastStack_onResolveLayout(ts, (Panel_resolvedRect)(base));
}

fn ToastStack_onResolveLayout(ToastStack ts, Rect resolvedRect)
{
    if (!ts.pointer)
        return;

    Panel base = ToastStack_panel(ts);
    f32 w = ToastStack_widthField(ts);
    if (!ToastStack_mountedField(ts) && resolvedRect.width > 0.0f)
        w = resolvedRect.width;

    f32 gap = ToastStack_gapField(ts);
    f32 curY = 0.0f;
    u32 count = ToastStack_count(ts);

    for (u32 i = 0u; i < count; i++) {
        Toast t = ToastStack_at(ts, i);
        if (!t.pointer)
            continue;

        Panel tp = Toast_panel(t);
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

    Frame frame = ToastStack_hostFrameField(ts);
    if (ToastStack_mountedField(ts) && frame.pointer && !Memory_isFreed(frame.pointer) &&
        Memory_arenaFor(frame.pointer) != nullptr) {
        Rect root = Frame_root(frame);
        f32 margin = ToastStack_marginField(ts);
        f32 sx = root.width > w + margin ? (root.width - w - margin) : 0.0f;
        f32 sy = root.height > curY + margin ? (root.height - curY - margin) : margin;
        (Panel_setLocation)(base, sx, sy);
    }
}

fn ToastStack_onCleanup(ToastStack ts)
{
    if (!ts.pointer)
        return;

    Panel base = ToastStack_panel(ts);
    Frame frame = ToastStack_hostFrameField(ts);
    if (ToastStack_mountedField(ts) && base.pointer && (Panel_parent)(base).pointer &&
        frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    ToastStack_setMountedField(ts, false);
    ToastStack_setHostFrameField(ts, Frame_zero());
}
