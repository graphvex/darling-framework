/** darling/input/text_input.c -- unified single/multiline TextInput inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "input/text_input_internal.h"
#include "bridge/clipboard.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"
#include "vexspoke/input/key.h"

#include <math.h>
#include <string.h>

#define TEXT_INPUT_DEFAULT_W      260.0f
#define TEXT_INPUT_DEFAULT_H      38.0f
#define TEXT_INPUT_MULTI_W        320.0f
#define TEXT_INPUT_MULTI_H        120.0f
#define TEXT_INPUT_MIN_W          32.0f
#define TEXT_INPUT_MIN_H          24.0f
#define TEXT_INPUT_PAD_X          12.0f
#define TEXT_INPUT_MULTI_PAD_Y    10.0f
#define TEXT_INPUT_INIT_CAP       128u
#define TEXT_INPUT_HISTORY_CAP    64u
#define TEXT_INPUT_BLINK_SEC      0.53f
#define TEXT_INPUT_CARET_W        2.0f
#define TEXT_INPUT_SCROLL_STEP    28.0f
#define TEXT_INPUT_PASTE_CAP      4096u

_Static_assert(offsetof(TextInputData, base) == 0, "TextInput must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TextInput ============================================================================
 * Unified single-line and multiline text input widget inheriting Panel at
 * offset 0. Owns an arena-backed UTF-8 buffer, a History undo/redo snapshot
 * stack, a clipped inner viewport Panel holding text/placeholder Labels and
 * a blinking caret Panel, plus keyboard, clipboard, and pointer drag selection.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TextInput (input/text_input.c)
 * ============================================================================
 * Editable text input supporting single-line submit, multiline editing,
 * password masking, selection highlights, undo/redo, and OS clipboard.
 *
 * --CONSTANTS----------------------------
 * private  TEXT_INPUT_DEFAULT_W   default single-line width (260.0)
 * private  TEXT_INPUT_DEFAULT_H   default single-line height (38.0)
 * private  TEXT_INPUT_MULTI_W     default multiline width (320.0)
 * private  TEXT_INPUT_MULTI_H     default multiline height (120.0)
 * private  TEXT_INPUT_PAD_X       horizontal inner text padding (12.0)
 * private  TEXT_INPUT_INIT_CAP    initial UTF-8 buffer capacity (128)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded host Panel at offset 0
 * private  Panel viewport        owns clipped viewport Panel, 1:1
 * private  Label textLabel       owns text display Label, 1:1
 * private  Label placeholderLabel owns placeholder Label, 1:1
 * private  Panel caretPanel      owns caret bar Panel, 1:1
 * private  History history       owns undo/redo History stack, 1:1
 * private  utf8 *textBuf          owns UTF-8 text buffer, 1:N
 * private  utf8 *displayBuf       owns masked '*' display buffer, 1:N
 * private  utf8 *placeholderBuf   owns placeholder string buffer, 1:N
 *
 * --CONSTRUCTORS-------------------------
 * public   TextInput(...)         0/2/3-arity constructors
 * public   TextInput_initInPlace  shared initializer for subclasses
 *
 * --FUNCTIONS----------------------------
 * public   TextInput_destroy      destroys detached TextInput public   TextInput_cleanup      frees extra owned buffers and History public   TextInput_selectAll    selects entire text buffer
 * public   TextInput_onResolveLayout  updates inner viewport, labels, caret
 *
 * --GETTERS------------------------------
 * public   TextInput_panel        returns base Panel pointer
 * public   TextInput_text         returns NUL-terminated text buffer
 * public   TextInput_placeholder  returns NUL-terminated placeholder string
 * public   TextInput_mode         returns TEXT_INPUT_SINGLE or MULTILINE
 * public   TextInput_maxLength    returns max codepoint limit (0 = unlimited)
 * public   TextInput_isReadOnly   returns read-only state
 * public   TextInput_hasError     returns error highlight state
 * public   TextInput_isMasked     returns masked password state
 * public   TextInput_selectionStart returns anchor byte offset
 * public   TextInput_selectionEnd returns caret byte offset
 * public   TextInput_lineCount    returns hard-newline line count
 *
 * --SETTERS------------------------------
 * public   TextInput_setText      replaces text buffer programmatically
 * public   TextInput_setPlaceholder  sets placeholder text
 * public   TextInput_setMode      switches single/multiline mode
 * public   TextInput_setMaxLength sets max codepoint limit
 * public   TextInput_setReadOnly  toggles read-only mode
 * public   TextInput_setError     toggles danger error border
 * public   TextInput_setMasked    toggles '*' masking and blocks copy/cut
 * public   TextInput_setFont      updates font family, size, and bold
 * public   TextInput_setSelection sets selection/caret byte range
 * public   TextInput_onChange     binds text change callback
 * public   TextInput_onSubmit     binds single-line Enter callback
 * ============================================================================
 */

;;GETTER
static Panel tiBaseMut(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ti.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel tiBaseConst(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = ti.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel tiViewport(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).viewport;
}

;;SETTER
static fn tiSetViewport(TextInput ti, Panel v)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).viewport = v;
}

;;GETTER
static Label tiTextLabel(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).textLabel;
}

;;SETTER
static fn tiSetTextLabel(TextInput ti, Label l)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).textLabel = l;
}

;;GETTER
static Label tiPlaceholderLabel(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).placeholderLabel;
}

;;SETTER
static fn tiSetPlaceholderLabel(TextInput ti, Label l)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).placeholderLabel = l;
}

;;GETTER
static Panel tiCaretPanel(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).caretPanel;
}

;;SETTER
static fn tiSetCaretPanel(TextInput ti, Panel c)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).caretPanel = c;
}

;;GETTER
static History tiHistory(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return History_zero();

    return (*d).history;
}

;;SETTER
static fn tiSetHistory(TextInput ti, History h)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).history = h;
}

;;GETTER
static utf8 *tiTextBuf(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).textBuf;
}

;;GETTER
static u32 tiTextLen(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).textLen;
}

;;GETTER
static u32 tiTextCap(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).textCap;
}

;;SETTER
static fn tiSetTextStorage(TextInput ti, utf8 *buf, u32 len, u32 cap)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).textBuf = buf;
    (*d).textLen = len;
    (*d).textCap = cap;
}

;;SETTER
static fn tiSetTextLenField(TextInput ti, u32 len)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).textLen = len;
}

;;GETTER
static utf8 *tiDisplayBuf(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).displayBuf;
}

;;GETTER
static u32 tiDisplayCap(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).displayCap;
}

;;SETTER
static fn tiSetDisplayStorage(TextInput ti, utf8 *buf, u32 cap)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).displayBuf = buf;
    (*d).displayCap = cap;
}

;;GETTER
static utf8 *tiPlaceholderBuf(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).placeholderBuf;
}

;;GETTER
static u32 tiPlaceholderCap(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).placeholderCap;
}

;;SETTER
static fn tiSetPlaceholderStorage(TextInput ti, utf8 *buf, u32 cap)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).placeholderBuf = buf;
    (*d).placeholderCap = cap;
}

;;GETTER
static string tiFontFamilyField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return "Helvetica Neue";

    return (*d).fontFamilyBuf;
}

;;SETTER
static fn tiSetFontFamilyField(TextInput ti, string family)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    string src = (family && family[0] != '\0') ? family : "Helvetica Neue";
    bytes i = 0u;
    while (i + 1u < TEXT_INPUT_FONT_FAMILY_CAP && src[i] != '\0') {
        (*d).fontFamilyBuf[i] = src[i];
        i = i + 1u;
    }
    (*d).fontFamilyBuf[i] = '\0';
}

;;GETTER
static f32 tiFontSizeField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return LABEL_DEFAULT_FONT_SIZE;

    return (*d).fontSize;
}

;;SETTER
static fn tiSetFontProps(TextInput ti, f32 sizePx, bool bold)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).fontSize = sizePx;
    (*d).fontBold = bold;
}

;;GETTER
static TextInputMode tiModeField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return TEXT_INPUT_SINGLE;

    return (*d).mode;
}

;;SETTER
static fn tiSetModeField(TextInput ti, TextInputMode mode)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).mode = mode;
}

;;GETTER
static u32 tiMaxLenField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).maxLength;
}

;;SETTER
static fn tiSetMaxLenField(TextInput ti, u32 maxLen)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).maxLength = maxLen;
}

;;GETTER
static u32 tiSelStartField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).selStart;
}

