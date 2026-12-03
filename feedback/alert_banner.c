#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "feedback/alert_banner_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define ALERT_MIN_HEIGHT  64.0f
#define ALERT_PAD_Y       12.0f
#define ALERT_ACCENT_W    4.0f
#define ALERT_TEXT_X      42.0f
#define ALERT_ACTION_W    88.0f
#define ALERT_ACTION_H    28.0f
#define ALERT_CLOSE_SIZE  24.0f

_Static_assert(offsetof(AlertBannerData, base) == 0, "AlertBanner must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: AlertBanner ============================================================================
 * Inline semantic feedback banner widget embedding Panel at offset 0. Displays
 * variant-tinted surface/border/accent bar, badge indicator, headline and
 * wrapped message Labels, optional action Button, and optional dismiss Button.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: AlertBanner (feedback/alert_banner.c)
 * ============================================================================
 * Semantic inline notification banner with variant styling, optional action
 * trigger, and optional dismissal control.
 *
 * --CONSTANTS----------------------------
 * public   ALERT_BANNER_DEFAULT_WIDTH default width (420.0f)
 * private  ALERT_MIN_HEIGHT           minimum banner height (64.0f)
 *
 * --FIELDS-------------------------------
 * public   Panel base                 embedded banner Panel at offset 0
 * private  Panel accentBar           owns left accent bar Panel, 1:1
 * private  Label badgeLabel          owns semantic badge Label, 1:1
 * private  Label titleLabel          owns headline Label, 1:1
 * private  Label messageLabel        owns wrapped body Label, 1:1
 * private  Button actionButton       owns optional action Button, 1:1
 * private  Button dismissButton      owns dismiss 'x' Button, 1:1
 * private  AlertVariant variant       semantic AlertVariant
 * private  f32 width                  configured banner width
 * private  bool dismissible           dismiss button visibility flag
 * private  bool hasAction             action button active flag
 * private  bool dismissed             true once dismissed
 * private  utf8 title[]               NUL-terminated title text
 * private  utf8 message[]             NUL-terminated message text
 * private  utf8 actionLabel[]         NUL-terminated action text
 * private  AlertBannerActionFn onActionCb  action callback
 * private  any onActionUd             action userdata
 * private  AlertBannerDismissFn onDismissCb dismiss callback
 * private  any onDismissUd            dismiss userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   AlertBanner_3(v, t, m)     default-width AlertBanner public   AlertBanner_4(v, t, m, w)  explicit-width AlertBanner * --FUNCTIONS----------------------------
 * public   AlertBanner_destroy        destroys detached AlertBanner public   AlertBanner_clearAction    clears and hides action Button public   AlertBanner_dismiss        hides banner and fires onDismiss
 * public   AlertBanner_onResolveLayout updates child positions on resize
 * private  alertCopyBounded           copies string into bounded utf8 buffer
 * private  alertApplyTheme            applies variant colors and badge text
 * private  alertSyncLayout            computes wrapped height and child frames
 * private  alertOnActionClick         ButtonClickFn invoking onActionCb
 * private  alertOnDismissClick        ButtonClickFn invoking AlertBanner_dismiss
 * private  alertLayoutHook            PanelLayoutFn forwarding layout sync
 *
 * --GETTERS------------------------------
 * public   AlertBanner_panel          returns base Panel pointer
 * public   AlertBanner_variant        returns active AlertVariant
 * public   AlertBanner_title          returns title string
 * public   AlertBanner_message        returns message string
 * public   AlertBanner_isDismissible  returns dismissible flag
 * public   AlertBanner_isDismissed    returns dismissed flag
 *
 * --SETTERS------------------------------
 * public   AlertBanner_setVariant     updates variant styling
 * public   AlertBanner_setTitle       updates title text and layout
 * public   AlertBanner_setMessage     updates message text and layout
 * public   AlertBanner_setDismissible toggles dismiss Button visibility
 * public   AlertBanner_setAction      sets action Button label and callback
 * public   AlertBanner_onDismiss      registers dismiss callback
 * ============================================================================
 */

;;GETTER
Panel AlertBanner_panel(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ab.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel AlertBanner_accentField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).accentBar;
}

