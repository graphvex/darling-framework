#ifndef DARLING_KIT_AVATAR_INTERNAL_H
#define DARLING_KIT_AVATAR_INTERNAL_H

/**
 * darling/kit/avatar_internal.h -- internal storage layout for Avatar
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/avatar.h"

#define AVATAR_INITIALS_CAP 16u

/**
 * Avatar storage inheriting Panel at offset 0.
 *
 * Panel base          - embedded circular host Panel
 * Label *label        - owned centered initials Label
 * utf8 initials[]     - NUL-terminated owned copy of initials text
 * AvatarStatus status - presence status dot mode
 * f32 size            - logical diameter in Frame units
 * u32 bgRGBA          - fallback circle fill color
 * u32 textRGBA        - initials glyph color
 * bool hasImage       - true when a valid GraphicsImage is mounted
 */
struct Avatar {
    ContentPanel base;
    Label *label;
    utf8 initials[AVATAR_INITIALS_CAP];
    AvatarStatus status;
    f32 size;
    u32 bgRGBA;
    u32 textRGBA;
    bool hasImage;
};

#endif