;;GETTER
static u32 tiSelEndField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).selEnd;
}

;;SETTER
static fn tiSetSelectionFields(TextInput ti, u32 start, u32 end)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).selStart = start;
    (*d).selEnd = end;
}

;;GETTER
static f32 tiScrollXField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).scrollX;
}

;;GETTER
static f32 tiScrollYField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).scrollY;
}

;;SETTER
static fn tiSetScrollFields(TextInput ti, f32 sx, f32 sy)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).scrollX = sx;
    (*d).scrollY = sy;
}

;;GETTER
static f32 tiLeftInsetField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).leftInset;
}

;;GETTER
static f32 tiRightInsetField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).rightInset;
}

;;SETTER
static fn tiSetInsetsFields(TextInput ti, f32 leftInset, f32 rightInset)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).leftInset = leftInset;
    (*d).rightInset = rightInset;
}

;;GETTER
static f32 tiBlinkTimerField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).blinkTimer;
}

;;GETTER
static bool tiCaretBlinkOnField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).caretBlinkOn;
}

;;SETTER
static fn tiSetBlinkFields(TextInput ti, f32 timer, bool on)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).blinkTimer = timer;
    (*d).caretBlinkOn = on;
}

;;GETTER
static bool tiReadOnlyField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).readOnly;
}

;;SETTER
static fn tiSetReadOnlyField(TextInput ti, bool ro)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).readOnly = ro;
}

;;GETTER
static bool tiHasErrorField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasError;
}

;;SETTER
static fn tiSetHasErrorField(TextInput ti, bool err)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).hasError = err;
}

;;GETTER
static bool tiMaskedField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).masked;
}

;;SETTER
static fn tiSetMaskedField(TextInput ti, bool masked)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).masked = masked;
}

;;GETTER
static bool tiDraggingField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dragging;
}

;;SETTER
static fn tiSetDraggingField(TextInput ti, bool dragging)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).dragging = dragging;
}

;;GETTER
static f32 tiDragScreenXField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenX;
}

;;GETTER
static f32 tiDragScreenYField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).dragScreenY;
}

;;SETTER
static fn tiSetDragScreenPos(TextInput ti, f32 sx, f32 sy)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).dragScreenX = sx;
    (*d).dragScreenY = sy;
}

;;GETTER
static TextInputChangeFn tiOnChangeFn(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any tiOnChangeUd(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn tiSetOnChangeFields(TextInput ti, TextInputChangeFn cb, any ud)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

;;GETTER
static TextInputSubmitFn tiOnSubmitFn(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSubmitCb;
}

;;GETTER
static any tiOnSubmitUd(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSubmitUd;
}

;;SETTER
static fn tiSetOnSubmitFields(TextInput ti, TextInputSubmitFn cb, any ud)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSubmitCb = cb;
    (*d).onSubmitUd = ud;
}

;;GETTER
static TextInputChangeFn tiObserverChangeFn(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).observerChangeCb;
}

;;GETTER
static TextInputSubmitFn tiObserverSubmitFn(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).observerSubmitCb;
}

;;GETTER
static TextInputStateFn tiObserverStateFn(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).observerStateCb;
}

;;GETTER
static any tiObserverUd(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).observerUd;
}

;;SETTER
static fn tiSetObserverFields(TextInput ti, TextInputChangeFn onChange,
                               TextInputSubmitFn onSubmit, TextInputStateFn onState, any ud)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return;

    (*d).observerChangeCb = onChange;
    (*d).observerSubmitCb = onSubmit;
    (*d).observerStateCb = onState;
    (*d).observerUd = ud;
}

static bool utf8IsCont(u8 b)
{
    return (b & 0xC0u) == 0x80u;
}

static u32 utf8SeqLen(u8 lead)
{
    if (lead < 0x80u)
        return 1u;

    if ((lead & 0xE0u) == 0xC0u)
        return 2u;

    if ((lead & 0xF0u) == 0xE0u)
        return 3u;

    if ((lead & 0xF8u) == 0xF0u)
        return 4u;

    return 1u;
}

static u32 utf8ClampBoundary(string text, u32 len, u32 pos)
{
    if (pos >= len)
        return len;

    while (pos > 0u && utf8IsCont((u8) text[pos]))
        pos = pos - 1u;

    return pos;
}

static u32 utf8PrevCp(string text, u32 len, u32 pos)
{
    if (pos == 0u || !text)
        return 0u;

    u32 p = pos > len ? len : pos;
    if (p == 0u)
        return 0u;

    p = p - 1u;
    while (p > 0u && utf8IsCont((u8) text[p]))
        p = p - 1u;

    return p;
}

static u32 utf8NextCp(string text, u32 len, u32 pos)
{
    if (!text || pos >= len)
        return len;

    u32 step = utf8SeqLen((u8) text[pos]);
    u32 next = pos + step;
    if (next > len)
        next = len;

    while (next < len && utf8IsCont((u8) text[next]))
        next = next + 1u;

    return next;
}

static u32 utf8CountCodepoints(string text, u32 byteLen)
{
    if (!text || byteLen == 0u)
        return 0u;

    u32 count = 0u;
    u32 i = 0u;
    while (i < byteLen && text[i] != '\0') {
        count = count + 1u;
        i = utf8NextCp(text, byteLen, i);
    }
    return count;
}

static u32 utf8ByteForCodepoints(string text, u32 byteLen, u32 maxCps)
{
    if (!text || byteLen == 0u || maxCps == 0u)
        return 0u;

    u32 count = 0u;
    u32 i = 0u;
    while (i < byteLen && text[i] != '\0' && count < maxCps) {
        count = count + 1u;
        i = utf8NextCp(text, byteLen, i);
    }
    return i;
}

static u32 utf8EncodeCp(u32 cp, utf8 out[4])
{
    if (cp < 0x20u || cp == 0x7Fu || (cp >= 0xD800u && cp <= 0xDFFFu) ||
        (cp >= 0xF700u && cp <= 0xF8FFu) || cp > 0x10FFFFu) {
        return 0u;
    }

    if (cp < 0x80u) {
        out[0] = (utf8) cp;
        return 1u;
    }
    if (cp < 0x800u) {
        out[0] = (utf8) (0xC0u | (cp >> 6u));
        out[1] = (utf8) (0x80u | (cp & 0x3Fu));
        return 2u;
    }
    if (cp < 0x10000u) {
        out[0] = (utf8) (0xE0u | (cp >> 12u));
        out[1] = (utf8) (0x80u | ((cp >> 6u) & 0x3Fu));
        out[2] = (utf8) (0x80u | (cp & 0x3Fu));
        return 3u;
    }
    out[0] = (utf8) (0xF0u | (cp >> 18u));
    out[1] = (utf8) (0x80u | ((cp >> 12u) & 0x3Fu));
    out[2] = (utf8) (0x80u | ((cp >> 6u) & 0x3Fu));
    out[3] = (utf8) (0x80u | (cp & 0x3Fu));
    return 4u;
}

static bool tiIsWordByte(utf8 ch)
{
    if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
        (ch >= '0' && ch <= '9') || ch == '_') {
        return true;
    }
    return false;
}

static bool tiEnsureTextCap(TextInput ti, u32 neededBytes)
{
    u32 curCap = tiTextCap(ti);
    if (neededBytes + 1u <= curCap && tiTextBuf(ti) != nullptr)
        return true;

    u32 nextCap = curCap > 0u ? curCap : TEXT_INPUT_INIT_CAP;
    while (nextCap < neededBytes + 1u) {
        if (nextCap > 0x3FFFFFFFu)
            return false;

        nextCap = nextCap * 2u;
    }

    utf8 *cur = tiTextBuf(ti);
    utf8 *grown = (utf8*) MemoryArena_realloc(Darling_arena(), cur, (bytes) nextCap);
    if (!grown)
        return false;

    if (!cur)
        grown[0] = '\0';

    tiSetTextStorage(ti, grown, tiTextLen(ti), nextCap);
    return true;
}

static bool tiEnsureDisplayCap(TextInput ti, u32 neededBytes)
{
    u32 curCap = tiDisplayCap(ti);
    if (neededBytes + 1u <= curCap && tiDisplayBuf(ti) != nullptr)
        return true;

    u32 nextCap = curCap > 0u ? curCap : TEXT_INPUT_INIT_CAP;
    while (nextCap < neededBytes + 1u) {
        if (nextCap > 0x3FFFFFFFu)
            return false;

        nextCap = nextCap * 2u;
    }

    utf8 *grown = (utf8*) MemoryArena_realloc(Darling_arena(), tiDisplayBuf(ti), (bytes) nextCap);
    if (!grown)
        return false;

    tiSetDisplayStorage(ti, grown, nextCap);
    return true;
}