;;SETTER
static fn AlertBanner_setAccentField(AlertBanner ab, Panel bar)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).accentBar = bar;
}

;;GETTER
static Label AlertBanner_badgeField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).badgeLabel;
}

;;SETTER
static fn AlertBanner_setBadgeField(AlertBanner ab, Label lbl)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).badgeLabel = lbl;
}

;;GETTER
static Label AlertBanner_titleLabelField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn AlertBanner_setTitleLabelField(AlertBanner ab, Label lbl)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).titleLabel = lbl;
}

;;GETTER
static Label AlertBanner_msgLabelField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).messageLabel;
}

;;SETTER
static fn AlertBanner_setMsgLabelField(AlertBanner ab, Label lbl)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).messageLabel = lbl;
}

;;GETTER
static Button AlertBanner_actionBtnField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).actionButton;
}

;;SETTER
static fn AlertBanner_setActionBtnField(AlertBanner ab, Button btn)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).actionButton = btn;
}

;;GETTER
static Button AlertBanner_dismissBtnField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).dismissButton;
}

;;SETTER
static fn AlertBanner_setDismissBtnField(AlertBanner ab, Button btn)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).dismissButton = btn;
}

;;GETTER
AlertVariant AlertBanner_variant(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return ALERT_INFO;

    return (*d).variant;
}

;;SETTER
static fn AlertBanner_setVariantField(AlertBanner ab, AlertVariant variant)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).variant = variant;
}

;;GETTER
static f32 AlertBanner_widthField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return ALERT_BANNER_DEFAULT_WIDTH;

    return (*d).width;
}

;;SETTER
static fn AlertBanner_setWidthField(AlertBanner ab, f32 width)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).width = width;
}

;;GETTER
bool AlertBanner_isDismissible(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dismissible;
}

;;SETTER
static fn AlertBanner_setDismissibleField(AlertBanner ab, bool dismissible)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).dismissible = dismissible;
}

;;GETTER
static bool AlertBanner_hasActionField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasAction;
}

;;SETTER
static fn AlertBanner_setHasActionField(AlertBanner ab, bool hasAction)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).hasAction = hasAction;
}

;;GETTER
bool AlertBanner_isDismissed(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dismissed;
}

;;SETTER
static fn AlertBanner_setDismissedField(AlertBanner ab, bool dismissed)
{
    AlertBannerData *d = ab.pointer;
    if (d && d != FREED)
        (*d).dismissed = dismissed;
}

;;GETTER
string AlertBanner_title(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;GETTER
string AlertBanner_message(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).message;
}

;;GETTER
static string AlertBanner_actionLabelField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).actionLabel;
}

;;GETTER
static utf8 *AlertBanner_titleBufMut(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).title;
}

;;GETTER
static utf8 *AlertBanner_messageBufMut(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).message;
}

;;GETTER
static utf8 *AlertBanner_actionBufMut(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).actionLabel;
}

;;GETTER
static AlertBannerActionFn AlertBanner_onActionFnField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onActionCb;
}

;;GETTER
static any AlertBanner_onActionUdField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onActionUd;
}

;;SETTER
static fn AlertBanner_setActionFields(AlertBanner ab, AlertBannerActionFn cb, any ud)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return;

    (*d).onActionCb = cb;
    (*d).onActionUd = ud;
}

;;GETTER
static AlertBannerDismissFn AlertBanner_onDismissFnField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onDismissCb;
}

;;GETTER
static any AlertBanner_onDismissUdField(AlertBanner ab)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onDismissUd;
}

