/** darling/input/password_field.c -- PasswordField inheriting TextInput. */

#include "vex.h"
#include "input/password_field_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define PF_DEFAULT_W 260.0f
#define PF_DEFAULT_H 38.0f
#define PF_BTN_W     52.0f
#define PF_BTN_PAD_R 6.0f

_Static_assert(offsetof(PasswordField, base) == 0, "PasswordField must inherit TextInput at offset 0");

;;INHERITS("TextInput")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: PasswordField
 * ============================================================================
 * Masked secret-entry widget inheriting TextInput at offset 0 with an
 * integrated trailing Show/Hide toggle Button. While masked, clipboard copy
 * and cut are blocked by TextInput and '*' characters render instead of
 * plaintext; toggling revealed updates masking without clearing input text.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: PasswordField (input/password_field.c)
 * ============================================================================
 * Masked TextInput subclass with trailing Show/Hide toggle Button.
 *
 * --CONSTANTS----------------------------
 * private  PF_DEFAULT_W           default password field width (260.0)
 * private  PF_DEFAULT_H           default password field height (38.0)
 * private  PF_BTN_W               reveal toggle button width (52.0)
 * private  PF_BTN_PAD_R           right edge button margin (6.0)
 *
 * --FIELDS-------------------------------
 * public   TextInput base         embedded TextInput at offset 0
 * private  Button *revealBtn      owns Show/Hide toggle Button, 1:1
 * private  PasswordFieldChangeFn onChangeCb  change callback
 * private  any onChangeUd         change callback userdata
 * private  PasswordFieldSubmitFn onSubmitCb  submit callback
 * private  any onSubmitUd         submit callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   PasswordField(...)     0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   PasswordField_destroy  destroys detached PasswordField
 *
 * --GETTERS------------------------------
 * public   PasswordField_panel    returns base Panel pointer
 * public   PasswordField_text     returns underlying secret text
 * public   PasswordField_isRevealed  returns plaintext reveal state
 * public   PasswordField_hasError returns error border flag
 * public   PasswordField_isReadOnly  returns read-only flag
 *
 * --SETTERS------------------------------
 * public   PasswordField_setText  sets secret text programmatically
 * public   PasswordField_setPlaceholder  sets placeholder prompt
 * public   PasswordField_setRevealed  toggles masking and button caption
 * public   PasswordField_setError toggles error highlight
 * public   PasswordField_setReadOnly  toggles read-only state
 * public   PasswordField_onChange binds text change callback
 * public   PasswordField_onSubmit binds Enter submit callback
 * ============================================================================
 */

;;GETTER
static TextInput *pfBaseMut(PasswordField *pf)
{
    if (!pf)
        return nullptr;

    return &(*pf).base;
}

;;GETTER
static const TextInput *pfBaseConst(const PasswordField *pf)
{
    if (!pf)
        return nullptr;

    return &(*pf).base;
}

;;GETTER
static Button *pfRevealBtnField(const PasswordField *pf)
{
    return pf ? (*pf).revealBtn : nullptr;
}

;;SETTER
static fn pfSetRevealBtnField(PasswordField *pf, Button *btn)
{
    if (pf)
        (*pf).revealBtn = btn;
}

;;GETTER
static PasswordFieldChangeFn pfOnChangeFn(const PasswordField *pf)
{
    return pf ? (*pf).onChangeCb : nullptr;
}

;;GETTER
static any pfOnChangeUd(const PasswordField *pf)
{
    return pf ? (*pf).onChangeUd : nullptr;
}

;;SETTER
static fn pfSetOnChangeFields(PasswordField *pf, PasswordFieldChangeFn cb, any ud)
{
    if (!pf)
        return;

    (*pf).onChangeCb = cb;
    (*pf).onChangeUd = ud;
}

;;GETTER
static PasswordFieldSubmitFn pfOnSubmitFn(const PasswordField *pf)
{
    return pf ? (*pf).onSubmitCb : nullptr;
}

;;GETTER
static any pfOnSubmitUd(const PasswordField *pf)
{
    return pf ? (*pf).onSubmitUd : nullptr;
}

;;SETTER
static fn pfSetOnSubmitFields(PasswordField *pf, PasswordFieldSubmitFn cb, any ud)
{
    if (!pf)
        return;

    (*pf).onSubmitCb = cb;
    (*pf).onSubmitUd = ud;
}

static fn pfSyncButtonLayout(PasswordField *pf, f32 width, f32 height)
{
    Button *btn = pfRevealBtnField(pf);
    if (!btn)
        return;

    Panel *bp = Button_panel(btn);
    if (!bp)
        return;

    f32 w = width > 0.0f ? width : PF_DEFAULT_W;
    f32 h = height > 0.0f ? height : PF_DEFAULT_H;
    f32 bw = PF_BTN_W;
    if (bw > w * 0.45f)
        bw = w * 0.45f;

    if (bw < 28.0f)
        bw = 28.0f;

    f32 bh = h - 10.0f;
    if (bh < 18.0f)
        bh = 18.0f;

    if (bh > 28.0f)
        bh = 28.0f;

    Button_setSize(btn, bw, bh);
    f32 bx = w - bw - PF_BTN_PAD_R;
    if (bx < 2.0f)
        bx = 2.0f;

    f32 by = (h - bh) * 0.5f;
    if (by < 2.0f)
        by = 2.0f;

    (Panel_setOffset)(bp, bx, by);
    TextInput_setContentInsets(pfBaseMut(pf), 0.0f, bw + PF_BTN_PAD_R);
}

static fn pfOnRevealClick([[maybe_unused]] Button *btn, any ud)
{
    PasswordField *pf = (PasswordField*) ud;
    if (!pf)
        return;

    PasswordField_setRevealed(pf, !PasswordField_isRevealed(pf));
}