static u32 tiByteToDispIndex(TextInput ti, u32 byteIdx)
{
    string buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 clamped = byteIdx > len ? len : byteIdx;
    if (!tiMaskedField(ti) || !buf)
        return clamped;

    return utf8CountCodepoints(buf, clamped);
}

static u32 tiDispToByteIndex(TextInput ti, u32 dispIdx)
{
    string buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    if (!tiMaskedField(ti) || !buf)
        return dispIdx > len ? len : dispIdx;

    return utf8ByteForCodepoints(buf, len, dispIdx);
}

static string tiActiveDisplayText(TextInput ti)
{
    if (!ti.pointer)
        return "";

    if (tiMaskedField(ti)) {
        utf8 *disp = tiDisplayBuf(ti);
        return disp ? disp : "";
    }
    utf8 *txt = tiTextBuf(ti);
    return txt ? txt : "";
}

static f32 tiMeasureLineHeight(TextInput ti)
{
    Label lbl = tiTextLabel(ti);
    if (lbl.pointer) {
        TextAtlas atlas = Label_atlas(lbl);
        if (atlas.pointer) {
            f32 lh = TextAtlas_lineHeight(atlas);
            if (lh > 0.0f)
                return lh;
        }
    }
    return tiFontSizeField(ti) * 1.25f;
}

static f32 tiMeasureRangeWidth(Label lbl, string text, bytes start, bytes end, f32 fontSize)
{
    if (!text || end <= start)
        return 0.0f;

    TextAtlas atlas;
    atlas.id = 0;
    atlas.pointer = nullptr;
    if (lbl.pointer)
    {
        atlas = Label_atlas(lbl);
    }
    if (atlas.pointer)
        return TextAtlas_measureRange(atlas, text, start, end);

    f32 cw = fontSize * 0.56f;
    f32 w = 0.0f;
    u32 col = 0u;
    for (bytes i = start; i < end && text[i] != '\0'; i++) {
        u8 c = (u8) text[i];
        if (c == (u8) '\t') {
            u32 spaces = 4u - (col % 4u);
            w += cw * (f32) spaces;
            col += spaces;
        } else if (c >= 32u && c <= 126u) {
            w += cw;
            col += 1u;
        } else if ((c & 0xC0u) != 0x80u) {
            w += cw;
            col += 1u;
        }
    }
    return w;
}

static f32 tiComputePadY(TextInput ti, f32 panelH, f32 lh)
{
    if (tiModeField(ti) == TEXT_INPUT_MULTILINE)
        return TEXT_INPUT_MULTI_PAD_Y;

    f32 py = (panelH - lh) * 0.5f;
    if (py < 4.0f)
        py = 4.0f;

    return py;
}

static fn tiComputeDispCaretPos(TextInput ti, u32 dispCaret, f32 lh, f32 *outX, f32 *outY)
{
    string disp = tiActiveDisplayText(ti);
    bytes dispLen = strlen(disp);
    bytes idx = dispCaret;
    if (idx > dispLen)
        idx = dispLen;

    bytes lineStart = 0u;
    u32 lineNum = 0u;
    for (bytes i = 0u; i < idx; i++) {
        if (disp[i] == '\n') {
            lineStart = i + 1u;
            lineNum = lineNum + 1u;
        }
    }

    *outX = tiMeasureRangeWidth(tiTextLabel(ti), disp, lineStart, idx, tiFontSizeField(ti));
    *outY = (f32) lineNum * lh;
}

;;GETTER
static bool tiFramelessField(TextInput ti)
{
    TextInputData *d = ti.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).frameless;
}

;;SETTER
static fn tiSetFramelessField(TextInput ti, bool v)
{
    TextInputData *d = ti.pointer;
    if (d && d != FREED)
        (*d).frameless = v;
}

static fn tiSyncVisualBorders(TextInput ti)
{
    Panel p = tiBaseMut(ti);
    if (!p.pointer)
        return;

    if (tiFramelessField(ti)) {
        (Panel_setBackground)(p, 0u);
        (Panel_setBorder)(p, 0u, 0.0f);
        (Panel_setHoverStyle)(p, 0u, 0.0f, 0.0f);
        return;
    }

    bool focused = Panel_isFocused(p);
    bool ro = tiReadOnlyField(ti);
    bool err = tiHasErrorField(ti);
    u32 bg = ro ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SURFACE);
    u32 border = Theme_color(THEME_COLOR_BORDER);
    f32 bw = 1.5f;

    if (err) {
        border = Theme_color(THEME_COLOR_DANGER);
        bw = 1.8f;
    } else if (focused) {
        border = Theme_color(THEME_COLOR_ACCENT);
        bw = 1.8f;
    }

    (Panel_setBackground)(p, bg);
    (Panel_setBorder)(p, border, bw);
    (Panel_setHoverStyle)(p, err ? Theme_color(THEME_COLOR_DANGER) : Theme_color(THEME_COLOR_ACCENT), bw, 0.0f);
}

static fn tiSyncDisplayAndLayout(TextInput ti, f32 panelW, f32 panelH)
{
    if (!ti.pointer)
        return;

    Label txtLbl = tiTextLabel(ti);
    Label phLbl = tiPlaceholderLabel(ti);
    Panel vp = tiViewport(ti);
    Panel caret = tiCaretPanel(ti);
    if (!txtLbl.pointer || !phLbl.pointer || !vp.pointer || !caret.pointer)
        return;

    u32 len = tiTextLen(ti);
    utf8 *rawBuf = tiTextBuf(ti);
    if (tiMaskedField(ti)) {
        u32 cps = utf8CountCodepoints(rawBuf ? rawBuf : "", len);
        if (tiEnsureDisplayCap(ti, cps)) {
            utf8 *db = tiDisplayBuf(ti);
            for (u32 i = 0u; i < cps; i++)
                db[i] = '*';
            db[cps] = '\0';
        }
    }

    string disp = tiActiveDisplayText(ti);
    Label_setText(txtLbl, disp);
    bool empty = len == 0u;
    Label_setVisible(txtLbl, !empty);
    Label_setVisible(phLbl, empty);

    u32 d0 = tiByteToDispIndex(ti, tiSelStartField(ti));
    u32 d1 = tiByteToDispIndex(ti, tiSelEndField(ti));
    u32 dLo = d0 < d1 ? d0 : d1;
    u32 dHi = d0 < d1 ? d1 : d0;
    Label_setSelection(txtLbl, (i32) dLo, (i32) dHi);

    f32 lh = tiMeasureLineHeight(ti);
    f32 w = panelW > 0.0f ? panelW : TEXT_INPUT_DEFAULT_W;
    f32 h = panelH > 0.0f ? panelH : TEXT_INPUT_DEFAULT_H;
    f32 padY = tiComputePadY(ti, h, lh);
    f32 xMin = TEXT_INPUT_PAD_X + tiLeftInsetField(ti);
    f32 viewW = w - xMin - TEXT_INPUT_PAD_X - tiRightInsetField(ti);
    if (viewW < 4.0f)
        viewW = 4.0f;

    f32 viewH = h - padY * 2.0f;
    if (viewH < 4.0f)
        viewH = 4.0f;

    (Panel_setLocation)(vp, xMin, padY);
    (Panel_setSize)(vp, viewW, viewH);

    f32 cx = 0.0f;
    f32 cy = 0.0f;
    tiComputeDispCaretPos(ti, d1, lh, &cx, &cy);

    f32 sx = tiScrollXField(ti);
    f32 sy = tiScrollYField(ti);
    if (cx - sx > viewW - TEXT_INPUT_CARET_W)
        sx = cx - (viewW - TEXT_INPUT_CARET_W);

    if (cx < sx)
        sx = cx;

    if (sx < 0.0f)
        sx = 0.0f;

    if (tiModeField(ti) == TEXT_INPUT_MULTILINE) {
        if (cy + lh - sy > viewH)
            sy = cy + lh - viewH;

        if (cy < sy)
            sy = cy;

        if (sy < 0.0f)
            sy = 0.0f;
    } else {
        sy = 0.0f;
    }
    tiSetScrollFields(ti, sx, sy);

    Label_setOffset(txtLbl, -sx, -sy);
    Label_setOffset(phLbl, 0.0f, 0.0f);

    Panel p = tiBaseMut(ti);
    bool showCaret = Panel_isFocused(p) && !tiReadOnlyField(ti) && tiCaretBlinkOnField(ti);
    (Panel_setSize)(caret, TEXT_INPUT_CARET_W, lh);
    (Panel_setLocation)(caret, cx - sx, cy - sy);
    (Panel_setVisible)(caret, showCaret);
    tiSyncVisualBorders(ti);
}

