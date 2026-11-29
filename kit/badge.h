#ifndef DARLING_KIT_BADGE_H
#define DARLING_KIT_BADGE_H

/**
 * darling/kit/badge.h -- semantic status Badge widget inheriting Panel at
 * offset 0 with Dark/Light/High-Contrast theme tokens.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("BadgeVariant")

/**
 * Semantic color variant for a Badge.
 *
 * BADGE_DEFAULT   - primary accent fill with contrasting foreground text
 * BADGE_SECONDARY - muted surface fill with primary text
 * BADGE_SUCCESS   - success semantic fill
 * BADGE_WARNING   - warning semantic fill
 * BADGE_DANGER    - danger semantic fill
 * BADGE_OUTLINE   - transparent fill with border stroke and primary text
 */
typedef enum BadgeVariant {
    BADGE_DEFAULT   = 0,
    BADGE_SECONDARY = 1,
    BADGE_SUCCESS   = 2,
    BADGE_WARNING   = 3,
    BADGE_DANGER    = 4,
    BADGE_OUTLINE   = 5
} BadgeVariant;

;;CLASSNAME("Badge")

typedef struct Badge Badge;

Badge *Badge_0();
Badge *Badge_1(string text);
Badge *Badge_2(string text, BadgeVariant variant);
#define Badge(...) CONSTRUCTOR_DISPATCH(Badge, __VA_ARGS__)
fn Badge_destroy(Badge *badge);

Panel *Badge_panel(const Badge *badge);
fn Badge_setText(Badge *badge, string text);
fn Badge_setTextArgs(Badge *badge, const PrintArg *args, bytes count);
#define Badge_setText(badge, ...) \
    Badge_setTextArgs((badge), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
string Badge_text(const Badge *badge);
fn Badge_setVariant(Badge *badge, BadgeVariant variant);
BadgeVariant Badge_variant(const Badge *badge);
fn Badge_setFontSize(Badge *badge, f32 px);

#endif
