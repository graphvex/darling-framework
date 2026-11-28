/** darling/kit/avatar.c -- circular Avatar inheriting Panel at offset 0. */

#include "vex.h"
#include "kit/avatar_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define AVATAR_DEFAULT_SIZE 40.0f

_Static_assert(offsetof(Avatar, base) == 0, "Avatar must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Avatar (graphvex/darling/kit/avatar.c)
 * ============================================================================
 * Circular profile avatar inheriting Panel at offset 0. Displays centered
 * initials over a themed fill or a corner-clipped GraphicsImage, plus a
 * bottom-right presence status dot badge via Panel_setBadge.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Avatar (kit/avatar.c)
 * ============================================================================
 * Circular user Avatar with image/initials fallback and status dot badge.
 *
 * --CONSTANTS----------------------------
 * private  AVATAR_DEFAULT_SIZE default diameter (40.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label *label        owned centered initials Label
 * private  utf8 initials[]     owned NUL-terminated initials text
 * private  AvatarStatus status presence badge status
 * private  f32 size            logical diameter in Frame units
 * private  u32 bgRGBA          fallback background RGBA8
 * private  u32 textRGBA        initials text RGBA8
 * private  bool hasImage       image mounted flag
 *
 * --CONSTRUCTORS-------------------------
 * public   Avatar(...)         0/1/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Avatar_destroy      destroys detached Avatar
 * public   Avatar_clearImage   removes image and restores initials
 * private  avatarCopyInitials  copies bounded initials text
 * private  avatarSyncVisual    syncs circle radius, badge dot, and initials
 * private  avatarLayoutHook    Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Avatar_panel        returns base Panel pointer
 * public   Avatar_initials     returns owned initials string
 * public   Avatar_status       returns active AvatarStatus
 *
 * --SETTERS------------------------------
 * public   Avatar_setInitials  updates initials text
 * public   Avatar_setImage     mounts circular-clipped GraphicsImage
 * public   Avatar_setStatus    updates presence status dot
 * public   Avatar_setColors    updates fallback fill and initials colors
 * ============================================================================
 */

;;GETTER
static Panel *Avatar_baseMut(Avatar *av)
{
    if (!av)
        return nullptr;

    return (Panel*) &(*av).base;
}

;;GETTER
static const Panel *Avatar_baseConst(const Avatar *av)
{
    if (!av)
        return nullptr;

    return (Panel*) &(*av).base;
}

;;GETTER
static Label *Avatar_labelField(const Avatar *av)
{
    if (!av)
        return nullptr;

    return (*av).label;
}

;;SETTER
static fn Avatar_setLabelField(Avatar *av, Label *l)
{
    if (!av)
        return;

    (*av).label = l;
}

;;GETTER
static string Avatar_initialsField(const Avatar *av)
{
    if (!av)
        return "";

    return (*av).initials;
}

;;GETTER
static utf8 *Avatar_initialsBuf(Avatar *av)
{
    if (!av)
        return nullptr;

    return (*av).initials;
}

;;GETTER
static AvatarStatus Avatar_statusField(const Avatar *av)
{
    if (!av)
        return AVATAR_NONE;

    return (*av).status;
}

;;SETTER
static fn Avatar_setStatusField(Avatar *av, AvatarStatus st)
{
    if (!av)
        return;

    (*av).status = st;
}

;;GETTER
static f32 Avatar_sizeField(const Avatar *av)
{
    if (!av)
        return AVATAR_DEFAULT_SIZE;

    return (*av).size;
}

;;SETTER
static fn Avatar_setSizeField(Avatar *av, f32 sz)
{
    if (!av)
        return;

    (*av).size = sz;
}

;;GETTER
static u32 Avatar_bgField(const Avatar *av)
{
    if (!av)
        return 0u;

    return (*av).bgRGBA;
}

;;GETTER
static u32 Avatar_textColorField(const Avatar *av)
{
    if (!av)
        return 0u;

    return (*av).textRGBA;
}

;;SETTER
static fn Avatar_setColorFields(Avatar *av, u32 bgRGBA, u32 textRGBA)
{
    if (!av)
        return;

    (*av).bgRGBA = bgRGBA;
    (*av).textRGBA = textRGBA;
}

;;GETTER
static bool Avatar_hasImageField(const Avatar *av)
{
    if (!av)
        return false;

    return (*av).hasImage;
}

;;SETTER
static fn Avatar_setHasImageField(Avatar *av, bool v)
{
    if (!av)
        return;

    (*av).hasImage = v;
}

static fn avatarCopyInitials(Avatar *av, string initials)
{
    utf8 *dst = Avatar_initialsBuf(av);
    if (!dst)
        return;

    if (!initials) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(initials);
    if (n >= AVATAR_INITIALS_CAP)
        n = AVATAR_INITIALS_CAP - 1u;

    if (n > 0u)
        memcpy(dst, initials, n);

    dst[n] = '\0';
}

static fn avatarSyncVisual(Avatar *av, f32 sz)
{
    Panel *p = Avatar_baseMut(av);
    Label *l = Avatar_labelField(av);
    if (!p || !l)
        return;

    f32 useSz = sz > 8.0f ? sz : 8.0f;
    (Panel_setRadius)(p, useSz * 0.5f);
    (Panel_setBackground)(p, Avatar_bgField(av));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.5f);

    bool showInit = !Avatar_hasImageField(av);
    Label_setVisible(l, showInit);
    Label_setColor(l, Avatar_textColorField(av));
    f32 fs = useSz * 0.38f;
    if (fs < 9.0f)
        fs = 9.0f;

    Label_setFont(l, "Helvetica", fs, true);
    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    Label_setOffset(l, (useSz - lw) * 0.5f, (useSz - lh) * 0.5f);

    AvatarStatus st = Avatar_statusField(av);
    if (st == AVATAR_NONE) {
        (Panel_setBadge)(p, 0.0f, 0.0f, 0.0f, 0u, 0u);
        return;
    }

    u32 dotColor = Theme_color(THEME_COLOR_TEXT_MUTED);
    if (st == AVATAR_ONLINE)
        dotColor = Theme_color(THEME_COLOR_SUCCESS);
    else if (st == AVATAR_IDLE)
        dotColor = Theme_color(THEME_COLOR_WARNING);
    else if (st == AVATAR_BUSY)
        dotColor = Theme_color(THEME_COLOR_DANGER);

    f32 dotR = useSz * 0.14f;
    if (dotR < 3.5f)
        dotR = 3.5f;

    if (dotR > 9.0f)
        dotR = 9.0f;

    f32 pos = useSz - dotR - 1.0f;
    (Panel_setBadge)(p, pos, pos, dotR, dotColor, Theme_color(THEME_COLOR_BG));
}

static fn avatarLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    Avatar *av = (Avatar*) ud;
    if (!av || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    f32 sz = resolvedRect.width < resolvedRect.height ? resolvedRect.width : resolvedRect.height;
    avatarSyncVisual(av, sz);
}

;;CONSTRUCTOR
Avatar *Avatar_2(f32 size, string initials)
{
    Avatar *av = (Avatar*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Avatar));
    if (!av)
        return nullptr;

    memset(av, 0, sizeof(Avatar));
    f32 sz = (isfinite(size) && size >= 12.0f) ? size : AVATAR_DEFAULT_SIZE;
    Panel *p = Avatar_baseMut(av);
    if (!ContentPanel_initBase((ContentPanel*) p, sz, sz, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), av);
        return nullptr;
    }

    avatarCopyInitials(av, initials);
    Avatar_setSizeField(av, sz);
    Avatar_setStatusField(av, AVATAR_NONE);
    Avatar_setColorFields(av, Theme_color(THEME_COLOR_SURFACE_ALT), Theme_color(THEME_COLOR_TEXT));

    Label *l = Label(Avatar_initialsField(av), Theme_color(THEME_COLOR_TEXT));
    if (!l || !(Panel_addLabel)(p, l)) {
        Label_destroy(l);
        Panel_destroy(p);
        return nullptr;
    }

    Avatar_setLabelField(av, l);
    (Panel_setOnLayout)(p, avatarLayoutHook, av);
    avatarSyncVisual(av, sz);
    return av;
}