static fn tiSyncCurrent(TextInput ti)
{
    Panel p = tiBaseMut(ti);
    if (!p.pointer)
        return;

    Rect r = (Panel_resolvedRect)(p);
    f32 w = r.width > 0.0f ? r.width : (Panel_width)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    tiSyncDisplayAndLayout(ti, w, h);
}

static fn tiNotifyState(TextInput ti)
{
    TextInputStateFn fnState = tiObserverStateFn(ti);
    if (fnState)
        fnState(ti, tiObserverUd(ti));
}

static fn tiNotifyChanged(TextInput ti)
{
    string txt = TextInput_text(ti);
    TextInputChangeFn obs = tiObserverChangeFn(ti);
    if (obs)
        obs(ti, txt, tiObserverUd(ti));

    TextInputChangeFn cb = tiOnChangeFn(ti);
    if (cb)
        cb(ti, txt, tiOnChangeUd(ti));

    tiNotifyState(ti);
}

static fn tiNotifySubmitted(TextInput ti)
{
    string txt = TextInput_text(ti);
    TextInputSubmitFn obs = tiObserverSubmitFn(ti);
    if (obs)
        obs(ti, txt, tiObserverUd(ti));

    TextInputSubmitFn cb = tiOnSubmitFn(ti);
    if (cb)
        cb(ti, txt, tiOnSubmitUd(ti));
}

static fn tiResetBlink(TextInput ti)
{
    tiSetBlinkFields(ti, 0.0f, true);
}

static fn tiPushHistorySnapshot(TextInput ti)
{
    History h = tiHistory(ti);
    if (h.pointer)
        (discard) History_push(h, TextInput_text(ti), tiSelStartField(ti), tiSelEndField(ti));
}

static bool tiApplyReplace(TextInput ti, u32 rangeStart, u32 rangeEnd,
                           string ins, u32 insBytes, bool recordHistory, bool fireChange)
{
    if (!ti.pointer || !tiEnsureTextCap(ti, tiTextLen(ti)))
        return false;

    u32 len = tiTextLen(ti);
    utf8 *buf = tiTextBuf(ti);
    u32 lo = rangeStart < rangeEnd ? rangeStart : rangeEnd;
    u32 hi = rangeStart < rangeEnd ? rangeEnd : rangeStart;
    if (lo > len)
        lo = len;

    if (hi > len)
        hi = len;

    lo = utf8ClampBoundary(buf, len, lo);
    hi = utf8ClampBoundary(buf, len, hi);

    u32 useIns = ins ? insBytes : 0u;
    u32 maxLen = tiMaxLenField(ti);
    if (maxLen > 0u) {
        u32 keptLeft = utf8CountCodepoints(buf, lo);
        u32 keptRight = utf8CountCodepoints(buf + hi, len - hi);
        u32 keptTotal = keptLeft + keptRight;
        if (keptTotal >= maxLen) {
            useIns = 0u;
        } else {
            u32 room = maxLen - keptTotal;
            u32 insCps = utf8CountCodepoints(ins ? ins : "", useIns);
            if (insCps > room)
                useIns = utf8ByteForCodepoints(ins, useIns, room);
        }
    }

    u32 tailLen = len - hi;
    u32 nextLen = lo + useIns + tailLen;
    if (!tiEnsureTextCap(ti, nextLen))
        return false;

    buf = tiTextBuf(ti);
    if (tailLen > 0u && hi != lo + useIns)
        memmove(buf + lo + useIns, buf + hi, tailLen);

    if (useIns > 0u && ins)
        memcpy(buf + lo, ins, useIns);

    buf[nextLen] = '\0';
    tiSetTextLenField(ti, nextLen);
    u32 caret = lo + useIns;
    tiSetSelectionFields(ti, caret, caret);
    tiResetBlink(ti);

    if (recordHistory)
        tiPushHistorySnapshot(ti);

    tiSyncCurrent(ti);
    if (fireChange)
        tiNotifyChanged(ti);
    else
        tiNotifyState(ti);

    return true;
}

static u32 tiLineStartAt(string buf, u32 pos)
{
    u32 p = pos;
    while (p > 0u && buf[p - 1u] != '\n')
        p = p - 1u;

    return p;
}

static u32 tiLineEndAt(string buf, u32 len, u32 pos)
{
    u32 p = pos;
    while (p < len && buf[p] != '\n')
        p = p + 1u;

    return p;
}

static u32 tiStepWordLeft(string buf, u32 len, u32 pos)
{
    u32 p = utf8PrevCp(buf, len, pos);
    while (p > 0u && !tiIsWordByte(buf[p]))
        p = utf8PrevCp(buf, len, p);

    while (p > 0u && tiIsWordByte(buf[utf8PrevCp(buf, len, p)]))
        p = utf8PrevCp(buf, len, p);

    return p;
}

static u32 tiStepWordRight(string buf, u32 len, u32 pos)
{
    u32 p = pos;
    while (p < len && !tiIsWordByte(buf[p]))
        p = utf8NextCp(buf, len, p);

    while (p < len && tiIsWordByte(buf[p]))
        p = utf8NextCp(buf, len, p);

    return p;
}

static fn tiMoveCaretVertical(TextInput ti, i32 dir, bool keepAnchor)
{
    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 caret = tiSelEndField(ti);
    if (!buf)
        return;

    u32 curStart = tiLineStartAt(buf, caret);
    u32 curEnd = tiLineEndAt(buf, len, caret);
    u32 nextCaret = caret;

    if (dir < 0) {
        if (curStart == 0u) {
            nextCaret = 0u;
        } else {
            u32 prevEnd = curStart - 1u;
            u32 prevStart = tiLineStartAt(buf, prevEnd);
            u32 colCps = utf8CountCodepoints(buf + curStart, caret - curStart);
            u32 target = prevStart + utf8ByteForCodepoints(buf + prevStart, prevEnd - prevStart, colCps);
            nextCaret = target > prevEnd ? prevEnd : target;
        }
    } else {
        if (curEnd >= len) {
            nextCaret = len;
        } else {
            u32 nextStart = curEnd + 1u;
            u32 nextEnd = tiLineEndAt(buf, len, nextStart);
            u32 colCps = utf8CountCodepoints(buf + curStart, caret - curStart);
            u32 target = nextStart + utf8ByteForCodepoints(buf + nextStart, nextEnd - nextStart, colCps);
            nextCaret = target > nextEnd ? nextEnd : target;
        }
    }

    u32 anchor = keepAnchor ? tiSelStartField(ti) : nextCaret;
    tiSetSelectionFields(ti, anchor, nextCaret);
    tiResetBlink(ti);
    tiSyncCurrent(ti);
    tiNotifyState(ti);
}

static bool tiCopySelectionToClipboard(TextInput ti)
{
    if (!ti.pointer || tiMaskedField(ti))
        return false;

    u32 s0 = tiSelStartField(ti);
    u32 s1 = tiSelEndField(ti);
    if (s0 == s1)
        return false;

    u32 lo = s0 < s1 ? s0 : s1;
    u32 hi = s0 < s1 ? s1 : s0;
    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    if (!buf || hi > len || lo >= hi)
        return false;

    u32 segLen = hi - lo;
    utf8 *tmp = (utf8*) MemoryArena_alloc(Darling_arena(), 0, (bytes) segLen + 1u);
    if (!tmp)
        return false;

    memcpy(tmp, buf + lo, segLen);
    tmp[segLen] = '\0';
    bool ok = DarlingClipboard_setText((string) tmp);
    MemoryArena_free(Darling_arena(), tmp);
    return ok;
}

