#define DARLING_PANEL_IMPL
#include "vex.h"
#include "overlay/popover_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define POPOVER_VIEW_MARGIN 4.0f
#define POPOVER_BG_RGBA     0x1A202CFFu
#define POPOVER_BORDER_RGBA 0x3B4252FFu
#define POPOVER_SHADOW_RGBA 0x00000088u

_Static_assert(offsetof(Popover, base) == 0, "Popover must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Popover
 * ============================================================================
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
 * private  Panel *content         mounted content child Panel
 * private  Frame *hostFrame       borrows Frame, 1:1 while open
 * private  Panel *previousFocus   borrows prior focus target for restore
 * private  f32 width              configured width
 * private  f32 height             configured height
 * private  f32 gap                anchor spacing
 * private  bool open              true while mounted in OverlayRoot
 * private  bool closing           re-entrancy guard during close
 * private  PopoverCloseFn onCloseCb close notification callback
 * private  any onCloseUd          callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Popover_0()            default-sized Popover
 * public   Popover_2(w, h)        explicit-sized Popover
 *
 * --FUNCTIONS----------------------------
 * public   Popover_destroy        closes and destroys Popover Panel tree
 * public   Popover_openFor        mounts anchored near target Panel
 * public   Popover_openAt         mounts at clamped Frame coordinates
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
 * public   Popover_setContentRaw  replaces mounted content Panel
 * public   Popover_setGap         updates anchor gap distance
 * public   Popover_onClose        registers close callback
 * ============================================================================
 */

;;GETTER
Panel *Popover_panel(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (Panel*) &(*pop).base;
}

;;GETTER
Panel *Popover_content(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (*pop).content;
}

;;SETTER
static fn Popover_setContentField(Popover *pop, Panel *content)
{
    if (pop)
        (*pop).content = content;
}

;;GETTER
static Frame *Popover_hostFrameField(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (*pop).hostFrame;
}

;;SETTER
static fn Popover_setHostFrameField(Popover *pop, Frame *frame)
{
    if (pop)
        (*pop).hostFrame = frame;
}

;;GETTER
static Panel *Popover_prevFocusField(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (*pop).previousFocus;
}

;;SETTER
static fn Popover_setPrevFocusField(Popover *pop, Panel *prev)
{
    if (pop)
        (*pop).previousFocus = prev;
}

;;GETTER
static f32 Popover_widthField(const Popover *pop)
{
    if (!pop)
        return POPOVER_DEFAULT_WIDTH;

    return (*pop).width;
}

;;GETTER
static f32 Popover_heightField(const Popover *pop)
{
    if (!pop)
        return POPOVER_DEFAULT_HEIGHT;

    return (*pop).height;
}

;;SETTER
static fn Popover_setSizeFields(Popover *pop, f32 width, f32 height)
{
    if (!pop)
        return;

    (*pop).width = width;
    (*pop).height = height;
}

;;GETTER
static f32 Popover_gapField(const Popover *pop)
{
    if (!pop)
        return POPOVER_DEFAULT_GAP;

    return (*pop).gap;
}

;;SETTER
static fn Popover_setGapField(Popover *pop, f32 gap)
{
    if (pop)
        (*pop).gap = gap;
}

;;GETTER
bool Popover_isOpen(const Popover *pop)
{
    if (!pop)
        return false;

    return (*pop).open;
}

;;SETTER
static fn Popover_setOpenField(Popover *pop, bool open)
{
    if (pop)
        (*pop).open = open;
}

;;GETTER
static bool Popover_isClosingField(const Popover *pop)
{
    if (!pop)
        return false;

    return (*pop).closing;
}

;;SETTER
static fn Popover_setClosingField(Popover *pop, bool closing)
{
    if (pop)
        (*pop).closing = closing;
}

;;GETTER
static PopoverCloseFn Popover_onCloseFnField(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (*pop).onCloseCb;
}

;;GETTER
static any Popover_onCloseUdField(const Popover *pop)
{
    if (!pop)
        return nullptr;

    return (*pop).onCloseUd;
}

;;SETTER
fn Popover_onClose(Popover *pop, PopoverCloseFn cb, any userdata)
{
    if (!pop)
        return;

    (*pop).onCloseCb = cb;
    (*pop).onCloseUd = userdata;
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
 * @param anchor anchor Panel
 * @return resolved or logical rectangle
 */
static Rect popoverAnchorRect(const Panel *anchor)
{
    if (!anchor)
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

static fn popoverOverlayOnDismiss(OverlayRoot *root, Panel *content, any userdata)
{
    (discard) root;
    (discard) content;
    Popover *pop = (Popover*) userdata;
    if (!pop)
        return;

    Popover_close(pop);
}

static fn popoverCleanupHook(Panel *panel, any userdata)
{
    (discard) panel;
    Popover *pop = (Popover*) userdata;
    if (pop)
        Popover_close(pop);
}

;;CONSTRUCTOR
Popover *Popover_2(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : POPOVER_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : POPOVER_DEFAULT_HEIGHT;

    Popover *pop = (Popover*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Popover));
    if (!pop)
        return nullptr;

    memset(pop, 0, sizeof(Popover));
    Popover_setSizeFields(pop, w, h);
    Popover_setGapField(pop, POPOVER_DEFAULT_GAP);

    Panel *base = Popover_panel(pop);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = pop;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) base, w, h, handler)) {
        MemoryArena_free(Darling_arena(), pop);
        return nullptr;
    }

    (Panel_setBackground)(base, POPOVER_BG_RGBA);
    (Panel_setBorder)(base, POPOVER_BORDER_RGBA, 1.0f);
    (Panel_setRadius)(base, 10.0f);
    (Panel_setShadow)(base, 0.0f, 8.0f, 20.0f, POPOVER_SHADOW_RGBA);
    (Panel_setClipsChildren)(base, true);
    (Panel_setVisible)(base, false);
    Panel_setOnCleanup(base, popoverCleanupHook, pop);
    return pop;
}

