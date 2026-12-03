#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/toast_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define TOAST_MIN_HEIGHT    58.0f
#define TOAST_PAD_Y         10.0f
#define TOAST_TEXT_X        22.0f
#define TOAST_ACCENT_W      4.0f
#define TOAST_CLOSE_SIZE    22.0f
#define TOAST_BG_RGBA       0x161B26F5u
#define TOAST_BORDER_RGBA   0x334155FFu
#define TOAST_TITLE_RGBA    0xF1F5F9FFu
#define TOAST_MSG_RGBA      0xCBD5E1FFu
#define TOAST_SHADOW_RGBA   0x00000080u

_Static_assert(offsetof(ToastData, base) == 0, "Toast must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Toast ============================================================================
 * Non-modal notification card widget embedding Panel at offset 0. Renders a
 * colored left accent bar, headline and wrapped body Labels, and an optional
 * dismiss 'x' Button, with owner-stepped auto-dismiss timing.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Toast (overlay/toast.c)
 * ============================================================================
 * Notification card Panel with semantic variant colors, optional close button,
 * and elapsed countdown timer.
 *
 * --CONSTANTS----------------------------
 * public   TOAST_DEFAULT_WIDTH    default card width (340.0f)
 * public   TOAST_DEFAULT_DURATION default auto-dismiss timeout (4.0f)
 * private  TOAST_MIN_HEIGHT       minimum card height (58.0f)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded card Panel at offset 0
 * private  Panel accentBar       owns left accent bar Panel, 1:1
 * private  Label titleLabel      owns title Label, 1:1
 * private  Label messageLabel    owns body message Label, 1:1
 * private  Button dismissButton  owns dismiss 'x' Button, 1:1
 * private  ToastVariant variant   semantic variant
 * private  f32 width              card width
 * private  f32 durationSec        auto-dismiss timeout in seconds
 * private  f32 elapsedSec         elapsed active time in seconds
 * private  bool dismissible       true if close button is visible
 * private  bool dismissed         true once dismissed or expired
 * private  bool managedByStack    true when ticked by ToastStack private  utf8 title[]           NUL-terminated title text
 * private  utf8 message[]         NUL-terminated message text
 * private  ToastDismissFn onDismissCb optional dismiss callback
 * private  any onDismissUd        dismiss callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Toast_2(title, msg)    info Toast at default width
 * public   Toast_3(t, m, var)     variant Toast at default width
 * public   Toast_4(t, m, var, w)  variant Toast at explicit width
 *
 * --FUNCTIONS----------------------------
 * public   Toast_destroy          destroys detached Toast and child widgets
 * public   Toast_dismiss          marks dismissed and fires onDismiss callback
 * public   Toast_step             advances auto-dismiss timer
 * private  toastVariantColor      maps ToastVariant to RGBA8 accent color
 * private  toastCopyText          bounded string copy helper
 * private  toastSyncLayout        sizes and positions accent, labels, and button
 * private  toastOnCloseClick      ButtonClickFn dismissing Toast private  toastLayoutHook        PanelLayoutFn keeping layout aligned
 * private  toastTickHook          PanelTickFn for standalone auto-dismiss
 *
 * --GETTERS------------------------------
 * public   Toast_panel            returns base Panel pointer
 * public   Toast_variant          returns active ToastVariant
 * public   Toast_title            returns title string
 * public   Toast_message          returns message string
 * public   Toast_duration         returns auto-dismiss timeout
 * public   Toast_remaining        returns remaining timeout seconds
 * public   Toast_isDismissible    returns dismissible flag
 * public   Toast_isDismissed      returns dismissed flag
 *
 * --SETTERS------------------------------
 * public   Toast_setVariant       updates variant and accent color
 * public   Toast_setTitle         updates title text and layout
 * public   Toast_setMessage       updates message text and layout
 * public   Toast_setDuration      sets auto-dismiss timeout
 * public   Toast_setDismissible   toggles 'x' button visibility
 * public   Toast_onDismiss        registers dismiss callback
 * public   Toast_setManagedByStack sets stack-managed flag
 * ============================================================================
 */

;;GETTER
Panel Toast_panel(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = t.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Toast_accentField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).accentBar;
}

;;SETTER
static fn Toast_setAccentField(Toast t, Panel bar)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).accentBar = bar;
}

;;GETTER
static Label Toast_titleLabelField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn Toast_setTitleLabelField(Toast t, Label lbl)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).titleLabel = lbl;
}

;;GETTER
static Label Toast_msgLabelField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).messageLabel;
}