static bool tiHandlePaste(TextInput ti)
{
    if (!ti.pointer || tiReadOnlyField(ti))
        return false;

    utf8 raw[TEXT_INPUT_PASTE_CAP];
    bytes got = DarlingClipboard_getText(raw, sizeof(raw));
    if (got == 0u)
        return true;

    utf8 filtered[TEXT_INPUT_PASTE_CAP];
    u32 outLen = 0u;
    bool single = tiModeField(ti) == TEXT_INPUT_SINGLE;
    for (bytes i = 0u; i < got && raw[i] != '\0'; i++) {
        utf8 ch = raw[i];
        if (ch == '\r')
            continue;

        if (ch == '\n' && single) {
            filtered[outLen] = ' ';
            outLen = outLen + 1u;
            continue;
        }
        filtered[outLen] = ch;
        outLen = outLen + 1u;
    }
    filtered[outLen] = '\0';
    (discard) tiApplyReplace(ti, tiSelStartField(ti), tiSelEndField(ti),
                             filtered, outLen, true, true);
    return true;
}

static bool tiHandleUndoRedo(TextInput ti, bool redo)
{
    if (!ti.pointer || tiReadOnlyField(ti))
        return false;

    History h = tiHistory(ti);
    if (!h.pointer)
        return true;

    u32 c0 = 0u;
    u32 c1 = 0u;
    string snap = redo ? History_redo(h, &c0, &c1) : History_undo(h, &c0, &c1);
    if (!snap)
        return true;

    u32 snapLen = (u32) strlen(snap);
    if (!tiEnsureTextCap(ti, snapLen))
        return true;

    utf8 *buf = tiTextBuf(ti);
    memcpy(buf, snap, (bytes) snapLen + 1u);
    tiSetTextLenField(ti, snapLen);
    if (c0 > snapLen)
        c0 = snapLen;

    if (c1 > snapLen)
        c1 = snapLen;

    tiSetSelectionFields(ti, c0, c1);
    tiResetBlink(ti);
    tiSyncCurrent(ti);
    tiNotifyChanged(ti);
    return true;
}

static u32 tiHitByteFromLocal(TextInput ti, f32 localX, f32 localY)
{
    Panel vp = tiViewport(ti);
    Label lbl = tiTextLabel(ti);
    if (!ti.pointer || !vp.pointer || !lbl.pointer)
        return 0u;

    f32 vpX = (Panel_locationX)(vp);
    f32 vpY = (Panel_locationY)(vp);
    f32 lblX = localX - vpX + tiScrollXField(ti);
    f32 lblY = localY - vpY + tiScrollYField(ti);
    i32 dispIdx = Label_hitIndex(lbl, lblX, lblY);
    if (dispIdx < 0)
        dispIdx = 0;

    return tiDispToByteIndex(ti, (u32) dispIdx);
}

static fn tiOnPress(Panel panel, f32 localX, f32 localY, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer || !panel.pointer)
        return;

    f32 sx = 0.0f;
    f32 sy = 0.0f;
    if (Panel_projectPoint(panel, localX, localY, &sx, &sy)) {
        tiSetDragScreenPos(ti, sx, sy);
    } else {
        Rect r = (Panel_resolvedRect)(panel);
        tiSetDragScreenPos(ti, r.x + localX, r.y + localY);
    }

    tiSetDraggingField(ti, true);
    u32 hitByte = tiHitByteFromLocal(ti, localX, localY);
    bool shift = Key_isDown(KEY_LEFT_SHIFT) || Key_isDown(KEY_RIGHT_SHIFT);
    u32 anchor = shift ? tiSelStartField(ti) : hitByte;
    tiSetSelectionFields(ti, anchor, hitByte);
    tiResetBlink(ti);
    tiSyncCurrent(ti);
    tiNotifyState(ti);
}

static fn tiOnDrag(Panel panel, f32 dx, f32 dy, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer || !panel.pointer)
        return;

    (Panel_moveBy)(panel, -dx, -dy);
    if (!tiDraggingField(ti))
        return;

    f32 nx = tiDragScreenXField(ti) + dx;
    f32 ny = tiDragScreenYField(ti) + dy;
    tiSetDragScreenPos(ti, nx, ny);

    f32 lx = 0.0f;
    f32 ly = 0.0f;
    if (Panel_unprojectPoint(panel, nx, ny, &lx, &ly)) {
        u32 hitByte = tiHitByteFromLocal(ti, lx, ly);
        tiSetSelectionFields(ti, tiSelStartField(ti), hitByte);
        tiResetBlink(ti);
        tiSyncCurrent(ti);
        tiNotifyState(ti);
    }
}

static fn tiOnRelease([[maybe_unused]] Panel panel,
                      [[maybe_unused]] f32 localX,
                      [[maybe_unused]] f32 localY,
                      any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (ti.pointer)
        tiSetDraggingField(ti, false);
}

static bool tiOnScroll([[maybe_unused]] Panel panel, f32 dx, f32 dy, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer || tiModeField(ti) != TEXT_INPUT_MULTILINE)
        return false;

    Label lbl = tiTextLabel(ti);
    Panel vp = tiViewport(ti);
    if (!lbl.pointer || !vp.pointer)
        return false;

    f32 maxSY = Label_height(lbl) - (Panel_height)(vp);
    if (maxSY < 0.0f)
        maxSY = 0.0f;

    f32 maxSX = Label_width(lbl) - (Panel_width)(vp);
    if (maxSX < 0.0f)
        maxSX = 0.0f;

    f32 sx = tiScrollXField(ti) - dx * TEXT_INPUT_SCROLL_STEP;
    f32 sy = tiScrollYField(ti) - dy * TEXT_INPUT_SCROLL_STEP;
    if (sx < 0.0f)
        sx = 0.0f;

    if (sx > maxSX)
        sx = maxSX;

    if (sy < 0.0f)
        sy = 0.0f;

    if (sy > maxSY)
        sy = maxSY;

    tiSetScrollFields(ti, sx, sy);
    Label_setOffset(lbl, -sx, -sy);
    tiNotifyState(ti);
    return true;
}