;;SETTER
fn AlertBanner_onDismiss(AlertBanner ab, AlertBannerDismissFn cb, any userdata)
{
    AlertBannerData *d = ab.pointer;
    if (!d || d == FREED)
        return;

    (*d).onDismissCb = cb;
    (*d).onDismissUd = userdata;
}

static fn alertCopyBounded(utf8 *dst, bytes cap, string src)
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

static fn alertApplyTheme(AlertBanner ab)
{
    if (!ab.pointer)
        return;

    AlertVariant v = AlertBanner_variant(ab);
    u32 bg = 0x16263EFFu;
    u32 border = 0x38BDF888u;
    u32 accent = 0x38BDF8FFu;
    string badge = "i";

    if (v == ALERT_SUCCESS) {
        bg = 0x122B24FFu;
        border = 0x34D39988u;
        accent = 0x34D399FFu;
        badge = "+";
    } else if (v == ALERT_WARNING) {
        bg = 0x2D2312FFu;
        border = 0xFBBF2488u;
        accent = 0xFBBF24FFu;
        badge = "!";
    } else if (v == ALERT_ERROR) {
        bg = 0x2F151EFFu;
        border = 0xF43F5E88u;
        accent = 0xF43F5EFFu;
        badge = "!";
    }

    Panel base = AlertBanner_panel(ab);
    (Panel_setBackground)(base, bg);
    (Panel_setBorder)(base, border, 1.0f);

    Panel bar = AlertBanner_accentField(ab);
    if (bar.pointer)
        (Panel_setBackground)(bar, accent);

    Label badgeLbl = AlertBanner_badgeField(ab);
    if (badgeLbl.pointer) {
        Label_setText(badgeLbl, badge);
        Label_setColor(badgeLbl, accent);
    }

    Button act = AlertBanner_actionBtnField(ab);
    if (act.pointer)
        Button_setBorderColors(act, border, accent, 1.0f);
}

static fn alertSyncLayout(AlertBanner ab, f32 targetW)
{
    if (!ab.pointer)
        return;

    Panel base = AlertBanner_panel(ab);
    f32 w = targetW > 0.0f ? targetW : AlertBanner_widthField(ab);
    if (w <= 0.0f)
        w = ALERT_BANNER_DEFAULT_WIDTH;

    bool hasAct = AlertBanner_hasActionField(ab);
    bool hasDismiss = AlertBanner_isDismissible(ab);
    f32 rightSpace = 14.0f;
    if (hasDismiss)
        rightSpace += ALERT_CLOSE_SIZE + 8.0f;

    if (hasAct)
        rightSpace += ALERT_ACTION_W + 10.0f;

    f32 textMaxW = w - ALERT_TEXT_X - rightSpace;
    if (textMaxW < 80.0f)
        textMaxW = 80.0f;

    Label tl = AlertBanner_titleLabelField(ab);
    Label ml = AlertBanner_msgLabelField(ab);
    f32 curY = ALERT_PAD_Y;

    if (tl.pointer) {
        Label_setMaxWidth(tl, textMaxW);
        Label_setOffset(tl, ALERT_TEXT_X, curY);
        f32 th = Label_height(tl);
        if (th <= 0.0f)
            th = 18.0f;
        curY += th + 4.0f;
    }

    if (ml.pointer && AlertBanner_message(ab)[0] != '\0') {
        Label_setVisible(ml, true);
        Label_setMaxWidth(ml, textMaxW);
        Label_setOffset(ml, ALERT_TEXT_X, curY);
        f32 mh = Label_height(ml);
        if (mh <= 0.0f)
            mh = 16.0f;
        curY += mh + ALERT_PAD_Y;
    } else {
        if (ml.pointer)
            Label_setVisible(ml, false);
        curY += ALERT_PAD_Y;
    }

    if (curY < ALERT_MIN_HEIGHT)
        curY = ALERT_MIN_HEIGHT;

    (Panel_setSize)(base, w, curY);

    Panel bar = AlertBanner_accentField(ab);
    if (bar.pointer) {
        (Panel_setLocation)(bar, 8.0f, 8.0f);
        (Panel_setSize)(bar, ALERT_ACCENT_W, curY - 16.0f);
    }

    Label badge = AlertBanner_badgeField(ab);
    if (badge.pointer)
        Label_setOffset(badge, 20.0f, ALERT_PAD_Y);

    f32 cursorRight = w - 10.0f;
    Button dismissBtn = AlertBanner_dismissBtnField(ab);
    if (dismissBtn.pointer) {
        Panel dp = Button_panel(dismissBtn);
        (Panel_setVisible)(dp, hasDismiss);
        if (hasDismiss) {
            cursorRight -= ALERT_CLOSE_SIZE;
            (Panel_setLocation)(dp, cursorRight, (curY - ALERT_CLOSE_SIZE) * 0.5f);
            cursorRight -= 8.0f;
        }
    }

    Button actBtn = AlertBanner_actionBtnField(ab);
    if (actBtn.pointer) {
        Panel ap = Button_panel(actBtn);
        (Panel_setVisible)(ap, hasAct);
        if (hasAct) {
            cursorRight -= ALERT_ACTION_W;
            (Panel_setLocation)(ap, cursorRight, (curY - ALERT_ACTION_H) * 0.5f);
        }
    }
}