;;SETTER
static fn Toast_setMsgLabelField(Toast t, Label lbl)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).messageLabel = lbl;
}

;;GETTER
static Button Toast_dismissBtnField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).dismissButton;
}

;;SETTER
static fn Toast_setDismissBtnField(Toast t, Button btn)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).dismissButton = btn;
}

;;GETTER
ToastVariant Toast_variant(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return TOAST_INFO;

    return (*d).variant;
}

;;SETTER
static fn Toast_setVariantField(Toast t, ToastVariant variant)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).variant = variant;
}

;;GETTER
static f32 Toast_widthField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return TOAST_DEFAULT_WIDTH;

    return (*d).width;
}

;;SETTER
static fn Toast_setWidthField(Toast t, f32 width)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).width = width;
}

;;GETTER
f32 Toast_duration(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).durationSec;
}

;;SETTER
static fn Toast_setDurationField(Toast t, f32 sec)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).durationSec = sec;
}

;;GETTER
static f32 Toast_elapsedField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).elapsedSec;
}

;;SETTER
static fn Toast_setElapsedField(Toast t, f32 sec)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).elapsedSec = sec;
}

;;GETTER
bool Toast_isDismissible(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dismissible;
}

;;SETTER
static fn Toast_setDismissibleField(Toast t, bool dismissible)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).dismissible = dismissible;
}

;;GETTER
bool Toast_isDismissed(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dismissed;
}

;;SETTER
static fn Toast_setDismissedField(Toast t, bool dismissed)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).dismissed = dismissed;
}

;;GETTER
static bool Toast_managedField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).managedByStack;
}

;;SETTER
fn Toast_setManagedByStack(Toast t, bool managed)
{
    ToastData *d = t.pointer;
    if (d && d != FREED)
        (*d).managedByStack = managed;
}

;;GETTER
string Toast_title(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;GETTER
static utf8 *Toast_titleBufMut(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).title;
}

;;GETTER
string Toast_message(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).message;
}

;;GETTER
static utf8 *Toast_messageBufMut(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).message;
}

static fn toastCopyText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0;
}

;;GETTER
static ToastDismissFn Toast_onDismissFnField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onDismissCb;
}

;;GETTER
static any Toast_onDismissUdField(Toast t)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onDismissUd;
}

;;SETTER
fn Toast_onDismiss(Toast t, ToastDismissFn cb, any userdata)
{
    ToastData *d = t.pointer;
    if (!d || d == FREED)
        return;

    (*d).onDismissCb = cb;
    (*d).onDismissUd = userdata;
}

/**
 * Resolves the RGBA8 accent bar color for a ToastVariant.
 * @param variant semantic variant
 * @return packed RGBA8 color
 */
static u32 toastVariantColor(ToastVariant variant)
{
    switch (variant) {
        case TOAST_SUCCESS:
            return 0x34D399FFu;
        case TOAST_WARNING:
            return 0xFBBF24FFu;
        case TOAST_ERROR:
            return 0xF43F5EFFu;
        default:
            return 0x38BDF8FFu;
    }
}

/**
 * Recomputes label wrapping, card height, and child positions.
 * @param t      toast instance
 * @param targetW target width in Frame units (<= 0 uses configured width)
 */
static fn toastSyncLayout(Toast t, f32 targetW)
{
    if (!t.pointer)
        return;

    Panel base = Toast_panel(t);
    f32 w = targetW > 0.0f ? targetW : Toast_widthField(t);
    if (w <= 0.0f)
        w = TOAST_DEFAULT_WIDTH;

    f32 rightPad = Toast_isDismissible(t) ? 38.0f : 14.0f;
    f32 textMaxW = w - TOAST_TEXT_X - rightPad;
    if (textMaxW < 60.0f)
        textMaxW = 60.0f;

    Label tl = Toast_titleLabelField(t);
    Label ml = Toast_msgLabelField(t);
    f32 curY = TOAST_PAD_Y;

    if (tl.pointer) {
        Label_setMaxWidth(tl, textMaxW);
        Label_setOffset(tl, TOAST_TEXT_X, curY);
        f32 th = Label_height(tl);
        if (th <= 0.0f)
            th = 18.0f;
        curY += th + 4.0f;
    }

    if (ml.pointer && Toast_message(t)[0] != '\0') {
        Label_setVisible(ml, true);
        Label_setMaxWidth(ml, textMaxW);
        Label_setOffset(ml, TOAST_TEXT_X, curY);
        f32 mh = Label_height(ml);
        if (mh <= 0.0f)
            mh = 16.0f;
        curY += mh + TOAST_PAD_Y;
    } else {
        if (ml.pointer)
            Label_setVisible(ml, false);
        curY += TOAST_PAD_Y;
    }

    if (curY < TOAST_MIN_HEIGHT)
        curY = TOAST_MIN_HEIGHT;

    (Panel_setSize)(base, w, curY);

    Panel bar = Toast_accentField(t);
    if (bar.pointer) {
        (Panel_setLocation)(bar, 8.0f, 8.0f);
        (Panel_setSize)(bar, TOAST_ACCENT_W, curY - 16.0f);
    }

    Button btn = Toast_dismissBtnField(t);
    if (btn.pointer) {
        Panel bp = Button_panel(btn);
        (Panel_setLocation)(bp, w - TOAST_CLOSE_SIZE - 8.0f, 8.0f);
        (Panel_setVisible)(bp, Toast_isDismissible(t));
    }
}

