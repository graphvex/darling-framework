/** darling/label/kbd.c -- keyboard shortcut keycap Kbd inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "label/kbd_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <string.h>

#define KBD_PAD_X      8.0f
#define KBD_PAD_Y      3.0f
#define KBD_FONT_SIZE  12.0f
#define KBD_MIN_HEIGHT 22.0f

_Static_assert(offsetof(KbdData, base) == 0, "Kbd must inherit Panel at offset 0");

;;INHERITS(Panel)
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
 * private  Label label        owned Menlo Label private  utf8 keys[]         owned NUL-terminated key string buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   Kbd(...)            0/1-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Kbd_destroy         destroys detached Kbd private  kbdCopyKeys         copies bounded shortcut string
 * private  kbdSyncLayout       sizes Panel and centers keycap Label private  kbdLayoutHook       Panel_setOnLayout callback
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
static Panel Kbd_baseMut(Kbd k)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = k.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Kbd_baseConst(Kbd k)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = k.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label Kbd_labelField(Kbd k)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).label;
}

;;SETTER
static fn Kbd_setLabelField(Kbd k, Label l)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return;

    (*d).label = l;
}

;;GETTER
static string Kbd_keysPtr(Kbd k)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).keys;
}

;;GETTER
static utf8 *Kbd_keysBuf(Kbd k)
{
    KbdData *d = k.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).keys;
}

static fn kbdCopyKeys(Kbd k, string keys)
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

static fn kbdCenterLabel(Kbd k, f32 w, f32 h)
{
    Label l = Kbd_labelField(k);
    if (!l.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(l, &lw, &lh);
    f32 ox = w > lw ? (w - lw) * 0.5f : KBD_PAD_X;
    f32 oy = h > lh ? (h - lh) * 0.5f - 0.5f : KBD_PAD_Y;
    Label_setOffset(l, ox, oy);
}

static fn kbdSyncLayout(Kbd k)
{
    Panel p = Kbd_baseMut(k);
    Label l = Kbd_labelField(k);
    if (!p.pointer || !l.pointer)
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

static fn kbdLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Kbd k = Kbd_zero();
    k.id = TYPE_BYTE_ARRAY;
    k.pointer = (KbdData*) ud;
    if (!k.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    kbdCenterLabel(k, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
Kbd Kbd_1(string keys)
{
    KbdData *d = (KbdData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(KbdData));
    if (!d)
        return Kbd_zero();

    memset(d, 0, sizeof(KbdData));
    Kbd k = Kbd_zero();
    k.id = TYPE_BYTE_ARRAY;
    k.pointer = d;
    Panel p = Kbd_baseMut(k);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), 36.0f, KBD_MIN_HEIGHT, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), k.pointer);
        return Kbd_zero();
    }

    kbdCopyKeys(k, keys);
    Label l = Label(Kbd_keysPtr(k), Theme_color(THEME_COLOR_TEXT));
    if (!l.pointer || !(Panel_addLabel)(p, l)) {
        Label_destroy(&l);
        Panel_destroy(&p);
        return Kbd_zero();
    }

    Label_setFont(l, "Menlo", KBD_FONT_SIZE, true);
    Kbd_setLabelField(k, l);
    (Panel_setOnLayout)(p, kbdLayoutHook, k.pointer);
    kbdSyncLayout(k);
    return k;
}

;;CONSTRUCTOR
Kbd Kbd_0()
{
    return Kbd_1("");
}

;;DECONSTRUCT
fn Kbd_destroy(Kbd *kbd)
{
    if (!kbd)
        return;

    Panel p = Kbd_panel(*kbd);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Kbd_panel(Kbd kbd)
{
    return (Panel ) Kbd_baseConst(kbd);
}

fn Kbd_setKeys(Kbd kbd, string keys)
{
    if (!kbd.pointer)
        return;

    kbdCopyKeys(kbd, keys);
    Label l = Kbd_labelField(kbd);
    if (l.pointer)
        Label_setText(l, Kbd_keysPtr(kbd));

    kbdSyncLayout(kbd);
}

string Kbd_keys(Kbd kbd)
{
    return Kbd_keysPtr(kbd);
}
