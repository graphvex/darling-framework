/** darling/kit/chip.c -- selectable/removable filter Chip inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/chip_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <string.h>

#define CHIP_PAD_X      11.0f
#define CHIP_PAD_Y      5.0f
#define CHIP_CLOSE_SIZE 16.0f
#define CHIP_CLOSE_GAP  6.0f
#define CHIP_FONT_SIZE  13.0f
#define CHIP_HEIGHT     28.0f

_Static_assert(offsetof(ChipData, base) == 0, "Chip must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Chip (graphvex/darling/kit/chip.c)
 * ============================================================================
 * Interactive filter tag widget inheriting Panel at offset 0. Supports
 * selectable toggle state, hover/selected styling via active Theme tokens,
 * click callback notification, and an optional clickable 'x' dismiss button
 * that invokes onRemove independently of body clicks.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Chip (kit/chip.c)
 * ============================================================================
 * Selectable and optionally removable filter Chip over Panel and Labels.
 *
 * --CONSTANTS----------------------------
 * private  CHIP_PAD_X          horizontal padding (11.0)
 * private  CHIP_PAD_Y          vertical padding (5.0)
 * private  CHIP_CLOSE_SIZE     dismiss button square size (16.0)
 * private  CHIP_CLOSE_GAP      gap between caption and close button (6.0)
 * private  CHIP_FONT_SIZE      default caption font size (13.0)
 * private  CHIP_HEIGHT         chip pill height (28.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label label        owned caption Label private  Panel closeBtn     owned dismiss child Panel private  Label closeLabel   owned 'x' Label inside closeBtn
 * private  utf8 text[]         owned NUL-terminated caption buffer
 * private  bool removable      dismiss button visibility toggle
 * private  bool selected       selection state toggle
 * private  ChipClickFn onClickCb   body click callback
 * private  any onClickUd           body click userdata
 * private  ChipRemoveFn onRemoveCb dismiss click callback
 * private  any onRemoveUd          dismiss click userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Chip(...)           1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Chip_destroy        destroys detached Chip private  chipCopyText        copies bounded caption text
 * private  chipSyncVisual      applies selected/normal colors and hover style
 * private  chipSyncLayout      updates size and positions caption + closeBtn
 * private  chipOnBodyRelease   body click toggle + callback
 * private  chipOnCloseRelease  close button callback
 * private  chipLayoutHook      Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Chip_panel          returns base Panel pointer
 * public   Chip_text           returns owned caption string
 * public   Chip_isSelected     returns selection state
 * public   Chip_isRemovable    returns dismissible state
 *
 * --SETTERS------------------------------
 * public   Chip_setText        updates caption text and resizes
 * public   Chip_setSelected    updates selection state and visuals
 * public   Chip_setRemovable   toggles dismiss button visibility and resizes
 * public   Chip_onClick        binds body click callback
 * public   Chip_onRemove       binds dismiss click callback
 * ============================================================================
 */

;;GETTER
static Panel Chip_baseMut(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Chip_baseConst(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = c.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label Chip_labelField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Chip_setLabelField(Chip c, Label l)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).label = l;
}

;;GETTER
static Panel Chip_closeBtnField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).closeBtn;
}

;;SETTER
static fn Chip_setCloseBtnField(Chip c, Panel btn)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).closeBtn = btn;
}

;;GETTER
static Label Chip_closeLabelField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).closeLabel;
}

;;SETTER
static fn Chip_setCloseLabelField(Chip c, Label l)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).closeLabel = l;
}

;;GETTER
static string Chip_textField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).text;
}

;;GETTER
static utf8 *Chip_textBuf(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).text;
}

;;GETTER
static bool Chip_removableField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).removable;
}

;;SETTER
static fn Chip_setRemovableField(Chip c, bool v)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).removable = v;
}

;;GETTER
static bool Chip_selectedField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).selected;
}

;;SETTER
static fn Chip_setSelectedField(Chip c, bool v)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).selected = v;
}

;;GETTER
static ChipClickFn Chip_onClickFnField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onClickCb;
}

;;GETTER
static any Chip_onClickUdField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onClickUd;
}

;;SETTER
static fn Chip_setOnClickFields(Chip c, ChipClickFn cb, any ud)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).onClickCb = cb;
    (*d).onClickUd = ud;
}

;;GETTER
static ChipRemoveFn Chip_onRemoveFnField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onRemoveCb;
}

;;GETTER
static any Chip_onRemoveUdField(Chip c)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onRemoveUd;
}

;;SETTER
static fn Chip_setOnRemoveFields(Chip c, ChipRemoveFn cb, any ud)
{
    ChipData *d = c.pointer;
    if (!d || d == FREED)
        return;

    (*d).onRemoveCb = cb;
    (*d).onRemoveUd = ud;
}