static bool tiOnKey([[maybe_unused]] Panel panel, i32 keyCode, u32 modifiers,
                    [[maybe_unused]] bool isRepeat, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer)
        return false;

    bool shift = (modifiers & PANEL_KEY_MOD_SHIFT) != 0u;
    bool cmdOrCtrl = (modifiers & (PANEL_KEY_MOD_CMD | PANEL_KEY_MOD_CTRL)) != 0u;
    bool wordMod = (modifiers & (PANEL_KEY_MOD_ALT | PANEL_KEY_MOD_CTRL)) != 0u;
    bool lineCmd = (modifiers & PANEL_KEY_MOD_CMD) != 0u;

    if (cmdOrCtrl) {
        if (keyCode == KEY_A) {
            TextInput_selectAll(ti);
            return true;
        }
        if (keyCode == KEY_C) {
            (discard) tiCopySelectionToClipboard(ti);
            return true;
        }
        if (keyCode == KEY_X) {
            if (!tiMaskedField(ti) && !tiReadOnlyField(ti) &&
                tiSelStartField(ti) != tiSelEndField(ti)) {
                if (tiCopySelectionToClipboard(ti)) {
                    (discard) tiApplyReplace(ti, tiSelStartField(ti), tiSelEndField(ti),
                                             "", 0u, true, true);
                }
            }
            return true;
        }
        if (keyCode == KEY_V)
            return tiHandlePaste(ti);

        if (keyCode == KEY_Z)
            return tiHandleUndoRedo(ti, shift);

        if (keyCode == KEY_Y && (modifiers & PANEL_KEY_MOD_CTRL) != 0u)
            return tiHandleUndoRedo(ti, true);
    }

    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 s0 = tiSelStartField(ti);
    u32 s1 = tiSelEndField(ti);

    if (keyCode == KEY_LEFT) {
        u32 next = s1;
        if (!shift && s0 != s1) {
            next = s0 < s1 ? s0 : s1;
        } else if (lineCmd && buf) {
            next = tiLineStartAt(buf, s1);
        } else if (wordMod && buf) {
            next = tiStepWordLeft(buf, len, s1);
        } else {
            next = utf8PrevCp(buf, len, s1);
        }
        tiSetSelectionFields(ti, shift ? s0 : next, next);
        tiResetBlink(ti);
        tiSyncCurrent(ti);
        tiNotifyState(ti);
        return true;
    }

    if (keyCode == KEY_RIGHT) {
        u32 next = s1;
        if (!shift && s0 != s1) {
            next = s0 < s1 ? s1 : s0;
        } else if (lineCmd && buf) {
            next = tiLineEndAt(buf, len, s1);
        } else if (wordMod && buf) {
            next = tiStepWordRight(buf, len, s1);
        } else {
            next = utf8NextCp(buf, len, s1);
        }
        tiSetSelectionFields(ti, shift ? s0 : next, next);
        tiResetBlink(ti);
        tiSyncCurrent(ti);
        tiNotifyState(ti);
        return true;
    }

    if (keyCode == KEY_HOME) {
        u32 next = (tiModeField(ti) == TEXT_INPUT_MULTILINE && !cmdOrCtrl && buf)
            ? tiLineStartAt(buf, s1) : 0u;
        tiSetSelectionFields(ti, shift ? s0 : next, next);
        tiResetBlink(ti);
        tiSyncCurrent(ti);
        tiNotifyState(ti);
        return true;
    }

    if (keyCode == KEY_END) {
        u32 next = (tiModeField(ti) == TEXT_INPUT_MULTILINE && !cmdOrCtrl && buf)
            ? tiLineEndAt(buf, len, s1) : len;
        tiSetSelectionFields(ti, shift ? s0 : next, next);
        tiResetBlink(ti);
        tiSyncCurrent(ti);
        tiNotifyState(ti);
        return true;
    }

    if (keyCode == KEY_UP) {
        if (tiModeField(ti) == TEXT_INPUT_MULTILINE) {
            tiMoveCaretVertical(ti, -1, shift);
        } else {
            tiSetSelectionFields(ti, shift ? s0 : 0u, 0u);
            tiResetBlink(ti);
            tiSyncCurrent(ti);
            tiNotifyState(ti);
        }
        return true;
    }

    if (keyCode == KEY_DOWN) {
        if (tiModeField(ti) == TEXT_INPUT_MULTILINE) {
            tiMoveCaretVertical(ti, 1, shift);
        } else {
            tiSetSelectionFields(ti, shift ? s0 : len, len);
            tiResetBlink(ti);
            tiSyncCurrent(ti);
            tiNotifyState(ti);
        }
        return true;
    }

    if (keyCode == KEY_ENTER) {
        if (tiModeField(ti) == TEXT_INPUT_SINGLE) {
            tiNotifySubmitted(ti);
            return true;
        }
        if (!tiReadOnlyField(ti)) {
            utf8 nl[1];
            nl[0] = '\n';
            (discard) tiApplyReplace(ti, s0, s1, nl, 1u, true, true);
        }
        return true;
    }

    if (keyCode == KEY_BACKSPACE) {
        if (tiReadOnlyField(ti))
            return true;

        if (s0 != s1) {
            (discard) tiApplyReplace(ti, s0, s1, "", 0u, true, true);
        } else if (s1 > 0u) {
            u32 prev = wordMod ? tiStepWordLeft(buf, len, s1) : utf8PrevCp(buf, len, s1);
            (discard) tiApplyReplace(ti, prev, s1, "", 0u, true, true);
        }
        return true;
    }

    if (keyCode == KEY_DELETE) {
        if (tiReadOnlyField(ti))
            return true;

        if (s0 != s1) {
            (discard) tiApplyReplace(ti, s0, s1, "", 0u, true, true);
        } else if (s1 < len) {
            u32 next = wordMod ? tiStepWordRight(buf, len, s1) : utf8NextCp(buf, len, s1);
            (discard) tiApplyReplace(ti, s1, next, "", 0u, true, true);
        }
        return true;
    }

    return false;
}

static bool tiOnChar([[maybe_unused]] Panel panel, u32 codepoint, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer || tiReadOnlyField(ti))
        return false;

    if (Key_isDown(KEY_LEFT_SUPER) || Key_isDown(KEY_RIGHT_SUPER) ||
        Key_isDown(KEY_LEFT_CONTROL) || Key_isDown(KEY_RIGHT_CONTROL) ||
        Key_isDown(KEY_DELETE) || Key_isDown(KEY_HOME) || Key_isDown(KEY_END) ||
        Key_isDown(KEY_PAGE_UP) || Key_isDown(KEY_PAGE_DOWN)) {
        return false;
    }

    utf8 encoded[4];
    u32 n = utf8EncodeCp(codepoint, encoded);
    if (n == 0u)
        return false;

    return tiApplyReplace(ti, tiSelStartField(ti), tiSelEndField(ti),
                          encoded, n, true, true);
}

static fn tiOnFocus([[maybe_unused]] Panel panel, bool focused, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer)
        return;

    if (focused) {
        tiResetBlink(ti);
    } else {
        tiSetBlinkFields(ti, 0.0f, false);
        tiSetDraggingField(ti, false);
    }
    tiSyncCurrent(ti);
}

static bool tiOnTick(Panel panel, f32 dtSeconds, any ud)
{
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = (TextInputData*) ud;
    if (!ti.pointer || !panel.pointer || !Panel_isFocused(panel) || tiReadOnlyField(ti))
        return false;

    if (!isfinite(dtSeconds) || dtSeconds <= 0.0f)
        return false;

    f32 timer = tiBlinkTimerField(ti) + dtSeconds;
    if (timer >= TEXT_INPUT_BLINK_SEC) {
        while (timer >= TEXT_INPUT_BLINK_SEC)
            timer -= TEXT_INPUT_BLINK_SEC;

        bool nextOn = !tiCaretBlinkOnField(ti);
        tiSetBlinkFields(ti, timer, nextOn);
        Panel caret = tiCaretPanel(ti);
        if (caret.pointer)
            (Panel_setVisible)(caret, nextOn);

        return true;
    }
    tiSetBlinkFields(ti, timer, tiCaretBlinkOnField(ti));
    return false;
}

static fn tiLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    TextInput _h = TextInput_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (TextInputData*) ud;
    TextInput_onResolveLayout(_h, resolvedRect);
}

static fn tiCleanupHook([[maybe_unused]] Panel panel, any ud)
{
    TextInput _h = TextInput_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (TextInputData*) ud;
    TextInput_cleanup(_h);
}

/**
 * Releases TextInput's arena-allocated text, display, placeholder, and History buffers without freeing the embedded Panel storage itself.
 * @param ti target TextInput
 */
fn TextInput_cleanup(TextInput ti)
{
    if (!ti.pointer)
        return;

    History h = tiHistory(ti);
    if (h.pointer) {
        History_destroy(&h);
        tiSetHistory(ti, History_zero());
    }

    utf8 *tb = tiTextBuf(ti);
    if (tb) {
        MemoryArena_free(Darling_arena(), tb);
        tiSetTextStorage(ti, nullptr, 0u, 0u);
    }

    utf8 *db = tiDisplayBuf(ti);
    if (db) {
        MemoryArena_free(Darling_arena(), db);
        tiSetDisplayStorage(ti, nullptr, 0u);
    }

    utf8 *pb = tiPlaceholderBuf(ti);
    if (pb) {
        MemoryArena_free(Darling_arena(), pb);
        tiSetPlaceholderStorage(ti, nullptr, 0u);
    }
}

/**
 * Initializes a TextInput in-place inside caller or subclass storage.
 * @param ti      target TextInput storage
 * @param mode    TEXT_INPUT_SINGLE or TEXT_INPUT_MULTILINE
 * @param width   initial logical width
 * @param height  initial logical height
 * @param handler PanelHandler describing concrete subclass instance
 * @return true on success, false on allocation or attach failure
 */
