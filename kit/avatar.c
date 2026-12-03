/** darling/kit/avatar.c -- circular Avatar inheriting Panel at offset 0. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/avatar_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define AVATAR_DEFAULT_SIZE 40.0f

_Static_assert(offsetof(AvatarData, base) == 0, "Avatar must inherit Panel at offset 0");

;;INHERITS(Panel)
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
 * private  Label label        owned centered initials Label private  utf8 initials[]     owned NUL-terminated initials text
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
 * public   Avatar_destroy      destroys detached Avatar public   Avatar_clearImage   removes image and restores initials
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
static Panel Avatar_baseMut(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = av.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Avatar_baseConst(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = av.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label Avatar_labelField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Avatar_setLabelField(Avatar av, Label l)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return;

    (*d).label = l;
}

;;GETTER
static string Avatar_initialsField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).initials;
}

;;GETTER
static utf8 *Avatar_initialsBuf(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).initials;
}

;;GETTER
static AvatarStatus Avatar_statusField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return AVATAR_NONE;

    return (*d).status;
}

;;SETTER
static fn Avatar_setStatusField(Avatar av, AvatarStatus st)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return;

    (*d).status = st;
}

;;GETTER
static f32 Avatar_sizeField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return AVATAR_DEFAULT_SIZE;

    return (*d).size;
}

;;SETTER
static fn Avatar_setSizeField(Avatar av, f32 sz)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return;

    (*d).size = sz;
}

;;GETTER
static u32 Avatar_bgField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).bgRGBA;
}

;;GETTER
static u32 Avatar_textColorField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).textRGBA;
}

;;SETTER
static fn Avatar_setColorFields(Avatar av, u32 bgRGBA, u32 textRGBA)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return;

    (*d).bgRGBA = bgRGBA;
    (*d).textRGBA = textRGBA;
}

;;GETTER
static bool Avatar_hasImageField(Avatar av)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasImage;
}

;;SETTER
static fn Avatar_setHasImageField(Avatar av, bool v)
{
    AvatarData *d = av.pointer;
    if (!d || d == FREED)
        return;

    (*d).hasImage = v;
}

static fn avatarCopyInitials(Avatar av, string initials)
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

static fn avatarSyncVisual(Avatar av, f32 sz)
{
    Panel p = Avatar_baseMut(av);
    Label l = Avatar_labelField(av);
    if (!p.pointer || !l.pointer)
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

static fn avatarLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Avatar av = Avatar_zero();
    av.id = TYPE_BYTE_ARRAY;
    av.pointer = (AvatarData*) ud;
    if (!av.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    f32 sz = resolvedRect.width < resolvedRect.height ? resolvedRect.width : resolvedRect.height;
    avatarSyncVisual(av, sz);
}

;;CONSTRUCTOR
Avatar Avatar_2(f32 size, string initials)
{
    AvatarData *d = (AvatarData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(AvatarData));
    if (!d)
        return Avatar_zero();

    memset(d, 0, sizeof(AvatarData));
    Avatar av = Avatar_zero();
    av.id = TYPE_BYTE_ARRAY;
    av.pointer = d;
    f32 sz = (isfinite(size) && size >= 12.0f) ? size : AVATAR_DEFAULT_SIZE;
    Panel p = Avatar_baseMut(av);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), sz, sz, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), av.pointer);
        return Avatar_zero();
    }

    avatarCopyInitials(av, initials);
    Avatar_setSizeField(av, sz);
    Avatar_setStatusField(av, AVATAR_NONE);
    Avatar_setColorFields(av, Theme_color(THEME_COLOR_SURFACE_ALT), Theme_color(THEME_COLOR_TEXT));

    Label l = Label(Avatar_initialsField(av), Theme_color(THEME_COLOR_TEXT));
    if (!l.pointer || !(Panel_addLabel)(p, l)) {
        Label_destroy(&l);
        Panel_destroy(&p);
        return Avatar_zero();
    }

    Avatar_setLabelField(av, l);
    (Panel_setOnLayout)(p, avatarLayoutHook, av.pointer);
    avatarSyncVisual(av, sz);
    return av;
}

;;CONSTRUCTOR
Avatar Avatar_1(f32 size)
{
    return Avatar_2(size, "");
}

;;CONSTRUCTOR
Avatar Avatar_0()
{
    return Avatar_2(AVATAR_DEFAULT_SIZE, "");
}

;;DECONSTRUCT
fn Avatar_destroy(Avatar *avatar)
{
    if (!avatar)
        return;

    Panel p = Avatar_panel(*avatar);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Avatar_panel(Avatar avatar)
{
    return (Panel ) Avatar_baseConst(avatar);
}

fn Avatar_setInitials(Avatar avatar, string initials)
{
    if (!avatar.pointer)
        return;

    avatarCopyInitials(avatar, initials);
    Label l = Avatar_labelField(avatar);
    if (l.pointer)
        Label_setText(l, Avatar_initialsField(avatar));

    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

string Avatar_initials(Avatar avatar)
{
    return Avatar_initialsField(avatar);
}

fn Avatar_setImage(Avatar avatar, GraphicsImage img)
{
    if (!avatar.pointer)
        return;

    Panel p = Avatar_baseMut(avatar);
    if (!p.pointer)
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

fn Avatar_clearImage(Avatar avatar)
{
    if (!avatar.pointer)
        return;

    Panel p = Avatar_baseMut(avatar);
    if (p.pointer)
        (Panel_clearImages)(p);

    Avatar_setHasImageField(avatar, false);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

fn Avatar_setStatus(Avatar avatar, AvatarStatus status)
{
    if (!avatar.pointer)
        return;

    Avatar_setStatusField(avatar, status);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}

AvatarStatus Avatar_status(Avatar avatar)
{
    return Avatar_statusField(avatar);
}

fn Avatar_setColors(Avatar avatar, u32 bgRGBA, u32 textRGBA)
{
    if (!avatar.pointer)
        return;

    Avatar_setColorFields(avatar, bgRGBA, textRGBA);
    avatarSyncVisual(avatar, Avatar_sizeField(avatar));
}
