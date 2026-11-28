#define DARLING_PANEL_IMPL
#include "vex.h"
#include "overlay/sheet_internal.h"
#include "overlay/overlay_root.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SHEET_HEADER_HEIGHT  46.0f
#define SHEET_MIN_EXTENT     120.0f
#define SHEET_ANIM_DURATION  0.22f
#define SHEET_BG_RGBA        0x161B26FFu
#define SHEET_HEADER_RGBA    0x1E2534FFu
#define SHEET_BORDER_RGBA    0x334155FFu
#define SHEET_SCRIM_RGBA     0x00000088u
#define SHEET_SHADOW_RGBA    0x00000099u

_Static_assert(offsetof(Sheet, base) == 0, "Sheet must embed Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Sheet
 * ============================================================================
 * Anchored slide-in modal drawer widget embedding Panel at offset 0. Mounts
 * onto Frame_overlay(frame) with a dimmed modal scrim, outside-click and Esc
 * dismissal, smooth cubic ease-out slide-in animation via Panel_onTick, a
 * title header bar with Close button, and a clipped content body slot.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Sheet (overlay/sheet.c)
 * ============================================================================
 * Edge-anchored modal drawer Panel with animated slide-in transition and
 * light/Esc dismissal.
 *
 * --CONSTANTS----------------------------
 * public   SHEET_DEFAULT_EXTENT   default drawer extent (360.0f)
 * private  SHEET_HEADER_HEIGHT    header bar height (46.0f)
 * private  SHEET_ANIM_DURATION    slide-in duration in seconds (0.22f)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded drawer Panel at offset 0
 * private  Panel *headerBar       owns header Panel, 1:1
 * private  Label *titleLabel      owns header title Label, 1:1
 * private  Button *closeButton    owns close 'X' Button, 1:1
 * private  Panel *bodySlot        owns body host Panel, 1:1
 * private  Panel *content         mounted content child Panel
 * private  Frame *hostFrame       borrows Frame, 1:1 while open
 * private  Panel *previousFocus   borrows prior focused Panel
 * private  SheetSide side         anchored viewport side
 * private  f32 extentPx           configured width or height extent
 * private  f32 progress           normalized slide progress in [0.0, 1.0]
 * private  bool open              true while mounted in OverlayRoot
 * private  bool closing           re-entrancy guard during close
 * private  utf8 title[]           NUL-terminated header title
 * private  SheetCloseFn onCloseCb close callback
 * private  any onCloseUd          close callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Sheet_0()              right-side default Sheet
 * public   Sheet_1(side)          default-extent Sheet on side
 * public   Sheet_2(side, extent)  sized Sheet on side
 * public   Sheet_3(side, ext, t)  titled Sheet on side
 *
 * --FUNCTIONS----------------------------
 * public   Sheet_destroy          closes and destroys Sheet Panel tree
 * public   Sheet_open             mounts drawer in Frame_overlay and animates
 * public   Sheet_close            unmounts drawer and restores focus
 * private  sheetEaseOutCubic      smooth ease-out curve for slide transition
 * private  sheetSyncGeometry      computes animated bounds from Frame_root
 * private  sheetSyncInnerLayout   aligns header, close button, and bodySlot
 * private  sheetOnCloseClick      ButtonClickFn closing Sheet
 * private  sheetOverlayOnDismiss  OverlayDismissFn closing Sheet
 * private  sheetTickHook          PanelTickFn advancing slide-in progress
 * private  sheetLayoutHook        PanelLayoutFn aligning inner children
 * private  sheetCleanupHook       PanelCleanupFn closing open overlay
 *
 * --GETTERS------------------------------
 * public   Sheet_panel            returns base Panel pointer
 * public   Sheet_side             returns anchored SheetSide
 * public   Sheet_extent           returns configured extent
 * public   Sheet_title            returns header title string
 * public   Sheet_content          returns mounted content Panel
 * public   Sheet_isOpen           returns true while open
 * public   Sheet_progress         returns normalized slide progress
 *
 * --SETTERS------------------------------
 * public   Sheet_setSide          updates anchored side
 * public   Sheet_setExtent        updates drawer extent
 * public   Sheet_setTitle         updates header title text
 * public   Sheet_setContentRaw    replaces body content Panel
 * public   Sheet_onClose          registers close callback
 * ============================================================================
 */

;;GETTER
Panel *Sheet_panel(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (Panel*) &(*s).base;
}

;;GETTER
static Panel *Sheet_headerBarField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).headerBar;
}