static fn alertOnActionClick(Button button, any userdata)
{
    (discard) button;
    AlertBanner ab = AlertBanner_zero();
    ab.id = TYPE_BYTE_ARRAY;
    ab.pointer = (AlertBannerData*) userdata;
    if (!ab.pointer)
        return;

    AlertBannerActionFn cb = AlertBanner_onActionFnField(ab);
    if (cb)
        cb(ab, AlertBanner_onActionUdField(ab));
}

static fn alertOnDismissClick(Button button, any userdata)
{
    (discard) button;
    AlertBanner ab = AlertBanner_zero();
    ab.id = TYPE_BYTE_ARRAY;
    ab.pointer = (AlertBannerData*) userdata;
    if (ab.pointer)
        AlertBanner_dismiss(ab);
}

static fn alertLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    AlertBanner ab = AlertBanner_zero();
    ab.id = TYPE_BYTE_ARRAY;
    ab.pointer = (AlertBannerData*) userdata;
    if (ab.pointer)
        AlertBanner_onResolveLayout(ab, resolvedRect);
}

;;CONSTRUCTOR
AlertBanner AlertBanner_4(AlertVariant variant, string title, string message, f32 width)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : ALERT_BANNER_DEFAULT_WIDTH;

    AlertBannerData *d = (AlertBannerData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(AlertBannerData));
    if (!d)
        return AlertBanner_zero();

    memset(d, 0, sizeof(AlertBannerData));
    AlertBanner ab = AlertBanner_zero();
    ab.id = TYPE_BYTE_ARRAY;
    ab.pointer = d;
    AlertBanner_setVariantField(ab, variant);
    AlertBanner_setWidthField(ab, w);
    AlertBanner_setDismissibleField(ab, true);
    alertCopyBounded(AlertBanner_titleBufMut(ab), ALERT_BANNER_TITLE_CAP, title ? title : "");
    alertCopyBounded(AlertBanner_messageBufMut(ab), ALERT_BANNER_MESSAGE_CAP, message ? message : "");

    Panel base = AlertBanner_panel(ab);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = ab.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, ALERT_MIN_HEIGHT, handler)) {
        MemoryArena_free(Darling_arena(), ab.pointer);
        return AlertBanner_zero();
    }

    Panel bar = Panel(ALERT_ACCENT_W, ALERT_MIN_HEIGHT - 16.0f);
    Label badge = Label("i", 0x38BDF8FFu);
    Label tl = Label(AlertBanner_title(ab), 0xF8FAFCFFu);
    Label ml = Label(AlertBanner_message(ab), 0xCBD5E1FFu);
    Button actBtn = Button("Action", ALERT_ACTION_W, ALERT_ACTION_H);
    Button dismissBtn = Button("x", ALERT_CLOSE_SIZE, ALERT_CLOSE_SIZE);

    if (!bar.pointer || !badge.pointer || !tl.pointer || !ml.pointer || !actBtn.pointer || !dismissBtn.pointer) {
        Button_destroy(&dismissBtn);
        Button_destroy(&actBtn);
        Label_destroy(&ml);
        Label_destroy(&tl);
        Label_destroy(&badge);
        Panel_destroy(&bar);
        Panel_destroy(&base);
        return AlertBanner_zero();
    }

    (Panel_setRadius)(base, 10.0f);
    (Panel_setRadius)(bar, 2.0f);
    (Panel_setPointerEvents)(bar, PANEL_POINTER_NONE);

    Label_setFont(badge, "Helvetica Neue", 15.0f, true);
    Label_setFont(tl, "Helvetica Neue", 14.0f, true);
    Label_setWrap(tl, LABEL_WRAP_WORD);
    Label_setFont(ml, "Helvetica Neue", 13.0f, false);
    Label_setWrap(ml, LABEL_WRAP_WORD);

    Button_setFontSize(actBtn, 12.0f);
    Button_setColors(actBtn, 0x1E293B88u, 0x334155CCu, 0x0F172AFFu);
    Button_setTextColor(actBtn, 0xF1F5F9FFu);
    (Panel_setRadius)(Button_panel(actBtn), 6.0f);
    (Panel_setVisible)(Button_panel(actBtn), false);
    Button_onClick(actBtn, alertOnActionClick, ab.pointer);

    Button_setFontSize(dismissBtn, 12.0f);
    Button_setColors(dismissBtn, 0x00000000u, 0x334155AAu, 0x475569FFu);
    Button_setBorderColors(dismissBtn, 0x00000000u, 0x00000000u, 0.0f);
    Button_setTextColor(dismissBtn, 0x94A3B8FFu);
    (Panel_setRadius)(Button_panel(dismissBtn), 6.0f);
    Button_onClick(dismissBtn, alertOnDismissClick, ab.pointer);

    if (!(Panel_add)(base, bar) || !(Panel_addLabel)(base, badge) ||
        !(Panel_addLabel)(base, tl) || !(Panel_addLabel)(base, ml) ||
        !(Panel_add)(base, Button_panel(actBtn)) ||
        !(Panel_add)(base, Button_panel(dismissBtn))) {
        Button_destroy(&dismissBtn);
        Button_destroy(&actBtn);
        Label_destroy(&ml);
        Label_destroy(&tl);
        Label_destroy(&badge);
        Panel_destroy(&bar);
        Panel_destroy(&base);
        return AlertBanner_zero();
    }

    AlertBanner_setAccentField(ab, bar);
    AlertBanner_setBadgeField(ab, badge);
    AlertBanner_setTitleLabelField(ab, tl);
    AlertBanner_setMsgLabelField(ab, ml);
    AlertBanner_setActionBtnField(ab, actBtn);
    AlertBanner_setDismissBtnField(ab, dismissBtn);

    Panel_setOnLayout(base, alertLayoutHook, ab.pointer);
    alertApplyTheme(ab);
    alertSyncLayout(ab, w);
    return ab;
}

