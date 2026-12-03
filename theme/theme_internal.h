#ifndef DARLING_THEME_INTERNAL_H
#define DARLING_THEME_INTERNAL_H

/**
 * darling/theme/theme_internal.h -- concrete design-token Theme struct.
 */

#include "vex.h"
#include "theme/theme.h"

/**
 * Immutable/active design-token palette for Darling controls.
 *
 * ThemeMode mode         - active theme mode enum
 * u32 colors[16]         - indexed RGBA8 token slots by ThemeColorRole
 * f32 radii[4]           - sm/md/lg/pill corner radius tokens
 * f32 spacing[4]         - xs/sm/md/lg spacing scale tokens
 */
struct ThemeData {
    ThemeMode mode;
    u32 colors[THEME_COLOR_COUNT];
    f32 radii[4];
    f32 spacing[4];
};

#endif
