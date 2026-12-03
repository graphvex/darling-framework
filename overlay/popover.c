#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/popover_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define POPOVER_VIEW_MARGIN 4.0f
#define POPOVER_BG_RGBA     0x1A202CFFu
#define POPOVER_BORDER_RGBA 0x3B4252FFu
#define POPOVER_SHADOW_RGBA 0x00000088u

_Static_assert(offsetof(PopoverData, base) == 0, "Popover must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Popover ============================================================================
 * Click-anchored non-modal overlay card embedding Panel at offset 0. Mounts
 * into Frame_overlay(frame) with outside-click light dismissal, automatic
 * viewport clamping against Frame_root(frame), and optional focus return.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Popover (overlay/popover.c)
 * ============================================================================
 * Anchored overlay surface hosting a user content Panel with light-dismiss
 * and viewport clamping.
 *
 * --CONSTANTS----------------------------
 * public   POPOVER_DEFAULT_WIDTH  default width (280.0f)
 * public   POPOVER_DEFAULT_HEIGHT default height (180.0f)
 * public   POPOVER_DEFAULT_GAP    default anchor gap (6.0f)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded host Panel at offset 0
 * private  Panel content         mounted content child Panel private  Frame hostFrame       borrows Frame, 1:1 while open
 * private  Panel previousFocus   borrows prior focus target for restore
 * private  f32 width              configured width
 * private  f32 height             configured height
 * private  f32 gap                anchor spacing
 * private  bool open              true while mounted in OverlayRoot private  bool closing           re-entrancy guard during close
 * private  PopoverCloseFn onCloseCb close notification callback
 * private  any onCloseUd          callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Popover_0()            default-sized Popover public   Popover_2(w, h)        explicit-sized Popover * --FUNCTIONS----------------------------
 * public   Popover_destroy        closes and destroys Popover Panel tree
 * public   Popover_openFor        mounts anchored near target Panel public   Popover_openAt         mounts at clamped Frame coordinates
 * public   Popover_close          unmounts from OverlayRoot and fires hook
 * private  popoverClampCoord      clamps coordinate within viewport axis
 * private  popoverAnchorRect      resolves anchor bounds with fallback
 * private  popoverOverlayOnDismiss OverlayRoot light-dismiss callback
 * private  popoverCleanupHook     Panel cleanup hook unmounting if open
 *
 * --GETTERS------------------------------
 * public   Popover_panel          returns embedded base Panel pointer
 * public   Popover_content        returns mounted content Panel pointer
 * public   Popover_isOpen         returns true while open
 *
 * --SETTERS------------------------------
 * public   Popover_setContentRaw  replaces mounted content Panel public   Popover_setGap         updates anchor gap distance
 * public   Popover_onClose        registers close callback
 * ============================================================================
 */

;;GETTER
Panel Popover_panel(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = pop.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
Panel Popover_content(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).content;
}

;;SETTER
static fn Popover_setContentField(Popover pop, Panel content)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).content = content;
}

;;GETTER
static Frame Popover_hostFrameField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn Popover_setHostFrameField(Popover pop, Frame frame)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static Panel Popover_prevFocusField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).previousFocus;
}

;;SETTER
static fn Popover_setPrevFocusField(Popover pop, Panel prev)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).previousFocus = prev;
}

;;GETTER
static f32 Popover_widthField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return POPOVER_DEFAULT_WIDTH;

    return (*d).width;
}

;;GETTER
static f32 Popover_heightField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return POPOVER_DEFAULT_HEIGHT;

    return (*d).height;
}

;;SETTER
static fn Popover_setSizeFields(Popover pop, f32 width, f32 height)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return;

    (*d).width = width;
    (*d).height = height;
}

;;GETTER
static f32 Popover_gapField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return POPOVER_DEFAULT_GAP;

    return (*d).gap;
}

;;SETTER
static fn Popover_setGapField(Popover pop, f32 gap)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).gap = gap;
}

;;GETTER
bool Popover_isOpen(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).open;
}

;;SETTER
static fn Popover_setOpenField(Popover pop, bool open)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).open = open;
}

;;GETTER
static bool Popover_isClosingField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).closing;
}

;;SETTER
static fn Popover_setClosingField(Popover pop, bool closing)
{
    PopoverData *d = pop.pointer;
    if (d && d != FREED)
        (*d).closing = closing;
}

