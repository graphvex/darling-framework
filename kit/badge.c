/** darling/kit/badge.c -- semantic status Badge inheriting Panel at offset 0. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/badge_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define BADGE_PAD_X      9.0f
#define BADGE_PAD_Y      4.0f
#define BADGE_FONT_SIZE  12.0f
#define BADGE_MIN_HEIGHT 22.0f

_Static_assert(offsetof(BadgeData, base) == 0, "Badge must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Badge (graphvex/darling/kit/badge.c)
 * ============================================================================
 * Compact semantic status badge inheriting Panel at offset 0. Renders a
 * rounded label surface colored according to BadgeVariant and active Theme tokens, auto-sizing to its caption and re-centering on external resize.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Badge (kit/badge.c)
 * ============================================================================
 * Auto-sizing semantic status Badge backed by Panel and an owned Label.
 *
 * --CONSTANTS----------------------------
 * private  BADGE_PAD_X         horizontal padding (9.0)
 * private  BADGE_PAD_Y         vertical padding (4.0)
 * private  BADGE_FONT_SIZE     default font size (12.0)
 * private  BADGE_MIN_HEIGHT    minimum badge height (22.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label label        owned caption Label private  utf8 text[]         owned NUL-terminated caption buffer
 * private  BadgeVariant variant semantic variant
 *
 * --CONSTRUCTORS-------------------------
 * public   Badge(...)          0/1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Badge_destroy       destroys detached Badge private  badgeCopyText       copies bounded caption text
 * private  badgeSyncVisual     applies Theme colors for active variant
 * private  badgeSyncLayout     sizes Panel and centers caption Label private  badgeLayoutHook     Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Badge_panel         returns base Panel pointer
 * public   Badge_text          returns owned caption string
 * public   Badge_variant       returns active BadgeVariant
 *
 * --SETTERS------------------------------
 * public   Badge_setText       updates caption text and resizes
 * public   Badge_setVariant    updates semantic variant and colors
 * public   Badge_setFontSize   updates caption font size and resizes
 * ============================================================================
 */

;;GETTER
static Panel Badge_baseMut(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = b.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Badge_baseConst(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = b.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label Badge_labelField(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Badge_setLabelField(Badge b, Label l)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return;

    (*d).label = l;
}

;;GETTER
static string Badge_textField(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).text;
}

;;GETTER
static utf8 *Badge_textBuf(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).text;
}

;;GETTER
static BadgeVariant Badge_variantField(Badge b)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return BADGE_DEFAULT;

    return (*d).variant;
}

;;SETTER
static fn Badge_setVariantField(Badge b, BadgeVariant v)
{
    BadgeData *d = b.pointer;
    if (!d || d == FREED)
        return;

    (*d).variant = v;
}

static fn badgeCopyText(Badge b, string text)
{
    utf8 *dst = Badge_textBuf(b);
    if (!dst)
        return;

    if (!text) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(text);
    if (n >= BADGE_TEXT_CAP)
        n = BADGE_TEXT_CAP - 1u;

    if (n > 0u)
        memcpy(dst, text, n);

    dst[n] = '\0';
}

static fn badgeSyncVisual(Badge b)
{
    Panel p = Badge_baseMut(b);
    Label l = Badge_labelField(b);
    if (!p.pointer || !l.pointer)
        return;

    BadgeVariant v = Badge_variantField(b);
    u32 bg = Theme_color(THEME_COLOR_ACCENT);
    u32 fg = Theme_color(THEME_COLOR_ACCENT_FG);
    u32 border = 0u;
    f32 borderW = 0.0f;

    if (v == BADGE_SECONDARY) {
        bg = Theme_color(THEME_COLOR_SURFACE_ALT);
        fg = Theme_color(THEME_COLOR_TEXT);
        border = Theme_color(THEME_COLOR_BORDER);
        borderW = 1.0f;
    } else if (v == BADGE_SUCCESS) {
        bg = Theme_color(THEME_COLOR_SUCCESS);
        fg = ColorRGBA_pack(8u, 24u, 18u, 255u);
    } else if (v == BADGE_WARNING) {
        bg = Theme_color(THEME_COLOR_WARNING);
        fg = ColorRGBA_pack(24u, 16u, 4u, 255u);
    } else if (v == BADGE_DANGER) {
        bg = Theme_color(THEME_COLOR_DANGER);
        fg = ColorRGBA_pack(255u, 255u, 255u, 255u);
    } else if (v == BADGE_OUTLINE) {
        bg = 0u;
        fg = Theme_color(THEME_COLOR_TEXT);
        border = Theme_color(THEME_COLOR_BORDER);
        borderW = 1.0f;
    }

    (Panel_setBackground)(p, bg);
    (Panel_setBorder)(p, border, borderW);
    (Panel_setRadius)(p, 6.0f);
    Label_setColor(l, fg);
}

