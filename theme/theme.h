#ifndef DARLING_THEME_THEME_H
#define DARLING_THEME_THEME_H

/**
 * darling/theme/theme.h -- global and custom design-token palettes supporting
 * Dark, Light, and High-Contrast themes across all Darling controls.
 */

#include "vex.h"

;;CLASSNAME("ThemeMode")

typedef enum ThemeMode {
    THEME_DARK          = 0,
    THEME_LIGHT         = 1,
    THEME_HIGH_CONTRAST = 2
} ThemeMode;

;;CLASSNAME("ThemeColorRole")

typedef enum ThemeColorRole {
    THEME_COLOR_BG          = 0,
    THEME_COLOR_SURFACE     = 1,
    THEME_COLOR_SURFACE_ALT = 2,
    THEME_COLOR_BORDER      = 3,
    THEME_COLOR_TEXT        = 4,
    THEME_COLOR_TEXT_MUTED  = 5,
    THEME_COLOR_ACCENT      = 6,
    THEME_COLOR_ACCENT_FG   = 7,
    THEME_COLOR_SUCCESS     = 8,
    THEME_COLOR_WARNING     = 9,
    THEME_COLOR_DANGER      = 10,
    THEME_COLOR_FOCUS_RING  = 11,
    THEME_COLOR_SPOILER     = 12,
    THEME_COLOR_COUNT       = 16
} ThemeColorRole;

;;CLASSNAME("Theme")

CLASS(Theme);
static inline Theme Theme_zero()
{
    Theme out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


Theme Theme_0();
Theme Theme_1(ThemeMode mode);
#define Theme(...) CONSTRUCTOR_DISPATCH(Theme, __VA_ARGS__)
fn Theme_destroy(Theme *theme);

Theme Theme_current();
fn Theme_setMode(ThemeMode mode);
ThemeMode Theme_mode(Theme theme);
u32 Theme_colorOf(Theme theme, ThemeColorRole role);
u32 Theme_color(ThemeColorRole role);
fn Theme_setColor(Theme theme, ThemeColorRole role, u32 rgba);
f32 Theme_radius(Theme theme, u32 tier);
f32 Theme_spacing(Theme theme, u32 tier);

#endif
