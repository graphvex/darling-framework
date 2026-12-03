/** darling/theme/theme.c -- Dark / Light / High-Contrast design token system. */

#include "vex.h"
#include "re/type/re_type.h"
#include "theme/theme_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Theme ============================================================================
 * Process-wide and per-instance design token system providing Dark, Light, and
 * High-Contrast RGBA8 color roles (background, surface, border, text, accent,
 * semantic status, focus ring, spoiler redaction), radius scales, and spacing.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Theme (theme/theme.c)
 * ============================================================================
 * --CONSTRUCTORS-------------------------
 * public   Theme_0(...)           constructs default dark Theme public   Theme_1(...)           constructs Theme initialized for mode
 *
 * --FUNCTIONS----------------------------
 * public   Theme_destroy(...)     releases owned Theme public   Theme_current(...)     returns active global Theme pointer
 * public   Theme_setMode(...)     switches global ThemeMode cleanly
 *
 * --GETTERS------------------------------
 * public   Theme_mode(...)        active ThemeMode
 * public   Theme_colorOf(...)     resolves RGBA8 color from Theme + role
 * public   Theme_color(...)       resolves RGBA8 color from Theme_current
 * public   Theme_radius(...)      radius token by tier 0..3
 * public   Theme_spacing(...)     spacing token by tier 0..3
 *
 * --SETTERS------------------------------
 * public   Theme_setColor(...)    overrides one RGBA8 token slot
 * ============================================================================
 */

static bool s_themeInit = false;
static ThemeData s_globalTheme;

;;GETTER
static ThemeMode themeModeField(Theme t)
{
    ThemeData *d = t.pointer;
    if (!d || d == FREED)
        return THEME_DARK;

    return (*d).mode;
}
;;SETTER
static fn themeSetModeField(Theme t, ThemeMode m)
{
    ThemeData *d = t.pointer;
    if (d && d != FREED)
        (*d).mode = m;
}
;;GETTER
static u32 themeColorField(Theme t, u32 idx)
{
    ThemeData *d = t.pointer;
    return (t.pointer && idx < THEME_COLOR_COUNT) ? (*d).colors[idx] : 0u;
}
;;SETTER
static fn themeSetColorField(Theme t, u32 idx, u32 rgba)
{
    ThemeData *d = t.pointer;
    if (t.pointer && idx < THEME_COLOR_COUNT)
        (*d).colors[idx] = rgba;
}
;;GETTER
static f32 themeRadiusField(Theme t, u32 idx)
{
    ThemeData *d = t.pointer;
    return (t.pointer && idx < 4u) ? (*d).radii[idx] : 8.0f;
}
;;SETTER
static fn themeSetRadiusField(Theme t, u32 idx, f32 v)
{
    ThemeData *d = t.pointer;
    if (t.pointer && idx < 4u)
        (*d).radii[idx] = v;
}
;;GETTER
static f32 themeSpacingField(Theme t, u32 idx)
{
    ThemeData *d = t.pointer;
    return (t.pointer && idx < 4u) ? (*d).spacing[idx] : 8.0f;
}
;;SETTER
static fn themeSetSpacingField(Theme t, u32 idx, f32 v)
{
    ThemeData *d = t.pointer;
    if (t.pointer && idx < 4u)
        (*d).spacing[idx] = v;
}