static fn toastOnCloseClick(Button button, any userdata)
{
    (discard) button;
    Toast t = Toast_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = (ToastData*) userdata;
    if (t.pointer)
        Toast_dismiss(t);
}

static fn toastLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    Toast t = Toast_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = (ToastData*) userdata;
    if (!t.pointer || resolvedRect.width <= 0.0f)
        return;

    if (fabsf(resolvedRect.width - Toast_widthField(t)) > 0.5f) {
        Toast_setWidthField(t, resolvedRect.width);
        toastSyncLayout(t, resolvedRect.width);
    }
}

static bool toastTickHook(Panel panel, f32 dtSeconds, any userdata)
{
    (discard) panel;
    Toast t = Toast_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = (ToastData*) userdata;
    if (!t.pointer || Toast_managedField(t) || Toast_isDismissed(t))
        return false;

    if (Toast_step(t, dtSeconds)) {
        (Panel_setVisible)(Toast_panel(t), false);
        return true;
    }

    return false;
}

;;CONSTRUCTOR
Toast Toast_4(string title, string message, ToastVariant variant, f32 width)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : TOAST_DEFAULT_WIDTH;

    ToastData *d = (ToastData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ToastData));
    if (!d)
        return Toast_zero();

    memset(d, 0, sizeof(ToastData));
    Toast t = Toast_zero();
    t.id = TYPE_BYTE_ARRAY;
    t.pointer = d;
    Toast_setWidthField(t, w);
    Toast_setVariantField(t, variant);
    Toast_setDurationField(t, TOAST_DEFAULT_DURATION);
    Toast_setDismissibleField(t, true);
    toastCopyText(Toast_titleBufMut(t), TOAST_TITLE_CAP, title ? title : "");
    toastCopyText(Toast_messageBufMut(t), TOAST_MESSAGE_CAP, message ? message : "");

    Panel base = Toast_panel(t);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = t.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, TOAST_MIN_HEIGHT, handler)) {
        MemoryArena_free(Darling_arena(), t.pointer);
        return Toast_zero();
    }

    Panel bar = Panel(TOAST_ACCENT_W, TOAST_MIN_HEIGHT - 16.0f);
    Label tl = Label(Toast_title(t), TOAST_TITLE_RGBA);
    Label ml = Label(Toast_message(t), TOAST_MSG_RGBA);
    Button btn = Button("x", TOAST_CLOSE_SIZE, TOAST_CLOSE_SIZE);

    if (!bar.pointer || !tl.pointer || !ml.pointer || !btn.pointer) {
        Button_destroy(&btn);
        Label_destroy(&ml);
        Label_destroy(&tl);
        Panel_destroy(&bar);
        Panel_destroy(&base);
        return Toast_zero();
    }

    (Panel_setBackground)(base, TOAST_BG_RGBA);
    (Panel_setBorder)(base, TOAST_BORDER_RGBA, 1.0f);
    (Panel_setRadius)(base, 10.0f);
    (Panel_setShadow)(base, 0.0f, 6.0f, 16.0f, TOAST_SHADOW_RGBA);

    (Panel_setBackground)(bar, toastVariantColor(variant));
    (Panel_setRadius)(bar, 2.0f);
    (Panel_setPointerEvents)(bar, PANEL_POINTER_NONE);

    Label_setFont(tl, "Helvetica Neue", 13.5f, true);
    Label_setWrap(tl, LABEL_WRAP_WORD);
    Label_setFont(ml, "Helvetica Neue", 12.5f, false);
    Label_setWrap(ml, LABEL_WRAP_WORD);

    Button_setFontSize(btn, 12.0f);
    Button_setColors(btn, 0x00000000u, 0x334155AAu, 0x475569FFu);
    Button_setBorderColors(btn, 0x00000000u, 0x00000000u, 0.0f);
    Button_setTextColor(btn, 0x94A3B8FFu);
    (Panel_setRadius)(Button_panel(btn), 6.0f);
    Button_onClick(btn, toastOnCloseClick, t.pointer);

    if (!(Panel_add)(base, bar) || !(Panel_addLabel)(base, tl) ||
        !(Panel_addLabel)(base, ml) || !(Panel_add)(base, Button_panel(btn))) {
        Button_destroy(&btn);
        Label_destroy(&ml);
        Label_destroy(&tl);
        Panel_destroy(&bar);
        Panel_destroy(&base);
        return Toast_zero();
    }

    Toast_setAccentField(t, bar);
    Toast_setTitleLabelField(t, tl);
    Toast_setMsgLabelField(t, ml);
    Toast_setDismissBtnField(t, btn);

    Panel_setOnLayout(base, toastLayoutHook, t.pointer);
    Panel_onTick(base, toastTickHook, t.pointer);
    toastSyncLayout(t, w);
    return t;
}

