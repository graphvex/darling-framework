/** darling/label/kbd.c -- keyboard shortcut keycap Kbd inheriting Panel. */

#include "vex.h"
#include "label/kbd_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <string.h>

#define KBD_PAD_X      8.0f
#define KBD_PAD_Y      3.0f
#define KBD_FONT_SIZE  12.0f
#define KBD_MIN_HEIGHT 22.0f

_Static_assert(offsetof(Kbd, base) == 0, "Kbd must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Kbd (graphvex/darling/label/kbd.c)
 * ============================================================================
 * Styled keyboard shortcut keycap pill inheriting Panel at offset 0. Renders a
 * bordered surface with a tactile 2px bottom keycap edge and Menlo monospace
 * typography styled from active Theme tokens.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Kbd (label/kbd.c)
 * ============================================================================
 * Keycap shortcut pill Kbd backed by Panel and an owned monospace Label.
 *
 * --CONSTANTS----------------------------
 * private  KBD_PAD_X           horizontal padding (8.0)
 * private  KBD_PAD_Y           vertical padding (3.0)
 * private  KBD_FONT_SIZE       Menlo font size (12.0)
 * private  KBD_MIN_HEIGHT      minimum keycap height (22.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label *label        owned Menlo Label
 * private  utf8 keys[]         owned NUL-terminated key string buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   Kbd(...)            0/1-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Kbd_destroy         destroys detached Kbd
 * private  kbdCopyKeys         copies bounded shortcut string
 * private  kbdSyncLayout       sizes Panel and centers keycap Label
 * private  kbdLayoutHook       Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Kbd_panel           returns base Panel pointer
 * public   Kbd_keys            returns owned shortcut string
 *
 * --SETTERS------------------------------
 * public   Kbd_setKeys         updates shortcut string and resizes
 * ============================================================================
 */

;;GETTER
static Panel *Kbd_baseMut(Kbd *k)
{
    if (!k)
        return nullptr;

    return (Panel*) &(*k).base;
}

;;GETTER
static const Panel *Kbd_baseConst(const Kbd *k)
{
    if (!k)
        return nullptr;

    return (Panel*) &(*k).base;
}

;;GETTER
static Label *Kbd_labelField(const Kbd *k)
{
    if (!k)
        return nullptr;

    return (*k).label;
}

;;SETTER
static fn Kbd_setLabelField(Kbd *k, Label *l)
{
    if (!k)
        return;

    (*k).label = l;
}

;;GETTER
static string Kbd_keysPtr(const Kbd *k)
{
    if (!k)
        return "";

    return (*k).keys;
}

;;GETTER
static utf8 *Kbd_keysBuf(Kbd *k)
{
    if (!k)
        return nullptr;

    return (*k).keys;
}

static fn kbdCopyKeys(Kbd *k, string keys)
{
    utf8 *dst = Kbd_keysBuf(k);
    if (!dst)
        return;

    if (!keys) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(keys);
    if (n >= KBD_TEXT_CAP)
        n = KBD_TEXT_CAP - 1u;

    if (n > 0u)
        memcpy(dst, keys, n);

    dst[n] = '\0';
}

static fn kbdCenterLabel(Kbd *k, f32 w, f32 h)
{
    Label *l = Kbd_labelField(k);
    if (!l)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 ox = w > lw ? (w - lw) * 0.5f : KBD_PAD_X;
    f32 oy = h > lh ? (h - lh) * 0.5f - 0.5f : KBD_PAD_Y;
    Label_setOffset(l, ox, oy);
}

static fn kbdSyncLayout(Kbd *k)
{
    Panel *p = Kbd_baseMut(k);
    Label *l = Kbd_labelField(k);
    if (!p || !l)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 w = lw + KBD_PAD_X * 2.0f;
    f32 h = lh + KBD_PAD_Y * 2.0f + 1.0f;
    if (w < 22.0f)
        w = 22.0f;

    if (h < KBD_MIN_HEIGHT)
        h = KBD_MIN_HEIGHT;

    (Panel_setSize)(p, w, h);
    (Panel_setBackground)(p, Theme_color(THEME_COLOR_SURFACE_ALT));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.0f);
    (Panel_setBorderWidths)(p, 1.0f, 1.0f, 2.0f, 1.0f);
    (Panel_setRadius)(p, 5.0f);
    Label_setColor(l, Theme_color(THEME_COLOR_TEXT));
    kbdCenterLabel(k, w, h);
}

static fn kbdLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    Kbd *k = (Kbd*) ud;
    if (!k || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    kbdCenterLabel(k, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
Kbd *Kbd_1(string keys)
{
    Kbd *k = (Kbd*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Kbd));
    if (!k)
        return nullptr;

    memset(k, 0, sizeof(Kbd));
    Panel *p = Kbd_baseMut(k);
    if (!ContentPanel_initBase((ContentPanel*) p, 36.0f, KBD_MIN_HEIGHT, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), k);
        return nullptr;
    }

    kbdCopyKeys(k, keys);
    Label *l = Label(Kbd_keysPtr(k), Theme_color(THEME_COLOR_TEXT));
    if (!l || !(Panel_addLabel)(p, l)) {
        Label_destroy(l);
        Panel_destroy(p);
        return nullptr;
    }

    Label_setFont(l, "Menlo", KBD_FONT_SIZE, true);
    Kbd_setLabelField(k, l);
    (Panel_setOnLayout)(p, kbdLayoutHook, k);
    kbdSyncLayout(k);
    return k;
}

;;CONSTRUCTOR
Kbd *Kbd_0()
{
    return Kbd_1("");
}

;;DECONSTRUCT
fn Kbd_destroy(Kbd *kbd)
{
    if (!kbd)
        return;

    Panel *p = Kbd_panel(kbd);
    if (p && !(Panel_parent)(p) && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(p);
}

;;GETTER
Panel *Kbd_panel(const Kbd *kbd)
{
    return (Panel*) Kbd_baseConst(kbd);
}

fn Kbd_setKeys(Kbd *kbd, string keys)
{
    if (!kbd)
        return;

    kbdCopyKeys(kbd, keys);
    Label *l = Kbd_labelField(kbd);
    if (l)
        Label_setText(l, Kbd_keysPtr(kbd));

    kbdSyncLayout(kbd);
}

string Kbd_keys(const Kbd *kbd)
{
    return Kbd_keysPtr(kbd);
}