static fn applyPalette(Theme t, ThemeMode mode)
{
    if (!t.pointer)
        return;

    memset(t.pointer, 0, sizeof(ThemeData));
    themeSetModeField(t, mode);

    if (mode == THEME_LIGHT) {
        themeSetColorField(t, THEME_COLOR_BG, 0xF8FAFCFFu);
        themeSetColorField(t, THEME_COLOR_SURFACE, 0xFFFFFFFFu);
        themeSetColorField(t, THEME_COLOR_SURFACE_ALT, 0xF1F5F9FFu);
        themeSetColorField(t, THEME_COLOR_BORDER, 0xCBD5E1FFu);
        themeSetColorField(t, THEME_COLOR_TEXT, 0x0F172AFFu);
        themeSetColorField(t, THEME_COLOR_TEXT_MUTED, 0x64748BFFu);
        themeSetColorField(t, THEME_COLOR_ACCENT, 0x2563EBFFu);
        themeSetColorField(t, THEME_COLOR_ACCENT_FG, 0xFFFFFFFFu);
        themeSetColorField(t, THEME_COLOR_SUCCESS, 0x16A34AFFu);
        themeSetColorField(t, THEME_COLOR_WARNING, 0xD97706FFu);
        themeSetColorField(t, THEME_COLOR_DANGER, 0xDC2626FFu);
        themeSetColorField(t, THEME_COLOR_FOCUS_RING, 0x3B82F6FFu);
        themeSetColorField(t, THEME_COLOR_SPOILER, 0x334155FFu);
    } else if (mode == THEME_HIGH_CONTRAST) {
        themeSetColorField(t, THEME_COLOR_BG, 0x000000FFu);
        themeSetColorField(t, THEME_COLOR_SURFACE, 0x0A0A0AFFu);
        themeSetColorField(t, THEME_COLOR_SURFACE_ALT, 0x18181BFFu);
        themeSetColorField(t, THEME_COLOR_BORDER, 0xFFFFFFFFu);
        themeSetColorField(t, THEME_COLOR_TEXT, 0xFFFFFFFFu);
        themeSetColorField(t, THEME_COLOR_TEXT_MUTED, 0xD4D4D8FFu);
        themeSetColorField(t, THEME_COLOR_ACCENT, 0x38BDF8FFu);
        themeSetColorField(t, THEME_COLOR_ACCENT_FG, 0x000000FFu);
        themeSetColorField(t, THEME_COLOR_SUCCESS, 0x4ADE80FFu);
        themeSetColorField(t, THEME_COLOR_WARNING, 0xFACC15FFu);
        themeSetColorField(t, THEME_COLOR_DANGER, 0xF87171FFu);
        themeSetColorField(t, THEME_COLOR_FOCUS_RING, 0xFACC15FFu);
        themeSetColorField(t, THEME_COLOR_SPOILER, 0x27272AFFu);
    } else {
        themeSetColorField(t, THEME_COLOR_BG, 0x0B101BFFu);
        themeSetColorField(t, THEME_COLOR_SURFACE, 0x131A2AFFu);
        themeSetColorField(t, THEME_COLOR_SURFACE_ALT, 0x1E293BFFu);
        themeSetColorField(t, THEME_COLOR_BORDER, 0x334155FFu);
        themeSetColorField(t, THEME_COLOR_TEXT, 0xF1F5F9FFu);
        themeSetColorField(t, THEME_COLOR_TEXT_MUTED, 0x94A3B8FFu);
        themeSetColorField(t, THEME_COLOR_ACCENT, 0x38BDF8FFu);
        themeSetColorField(t, THEME_COLOR_ACCENT_FG, 0x082F49FFu);
        themeSetColorField(t, THEME_COLOR_SUCCESS, 0x34D399FFu);
        themeSetColorField(t, THEME_COLOR_WARNING, 0xFBBF24FFu);
        themeSetColorField(t, THEME_COLOR_DANGER, 0xF43F5EFFu);
        themeSetColorField(t, THEME_COLOR_FOCUS_RING, 0x60A5FAFFu);
        themeSetColorField(t, THEME_COLOR_SPOILER, 0x1E222AFFu);
    }

    themeSetRadiusField(t, 0u, 4.0f);
    themeSetRadiusField(t, 1u, 8.0f);
    themeSetRadiusField(t, 2u, 12.0f);
    themeSetRadiusField(t, 3u, 9999.0f);

    themeSetSpacingField(t, 0u, 4.0f);
    themeSetSpacingField(t, 1u, 8.0f);
    themeSetSpacingField(t, 2u, 16.0f);
    themeSetSpacingField(t, 3u, 24.0f);
}

;;CONSTRUCTOR
Theme Theme_0()
{
    return Theme_1(THEME_DARK);
}

;;CONSTRUCTOR
Theme Theme_1(ThemeMode mode)
{
    ThemeData *td = (ThemeData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ThemeData));
    Theme t = Theme_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = td;
    if (!t.pointer)
        return Theme_zero();

    applyPalette(t, mode);
    return t;
}

;;DECONSTRUCT
fn Theme_destroy(Theme *theme)
{
    if (theme)
        (discard) Object_free(*theme);
}

Theme Theme_current()
{
    if (!s_themeInit) {
        Theme g = Theme_zero();
        g.id = TYPE_BYTE_ARRAY;
        g.pointer = &s_globalTheme;
        applyPalette(g, THEME_DARK);
        s_themeInit = true;
    }
    Theme out = Theme_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &s_globalTheme;
    return out;
}

fn Theme_setMode(ThemeMode mode)
{
    Theme g = Theme_zero();
    g.id = TYPE_BYTE_ARRAY;
    g.pointer = &s_globalTheme;
    applyPalette(g, mode);
    s_themeInit = true;
}

ThemeMode Theme_mode(Theme theme)
{
    return theme.pointer ? themeModeField(theme) : themeModeField(Theme_current());
}

u32 Theme_colorOf(Theme theme, ThemeColorRole role)
{
    Theme src = theme.pointer ? theme : Theme_current();
    u32 idx = (u32) role;
    if (idx >= THEME_COLOR_COUNT)
        return 0u;

    return themeColorField(src, idx);
}

u32 Theme_color(ThemeColorRole role)
{
    return Theme_colorOf(Theme_current(), role);
}

fn Theme_setColor(Theme theme, ThemeColorRole role, u32 rgba)
{
    Theme dst = theme.pointer ? theme : (Theme ) Theme_current();
    u32 idx = (u32) role;
    if (dst.pointer && idx < THEME_COLOR_COUNT)
        themeSetColorField(dst, idx, rgba);
}

f32 Theme_radius(Theme theme, u32 tier)
{
    Theme src = theme.pointer ? theme : Theme_current();
    return themeRadiusField(src, tier < 4u ? tier : 3u);
}

f32 Theme_spacing(Theme theme, u32 tier)
{
    Theme src = theme.pointer ? theme : Theme_current();
    return themeSpacingField(src, tier < 4u ? tier : 3u);
}