;;SETTER
static fn Sheet_setHeaderBarField(Sheet *s, Panel *bar)
{
    if (s)
        (*s).headerBar = bar;
}

;;GETTER
static Label *Sheet_titleLabelField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).titleLabel;
}

;;SETTER
static fn Sheet_setTitleLabelField(Sheet *s, Label *lbl)
{
    if (s)
        (*s).titleLabel = lbl;
}

;;GETTER
static Button *Sheet_closeBtnField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).closeButton;
}

;;SETTER
static fn Sheet_setCloseBtnField(Sheet *s, Button *btn)
{
    if (s)
        (*s).closeButton = btn;
}

;;GETTER
static Panel *Sheet_bodySlotField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).bodySlot;
}

;;SETTER
static fn Sheet_setBodySlotField(Sheet *s, Panel *slot)
{
    if (s)
        (*s).bodySlot = slot;
}

;;GETTER
Panel *Sheet_content(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).content;
}

;;SETTER
static fn Sheet_setContentField(Sheet *s, Panel *content)
{
    if (s)
        (*s).content = content;
}

;;GETTER
static Frame *Sheet_hostFrameField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).hostFrame;
}

;;SETTER
static fn Sheet_setHostFrameField(Sheet *s, Frame *frame)
{
    if (s)
        (*s).hostFrame = frame;
}

;;GETTER
static Panel *Sheet_prevFocusField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).previousFocus;
}

;;SETTER
static fn Sheet_setPrevFocusField(Sheet *s, Panel *prev)
{
    if (s)
        (*s).previousFocus = prev;
}

;;GETTER
SheetSide Sheet_side(const Sheet *s)
{
    if (!s)
        return SHEET_RIGHT;

    return (*s).side;
}

;;SETTER
static fn Sheet_setSideField(Sheet *s, SheetSide side)
{
    if (s)
        (*s).side = side;
}

;;GETTER
f32 Sheet_extent(const Sheet *s)
{
    if (!s)
        return SHEET_DEFAULT_EXTENT;

    return (*s).extentPx;
}

;;SETTER
static fn Sheet_setExtentField(Sheet *s, f32 extentPx)
{
    if (s)
        (*s).extentPx = extentPx;
}

;;GETTER
f32 Sheet_progress(const Sheet *s)
{
    if (!s)
        return 0.0f;

    return (*s).progress;
}

;;SETTER
static fn Sheet_setProgressField(Sheet *s, f32 progress)
{
    if (s)
        (*s).progress = progress;
}

;;GETTER
bool Sheet_isOpen(const Sheet *s)
{
    if (!s)
        return false;

    return (*s).open;
}

;;SETTER
static fn Sheet_setOpenField(Sheet *s, bool open)
{
    if (s)
        (*s).open = open;
}

;;GETTER
static bool Sheet_isClosingField(const Sheet *s)
{
    if (!s)
        return false;

    return (*s).closing;
}

;;SETTER
static fn Sheet_setClosingField(Sheet *s, bool closing)
{
    if (s)
        (*s).closing = closing;
}

;;GETTER
string Sheet_title(const Sheet *s)
{
    if (!s)
        return "";

    return (*s).title;
}

;;GETTER
static utf8 *Sheet_titleBufMut(Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).title;
}

static fn sheetCopyText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0;
}

;;GETTER
static SheetCloseFn Sheet_onCloseFnField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).onCloseCb;
}

;;GETTER
static any Sheet_onCloseUdField(const Sheet *s)
{
    if (!s)
        return nullptr;

    return (*s).onCloseUd;
}

;;SETTER
fn Sheet_onClose(Sheet *s, SheetCloseFn cb, any userdata)
{
    if (!s)
        return;

    (*s).onCloseCb = cb;
    (*s).onCloseUd = userdata;
}

static f32 sheetEaseOutCubic(f32 t)
{
    f32 clamped = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    f32 inv = 1.0f - clamped;
    return 1.0f - inv * inv * inv;
}