;;CONSTRUCTOR
Toast Toast_3(string title, string message, ToastVariant variant)
{
    return Toast_4(title, message, variant, TOAST_DEFAULT_WIDTH);
}

;;CONSTRUCTOR
Toast Toast_2(string title, string message)
{
    return Toast_4(title, message, TOAST_INFO, TOAST_DEFAULT_WIDTH);
}

;;DECONSTRUCT
fn Toast_destroy(Toast *t)
{
    if (!t)
        return;

    Panel base = Toast_panel(*t);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

fn Toast_setVariant(Toast t, ToastVariant variant)
{
    if (!t.pointer)
        return;

    Toast_setVariantField(t, variant);
    Panel bar = Toast_accentField(t);
    if (bar.pointer)
        (Panel_setBackground)(bar, toastVariantColor(variant));
}

fn Toast_setTitle(Toast t, string title)
{
    if (!t.pointer)
        return;

    toastCopyText(Toast_titleBufMut(t), TOAST_TITLE_CAP, title ? title : "");
    Label tl = Toast_titleLabelField(t);
    if (tl.pointer)
        Label_setText(tl, Toast_title(t));

    toastSyncLayout(t, Toast_widthField(t));
}

fn Toast_setMessage(Toast t, string message)
{
    if (!t.pointer)
        return;

    toastCopyText(Toast_messageBufMut(t), TOAST_MESSAGE_CAP, message ? message : "");
    Label ml = Toast_msgLabelField(t);
    if (ml.pointer)
        Label_setText(ml, Toast_message(t));

    toastSyncLayout(t, Toast_widthField(t));
}

fn Toast_setDuration(Toast t, f32 seconds)
{
    if (!t.pointer)
        return;

    f32 d = isfinite(seconds) ? seconds : TOAST_DEFAULT_DURATION;
    if (d < 0.0f)
        d = 0.0f;

    Toast_setDurationField(t, d);
    Toast_setElapsedField(t, 0.0f);
}

f32 Toast_remaining(Toast t)
{
    if (!t.pointer || Toast_isDismissed(t))
        return 0.0f;

    f32 dur = Toast_duration(t);
    if (dur <= 0.0f)
        return 0.0f;

    f32 rem = dur - Toast_elapsedField(t);
    return rem > 0.0f ? rem : 0.0f;
}

fn Toast_setDismissible(Toast t, bool dismissible)
{
    if (!t.pointer)
        return;

    Toast_setDismissibleField(t, dismissible);
    toastSyncLayout(t, Toast_widthField(t));
}

fn Toast_dismiss(Toast t)
{
    if (!t.pointer || Toast_isDismissed(t))
        return;

    Toast_setDismissedField(t, true);
    ToastDismissFn cb = Toast_onDismissFnField(t);
    if (cb)
        cb(t, Toast_onDismissUdField(t));
}

bool Toast_step(Toast t, f32 dtSeconds)
{
    if (!t.pointer)
        return false;

    if (Toast_isDismissed(t))
        return true;

    f32 dur = Toast_duration(t);
    if (dur <= 0.0f)
        return false;

    if (isfinite(dtSeconds) && dtSeconds > 0.0f) {
        f32 elapsed = Toast_elapsedField(t) + dtSeconds;
        Toast_setElapsedField(t, elapsed);
        if (elapsed >= dur) {
            Toast_dismiss(t);
            return true;
        }
    }

    return false;
}
