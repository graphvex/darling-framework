/** darling/input/input_otp.c -- segmented InputOTP passcode widget. */

#include "vex.h"
#include "input/input_otp_internal.h"
#include "bridge/clipboard.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"
#include "vexspoke/input/key.h"

#include <math.h>
#include <string.h>

#define OTP_DEFAULT_W 312.0f
#define OTP_DEFAULT_H 48.0f
#define OTP_MIN_W     40.0f
#define OTP_MIN_H     28.0f
#define OTP_SLOT_GAP  8.0f
#define OTP_PASTE_CAP 256u

_Static_assert(offsetof(InputOTP, base) == 0, "InputOTP must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: InputOTP
 * ============================================================================
 * Passcode entry widget inheriting Panel at offset 0 with 1..12 rounded digit
 * boxes, focusable keyboard digit capture, Backspace step-back, multi-digit
 * clipboard paste distribution, and onChange/onComplete notifications.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: InputOTP (input/input_otp.c)
 * ============================================================================
 * Multi-slot numeric passcode widget inheriting Panel at offset 0.
 *
 * --CONSTANTS----------------------------
 * public   INPUT_OTP_MIN_SLOTS     minimum slot count (1)
 * public   INPUT_OTP_DEFAULT_SLOTS default slot count (6)
 * public   INPUT_OTP_MAX_SLOTS     maximum slot count (12)
 * private  OTP_DEFAULT_W           default widget width (312.0)
 * private  OTP_DEFAULT_H           default widget height (48.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded host Panel at offset 0
 * private  u32 slotCount           configured digit slot count
 * private  u32 activeSlot          currently selected slot index
 * private  Panel **slotPanels      owns slot Panel pointer array, 1:N
 * private  Label **slotLabels      owns slot Label pointer array, 1:N
 * private  utf8 digits[]           per-slot ASCII digit or '\0'
 * private  utf8 valueBuf[]         contiguous NUL-terminated digit buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   InputOTP(...)           0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   InputOTP_destroy        destroys detached InputOTP
 * public   InputOTP_clear          clears all digits and resets active slot
 *
 * --GETTERS------------------------------
 * public   InputOTP_panel          returns base Panel pointer
 * public   InputOTP_value          returns entered digits string
 * public   InputOTP_slotCount      returns number of digit slots
 * public   InputOTP_isComplete     returns true when every slot has a digit
 *
 * --SETTERS------------------------------
 * public   InputOTP_setValue       populates digit slots programmatically
 * public   InputOTP_onChange       binds digit change callback
 * public   InputOTP_onComplete     binds full-code completion callback
 * ============================================================================
 */

;;GETTER
static Panel *otpBaseMut(InputOTP *otp)
{
    if (!otp)
        return nullptr;

    return (Panel*) &(*otp).base;
}

;;GETTER
static const Panel *otpBaseConst(const InputOTP *otp)
{
    if (!otp)
        return nullptr;

    return (Panel*) &(*otp).base;
}

;;GETTER
static u32 otpSlotCountField(const InputOTP *otp)
{
    return otp ? (*otp).slotCount : 0u;
}

;;SETTER
static fn otpSetSlotCountField(InputOTP *otp, u32 count)
{
    if (otp)
        (*otp).slotCount = count;
}

;;GETTER
static u32 otpActiveSlotField(const InputOTP *otp)
{
    return otp ? (*otp).activeSlot : 0u;
}

;;SETTER
static fn otpSetActiveSlotField(InputOTP *otp, u32 idx)
{
    if (otp)
        (*otp).activeSlot = idx;
}

;;GETTER
static Panel **otpSlotPanelsField(const InputOTP *otp)
{
    return otp ? (*otp).slotPanels : nullptr;
}

;;GETTER
static Label **otpSlotLabelsField(const InputOTP *otp)
{
    return otp ? (*otp).slotLabels : nullptr;
}

;;SETTER
static fn otpSetSlotArrays(InputOTP *otp, Panel **panels, Label **labels)
{
    if (!otp)
        return;

    (*otp).slotPanels = panels;
    (*otp).slotLabels = labels;
}

;;GETTER
static utf8 otpDigitAt(const InputOTP *otp, u32 idx)
{
    if (!otp || idx >= INPUT_OTP_MAX_SLOTS)
        return '\0';

    return (*otp).digits[idx];
}

;;SETTER
static fn otpSetDigitAt(InputOTP *otp, u32 idx, utf8 ch)
{
    if (!otp || idx >= INPUT_OTP_MAX_SLOTS)
        return;

    (*otp).digits[idx] = ch;
    (*otp).digitStrings[idx][0] = ch;
    (*otp).digitStrings[idx][1] = '\0';
}

;;GETTER
static string otpDigitStrAt(const InputOTP *otp, u32 idx)
{
    if (!otp || idx >= INPUT_OTP_MAX_SLOTS)
        return "";

    return (*otp).digitStrings[idx];
}

;;GETTER
static string otpValueBufConst(const InputOTP *otp)
{
    return otp ? (*otp).valueBuf : "";
}

;;SETTER
static fn otpSetValueBufChar(InputOTP *otp, u32 idx, utf8 ch)
{
    if (otp && idx <= INPUT_OTP_MAX_SLOTS)
        (*otp).valueBuf[idx] = ch;
}

;;GETTER
static InputOTPChangeFn otpOnChangeFn(const InputOTP *otp)
{
    return otp ? (*otp).onChangeCb : nullptr;
}

;;GETTER
static any otpOnChangeUd(const InputOTP *otp)
{
    return otp ? (*otp).onChangeUd : nullptr;
}

;;SETTER
static fn otpSetOnChangeFields(InputOTP *otp, InputOTPChangeFn cb, any ud)
{
    if (!otp)
        return;

    (*otp).onChangeCb = cb;
    (*otp).onChangeUd = ud;
}

;;GETTER
static InputOTPCompleteFn otpOnCompleteFn(const InputOTP *otp)
{
    return otp ? (*otp).onCompleteCb : nullptr;
}

;;GETTER
static any otpOnCompleteUd(const InputOTP *otp)
{
    return otp ? (*otp).onCompleteUd : nullptr;
}

;;SETTER
static fn otpSetOnCompleteFields(InputOTP *otp, InputOTPCompleteFn cb, any ud)
{
    if (!otp)
        return;

    (*otp).onCompleteCb = cb;
    (*otp).onCompleteUd = ud;
}

static fn otpRebuildValueBuf(InputOTP *otp)
{
    if (!otp)
        return;

    u32 n = otpSlotCountField(otp);
    u32 out = 0u;
    for (u32 i = 0u; i < n; i++) {
        utf8 d = otpDigitAt(otp, i);
        if (d >= '0' && d <= '9') {
            otpSetValueBufChar(otp, out, d);
            out = out + 1u;
        }
    }
    otpSetValueBufChar(otp, out, '\0');
}

static fn otpSyncSlotsLayoutAndVisual(InputOTP *otp, f32 width, f32 height)
{
    if (!otp)
        return;

    u32 n = otpSlotCountField(otp);
    Panel **boxes = otpSlotPanelsField(otp);
    Label **lbls = otpSlotLabelsField(otp);
    if (n == 0u || !boxes || !lbls)
        return;

    f32 w = width > 0.0f ? width : OTP_DEFAULT_W;
    f32 h = height > 0.0f ? height : OTP_DEFAULT_H;
    f32 totalGap = (n > 1u) ? OTP_SLOT_GAP * (f32) (n - 1u) : 0.0f;
    f32 boxW = (w - totalGap) / (f32) n;
    if (boxW < 12.0f)
        boxW = 12.0f;

    f32 boxH = h;
    bool focused = Panel_isFocused(otpBaseConst(otp));
    u32 active = otpActiveSlotField(otp);

    for (u32 i = 0u; i < n; i++) {
        Panel *box = boxes[i];
        Label *lbl = lbls[i];
        if (!box || !lbl)
            continue;

        f32 x = (f32) i * (boxW + OTP_SLOT_GAP);
        (Panel_setOffset)(box, x, 0.0f);
        (Panel_setSize)(box, boxW, boxH);

        bool isAct = focused && (i == active);
        u32 border = isAct ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER);
        f32 bw = isAct ? 2.0f : 1.5f;
        (Panel_setBackground)(box, Theme_color(THEME_COLOR_SURFACE));
        (Panel_setBorder)(box, border, bw);

        Label_setText(lbl, otpDigitStrAt(otp, i));
        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        Label_setOffset(lbl, (boxW - lw) * 0.5f, (boxH - lh) * 0.5f);
    }
}

static fn otpSyncCurrent(InputOTP *otp)
{
    Panel *p = otpBaseMut(otp);
    if (!p)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    otpSyncSlotsLayoutAndVisual(otp, w, h);
}

static fn otpFireNotifications(InputOTP *otp)
{
    string val = InputOTP_value(otp);
    InputOTPChangeFn ccb = otpOnChangeFn(otp);
    if (ccb)
        ccb(otp, val, otpOnChangeUd(otp));

    if (InputOTP_isComplete(otp)) {
        InputOTPCompleteFn fcb = otpOnCompleteFn(otp);
        if (fcb)
            fcb(otp, val, otpOnCompleteUd(otp));
    }
}

static fn otpOnPress(Panel *panel, f32 localX, [[maybe_unused]] f32 localY, any ud)
{
    InputOTP *otp = (InputOTP*) ud;
    if (!otp || !panel)
        return;

    u32 n = otpSlotCountField(otp);
    if (n == 0u)
        return;

    Rect r = (Panel_resolvedRect)(panel);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(panel);
    f32 totalGap = (n > 1u) ? OTP_SLOT_GAP * (f32) (n - 1u) : 0.0f;
    f32 boxW = (w - totalGap) / (f32) n;
    f32 stride = boxW + OTP_SLOT_GAP;
    u32 idx = stride > 0.0f && localX > 0.0f ? (u32) (localX / stride) : 0u;
    if (idx >= n)
        idx = n - 1u;

    otpSetActiveSlotField(otp, idx);
    otpSyncCurrent(otp);
}

static fn otpOnFocus([[maybe_unused]] Panel *panel, [[maybe_unused]] bool focused, any ud)
{
    otpSyncCurrent((InputOTP*) ud);
}

static bool otpOnChar([[maybe_unused]] Panel *panel, u32 codepoint, any ud)
{
    InputOTP *otp = (InputOTP*) ud;
    if (!otp || codepoint < '0' || codepoint > '9')
        return false;

    if (Key_isDown(KEY_LEFT_SUPER) || Key_isDown(KEY_RIGHT_SUPER) ||
        Key_isDown(KEY_LEFT_CONTROL) || Key_isDown(KEY_RIGHT_CONTROL)) {
        return false;
    }

    u32 n = otpSlotCountField(otp);
    u32 cur = otpActiveSlotField(otp);
    if (cur >= n)
        cur = n - 1u;

    otpSetDigitAt(otp, cur, (utf8) codepoint);
    if (cur + 1u < n)
        otpSetActiveSlotField(otp, cur + 1u);

    otpRebuildValueBuf(otp);
    otpSyncCurrent(otp);
    otpFireNotifications(otp);
    return true;
}

static bool otpOnKey([[maybe_unused]] Panel *panel, i32 keyCode, u32 modifiers,
                     [[maybe_unused]] bool isRepeat, any ud)
{
    InputOTP *otp = (InputOTP*) ud;
    if (!otp)
        return false;

    u32 n = otpSlotCountField(otp);
    if (n == 0u)
        return false;

    u32 cur = otpActiveSlotField(otp);
    bool cmdOrCtrl = (modifiers & (PANEL_KEY_MOD_CMD | PANEL_KEY_MOD_CTRL)) != 0u;

    if (cmdOrCtrl && keyCode == KEY_C) {
        string val = InputOTP_value(otp);
        if (val && val[0] != '\0')
            (discard) DarlingClipboard_setText(val);

        return true;
    }

    if (cmdOrCtrl && keyCode == KEY_V) {
        utf8 clip[OTP_PASTE_CAP];
        bytes got = DarlingClipboard_getText(clip, sizeof(clip));
        if (got == 0u)
            return true;

        bool changed = false;
        u32 slot = cur;
        for (bytes i = 0u; i < got && clip[i] != '\0' && slot < n; i++) {
            if (clip[i] >= '0' && clip[i] <= '9') {
                otpSetDigitAt(otp, slot, clip[i]);
                slot = slot + 1u;
                changed = true;
            }
        }
        if (changed) {
            otpSetActiveSlotField(otp, slot < n ? slot : n - 1u);
            otpRebuildValueBuf(otp);
            otpSyncCurrent(otp);
            otpFireNotifications(otp);
        }
        return true;
    }

    if (keyCode == KEY_BACKSPACE) {
        if (otpDigitAt(otp, cur) != '\0') {
            otpSetDigitAt(otp, cur, '\0');
        } else if (cur > 0u) {
            cur = cur - 1u;
            otpSetActiveSlotField(otp, cur);
            otpSetDigitAt(otp, cur, '\0');
        } else {
            return true;
        }
        otpRebuildValueBuf(otp);
        otpSyncCurrent(otp);
        InputOTPChangeFn ccb = otpOnChangeFn(otp);
        if (ccb)
            ccb(otp, InputOTP_value(otp), otpOnChangeUd(otp));

        return true;
    }

    if (keyCode == KEY_DELETE) {
        if (otpDigitAt(otp, cur) != '\0') {
            otpSetDigitAt(otp, cur, '\0');
            otpRebuildValueBuf(otp);
            otpSyncCurrent(otp);
            InputOTPChangeFn ccb = otpOnChangeFn(otp);
            if (ccb)
                ccb(otp, InputOTP_value(otp), otpOnChangeUd(otp));
        }
        return true;
    }

    if (keyCode == KEY_LEFT) {
        if (cur > 0u) {
            otpSetActiveSlotField(otp, cur - 1u);
            otpSyncCurrent(otp);
        }
        return true;
    }

    if (keyCode == KEY_RIGHT) {
        if (cur + 1u < n) {
            otpSetActiveSlotField(otp, cur + 1u);
            otpSyncCurrent(otp);
        }
        return true;
    }

    if (keyCode == KEY_HOME) {
        otpSetActiveSlotField(otp, 0u);
        otpSyncCurrent(otp);
        return true;
    }

    if (keyCode == KEY_END) {
        otpSetActiveSlotField(otp, n - 1u);
        otpSyncCurrent(otp);
        return true;
    }

    return false;
}

static fn otpLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    otpSyncSlotsLayoutAndVisual((InputOTP*) ud, resolvedRect.width, resolvedRect.height);
}