;;CONSTRUCTOR
Avatar *Avatar_1(f32 size)
{
    return Avatar_2(size, "");
}

;;CONSTRUCTOR
Avatar *Avatar_0()
{
    return Avatar_2(AVATAR_DEFAULT_SIZE, "");
}

;;DECONSTRUCT
fn Avatar_destroy(Avatar *avatar)
{
    if (!avatar)
        return;

    Panel *p = Avatar_panel(avatar);
    if (p && !(Panel_parent)(p) && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(p);
}

;;GETTER
Panel *Avatar_panel(const Avatar *avatar)
{
    return (Panel*) Avatar_baseConst(avatar);
}

fn Avatar_setInitials(Avatar *avatar, string initials)
{
    if (!avatar)
        return;

    avatarCopyInitials(avatar, initials);
    Label *l = Avatar_labelField(avatar);
    if (l)
        Label_setText(l, Avatar_initialsField(avatar));

    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

string Avatar_initials(const Avatar *avatar)
{
    return Avatar_initialsField(avatar);
}

fn Avatar_setImage(Avatar *avatar, GraphicsImage img)
{
    if (!avatar)
        return;

    Panel *p = Avatar_baseMut(avatar);
    if (!p)
        return;

    (Panel_clearImages)(p);
    if (GraphicsImage_isValid(&img)) {
        f32 sz = Avatar_sizeField(avatar);
        (Panel_addImageFitted)(p, img, 0.0f, 0.0f, sz, sz, IMAGE_FIT_COVER, 1.0f, true);
        Avatar_setHasImageField(avatar, true);
    } else {
        Avatar_setHasImageField(avatar, false);
    }

    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

fn Avatar_clearImage(Avatar *avatar)
{
    if (!avatar)
        return;

    Panel *p = Avatar_baseMut(avatar);
    if (p)
        (Panel_clearImages)(p);

    Avatar_setHasImageField(avatar, false);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

fn Avatar_setStatus(Avatar *avatar, AvatarStatus status)
{
    if (!avatar)
        return;

    Avatar_setStatusField(avatar, status);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

AvatarStatus Avatar_status(const Avatar *avatar)
{
    return Avatar_statusField(avatar);
}

fn Avatar_setColors(Avatar *avatar, u32 bgRGBA, u32 textRGBA)
{
    if (!avatar)
        return;

    Avatar_setColorFields(avatar, bgRGBA, textRGBA);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}