static fn pfObservedChange([[maybe_unused]] TextInput *ti, string text, any ud)
{
    PasswordField *pf = (PasswordField*) ud;
    if (!pf)
        return;

    PasswordFieldChangeFn cb = pfOnChangeFn(pf);
    if (cb)
        cb(pf, text, pfOnChangeUd(pf));
}

static fn pfObservedSubmit([[maybe_unused]] TextInput *ti, string text, any ud)
{
    PasswordField *pf = (PasswordField*) ud;
    if (!pf)
        return;

    PasswordFieldSubmitFn cb = pfOnSubmitFn(pf);
    if (cb)
        cb(pf, text, pfOnSubmitUd(pf));
}

static fn pfLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    PasswordField *pf = (PasswordField*) ud;
    if (!pf)
        return;

    pfSyncButtonLayout(pf, resolvedRect.width, resolvedRect.height);
    TextInput_onResolveLayout(pfBaseMut(pf), resolvedRect);
}

static fn pfCleanupHook([[maybe_unused]] Panel *panel, any ud)
{
    PasswordField *pf = (PasswordField*) ud;
    if (pf)
        TextInput_cleanup(pfBaseMut(pf));
}

static PasswordField *PasswordField_init(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : PF_DEFAULT_W;
    f32 h = (isfinite(height) && height > 0.0f) ? height : PF_DEFAULT_H;

    PasswordField *pf = (PasswordField*) MemoryArena_alloc(Darling_arena(), 0, sizeof(PasswordField));
    if (!pf)
        return nullptr;

    memset(pf, 0, sizeof(PasswordField));
    TextInput *ti = pfBaseMut(pf);
    Panel *p = TextInput_panel(ti);

    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = pf;
    handler.kind = PANEL_KIND_PANEL;

    if (!TextInput_initInPlace(ti, TEXT_INPUT_SINGLE, w, h, handler)) {
        MemoryArena_free(Darling_arena(), pf);
        return nullptr;
    }

    (Panel_setOnCleanup)(p, pfCleanupHook, pf);

    Button *btn = Button("Show", PF_BTN_W, 24.0f);
    if (!btn || !(Panel_add)(p, Button_panel(btn))) {
        Button_destroy(btn);
        Panel_destroy(p);
        return nullptr;
    }

    Button_setFont(btn, "Helvetica Neue", 12.0f, true);
    Button_setColors(btn,
                     Theme_color(THEME_COLOR_SURFACE_ALT),
                     Theme_color(THEME_COLOR_BORDER),
                     Theme_color(THEME_COLOR_ACCENT));
    Button_setBorderColors(btn, Theme_color(THEME_COLOR_BORDER), Theme_color(THEME_COLOR_ACCENT), 1.0f);
    Button_setTextColor(btn, Theme_color(THEME_COLOR_TEXT));
    (Panel_setRadius)(Button_panel(btn), 6.0f);
    Button_onClick(btn, pfOnRevealClick, pf);

    pfSetRevealBtnField(pf, btn);
    TextInput_setMasked(ti, true);
    TextInput_setPlaceholder(ti, "Password");
    TextInput_setObserver(ti, pfObservedChange, pfObservedSubmit, nullptr, pf);
    (Panel_setOnLayout)(p, pfLayoutHook, pf);

    pfSyncButtonLayout(pf, w, h);
    return pf;
}

;;CONSTRUCTOR
PasswordField *PasswordField_0()
{
    return PasswordField_init(PF_DEFAULT_W, PF_DEFAULT_H);
}

;;CONSTRUCTOR
PasswordField *PasswordField_2(f32 width, f32 height)
{
    return PasswordField_init(width, height);
}

;;DECONSTRUCT
fn PasswordField_destroy(PasswordField *pf)
{
    if (!pf)
        return;

    Panel *p = PasswordField_panel(pf);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

Panel *PasswordField_panel(const PasswordField *pf)
{
    return TextInput_panel(pfBaseConst(pf));
}

fn PasswordField_setText(PasswordField *pf, string text)
{
    TextInput_setText(pfBaseMut(pf), text);
}

string PasswordField_text(const PasswordField *pf)
{
    return TextInput_text(pfBaseConst(pf));
}

fn PasswordField_setPlaceholder(PasswordField *pf, string placeholder)
{
    TextInput_setPlaceholder(pfBaseMut(pf), placeholder);
}

fn PasswordField_setRevealed(PasswordField *pf, bool revealed)
{
    if (!pf)
        return;

    TextInput_setMasked(pfBaseMut(pf), !revealed);
    Button *btn = pfRevealBtnField(pf);
    if (btn)
        Button_setText(btn, revealed ? "Hide" : "Show");
}

bool PasswordField_isRevealed(const PasswordField *pf)
{
    if (!pf)
        return false;

    return !TextInput_isMasked(pfBaseConst(pf));
}

fn PasswordField_setError(PasswordField *pf, bool err)
{
    TextInput_setError(pfBaseMut(pf), err);
}

bool PasswordField_hasError(const PasswordField *pf)
{
    return TextInput_hasError(pfBaseConst(pf));
}

fn PasswordField_setReadOnly(PasswordField *pf, bool ro)
{
    TextInput_setReadOnly(pfBaseMut(pf), ro);
}

bool PasswordField_isReadOnly(const PasswordField *pf)
{
    return TextInput_isReadOnly(pfBaseConst(pf));
}

fn PasswordField_onChange(PasswordField *pf, PasswordFieldChangeFn cb, any userdata)
{
    pfSetOnChangeFields(pf, cb, userdata);
}

fn PasswordField_onSubmit(PasswordField *pf, PasswordFieldSubmitFn cb, any userdata)
{
    pfSetOnSubmitFields(pf, cb, userdata);
}