static fn chipCopyText(Chip c, string text)
{
    utf8 *dst = Chip_textBuf(c);
    if (!dst)
        return;

    if (!text) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(text);
    if (n >= CHIP_TEXT_CAP)
        n = CHIP_TEXT_CAP - 1u;

    if (n > 0u)
        memcpy(dst, text, n);

    dst[n] = '\0';
}

static fn chipSyncVisual(Chip c)
{
    Panel p = Chip_baseMut(c);
    Label l = Chip_labelField(c);
    Panel closeBtn = Chip_closeBtnField(c);
    Label closeLbl = Chip_closeLabelField(c);
    if (!p.pointer || !l.pointer)
        return;

    bool sel = Chip_selectedField(c);
    u32 bg = sel ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_SURFACE_ALT);
    u32 fg = sel ? Theme_color(THEME_COLOR_ACCENT_FG) : Theme_color(THEME_COLOR_TEXT);
    u32 border = sel ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER);

    (Panel_setBackground)(p, bg);
    (Panel_setBorder)(p, border, 1.0f);
    (Panel_setHoverStyle)(p, Theme_color(THEME_COLOR_ACCENT), 1.5f, 0.0f);
    Label_setColor(l, fg);

    if (closeBtn.pointer) {
        u32 closeBg = sel ? ColorRGBA_pack(0u, 0u, 0u, 55u) : ColorRGBA_pack(255u, 255u, 255u, 22u);
        (Panel_setBackground)(closeBtn, closeBg);
        (Panel_setVisible)(closeBtn, Chip_removableField(c));
    }
    if (closeLbl.pointer)
        Label_setColor(closeLbl, fg);
}

static fn chipArrangeChildren(Chip c, f32 w, f32 h)
{
    Label l = Chip_labelField(c);
    Panel closeBtn = Chip_closeBtnField(c);
    Label closeLbl = Chip_closeLabelField(c);
    if (!l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 cy = h > lh ? (h - lh) * 0.5f : CHIP_PAD_Y;

    if (Chip_removableField(c) && closeBtn.pointer) {
        Label_setOffset(l, CHIP_PAD_X, cy);
        f32 bx = w - CHIP_PAD_X * 0.7f - CHIP_CLOSE_SIZE;
        f32 by = (h - CHIP_CLOSE_SIZE) * 0.5f;
        (Panel_setLocation)(closeBtn, bx, by);
        if (closeLbl.pointer) {
            f32 xw = 0.0f;
            f32 xh = 0.0f;
            Label_measure(closeLbl, &xw, &xh);
            Label_setOffset(closeLbl,
                            (CHIP_CLOSE_SIZE - xw) * 0.5f,
                            (CHIP_CLOSE_SIZE - xh) * 0.5f - 0.5f);
        }
    } else {
        f32 cx = w > lw ? (w - lw) * 0.5f : CHIP_PAD_X;
        Label_setOffset(l, cx, cy);
    }
}

static fn chipSyncLayout(Chip c)
{
    Panel p = Chip_baseMut(c);
    Label l = Chip_labelField(c);
    if (!p.pointer || !l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);

    f32 w = lw + CHIP_PAD_X * 2.0f;
    if (Chip_removableField(c))
        w += CHIP_CLOSE_GAP + CHIP_CLOSE_SIZE;

    f32 h = lh + CHIP_PAD_Y * 2.0f;
    if (h < CHIP_HEIGHT)
        h = CHIP_HEIGHT;

    if (w < h)
        w = h;

    (Panel_setSize)(p, w, h);
    (Panel_setRadius)(p, h * 0.5f);
    chipArrangeChildren(c, w, h);
}

static fn chipOnBodyRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    Chip c = Chip_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = (ChipData*) ud;
    if (!c.pointer || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    Chip_setSelected(c, !Chip_selectedField(c));
    ChipClickFn cb = Chip_onClickFnField(c);
    if (cb)
        cb(c, Chip_onClickUdField(c));
}

static fn chipOnCloseRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    Chip c = Chip_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = (ChipData*) ud;
    if (!c.pointer || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    ChipRemoveFn cb = Chip_onRemoveFnField(c);
    if (cb)
        cb(c, Chip_onRemoveUdField(c));
}

static fn chipOnCloseHover(Panel panel, bool hovered, any ud)
{
    Chip c = Chip_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = (ChipData*) ud;
    if (!c.pointer || !panel.pointer)
        return;

    bool sel = Chip_selectedField(c);
    if (hovered) {
        (Panel_setBackground)(panel, Theme_color(THEME_COLOR_DANGER));
        Label xl = Chip_closeLabelField(c);
        if (xl.pointer)
            Label_setColor(xl, ColorRGBA_pack(255u, 255u, 255u, 255u));
    } else {
        u32 closeBg = sel ? ColorRGBA_pack(0u, 0u, 0u, 55u) : ColorRGBA_pack(255u, 255u, 255u, 22u);
        (Panel_setBackground)(panel, closeBg);
        Label xl = Chip_closeLabelField(c);
        if (xl.pointer)
            Label_setColor(xl, sel ? Theme_color(THEME_COLOR_ACCENT_FG) : Theme_color(THEME_COLOR_TEXT));
    }
}

static fn chipLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Chip c = Chip_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = (ChipData*) ud;
    if (!c.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    (Panel_setRadius)(panel, resolvedRect.height * 0.5f);
    chipArrangeChildren(c, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
Chip Chip_2(string text, bool removable)
{
    ChipData *d = (ChipData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ChipData));
    if (!d)
        return Chip_zero();

    memset(d, 0, sizeof(ChipData));
    Chip c = Chip_zero();
    c.id = TYPE_BYTE_ARRAY;
    c.pointer = d;
    Panel p = Chip_baseMut(c);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), 64.0f, CHIP_HEIGHT, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), c.pointer);
        return Chip_zero();
    }

    chipCopyText(c, text);
    Chip_setRemovableField(c, removable);

    Label l = Label(Chip_textField(c), Theme_color(THEME_COLOR_TEXT));
    Panel closeBtn = Panel(CHIP_CLOSE_SIZE, CHIP_CLOSE_SIZE);
    Label closeLbl = Label("x", Theme_color(THEME_COLOR_TEXT));

    if (!l.pointer || !closeBtn.pointer || !closeLbl.pointer ||
        !(Panel_addLabel)(p, l) ||
        !(Panel_addLabel)(closeBtn, closeLbl) ||
        !(Panel_add)(p, closeBtn)) {
        Label_destroy(&closeLbl);
        Panel_destroy(&closeBtn);
        Label_destroy(&l);
        Panel_destroy(&p);
        return Chip_zero();
    }

    Label_setFont(l, "Helvetica", CHIP_FONT_SIZE, false);
    Label_setFont(closeLbl, "Helvetica", 11.0f, true);
    (Panel_setRadius)(closeBtn, CHIP_CLOSE_SIZE * 0.5f);
    (Panel_setCursor)(closeBtn, WINDOW_CURSOR_POINTING_HAND);
    (Panel_onHover)(closeBtn, chipOnCloseHover, c.pointer);
    (Panel_onRelease)(closeBtn, chipOnCloseRelease, c.pointer);

    (Panel_setCursor)(p, WINDOW_CURSOR_POINTING_HAND);
    (Panel_onRelease)(p, chipOnBodyRelease, c.pointer);
    (Panel_setOnLayout)(p, chipLayoutHook, c.pointer);

    Chip_setLabelField(c, l);
    Chip_setCloseBtnField(c, closeBtn);
    Chip_setCloseLabelField(c, closeLbl);

    chipSyncVisual(c);
    chipSyncLayout(c);
    return c;
}

