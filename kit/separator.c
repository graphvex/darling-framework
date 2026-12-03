/** darling/kit/separator.c -- hairline Separator divider inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/separator_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SEPARATOR_DEFAULT_LEN   120.0f
#define SEPARATOR_DEFAULT_THICK 1.0f

_Static_assert(offsetof(SeparatorData, base) == 0, "Separator must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Separator (graphvex/darling/kit/separator.c)
 * ============================================================================
 * Horizontal or vertical hairline divider inheriting Panel at offset 0.
 * Defaults to Theme_color(THEME_COLOR_BORDER) and supports explicit color
 * and thickness overrides while keeping hit-testing disabled by default.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Separator (kit/separator.c)
 * ============================================================================
 * Hairline horizontal/vertical divider Panel tracking Theme_color.
 *
 * --CONSTANTS----------------------------
 * private  SEPARATOR_DEFAULT_LEN   default divider length (120.0)
 * private  SEPARATOR_DEFAULT_THICK default hairline thickness (1.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  bool vertical       orientation toggle
 * private  f32 length          major-axis length in Frame units
 * private  f32 thickness       minor-axis thickness in Frame units
 * private  u32 colorRGBA       explicit color override or 0 for Theme * --CONSTRUCTORS-------------------------
 * public   Separator(...)      0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Separator_destroy   destroys detached Separator private  separatorSync       applies dimensions and Theme/override color
 * private  separatorLayoutHook Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Separator_panel     returns base Panel pointer
 * public   Separator_isVertical returns true when vertical
 *
 * --SETTERS------------------------------
 * public   Separator_setVertical  toggles orientation
 * public   Separator_setLength    updates length
 * public   Separator_setThickness updates thickness
 * public   Separator_setColor     sets color override (0 restores Theme)
 * ============================================================================
 */

;;GETTER
static Panel Separator_baseMut(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = s.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Separator_baseConst(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = s.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static bool Separator_verticalField(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).vertical;
}

;;SETTER
static fn Separator_setVerticalField(Separator s, bool v)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).vertical = v;
}

;;GETTER
static f32 Separator_lengthField(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return SEPARATOR_DEFAULT_LEN;

    return (*d).length;
}

;;SETTER
static fn Separator_setLengthField(Separator s, f32 len)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).length = len;
}

;;GETTER
static f32 Separator_thicknessField(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return SEPARATOR_DEFAULT_THICK;

    return (*d).thickness;
}

;;SETTER
static fn Separator_setThicknessField(Separator s, f32 th)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).thickness = th;
}

;;GETTER
static u32 Separator_colorField(Separator s)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).colorRGBA;
}

;;SETTER
static fn Separator_setColorField(Separator s, u32 rgba)
{
    SeparatorData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).colorRGBA = rgba;
}

static fn separatorSync(Separator s)
{
    Panel p = Separator_baseMut(s);
    if (!p.pointer)
        return;

    f32 len = Separator_lengthField(s);
    f32 thick = Separator_thicknessField(s);
    if (Separator_verticalField(s))
        (Panel_setSize)(p, thick, len);
    else
        (Panel_setSize)(p, len, thick);

    u32 overrideColor = Separator_colorField(s);
    u32 color = overrideColor != 0u ? overrideColor : Theme_color(THEME_COLOR_BORDER);
    (Panel_setBackground)(p, color);
    (Panel_setRadius)(p, 0.0f);
}

static fn separatorLayoutHook(Panel panel, [[maybe_unused]] Rect resolvedRect, any ud)
{
    Separator s = Separator_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SeparatorData*) ud;
    if (!s.pointer || !panel.pointer)
        return;

    u32 overrideColor = Separator_colorField(s);
    u32 color = overrideColor != 0u ? overrideColor : Theme_color(THEME_COLOR_BORDER);
    (Panel_setBackground)(panel, color);
}

;;CONSTRUCTOR
Separator Separator_2(bool vertical, f32 length)
{
    SeparatorData *d = (SeparatorData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SeparatorData));
    if (!d)
        return Separator_zero();

    memset(d, 0, sizeof(SeparatorData));
    Separator s = Separator_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = d;
    f32 len = (isfinite(length) && length > 0.0f) ? length : SEPARATOR_DEFAULT_LEN;
    f32 w = vertical ? SEPARATOR_DEFAULT_THICK : len;
    f32 h = vertical ? len : SEPARATOR_DEFAULT_THICK;

    Panel p = Separator_baseMut(s);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), s.pointer);
        return Separator_zero();
    }

    Separator_setVerticalField(s, vertical);
    Separator_setLengthField(s, len);
    Separator_setThicknessField(s, SEPARATOR_DEFAULT_THICK);
    Separator_setColorField(s, 0u);
    (Panel_setPointerEvents)(p, PANEL_POINTER_NONE);
    (Panel_setOnLayout)(p, separatorLayoutHook, s.pointer);

    separatorSync(s);
    return s;
}

;;CONSTRUCTOR
Separator Separator_0()
{
    return Separator_2(false, SEPARATOR_DEFAULT_LEN);
}

;;DECONSTRUCT
fn Separator_destroy(Separator *sep)
{
    if (!sep)
        return;

    Panel p = Separator_panel(*sep);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Separator_panel(Separator sep)
{
    return (Panel ) Separator_baseConst(sep);
}

fn Separator_setVertical(Separator sep, bool vertical)
{
    if (!sep.pointer)
        return;

    Separator_setVerticalField(sep, vertical);
    separatorSync(sep);
}

bool Separator_isVertical(Separator sep)
{
    return Separator_verticalField(sep);
}

fn Separator_setLength(Separator sep, f32 length)
{
    if (!sep.pointer || !isfinite(length) || length <= 0.0f)
        return;

    Separator_setLengthField(sep, length);
    separatorSync(sep);
}

fn Separator_setThickness(Separator sep, f32 thickness)
{
    if (!sep.pointer || !isfinite(thickness) || thickness <= 0.0f)
        return;

    Separator_setThicknessField(sep, thickness);
    separatorSync(sep);
}

fn Separator_setColor(Separator sep, u32 rgba)
{
    if (!sep.pointer)
        return;

    Separator_setColorField(sep, rgba);
    separatorSync(sep);
}