static fn otpCleanupHook([[maybe_unused]] Panel *panel, any ud)
{
    InputOTP *otp = (InputOTP*) ud;
    if (!otp)
        return;

    Panel **boxes = otpSlotPanelsField(otp);
    Label **lbls = otpSlotLabelsField(otp);
    if (boxes)
        MemoryArena_free(Darling_arena(), boxes);

    if (lbls)
        MemoryArena_free(Darling_arena(), lbls);

    otpSetSlotArrays(otp, nullptr, nullptr);
}

static InputOTP *InputOTP_init(u32 slotCount, f32 width, f32 height)
{
    u32 n = slotCount;
    if (n < INPUT_OTP_MIN_SLOTS)
        n = INPUT_OTP_MIN_SLOTS;

    if (n > INPUT_OTP_MAX_SLOTS)
        n = INPUT_OTP_MAX_SLOTS;

    f32 w = (isfinite(width) && width > 0.0f) ? width : ((f32) n * 44.0f + (f32) (n - 1u) * OTP_SLOT_GAP);
    f32 h = (isfinite(height) && height > 0.0f) ? height : OTP_DEFAULT_H;
    if (w < OTP_MIN_W)
        w = OTP_MIN_W;

    if (h < OTP_MIN_H)
        h = OTP_MIN_H;

    InputOTP *otp = (InputOTP*) MemoryArena_alloc(Darling_arena(), 0, sizeof(InputOTP));
    if (!otp)
        return nullptr;

    memset(otp, 0, sizeof(InputOTP));
    Panel *p = otpBaseMut(otp);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = otp;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) p, w, h, handler)) {
        MemoryArena_free(Darling_arena(), otp);
        return nullptr;
    }

    (Panel_setOnCleanup)(p, otpCleanupHook, otp);

    Panel **boxes = (Panel**) MemoryArena_alloc(Darling_arena(), 0, (bytes) n * sizeof(Panel*));
    Label **lbls = (Label**) MemoryArena_alloc(Darling_arena(), 0, (bytes) n * sizeof(Label*));
    if (!boxes || !lbls) {
        if (boxes)
            MemoryArena_free(Darling_arena(), boxes);

        if (lbls)
            MemoryArena_free(Darling_arena(), lbls);

        Panel_destroy(p);
        return nullptr;
    }
    memset(boxes, 0, (bytes) n * sizeof(Panel*));
    memset(lbls, 0, (bytes) n * sizeof(Label*));
    otpSetSlotArrays(otp, boxes, lbls);
    otpSetSlotCountField(otp, n);
    otpSetActiveSlotField(otp, 0u);

    for (u32 i = 0u; i < n; i++) {
        Panel *box = Panel(40.0f, h);
        Label *lbl = Label("", Theme_color(THEME_COLOR_TEXT));
        if (!box || !lbl) {
            Label_destroy(lbl);
            Panel_destroy(box);
            Panel_destroy(p);
            return nullptr;
        }
        Label_setFont(lbl, "Menlo", 18.0f, true);
        (Panel_setRadius)(box, Theme_radius(nullptr, 1u));
        (Panel_setPointerEvents)(box, PANEL_POINTER_NONE);
        if (!(Panel_addLabel)(box, lbl)) {
            Label_destroy(lbl);
            Panel_destroy(box);
            Panel_destroy(p);
            return nullptr;
        }
        if (!(Panel_add)(p, box)) {
            Panel_destroy(box);
            Panel_destroy(p);
            return nullptr;
        }
        boxes[i] = box;
        lbls[i] = lbl;
    }

    (Panel_setBackground)(p, 0u);
    (Panel_setFocusable)(p, true);
    (Panel_onPress)(p, otpOnPress, otp);
    (Panel_setOnKey)(p, otpOnKey, otp);
    (Panel_setOnChar)(p, otpOnChar, otp);
    (Panel_setOnFocus)(p, otpOnFocus, otp);
    (Panel_setOnLayout)(p, otpLayoutHook, otp);

    otpSyncSlotsLayoutAndVisual(otp, w, h);
    return otp;
}