;;CONSTRUCTOR
AlertBanner AlertBanner_3(AlertVariant variant, string title, string message)
{
    return AlertBanner_4(variant, title, message, ALERT_BANNER_DEFAULT_WIDTH);
}

;;DECONSTRUCT
fn AlertBanner_destroy(AlertBanner *ab)
{
    if (!ab)
        return;

    Panel base = AlertBanner_panel(*ab);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

fn AlertBanner_setVariant(AlertBanner ab, AlertVariant variant)
{
    if (!ab.pointer)
        return;

    AlertBanner_setVariantField(ab, variant);
    alertApplyTheme(ab);
}

fn (AlertBanner_setTitle)(AlertBanner ab, string title)
{
    if (!ab.pointer)
        return;

    alertCopyBounded(AlertBanner_titleBufMut(ab), ALERT_BANNER_TITLE_CAP, title ? title : "");
    Label tl = AlertBanner_titleLabelField(ab);
    if (tl.pointer)
        Label_setText(tl, AlertBanner_title(ab));

    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_setTitleArgs(AlertBanner ab, const PrintArg *args, bytes count)
{
    if (!ab.pointer)
        return;

    Label tl = AlertBanner_titleLabelField(ab);
    if (tl.pointer) {
        Label_setTextArgs(tl, args, count);
        alertCopyBounded(AlertBanner_titleBufMut(ab), ALERT_BANNER_TITLE_CAP, Label_text(tl));
    }
    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn (AlertBanner_setMessage)(AlertBanner ab, string message)
{
    if (!ab.pointer)
        return;

    alertCopyBounded(AlertBanner_messageBufMut(ab), ALERT_BANNER_MESSAGE_CAP, message ? message : "");
    Label ml = AlertBanner_msgLabelField(ab);
    if (ml.pointer)
        Label_setText(ml, AlertBanner_message(ab));

    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_setMessageArgs(AlertBanner ab, const PrintArg *args, bytes count)
{
    if (!ab.pointer)
        return;

    Label ml = AlertBanner_msgLabelField(ab);
    if (ml.pointer) {
        Label_setTextArgs(ml, args, count);
        alertCopyBounded(AlertBanner_messageBufMut(ab), ALERT_BANNER_MESSAGE_CAP, Label_text(ml));
    }
    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_setDismissible(AlertBanner ab, bool dismissible)
{
    if (!ab.pointer)
        return;

    AlertBanner_setDismissibleField(ab, dismissible);
    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_setAction(AlertBanner ab, string label,
                         AlertBannerActionFn cb, any userdata)
{
    if (!ab.pointer)
        return;

    if (!label || label[0] == '\0') {
        AlertBanner_clearAction(ab);
        return;
    }

    alertCopyBounded(AlertBanner_actionBufMut(ab), ALERT_BANNER_ACTION_CAP, label);
    AlertBanner_setActionFields(ab, cb, userdata);
    AlertBanner_setHasActionField(ab, true);

    Button act = AlertBanner_actionBtnField(ab);
    if (act.pointer)
        Button_setText(act, AlertBanner_actionLabelField(ab));

    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_clearAction(AlertBanner ab)
{
    if (!ab.pointer)
        return;

    alertCopyBounded(AlertBanner_actionBufMut(ab), ALERT_BANNER_ACTION_CAP, "");
    AlertBanner_setActionFields(ab, nullptr, nullptr);
    AlertBanner_setHasActionField(ab, false);
    alertSyncLayout(ab, AlertBanner_widthField(ab));
}

fn AlertBanner_dismiss(AlertBanner ab)
{
    if (!ab.pointer || AlertBanner_isDismissed(ab))
        return;

    AlertBanner_setDismissedField(ab, true);
    (Panel_setVisible)(AlertBanner_panel(ab), false);

    AlertBannerDismissFn cb = AlertBanner_onDismissFnField(ab);
    if (cb)
        cb(ab, AlertBanner_onDismissUdField(ab));
}

fn AlertBanner_onResolveLayout(AlertBanner ab, Rect resolvedRect)
{
    if (!ab.pointer || resolvedRect.width <= 0.0f)
        return;

    if (fabsf(resolvedRect.width - AlertBanner_widthField(ab)) > 0.5f) {
        AlertBanner_setWidthField(ab, resolvedRect.width);
        alertSyncLayout(ab, resolvedRect.width);
    }
}