static fn sheetSyncInnerLayout(Sheet *s, f32 w, f32 h)
{
    if (!s)
        return;

    Panel *hdr = Sheet_headerBarField(s);
    if (hdr) {
        (Panel_setLocation)(hdr, 0.0f, 0.0f);
        (Panel_setSize)(hdr, w, SHEET_HEADER_HEIGHT);
    }

    Button *closeBtn = Sheet_closeBtnField(s);
    if (closeBtn) {
        f32 bx = w > 40.0f ? (w - 38.0f) : 4.0f;
        (Panel_setLocation)(Button_panel(closeBtn), bx, 10.0f);
    }

    Panel *body = Sheet_bodySlotField(s);
    if (body) {
        f32 bodyH = h > SHEET_HEADER_HEIGHT ? (h - SHEET_HEADER_HEIGHT) : 0.0f;
        (Panel_setLocation)(body, 0.0f, SHEET_HEADER_HEIGHT);
        (Panel_setSize)(body, w, bodyH);
    }
}

static fn sheetSyncGeometry(Sheet *s, Frame *frame)
{
    if (!s || !frame)
        return;

    Rect root = Frame_root(frame);
    f32 rw = root.width > 0.0f ? root.width : 800.0f;
    f32 rh = root.height > 0.0f ? root.height : 600.0f;

    f32 ext = Sheet_extent(s);
    if (ext < SHEET_MIN_EXTENT)
        ext = SHEET_MIN_EXTENT;

    SheetSide side = Sheet_side(s);
    f32 ease = sheetEaseOutCubic(Sheet_progress(s));
    f32 w = ext;
    f32 h = rh;
    f32 x = 0.0f;
    f32 y = 0.0f;

    if (side == SHEET_LEFT) {
        if (w > rw)
            w = rw;
        x = -w * (1.0f - ease);
        y = 0.0f;
    } else if (side == SHEET_TOP) {
        w = rw;
        h = ext > rh ? rh : ext;
        x = 0.0f;
        y = -h * (1.0f - ease);
    } else if (side == SHEET_BOTTOM) {
        w = rw;
        h = ext > rh ? rh : ext;
        x = 0.0f;
        y = rh - h * ease;
    } else {
        if (w > rw)
            w = rw;
        x = rw - w * ease;
        y = 0.0f;
    }

    Panel *base = Sheet_panel(s);
    (Panel_setLocation)(base, x, y);
    (Panel_setSize)(base, w, h);
    sheetSyncInnerLayout(s, w, h);
}

static fn sheetOnCloseClick(Button *button, any userdata)
{
    (discard) button;
    Sheet *s = (Sheet*) userdata;
    if (s)
        Sheet_close(s);
}

static fn sheetOverlayOnDismiss(OverlayRoot *root, Panel *content, any userdata)
{
    (discard) root;
    (discard) content;
    Sheet *s = (Sheet*) userdata;
    if (s)
        Sheet_close(s);
}

static bool sheetTickHook(Panel *panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    Sheet *s = (Sheet*) userdata;
    if (!s || !Sheet_isOpen(s))
        return false;

    Frame *frame = Sheet_hostFrameField(s);
    if (!frame || Memory_isFreed(frame) || !Memory_arenaFor(frame))
        return false;

    f32 p = Sheet_progress(s);
    if (p >= 1.0f)
        return false;

    if (isfinite(dtSeconds) && dtSeconds > 0.0f) {
        p += dtSeconds / SHEET_ANIM_DURATION;
        if (p > 1.0f)
            p = 1.0f;
        Sheet_setProgressField(s, p);
        sheetSyncGeometry(s, frame);
    }

    return true;
}