;;CONSTRUCTOR
InputOTP *InputOTP_0()
{
    return InputOTP_init(INPUT_OTP_DEFAULT_SLOTS, OTP_DEFAULT_W, OTP_DEFAULT_H);
}

;;CONSTRUCTOR
InputOTP *InputOTP_1(u32 slotCount)
{
    return InputOTP_init(slotCount, 0.0f, OTP_DEFAULT_H);
}

;;CONSTRUCTOR
InputOTP *InputOTP_3(u32 slotCount, f32 width, f32 height)
{
    return InputOTP_init(slotCount, width, height);
}

;;DECONSTRUCT
fn InputOTP_destroy(InputOTP *otp)
{
    if (!otp)
        return;

    Panel *p = InputOTP_panel(otp);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

;;GETTER
Panel *InputOTP_panel(const InputOTP *otp)
{
    return (Panel*) otpBaseConst(otp);
}

fn InputOTP_setValue(InputOTP *otp, string code)
{
    if (!otp)
        return;

    u32 n = otpSlotCountField(otp);
    for (u32 i = 0u; i < n; i++)
        otpSetDigitAt(otp, i, '\0');

    u32 idx = 0u;
    if (code) {
        for (u32 i = 0u; code[i] != '\0' && idx < n; i++) {
            if (code[i] >= '0' && code[i] <= '9') {
                otpSetDigitAt(otp, idx, code[i]);
                idx = idx + 1u;
            }
        }
    }
    otpSetActiveSlotField(otp, idx < n ? idx : n - 1u);
    otpRebuildValueBuf(otp);
    otpSyncCurrent(otp);
}

string InputOTP_value(const InputOTP *otp)
{
    return otpValueBufConst(otp);
}

fn InputOTP_clear(InputOTP *otp)
{
    if (!otp)
        return;

    bool hadDigits = InputOTP_value(otp)[0] != '\0';
    u32 n = otpSlotCountField(otp);
    for (u32 i = 0u; i < n; i++)
        otpSetDigitAt(otp, i, '\0');

    otpSetActiveSlotField(otp, 0u);
    otpRebuildValueBuf(otp);
    otpSyncCurrent(otp);
    if (hadDigits) {
        InputOTPChangeFn ccb = otpOnChangeFn(otp);
        if (ccb)
            ccb(otp, "", otpOnChangeUd(otp));
    }
}

u32 InputOTP_slotCount(const InputOTP *otp)
{
    return otpSlotCountField(otp);
}

bool InputOTP_isComplete(const InputOTP *otp)
{
    if (!otp)
        return false;

    u32 n = otpSlotCountField(otp);
    if (n == 0u)
        return false;

    for (u32 i = 0u; i < n; i++) {
        utf8 d = otpDigitAt(otp, i);
        if (d < '0' || d > '9')
            return false;
    }
    return true;
}

fn InputOTP_onChange(InputOTP *otp, InputOTPChangeFn cb, any userdata)
{
    otpSetOnChangeFields(otp, cb, userdata);
}

fn InputOTP_onComplete(InputOTP *otp, InputOTPCompleteFn cb, any userdata)
{
    otpSetOnCompleteFields(otp, cb, userdata);
}
