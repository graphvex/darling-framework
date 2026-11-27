#ifndef DARLING_KIT_AVATAR_H
#define DARLING_KIT_AVATAR_H

/**
 * darling/kit/avatar.h -- circular Avatar widget inheriting Panel at offset 0
 * supporting initials fallback, clipped cover GraphicsImage, and bottom-right
 * presence status indicator dot.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("AvatarStatus")

/**
 * Presence indicator state rendered as a bottom-right circular dot badge.
 *
 * AVATAR_NONE    - no presence dot shown
 * AVATAR_ONLINE  - online presence (green)
 * AVATAR_IDLE    - idle/away presence (amber)
 * AVATAR_BUSY    - busy/do-not-disturb presence (red)
 * AVATAR_OFFLINE - offline presence (muted gray)
 */
typedef enum AvatarStatus {
    AVATAR_NONE    = 0,
    AVATAR_ONLINE  = 1,
    AVATAR_IDLE    = 2,
    AVATAR_BUSY    = 3,
    AVATAR_OFFLINE = 4
} AvatarStatus;

;;CLASSNAME("Avatar")

typedef struct Avatar Avatar;

Avatar *Avatar_0();
Avatar *Avatar_1(f32 size);
Avatar *Avatar_2(f32 size, string initials);
#define Avatar(...) CONSTRUCTOR_DISPATCH(Avatar, __VA_ARGS__)
fn Avatar_destroy(Avatar *avatar);

Panel *Avatar_panel(const Avatar *avatar);
fn Avatar_setInitials(Avatar *avatar, string initials);
string Avatar_initials(const Avatar *avatar);
fn Avatar_setImage(Avatar *avatar, GraphicsImage img);
fn Avatar_clearImage(Avatar *avatar);
fn Avatar_setStatus(Avatar *avatar, AvatarStatus status);
AvatarStatus Avatar_status(const Avatar *avatar);
fn Avatar_setColors(Avatar *avatar, u32 bgRGBA, u32 textRGBA);

#endif