static fn sheetLayoutHook(Panel *panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    Sheet *s = (Sheet*) userdata;
    if (!s || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    sheetSyncInnerLayout(s, resolvedRect.width, resolvedRect.height);
}

static fn sheetCleanupHook(Panel *panel, any userdata)
{
    (discard) panel;
    Sheet *s = (Sheet*) userdata;
    if (s)
        Sheet_close(s);
}

;;CONSTRUCTOR
Sheet *Sheet_3(SheetSide side, f32 extentPx, string title)
{
    f32 ext = (isfinite(extentPx) && extentPx > 0.0f) ? extentPx : SHEET_DEFAULT_EXTENT;
    if (ext < SHEET_MIN_EXTENT)
        ext = SHEET_MIN_EXTENT;

    Sheet *s = (Sheet*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Sheet));
    if (!s)
        return nullptr;

    memset(s, 0, sizeof(Sheet));
    Sheet_setSideField(s, side);
    Sheet_setExtentField(s, ext);
    sheetCopyText(Sheet_titleBufMut(s), SHEET_TITLE_CAP, title ? title : "Sheet");

    Panel *base = Sheet_panel(s);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = s;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) base, ext, 600.0f, handler)) {
        MemoryArena_free(Darling_arena(), s);
        return nullptr;
    }

    Panel *hdr = Panel(ext, SHEET_HEADER_HEIGHT);
    Label *titleLbl = Label(Sheet_title(s), 0xF1F5F9FFu);
    Button *closeBtn = Button("X", 28.0f, 26.0f);
    Panel *body = Panel(ext, 600.0f - SHEET_HEADER_HEIGHT);

    if (!hdr || !titleLbl || !closeBtn || !body) {
        Panel_destroy(body);
        Button_destroy(closeBtn);
        Label_destroy(titleLbl);
        Panel_destroy(hdr);
        Panel_destroy(base);
        return nullptr;
    }

    (Panel_setBackground)(base, SHEET_BG_RGBA);
    (Panel_setBorder)(base, SHEET_BORDER_RGBA, 1.0f);
    (Panel_setShadow)(base, 0.0f, 0.0f, 24.0f, SHEET_SHADOW_RGBA);
    (Panel_setClipsChildren)(base, true);
    (Panel_setVisible)(base, false);

    (Panel_setBackground)(hdr, SHEET_HEADER_RGBA);
    (Panel_setBorderWidths)(hdr, 0.0f, 0.0f, 1.0f, 0.0f);
    (Panel_setBorderColor)(hdr, 0x33u, 0x41u, 0x55u, 0xFFu);

    Label_setFont(titleLbl, "Helvetica Neue", 15.0f, true);
    Label_setOffset(titleLbl, 16.0f, 13.0f);

    Button_setFontSize(closeBtn, 12.0f);
    Button_setColors(closeBtn, 0x334155FFu, 0xDC2626FFu, 0x991B1BFFu);
    Button_setTextColor(closeBtn, 0xF8FAFCFFu);
    (Panel_setRadius)(Button_panel(closeBtn), 6.0f);
    Button_onClick(closeBtn, sheetOnCloseClick, s);

    (Panel_setBackground)(body, 0u);
    (Panel_setClipsChildren)(body, true);

    if (!(Panel_addLabel)(hdr, titleLbl) || !(Panel_add)(hdr, Button_panel(closeBtn)) ||
        !(Panel_add)(base, hdr) || !(Panel_add)(base, body)) {
        Panel_destroy(body);
        Button_destroy(closeBtn);
        Label_destroy(titleLbl);
        Panel_destroy(hdr);
        Panel_destroy(base);
        return nullptr;
    }

    Sheet_setHeaderBarField(s, hdr);
    Sheet_setTitleLabelField(s, titleLbl);
    Sheet_setCloseBtnField(s, closeBtn);
    Sheet_setBodySlotField(s, body);

    Panel_setOnLayout(base, sheetLayoutHook, s);
    Panel_onTick(base, sheetTickHook, s);
    Panel_setOnCleanup(base, sheetCleanupHook, s);
    sheetSyncInnerLayout(s, ext, 600.0f);
    return s;
}

;;CONSTRUCTOR
Sheet *Sheet_2(SheetSide side, f32 extentPx)
{
    return Sheet_3(side, extentPx, "Sheet");
}

;;CONSTRUCTOR
Sheet *Sheet_1(SheetSide side)
{
    return Sheet_3(side, SHEET_DEFAULT_EXTENT, "Sheet");
}

;;CONSTRUCTOR
Sheet *Sheet_0()
{
    return Sheet_3(SHEET_RIGHT, SHEET_DEFAULT_EXTENT, "Sheet");
}