;;CONSTRUCTOR
Chip Chip_1(string text)
{
    return Chip_2(text, false);
}

;;DECONSTRUCT
fn Chip_destroy(Chip *chip)
{
    if (!chip)
        return;

    Panel p = Chip_panel(*chip);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Chip_panel(Chip chip)
{
    return (Panel ) Chip_baseConst(chip);
}

fn (Chip_setText)(Chip chip, string text)
{
    if (!chip.pointer)
        return;

    chipCopyText(chip, text);
    Label l = Chip_labelField(chip);
    if (l.pointer)
        Label_setText(l, Chip_textField(chip));

    chipSyncLayout(chip);
}

fn Chip_setTextArgs(Chip chip, const PrintArg *args, bytes count)
{
    if (!chip.pointer)
        return;

    Label l = Chip_labelField(chip);
    if (l.pointer) {
        Label_setTextArgs(l, args, count);
        chipCopyText(chip, Label_text(l));
    }
    chipSyncLayout(chip);
}

string Chip_text(Chip chip)
{
    if (!chip.pointer)
        return "";

    Label l = Chip_labelField(chip);
    if (l.pointer && Label_hasReactive(l))
        return Label_text(l);

    return Chip_textField(chip);
}

fn Chip_setSelected(Chip chip, bool selected)
{
    if (!chip.pointer)
        return;

    Chip_setSelectedField(chip, selected);
    chipSyncVisual(chip);
}

bool Chip_isSelected(Chip chip)
{
    return Chip_selectedField(chip);
}

fn Chip_setRemovable(Chip chip, bool removable)
{
    if (!chip.pointer)
        return;

    Chip_setRemovableField(chip, removable);
    chipSyncVisual(chip);
    chipSyncLayout(chip);
}

bool Chip_isRemovable(Chip chip)
{
    return Chip_removableField(chip);
}

fn Chip_onClick(Chip chip, ChipClickFn cb, any userdata)
{
    Chip_setOnClickFields(chip, cb, userdata);
}

fn Chip_onRemove(Chip chip, ChipRemoveFn cb, any userdata)
{
    Chip_setOnRemoveFields(chip, cb, userdata);
}