;;GETTER
static PopoverCloseFn Popover_onCloseFnField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onCloseCb;
}

;;GETTER
static any Popover_onCloseUdField(Popover pop)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onCloseUd;
}

;;SETTER
fn Popover_onClose(Popover pop, PopoverCloseFn cb, any userdata)
{
    PopoverData *d = pop.pointer;
    if (!d || d == FREED)
        return;

    (*d).onCloseCb = cb;
    (*d).onCloseUd = userdata;
}

/**
 * Clamps a single axis coordinate inside the Frame viewport with margin.
 * @param pos      requested coordinate
 * @param extent   popover extent along the axis
 * @param viewSize Frame viewport extent along the axis
 * @return clamped coordinate
 */
static f32 popoverClampCoord(f32 pos, f32 extent, f32 viewSize)
{
    f32 p = isfinite(pos) ? pos : POPOVER_VIEW_MARGIN;
    if (viewSize <= 0.0f)
        return p;

    if (viewSize <= extent + POPOVER_VIEW_MARGIN * 2.0f)
        return 0.0f;

    if (p < POPOVER_VIEW_MARGIN)
        p = POPOVER_VIEW_MARGIN;

    f32 maxPos = viewSize - extent - POPOVER_VIEW_MARGIN;
    if (p > maxPos)
        p = maxPos;

    return p;
}

/**
 * Resolves an anchor Panel rectangle in Frame coordinates with fallback.
 * @param anchor anchor Panel @return resolved or logical rectangle
 */
static Rect popoverAnchorRect(Panel anchor)
{
    if (!anchor.pointer)
        return Rect_0();

    Rect r = Panel_resolvedRect(anchor);
    if (r.width > 0.0f && r.height > 0.0f)
        return r;

    r = Panel_screenBounds(anchor);
    if (r.width > 0.0f && r.height > 0.0f)
        return r;

    return Rect_4(Panel_locationX(anchor), Panel_locationY(anchor),
                  Panel_width(anchor), Panel_height(anchor));
}

static fn popoverOverlayOnDismiss(OverlayRoot root, Panel content, any userdata)
{
    (discard) root;
    (discard) content;
    Popover pop = Popover_zero();
    pop.id = TYPE_BYTE_ARRAY;
    pop.pointer = (PopoverData*) userdata;
    if (!pop.pointer)
        return;

    Popover_close(pop);
}

static fn popoverCleanupHook(Panel panel, any userdata)
{
    (discard) panel;
    Popover pop = Popover_zero();
    pop.id = TYPE_BYTE_ARRAY;
    pop.pointer = (PopoverData*) userdata;
    if (pop.pointer)
        Popover_close(pop);
}

;;CONSTRUCTOR
Popover Popover_2(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : POPOVER_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : POPOVER_DEFAULT_HEIGHT;

    PopoverData *d = (PopoverData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(PopoverData));
    if (!d)
        return Popover_zero();

    memset(d, 0, sizeof(PopoverData));
    Popover pop = Popover_zero();
    pop.id = TYPE_BYTE_ARRAY;
    pop.pointer = d;
    Popover_setSizeFields(pop, w, h);
    Popover_setGapField(pop, POPOVER_DEFAULT_GAP);

    Panel base = Popover_panel(pop);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = pop.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, handler)) {
        MemoryArena_free(Darling_arena(), pop.pointer);
        return Popover_zero();
    }

    (Panel_setBackground)(base, POPOVER_BG_RGBA);
    (Panel_setBorder)(base, POPOVER_BORDER_RGBA, 1.0f);
    (Panel_setRadius)(base, 10.0f);
    (Panel_setShadow)(base, 0.0f, 8.0f, 20.0f, POPOVER_SHADOW_RGBA);
    (Panel_setClipsChildren)(base, true);
    (Panel_setVisible)(base, false);
    Panel_setOnCleanup(base, popoverCleanupHook, pop.pointer);
    return pop;
}