bool TextInput_initInPlace(TextInput ti, TextInputMode mode, f32 width, f32 height, PanelHandler handler)
{
    if (!ti.pointer)
        return false;

    TextInputMode useMode = (mode == TEXT_INPUT_MULTILINE) ? TEXT_INPUT_MULTILINE : TEXT_INPUT_SINGLE;
    f32 defW = (useMode == TEXT_INPUT_MULTILINE) ? TEXT_INPUT_MULTI_W : TEXT_INPUT_DEFAULT_W;
    f32 defH = (useMode == TEXT_INPUT_MULTILINE) ? TEXT_INPUT_MULTI_H : TEXT_INPUT_DEFAULT_H;
    f32 w = (isfinite(width) && width > 0.0f) ? width : defW;
    f32 h = (isfinite(height) && height > 0.0f) ? height : defH;
    if (w < TEXT_INPUT_MIN_W)
        w = TEXT_INPUT_MIN_W;

    if (h < TEXT_INPUT_MIN_H)
        h = TEXT_INPUT_MIN_H;

    memset(ti.pointer, 0, sizeof(TextInputData));
    Panel p = tiBaseMut(ti);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, handler))
        return false;

    (Panel_setOnCleanup)(p, tiCleanupHook, ti.pointer);

    utf8 *tbuf = (utf8*) MemoryArena_alloc(Darling_arena(), 0, TEXT_INPUT_INIT_CAP);
    utf8 *pbuf = (utf8*) MemoryArena_alloc(Darling_arena(), 0, TEXT_INPUT_INIT_CAP);
    History hist = History(TEXT_INPUT_HISTORY_CAP);
    if (!tbuf || !pbuf || !hist.pointer) {
        if (tbuf)
            MemoryArena_free(Darling_arena(), tbuf);

        if (pbuf)
            MemoryArena_free(Darling_arena(), pbuf);

        History_destroy(&hist);
        return false;
    }
    tbuf[0] = '\0';
    pbuf[0] = '\0';
    tiSetTextStorage(ti, tbuf, 0u, TEXT_INPUT_INIT_CAP);
    tiSetPlaceholderStorage(ti, pbuf, TEXT_INPUT_INIT_CAP);
    tiSetHistory(ti, hist);
    tiSetModeField(ti, useMode);
    tiSetFontFamilyField(ti, "Helvetica Neue");
    tiSetFontProps(ti, LABEL_DEFAULT_FONT_SIZE, false);
    tiSetBlinkFields(ti, 0.0f, true);

    Panel vp = Panel(w - TEXT_INPUT_PAD_X * 2.0f, h - 8.0f);
    Label txtLbl = Label("", Theme_color(THEME_COLOR_TEXT));
    Label phLbl = Label("", Theme_color(THEME_COLOR_TEXT_MUTED));
    Panel caret = Panel(TEXT_INPUT_CARET_W, LABEL_DEFAULT_FONT_SIZE * 1.25f);
    if (!vp.pointer || !txtLbl.pointer || !phLbl.pointer || !caret.pointer) {
        Label_destroy(&txtLbl);
        Label_destroy(&phLbl);
        Panel_destroy(&caret);
        Panel_destroy(&vp);
        TextInput_cleanup(ti);
        return false;
    }

    (Panel_setClipsChildren)(vp, true);
    (Panel_setBackground)(vp, 0u);
    (Panel_setPointerEvents)(vp, PANEL_POINTER_NONE);

    (Panel_setBackground)(caret, Theme_color(THEME_COLOR_ACCENT));
    (Panel_setPointerEvents)(caret, PANEL_POINTER_NONE);
    (Panel_setVisible)(caret, false);

    Label_setHighlightable(txtLbl, true);
    Label_setHighlightColor(txtLbl, ColorRGBA_pack(59u, 130u, 246u, 128u));
    Label_setWrap(txtLbl, LABEL_WRAP_NONE);
    Label_setWrap(phLbl, LABEL_WRAP_NONE);

    if (!(Panel_addLabel)(vp, txtLbl)) {
        Label_destroy(&txtLbl);
        Label_destroy(&phLbl);
        Panel_destroy(&caret);
        Panel_destroy(&vp);
        TextInput_cleanup(ti);
        return false;
    }
    if (!(Panel_addLabel)(vp, phLbl)) {
        Label_destroy(&phLbl);
        Panel_destroy(&caret);
        Panel_destroy(&vp);
        TextInput_cleanup(ti);
        return false;
    }
    if (!(Panel_add)(vp, caret)) {
        Panel_destroy(&caret);
        Panel_destroy(&vp);
        TextInput_cleanup(ti);
        return false;
    }
    if (!(Panel_add)(p, vp)) {
        Panel_destroy(&vp);
        TextInput_cleanup(ti);
        return false;
    }

    tiSetViewport(ti, vp);
    tiSetTextLabel(ti, txtLbl);
    tiSetPlaceholderLabel(ti, phLbl);
    tiSetCaretPanel(ti, caret);

    (Panel_setRadius)(p, Theme_radius(Theme_zero(), 1u));
    (Panel_setClipsChildren)(p, true);
    (Panel_setFocusable)(p, true);
    (Panel_setDraggable)(p, true);
    (Panel_onPress)(p, tiOnPress, ti.pointer);
    (Panel_onDrag)(p, tiOnDrag, ti.pointer);
    (Panel_onRelease)(p, tiOnRelease, ti.pointer);
    (Panel_onScroll)(p, tiOnScroll, ti.pointer);
    (Panel_setOnKey)(p, tiOnKey, ti.pointer);
    (Panel_setOnChar)(p, tiOnChar, ti.pointer);
    (Panel_setOnFocus)(p, tiOnFocus, ti.pointer);
    (Panel_onTick)(p, tiOnTick, ti.pointer);
    (Panel_setOnLayout)(p, tiLayoutHook, ti.pointer);

    (discard) History_push(hist, "", 0u, 0u);
    tiSyncDisplayAndLayout(ti, w, h);
    return true;
}

static TextInput TextInput_init(TextInputMode mode, f32 width, f32 height)
{
    TextInputData *d = (TextInputData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(TextInputData));
    if (!d)
        return TextInput_zero();

    memset(d, 0, sizeof(TextInputData));
    TextInput ti = TextInput_zero();
    ti.id = TYPE_BYTE_ARRAY;
    ti.pointer = d;
    Panel p = tiBaseMut(ti);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = ti.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!TextInput_initInPlace(ti, mode, width, height, handler)) {
        MemoryArena_free(Darling_arena(), ti.pointer);
        return TextInput_zero();
    }
    return ti;
}

;;CONSTRUCTOR
TextInput TextInput_0()
{
    return TextInput_init(TEXT_INPUT_SINGLE, TEXT_INPUT_DEFAULT_W, TEXT_INPUT_DEFAULT_H);
}

;;CONSTRUCTOR
TextInput TextInput_2(f32 width, f32 height)
{
    return TextInput_init(TEXT_INPUT_SINGLE, width, height);
}

;;CONSTRUCTOR
TextInput TextInput_3(TextInputMode mode, f32 width, f32 height)
{
    return TextInput_init(mode, width, height);
}