;;CONSTRUCTOR
Popover *Popover_0()
{
    return Popover_2(POPOVER_DEFAULT_WIDTH, POPOVER_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Popover_destroy(Popover *pop)
{
    if (!pop)
        return;

    Popover_close(pop);
    Panel *base = Popover_panel(pop);
    if (base && !(Panel_parent)(base) && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(base);
}

fn Popover_setContentRaw(Popover *pop, Panel *content)
{
    if (!pop)
        return;

    Panel *base = Popover_panel(pop);
    Panel *prev = Popover_content(pop);
    if (prev == content)
        return;

    if (prev)
        (discard) (Panel_remove)(base, prev);

    Popover_setContentField(pop, content);
    if (content)
        (discard) (Panel_add)(base, content);
}

fn Popover_setGap(Popover *pop, f32 gap)
{
    if (!pop)
        return;

    f32 g = (isfinite(gap) && gap >= 0.0f) ? gap : POPOVER_DEFAULT_GAP;
    Popover_setGapField(pop, g);
}

fn Popover_openAt(Popover *pop, Frame *frame, f32 x, f32 y)
{
    if (!pop || !frame)
        return;

    OverlayRoot *ov = Frame_overlay(frame);
    if (!ov)
        return;

    Frame *prevFrame = Popover_hostFrameField(pop);
    if (Popover_isOpen(pop) && prevFrame && prevFrame != frame)
        Popover_close(pop);

    Panel *base = Popover_panel(pop);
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

    if (!OverlayRoot_pushRaw(ov, base, false, true, 0u, popoverOverlayOnDismiss, pop)) {
        Popover_setOpenField(pop, false);
        Popover_setHostFrameField(pop, nullptr);
        (Panel_setVisible)(base, false);
        return;
    }

    Frame_invalidate(frame);
}

fn Popover_openFor(Popover *pop, Frame *frame, Panel *anchor)
{
    if (!pop || !frame || !anchor)
        return;

    Panel *base = Popover_panel(pop);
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
    OverlayRoot *ov = Frame_overlay(frame);
    if (ov && Popover_isOpen(pop))
        OverlayRoot_setEntryOwner(ov, base, anchor);
}

fn Popover_close(Popover *pop)
{
    if (!pop || !Popover_isOpen(pop) || Popover_isClosingField(pop))
        return;

    Popover_setClosingField(pop, true);
    Panel *base = Popover_panel(pop);
    Frame *frame = Popover_hostFrameField(pop);
    bool wasMounted = base && (Panel_parent)(base) != nullptr;
    bool frameLive = wasMounted && frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr;

    if (frameLive) {
        OverlayRoot *ov = Frame_overlay(frame);
        if (ov)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    if (base)
        (Panel_setVisible)(base, false);

    Panel *prevFocus = Popover_prevFocusField(pop);
    Popover_setPrevFocusField(pop, nullptr);
    Popover_setHostFrameField(pop, nullptr);
    Popover_setOpenField(pop, false);

    if (frameLive && prevFocus && prevFocus != base &&
        !Memory_isFreed(prevFocus) && Memory_arenaFor(prevFocus) != nullptr) {
        Frame_setFocus(frame, prevFocus);
    }

    if (frameLive)
        Frame_invalidate(frame);

    Popover_setClosingField(pop, false);

    PopoverCloseFn cb = Popover_onCloseFnField(pop);
    if (cb)
        cb(pop, Popover_onCloseUdField(pop));
}