static fn badgeCenterLabel(Badge b, f32 w, f32 h)
{
    Label l = Badge_labelField(b);
    if (!l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 ox = w > lw ? (w - lw) * 0.5f : BADGE_PAD_X;
    f32 oy = h > lh ? (h - lh) * 0.5f : BADGE_PAD_Y;
    Label_setOffset(l, ox, oy);
}

static fn badgeSyncLayout(Badge b)
{
    Panel p = Badge_baseMut(b);
    Label l = Badge_labelField(b);
    if (!p.pointer || !l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 w = lw + BADGE_PAD_X * 2.0f;
    f32 h = lh + BADGE_PAD_Y * 2.0f;
    if (w < 24.0f)
        w = 24.0f;

    if (h < BADGE_MIN_HEIGHT)
        h = BADGE_MIN_HEIGHT;

    (Panel_setSize)(p, w, h);
    badgeCenterLabel(b, w, h);
}

static fn badgeLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Badge b = Badge_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = (BadgeData*) ud;
    if (!b.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    badgeCenterLabel(b, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
Badge Badge_2(string text, BadgeVariant variant)
{
    BadgeData *d = (BadgeData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(BadgeData));
    if (!d)
        return Badge_zero();

    memset(d, 0, sizeof(BadgeData));
    Badge b = Badge_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = d;
    Panel p = Badge_baseMut(b);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), 48.0f, BADGE_MIN_HEIGHT, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), b.pointer);
        return Badge_zero();
    }

    badgeCopyText(b, text);
    Badge_setVariantField(b, variant);

    Label l = Label(Badge_textField(b), Theme_color(THEME_COLOR_ACCENT_FG));
    if (!l.pointer || !(Panel_addLabel)(p, l)) {
        Label_destroy(&l);
        Panel_destroy(&p);
        return Badge_zero();
    }

    Label_setFont(l, "Helvetica", BADGE_FONT_SIZE, true);
    Badge_setLabelField(b, l);
    (Panel_setOnLayout)(p, badgeLayoutHook, b.pointer);

    badgeSyncVisual(b);
    badgeSyncLayout(b);
    return b;
}

;;CONSTRUCTOR
Badge Badge_1(string text)
{
    return Badge_2(text, BADGE_DEFAULT);
}

;;CONSTRUCTOR
Badge Badge_0()
{
    return Badge_2("", BADGE_DEFAULT);
}

;;DECONSTRUCT
fn Badge_destroy(Badge *badge)
{
    if (!badge)
        return;

    Panel p = Badge_panel(*badge);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Badge_panel(Badge badge)
{
    return (Panel ) Badge_baseConst(badge);
}

fn (Badge_setText)(Badge badge, string text)
{
    if (!badge.pointer)
        return;

    badgeCopyText(badge, text);
    Label l = Badge_labelField(badge);
    if (l.pointer)
        Label_setText(l, Badge_textField(badge));

    badgeSyncLayout(badge);
}

fn Badge_setTextArgs(Badge badge, const PrintArg *args, bytes count)
{
    if (!badge.pointer)
        return;

    Label l = Badge_labelField(badge);
    if (l.pointer) {
        Label_setTextArgs(l, args, count);
        badgeCopyText(badge, Label_text(l));
    }
    badgeSyncLayout(badge);
}

string Badge_text(Badge badge)
{
    if (!badge.pointer)
        return "";

    Label l = Badge_labelField(badge);
    if (l.pointer && Label_hasReactive(l))
        return Label_text(l);

    return Badge_textField(badge);
}

fn Badge_setVariant(Badge badge, BadgeVariant variant)
{
    if (!badge.pointer)
        return;

    Badge_setVariantField(badge, variant);
    badgeSyncVisual(badge);
}

BadgeVariant Badge_variant(Badge badge)
{
    return Badge_variantField(badge);
}

fn Badge_setFontSize(Badge badge, f32 px)
{
    if (!badge.pointer || !isfinite(px) || px < 6.0f)
        return;

    Label l = Badge_labelField(badge);
    if (l.pointer)
        Label_setFontSize(l, px);

    badgeSyncLayout(badge);
}