;;DECONSTRUCT
fn Sheet_destroy(Sheet *s)
{
    if (!s)
        return;

    Sheet_close(s);
    Panel *base = Sheet_panel(s);
    if (base && !(Panel_parent)(base) && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(base);
}

fn Sheet_setSide(Sheet *s, SheetSide side)
{
    if (!s)
        return;

    Sheet_setSideField(s, side);
    Frame *frame = Sheet_hostFrameField(s);
    if (Sheet_isOpen(s) && frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
        sheetSyncGeometry(s, frame);
}

fn Sheet_setExtent(Sheet *s, f32 extentPx)
{
    if (!s)
        return;

    f32 ext = (isfinite(extentPx) && extentPx > 0.0f) ? extentPx : SHEET_DEFAULT_EXTENT;
    if (ext < SHEET_MIN_EXTENT)
        ext = SHEET_MIN_EXTENT;

    Sheet_setExtentField(s, ext);
    Frame *frame = Sheet_hostFrameField(s);
    if (Sheet_isOpen(s) && frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr)
        sheetSyncGeometry(s, frame);
}

fn Sheet_setTitle(Sheet *s, string title)
{
    if (!s)
        return;

    sheetCopyText(Sheet_titleBufMut(s), SHEET_TITLE_CAP, title ? title : "");
    Label *lbl = Sheet_titleLabelField(s);
    if (lbl)
        Label_setText(lbl, Sheet_title(s));
}

fn Sheet_setContentRaw(Sheet *s, Panel *content)
{
    if (!s)
        return;

    Panel *body = Sheet_bodySlotField(s);
    Panel *prev = Sheet_content(s);
    if (!body || prev == content)
        return;

    if (prev)
        (discard) (Panel_remove)(body, prev);

    Sheet_setContentField(s, content);
    if (content)
        (discard) (Panel_add)(body, content);
}

bool Sheet_open(Sheet *s, Frame *frame)
{
    if (!s || !frame)
        return false;

    if (Sheet_isOpen(s))
        return true;

    OverlayRoot *ov = Frame_overlay(frame);
    if (!ov)
        return false;

    Panel *base = Sheet_panel(s);
    Sheet_setPrevFocusField(s, Frame_focused(frame));
    Sheet_setHostFrameField(s, frame);
    Sheet_setProgressField(s, 0.0f);
    Sheet_setOpenField(s, true);

    sheetSyncGeometry(s, frame);
    (Panel_setVisible)(base, true);

    if (!OverlayRoot_pushRaw(ov, base, true, true, SHEET_SCRIM_RGBA, sheetOverlayOnDismiss, s)) {
        Sheet_setOpenField(s, false);
        Sheet_setHostFrameField(s, nullptr);
        (Panel_setVisible)(base, false);
        return false;
    }

    Frame_invalidate(frame);
    return true;
}

fn Sheet_close(Sheet *s)
{
    if (!s || !Sheet_isOpen(s) || Sheet_isClosingField(s))
        return;

    Sheet_setClosingField(s, true);
    Panel *base = Sheet_panel(s);
    Frame *frame = Sheet_hostFrameField(s);
    bool wasMounted = base && (Panel_parent)(base) != nullptr;
    bool frameLive = wasMounted && frame && !Memory_isFreed(frame) && Memory_arenaFor(frame) != nullptr;

    if (frameLive) {
        OverlayRoot *ov = Frame_overlay(frame);
        if (ov)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    if (base)
        (Panel_setVisible)(base, false);

    Panel *prevFocus = Sheet_prevFocusField(s);
    Sheet_setPrevFocusField(s, nullptr);
    Sheet_setHostFrameField(s, nullptr);
    Sheet_setOpenField(s, false);
    Sheet_setProgressField(s, 0.0f);

    if (frameLive && prevFocus && prevFocus != base &&
        !Memory_isFreed(prevFocus) && Memory_arenaFor(prevFocus) != nullptr) {
        Frame_setFocus(frame, prevFocus);
    }

    if (frameLive)
        Frame_invalidate(frame);

    Sheet_setClosingField(s, false);

    SheetCloseFn cb = Sheet_onCloseFnField(s);
    if (cb)
        cb(s, Sheet_onCloseUdField(s));
}
