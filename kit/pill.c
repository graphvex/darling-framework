/** darling/kit/pill.c -- rounded capsule Pill inheriting Panel at offset 0. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/pill_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <string.h>

#define PILL_PAD_X      11.0f
#define PILL_PAD_Y      4.0f
#define PILL_FONT_SIZE  12.0f
#define PILL_MIN_HEIGHT 22.0f

_Static_assert(offsetof(PillData, base) == 0, "Pill must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Pill (graphvex/darling/kit/pill.c)
 * ============================================================================
 * Rounded capsule status/tag widget inheriting Panel at offset 0. Renders a
 * full-radius capsule with configurable fill and text RGBA8 colors, resizing
 * automatically to its caption and re-centering on layout updates.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Pill (kit/pill.c)
 * ============================================================================
 * Full-capsule tag Pill backed by Panel and an owned caption Label.
 *
 * --CONSTANTS----------------------------
 * private  PILL_PAD_X          horizontal padding (11.0)
 * private  PILL_PAD_Y          vertical padding (4.0)
 * private  PILL_FONT_SIZE      default font size (12.0)
 * private  PILL_MIN_HEIGHT     minimum capsule height (22.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label label        owned caption Label private  utf8 text[]         owned NUL-terminated caption buffer
 * private  u32 fillRGBA        capsule fill color
 * private  u32 textRGBA        caption color
 *
 * --CONSTRUCTORS-------------------------
 * public   Pill(...)           0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Pill_destroy        destroys detached Pill private  pillCopyText        copies bounded caption text
 * private  pillSyncLayout      updates size, capsule radius, and label offset
 * private  pillLayoutHook      Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Pill_panel          returns base Panel pointer
 * public   Pill_text           returns owned caption string
 *
 * --SETTERS------------------------------
 * public   Pill_setText        updates caption text and resizes
 * public   Pill_setColors      updates fill and caption RGBA8 colors
 * ============================================================================
 */

;;GETTER
static Panel Pill_baseMut(Pill p)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = p.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Pill_baseConst(Pill p)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = p.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label Pill_labelField(Pill p)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Pill_setLabelField(Pill p, Label l)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).label = l;
}

;;GETTER
static string Pill_textField(Pill p)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).text;
}

;;GETTER
static utf8 *Pill_textBuf(Pill p)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).text;
}

;;SETTER
static fn Pill_setColorFields(Pill p, u32 fillRGBA, u32 textRGBA)
{
    PillData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).fillRGBA = fillRGBA;
    (*d).textRGBA = textRGBA;
}

static fn pillCopyText(Pill p, string text)
{
    utf8 *dst = Pill_textBuf(p);
    if (!dst)
        return;

    if (!text) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(text);
    if (n >= PILL_TEXT_CAP)
        n = PILL_TEXT_CAP - 1u;

    if (n > 0u)
        memcpy(dst, text, n);

    dst[n] = '\0';
}

static fn pillCenterLabel(Pill p, f32 w, f32 h)
{
    Label l = Pill_labelField(p);
    if (!l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 ox = w > lw ? (w - lw) * 0.5f : PILL_PAD_X;
    f32 oy = h > lh ? (h - lh) * 0.5f : PILL_PAD_Y;
    Label_setOffset(l, ox, oy);
}

static fn pillSyncLayout(Pill p)
{
    Panel base = Pill_baseMut(p);
    Label l = Pill_labelField(p);
    if (!base.pointer || !l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 w = lw + PILL_PAD_X * 2.0f;
    f32 h = lh + PILL_PAD_Y * 2.0f;
    if (w < 26.0f)
        w = 26.0f;

    if (h < PILL_MIN_HEIGHT)
        h = PILL_MIN_HEIGHT;

    (Panel_setSize)(base, w, h);
    (Panel_setRadius)(base, h * 0.5f);
    pillCenterLabel(p, w, h);
}

static fn pillLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Pill p = Pill_zero();
    p.id = TYPE_BYTE_ARRAY;
    p.pointer = (PillData*) ud;
    if (!p.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    (Panel_setRadius)(panel, resolvedRect.height * 0.5f);
    pillCenterLabel(p, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
Pill Pill_3(string text, u32 fillRGBA, u32 textRGBA)
{
    PillData *d = (PillData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(PillData));
    if (!d)
        return Pill_zero();

    memset(d, 0, sizeof(PillData));
    Pill pill = Pill_zero();
    pill.id = TYPE_BYTE_ARRAY;
    pill.pointer = d;
    Panel base = Pill_baseMut(pill);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), 48.0f, PILL_MIN_HEIGHT, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), pill.pointer);
        return Pill_zero();
    }

    pillCopyText(pill, text);
    Pill_setColorFields(pill, fillRGBA, textRGBA);

    Label l = Label(Pill_textField(pill), textRGBA);
    if (!l.pointer || !(Panel_addLabel)(base, l)) {
        Label_destroy(&l);
        Panel_destroy(&base);
        return Pill_zero();
    }

    Label_setFont(l, "Helvetica", PILL_FONT_SIZE, true);
    Pill_setLabelField(pill, l);
    (Panel_setBackground)(base, fillRGBA);
    (Panel_setOnLayout)(base, pillLayoutHook, pill.pointer);

    pillSyncLayout(pill);
    return pill;
}

;;CONSTRUCTOR
Pill Pill_1(string text)
{
    return Pill_3(text, Theme_color(THEME_COLOR_SURFACE_ALT), Theme_color(THEME_COLOR_TEXT));
}

;;CONSTRUCTOR
Pill Pill_0()
{
    return Pill_1("");
}

;;DECONSTRUCT
fn Pill_destroy(Pill *pill)
{
    if (!pill)
        return;

    Panel p = Pill_panel(*pill);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Pill_panel(Pill pill)
{
    return (Panel ) Pill_baseConst(pill);
}

fn (Pill_setText)(Pill pill, string text)
{
    if (!pill.pointer)
        return;

    pillCopyText(pill, text);
    Label l = Pill_labelField(pill);
    if (l.pointer)
        Label_setText(l, Pill_textField(pill));

    pillSyncLayout(pill);
}

fn Pill_setTextArgs(Pill pill, const PrintArg *args, bytes count)
{
    if (!pill.pointer)
        return;

    Label l = Pill_labelField(pill);
    if (l.pointer) {
        Label_setTextArgs(l, args, count);
        pillCopyText(pill, Label_text(l));
    }
    pillSyncLayout(pill);
}

string Pill_text(Pill pill)
{
    if (!pill.pointer)
        return "";

    Label l = Pill_labelField(pill);
    if (l.pointer && Label_hasReactive(l))
        return Label_text(l);

    return Pill_textField(pill);
}

fn Pill_setColors(Pill pill, u32 fillRGBA, u32 textRGBA)
{
    if (!pill.pointer)
        return;

    Pill_setColorFields(pill, fillRGBA, textRGBA);
    Panel base = Pill_baseMut(pill);
    if (base.pointer)
        (Panel_setBackground)(base, fillRGBA);

    Label l = Pill_labelField(pill);
    if (l.pointer)
        Label_setColor(l, textRGBA);
}