;;CONSTRUCTOR
Popover Popover_0()
{
    return Popover_2(POPOVER_DEFAULT_WIDTH, POPOVER_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Popover_destroy(Popover *pop)
{
    if (!pop)
        return;

    Popover_close(*pop);
    Panel base = Popover_panel(*pop);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

fn Popover_setContentRaw(Popover pop, Panel content)
{
    if (!pop.pointer)
        return;

    Panel base = Popover_panel(pop);
    Panel prev = Popover_content(pop);
    if (prev.pointer == content.pointer)
        return;

    if (prev.pointer)
        (discard) (Panel_remove)(base, prev);

    Popover_setContentField(pop, content);
    if (content.pointer)
        (discard) (Panel_add)(base, content);
}

fn Popover_setGap(Popover pop, f32 gap)
{
    if (!pop.pointer)
        return;

    f32 g = (isfinite(gap) && gap >= 0.0f) ? gap : POPOVER_DEFAULT_GAP;
    Popover_setGapField(pop, g);
}

fn Popover_openAt(Popover pop, Frame frame, f32 x, f32 y)
{
    if (!pop.pointer || !frame.pointer)
        return;

    OverlayRoot ov = Frame_overlay(frame);
    if (!ov.pointer)
        return;

    Frame prevFrame = Popover_hostFrameField(pop);
    if (Popover_isOpen(pop) && prevFrame.pointer && prevFrame.pointer != frame.pointer)
        Popover_close(pop);

    Panel base = Popover_panel(pop);
    f32 pw = Panel_width(base);
    f32 ph = Panel_height(base);
    if (pw <= 0.0f)
        pw = Popover_widthField(pop);

    if (ph <= 0.0f)
        ph = Popover_heightField(pop);

    Rect root = Frame_root(frame);
    f32 cx = popoverClampCoord(x, pw, root.width);
    f32 cy = popoverClampCoord(y, ph, root.height);

    (Panel_setLocation)(base, cx, cy);
    (Panel_setVisible)(base, true);
    Popover_setPrevFocusField(pop, Frame_focused(frame));
    Popover_setHostFrameField(pop, frame);
    Popover_setOpenField(pop, true);

    if (!OverlayRoot_pushRaw(ov, base, false, true, 0u, popoverOverlayOnDismiss, pop.pointer)) {
        Popover_setOpenField(pop, false);
        Popover_setHostFrameField(pop, Frame_zero());
        (Panel_setVisible)(base, false);
        return;
    }

    Frame_invalidate(frame);
}

fn Popover_openFor(Popover pop, Frame frame, Panel anchor)
{
    if (!pop.pointer || !frame.pointer || !anchor.pointer)
        return;

    Panel base = Popover_panel(pop);
    f32 pw = Panel_width(base);
    f32 ph = Panel_height(base);
    if (pw <= 0.0f)
        pw = Popover_widthField(pop);

    if (ph <= 0.0f)
        ph = Popover_heightField(pop);

    Rect root = Frame_root(frame);
    Rect ar = popoverAnchorRect(anchor);
    f32 gap = Popover_gapField(pop);
    f32 x = ar.x;
    f32 y = ar.y + ar.height + gap;

    if (root.height > 0.0f && y + ph > root.height - POPOVER_VIEW_MARGIN &&
        ar.y - ph - gap >= POPOVER_VIEW_MARGIN) {
        y = ar.y - ph - gap;
    }

    Popover_openAt(pop, frame, x, y);
    OverlayRoot ov = Frame_overlay(frame);
    if (ov.pointer && Popover_isOpen(pop))
        OverlayRoot_setEntryOwner(ov, base, anchor);
}

fn Popover_close(Popover pop)
{
    if (!pop.pointer || !Popover_isOpen(pop) || Popover_isClosingField(pop))
        return;

    Popover_setClosingField(pop, true);
    Panel base = Popover_panel(pop);
    Frame frame = Popover_hostFrameField(pop);
    bool wasMounted = base.pointer && (Panel_parent)(base).pointer != nullptr;
    bool frameLive = wasMounted && frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr;

    if (frameLive) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    if (base.pointer)
        (Panel_setVisible)(base, false);

    Panel prevFocus = Popover_prevFocusField(pop);
    Popover_setPrevFocusField(pop, Panel_zero());
    Popover_setHostFrameField(pop, Frame_zero());
    Popover_setOpenField(pop, false);

    if (frameLive && prevFocus.pointer && prevFocus.pointer != base.pointer &&
        !Memory_isFreed(prevFocus.pointer) && Memory_arenaFor(prevFocus.pointer) != nullptr) {
        Frame_setFocus(frame, prevFocus);
    }

    if (frameLive)
        Frame_invalidate(frame);

    Popover_setClosingField(pop, false);

    PopoverCloseFn cb = Popover_onCloseFnField(pop);
    if (cb)
        cb(pop, Popover_onCloseUdField(pop));
}