;;DECONSTRUCT
fn TextInput_destroy(TextInput *ti)
{
    if (!ti)
        return;

    Panel p = TextInput_panel(*ti);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel TextInput_panel(TextInput ti)
{
    return (Panel ) tiBaseConst(ti);
}

fn TextInput_setText(TextInput ti, string text)
{
    if (!ti.pointer)
        return;

    string src = text ? text : "";
    u32 rawLen = (u32) strlen(src);
    utf8 *tmp = (utf8*) MemoryArena_alloc(Darling_arena(), 0, (bytes) rawLen + 1u);
    if (!tmp)
        return;

    u32 outLen = 0u;
    bool single = tiModeField(ti) == TEXT_INPUT_SINGLE;
    for (u32 i = 0u; i < rawLen; i++) {
        utf8 ch = src[i];
        if (ch == '\r')
            continue;

        if (ch == '\n' && single) {
            tmp[outLen] = ' ';
            outLen = outLen + 1u;
            continue;
        }
        tmp[outLen] = ch;
        outLen = outLen + 1u;
    }
    tmp[outLen] = '\0';

    History h = tiHistory(ti);
    if (h.pointer)
        History_clear(h);

    (discard) tiApplyReplace(ti, 0u, tiTextLen(ti), tmp, outLen, true, false);
    MemoryArena_free(Darling_arena(), tmp);
}

string TextInput_text(TextInput ti)
{
    if (!ti.pointer)
        return "";

    utf8 *buf = tiTextBuf(ti);
    return buf ? (string) buf : "";
}

fn TextInput_setPlaceholder(TextInput ti, string placeholder)
{
    if (!ti.pointer)
        return;

    string src = placeholder ? placeholder : "";
    u32 len = (u32) strlen(src);
    u32 curCap = tiPlaceholderCap(ti);
    if (len + 1u > curCap) {
        u32 nextCap = curCap > 0u ? curCap : TEXT_INPUT_INIT_CAP;
        while (nextCap < len + 1u) {
            if (nextCap > 0x3FFFFFFFu)
                return;

            nextCap = nextCap * 2u;
        }
        utf8 *grown = (utf8*) MemoryArena_realloc(Darling_arena(), tiPlaceholderBuf(ti), (bytes) nextCap);
        if (!grown)
            return;

        tiSetPlaceholderStorage(ti, grown, nextCap);
    }

    utf8 *pbuf = tiPlaceholderBuf(ti);
    if (!pbuf)
        return;

    memcpy(pbuf, src, (bytes) len + 1u);
    Label phLbl = tiPlaceholderLabel(ti);
    if (phLbl.pointer)
        Label_setText(phLbl, pbuf);

    tiSyncCurrent(ti);
}

string TextInput_placeholder(TextInput ti)
{
    if (!ti.pointer)
        return "";

    utf8 *pbuf = tiPlaceholderBuf(ti);
    return pbuf ? (string) pbuf : "";
}

fn TextInput_setMode(TextInput ti, TextInputMode mode)
{
    if (!ti.pointer)
        return;

    TextInputMode useMode = (mode == TEXT_INPUT_MULTILINE) ? TEXT_INPUT_MULTILINE : TEXT_INPUT_SINGLE;
    tiSetModeField(ti, useMode);
    if (useMode == TEXT_INPUT_SINGLE) {
        utf8 *buf = tiTextBuf(ti);
        u32 len = tiTextLen(ti);
        if (buf) {
            for (u32 i = 0u; i < len; i++) {
                if (buf[i] == '\n' || buf[i] == '\r')
                    buf[i] = ' ';
            }
        }
    }
    tiSyncCurrent(ti);
}

TextInputMode TextInput_mode(TextInput ti)
{
    return tiModeField(ti);
}

fn TextInput_setMaxLength(TextInput ti, u32 maxLen)
{
    if (!ti.pointer)
        return;

    tiSetMaxLenField(ti, maxLen);
    if (maxLen > 0u) {
        utf8 *buf = tiTextBuf(ti);
        u32 len = tiTextLen(ti);
        u32 cps = utf8CountCodepoints(buf ? buf : "", len);
        if (cps > maxLen) {
            u32 cut = utf8ByteForCodepoints(buf, len, maxLen);
            (discard) tiApplyReplace(ti, cut, len, "", 0u, false, false);
            return;
        }
    }
    tiSyncCurrent(ti);
}

u32 TextInput_maxLength(TextInput ti)
{
    return tiMaxLenField(ti);
}

fn TextInput_setReadOnly(TextInput ti, bool ro)
{
    if (!ti.pointer)
        return;

    tiSetReadOnlyField(ti, ro);
    tiSyncCurrent(ti);
}

bool TextInput_isReadOnly(TextInput ti)
{
    return tiReadOnlyField(ti);
}

fn TextInput_setError(TextInput ti, bool err)
{
    if (!ti.pointer)
        return;

    tiSetHasErrorField(ti, err);
    tiSyncVisualBorders(ti);
}

bool TextInput_hasError(TextInput ti)
{
    return tiHasErrorField(ti);
}

fn TextInput_setMasked(TextInput ti, bool masked)
{
    if (!ti.pointer)
        return;

    tiSetMaskedField(ti, masked);
    tiSyncCurrent(ti);
}

bool TextInput_isMasked(TextInput ti)
{
    return tiMaskedField(ti);
}

fn TextInput_setFont(TextInput ti, string family, f32 sizePx, bool bold)
{
    if (!ti.pointer)
        return;

    f32 sz = (isfinite(sizePx) && sizePx >= 6.0f) ? sizePx : LABEL_DEFAULT_FONT_SIZE;
    tiSetFontFamilyField(ti, family);
    tiSetFontProps(ti, sz, bold);
    string fam = tiFontFamilyField(ti);

    Label txtLbl = tiTextLabel(ti);
    Label phLbl = tiPlaceholderLabel(ti);
    if (txtLbl.pointer)
        Label_setFont(txtLbl, fam, sz, bold);

    if (phLbl.pointer)
        Label_setFont(phLbl, fam, sz, bold);

    tiSyncCurrent(ti);
    tiNotifyState(ti);
}

fn TextInput_setLigatures(TextInput ti, bool enabled)
{
    if (!ti.pointer)
        return;

    Label txtLbl = tiTextLabel(ti);
    Label phLbl = tiPlaceholderLabel(ti);
    if (txtLbl.pointer)
        Label_setLigatures(txtLbl, enabled);

    if (phLbl.pointer)
        Label_setLigatures(phLbl, enabled);

    tiSyncCurrent(ti);
}

fn TextInput_setSelection(TextInput ti, u32 start, u32 end)
{
    if (!ti.pointer)
        return;

    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 s0 = start > len ? len : start;
    u32 s1 = end > len ? len : end;
    if (buf) {
        s0 = utf8ClampBoundary(buf, len, s0);
        s1 = utf8ClampBoundary(buf, len, s1);
    }
    tiSetSelectionFields(ti, s0, s1);
    tiResetBlink(ti);
    tiSyncCurrent(ti);
    tiNotifyState(ti);
}

fn TextInput_selectAll(TextInput ti)
{
    if (!ti.pointer)
        return;

    tiSetSelectionFields(ti, 0u, tiTextLen(ti));
    tiResetBlink(ti);
    tiSyncCurrent(ti);
    tiNotifyState(ti);
}

u32 TextInput_selectionStart(TextInput ti)
{
    return tiSelStartField(ti);
}

u32 TextInput_selectionEnd(TextInput ti)
{
    return tiSelEndField(ti);
}

u32 TextInput_lineCount(TextInput ti)
{
    if (!ti.pointer)
        return 0u;

    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    if (!buf || len == 0u)
        return 1u;

    u32 lines = 1u;
    for (u32 i = 0u; i < len; i++) {
        if (buf[i] == '\n')
            lines = lines + 1u;
    }
    return lines;
}

fn TextInput_onChange(TextInput ti, TextInputChangeFn cb, any userdata)
{
    tiSetOnChangeFields(ti, cb, userdata);
}

fn TextInput_onSubmit(TextInput ti, TextInputSubmitFn cb, any userdata)
{
    tiSetOnSubmitFields(ti, cb, userdata);
}

fn TextInput_onResolveLayout(TextInput ti, Rect resolvedRect)
{
    if (!ti.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    tiSyncDisplayAndLayout(ti, resolvedRect.width, resolvedRect.height);
}

fn TextInput_setContentInsets(TextInput ti, f32 leftInset, f32 rightInset)
{
    if (!ti.pointer)
        return;

    f32 li = (isfinite(leftInset) && leftInset > 0.0f) ? leftInset : 0.0f;
    f32 ri = (isfinite(rightInset) && rightInset > 0.0f) ? rightInset : 0.0f;
    tiSetInsetsFields(ti, li, ri);
    tiSyncCurrent(ti);
}

fn TextInput_setFrameless(TextInput ti, bool frameless)
{
    if (!ti.pointer)
        return;

    tiSetFramelessField(ti, frameless);
    (Panel_setFocusRingVisible)(tiBaseMut(ti), !frameless);
    tiSyncVisualBorders(ti);
}

fn TextInput_setObserver(TextInput ti, TextInputChangeFn onChange,
                         TextInputSubmitFn onSubmit, TextInputStateFn onState, any ud)
{
    tiSetObserverFields(ti, onChange, onSubmit, onState, ud);
}

f32 TextInput_scrollY(TextInput ti)
{
    return tiScrollYField(ti);
}

f32 TextInput_lineHeight(TextInput ti)
{
    return tiMeasureLineHeight(ti);
}

f32 TextInput_padY(TextInput ti)
{
    Panel p = (Panel ) tiBaseConst(ti);
    if (!p.pointer)
        return TEXT_INPUT_MULTI_PAD_Y;

    Rect r = (Panel_resolvedRect)(p);
    f32 h = r.height > 0.0f ? r.height : (Panel_height)(p);
    return tiComputePadY(ti, h, tiMeasureLineHeight(ti));
}

u32 TextInput_caretLine(TextInput ti)
{
    if (!ti.pointer)
        return 1u;

    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 caret = tiSelEndField(ti);
    if (caret > len)
        caret = len;

    u32 line = 1u;
    for (u32 i = 0u; buf && i < caret; i++) {
        if (buf[i] == '\n')
            line = line + 1u;
    }
    return line;
}

u32 TextInput_caretCol(TextInput ti)
{
    if (!ti.pointer)
        return 1u;

    utf8 *buf = tiTextBuf(ti);
    u32 len = tiTextLen(ti);
    u32 caret = tiSelEndField(ti);
    if (!buf)
        return 1u;

    if (caret > len)
        caret = len;

    u32 ls = tiLineStartAt(buf, caret);
    return utf8CountCodepoints(buf + ls, caret - ls) + 1u;
}
