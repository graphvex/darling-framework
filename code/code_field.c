/** darling/code/code_field.c -- monospace CodeField editor inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "code/code_field_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CF_DEFAULT_W      520.0f
#define CF_DEFAULT_H      320.0f
#define CF_MIN_W          140.0f
#define CF_MIN_H          96.0f
#define CF_GUTTER_W       48.0f
#define CF_STATUS_H       24.0f
#define CF_FONT_SIZE      13.0f
#define CF_GUTTER_CAP_MIN 256u

_Static_assert(offsetof(CodeFieldData, base) == 0, "CodeField must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CodeField ============================================================================
 * Monospace source-code editor widget inheriting Panel at offset 0. Composes
 * a clipped left line-number gutter Panel, a multiline Menlo TextInput child
 * synchronized on scroll/edit/caret changes, and a bottom status footer
 * displaying cursor line/column, line/character/token counts, and language.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CodeField (code/code_field.c)
 * ============================================================================
 * Monospace code editor with line-number gutter and live token status bar.
 *
 * --CONSTANTS----------------------------
 * private  CF_DEFAULT_W           default editor width (520.0)
 * private  CF_DEFAULT_H           default editor height (320.0)
 * private  CF_GUTTER_W            left line-number gutter width (48.0)
 * private  CF_STATUS_H            bottom status bar height (24.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded host Panel at offset 0
 * private  Panel gutterPanel     owns line-number gutter Panel, 1:1
 * private  Label gutterLabel     owns line-number Label, 1:1
 * private  TextInput editor      owns Menlo multiline TextInput, 1:1
 * private  Panel statusPanel     owns bottom status footer Panel, 1:1
 * private  Label statusLabel     owns token/line summary Label, 1:1
 * private  utf8 *gutterBuf        owns formatted line-number text, 1:N
 * private  utf8 language[]        active language label (default "C23")
 *
 * --CONSTRUCTORS-------------------------
 * public   CodeField(...)         0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   CodeField_destroy      destroys detached CodeField * --GETTERS------------------------------
 * public   CodeField_panel        returns base Panel pointer
 * public   CodeField_text         returns editor source text
 * public   CodeField_language     returns active language tag
 * public   CodeField_lineCount    returns total line count
 * public   CodeField_editor       returns underlying multiline TextInput * --SETTERS------------------------------
 * public   CodeField_setText      replaces editor text and refreshes gutter
 * public   CodeField_setLanguage  sets status footer language tag
 * public   CodeField_onChange     binds code change callback
 * ============================================================================
 */

;;GETTER
static Panel cfBaseMut(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = cf.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel cfBaseConst(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = cf.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel cfGutterPanelField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).gutterPanel;
}

;;GETTER
static Label cfGutterLabelField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).gutterLabel;
}

;;SETTER
static fn cfSetGutterFields(CodeField cf, Panel gp, Label gl)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return;

    (*d).gutterPanel = gp;
    (*d).gutterLabel = gl;
}

;;GETTER
static TextInput cfEditorField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return TextInput_zero();

    return (*d).editor;
}

;;SETTER
static fn cfSetEditorField(CodeField cf, TextInput ed)
{
    CodeFieldData *d = cf.pointer;
    if (d && d != FREED)
        (*d).editor = ed;
}

;;GETTER
static Panel cfStatusPanelField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).statusPanel;
}

;;GETTER
static Label cfStatusLabelField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).statusLabel;
}

;;SETTER
static fn cfSetStatusFields(CodeField cf, Panel sp, Label sl)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return;

    (*d).statusPanel = sp;
    (*d).statusLabel = sl;
}

;;GETTER
static utf8 *cfGutterBufField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).gutterBuf;
}

;;GETTER
static u32 cfGutterCapField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).gutterCap;
}

;;SETTER
static fn cfSetGutterBufStorage(CodeField cf, utf8 *buf, u32 cap)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return;

    (*d).gutterBuf = buf;
    (*d).gutterCap = cap;
}

;;GETTER
static string cfLangField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return "C23";

    return (*d).language;
}

;;SETTER
static fn cfSetLangField(CodeField cf, string lang)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return;

    string src = (lang && lang[0] != '\0') ? lang : "C23";
    bytes i = 0u;
    while (i + 1u < CODE_FIELD_LANG_CAP && src[i] != '\0') {
        (*d).language[i] = src[i];
        i = i + 1u;
    }
    (*d).language[i] = '\0';
}

;;GETTER
static utf8 *cfStatusBufMut(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).statusBuf;
}

;;GETTER
static CodeFieldChangeFn cfOnChangeFn(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any cfOnChangeUd(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn cfSetOnChangeFields(CodeField cf, CodeFieldChangeFn cb, any ud)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

static bool cfIsIdentChar(utf8 ch)
{
    if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
        (ch >= '0' && ch <= '9') || ch == '_' || (u8) ch >= 0x80u) {
        return true;
    }
    return false;
}

static bool cfIsSpaceChar(utf8 ch)
{
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
}

static u32 cfCountTokens(string code)
{
    if (!code)
        return 0u;

    u32 count = 0u;
    u32 i = 0u;
    while (code[i] != '\0') {
        if (cfIsSpaceChar(code[i])) {
            i = i + 1u;
            continue;
        }
        count = count + 1u;
        if (cfIsIdentChar(code[i])) {
            while (code[i] != '\0' && cfIsIdentChar(code[i]))
                i = i + 1u;
        } else {
            i = i + 1u;
        }
    }
    return count;
}

;;GETTER
static bool cfHideStatusField(CodeField cf)
{
    CodeFieldData *d = cf.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hideStatus;
}

;;SETTER
static fn cfSetHideStatusField(CodeField cf, bool hide)
{
    CodeFieldData *d = cf.pointer;
    if (d && d != FREED)
        (*d).hideStatus = hide;
}

static fn cfSyncGutterAndStatus(CodeField cf)
{
    if (!cf.pointer)
        return;

    TextInput ed = cfEditorField(cf);
    Label gl = cfGutterLabelField(cf);
    Label sl = cfStatusLabelField(cf);
    if (!ed.pointer)
        return;

    u32 lines = TextInput_lineCount(ed);
    if (lines == 0u)
        lines = 1u;

    u32 needed = lines * 12u + 8u;
    u32 curCap = cfGutterCapField(cf);
    if (needed > curCap) {
        u32 nextCap = curCap > 0u ? curCap : CF_GUTTER_CAP_MIN;
        while (nextCap < needed)
            nextCap = nextCap * 2u;

        utf8 *grown = (utf8*) MemoryArena_realloc(Darling_arena(), cfGutterBufField(cf), (bytes) nextCap);
        if (grown)
            cfSetGutterBufStorage(cf, grown, nextCap);
    }

    utf8 *gbuf = cfGutterBufField(cf);
    u32 gcap = cfGutterCapField(cf);
    if (gbuf && gcap > 0u && gl.pointer) {
        u32 pos = 0u;
        for (u32 ln = 1u; ln <= lines && pos + 8u < gcap; ln++) {
            i32 n = snprintf(gbuf + pos, (bytes) (gcap - pos),
                             ln < lines ? "%3u\n" : "%3u", ln);
            if (n <= 0)
                break;

            pos += (u32) n;
        }
        gbuf[pos] = '\0';
        Label_setText(gl, gbuf);
        f32 sy = TextInput_scrollY(ed);
        f32 py = TextInput_padY(ed);
        Label_setOffset(gl, 8.0f, py - sy);
    }

    utf8 *sbuf = cfStatusBufMut(cf);
    if (sbuf && sl.pointer && !cfHideStatusField(cf)) {
        string code = TextInput_text(ed);
        u32 chars = (u32) strlen(code);
        u32 toks = cfCountTokens(code);
        u32 ln = TextInput_caretLine(ed);
        u32 col = TextInput_caretCol(ed);
        snprintf(sbuf, CODE_FIELD_STATUS_CAP,
                 "Ln %u, Col %u  |  %u lines, %u chars, %u tokens  |  %s",
                 ln, col, lines, chars, toks, cfLangField(cf));
        Label_setText(sl, sbuf);
    }
}

static fn cfSyncLayout(CodeField cf, f32 width, f32 height)
{
    if (!cf.pointer)
        return;

    f32 w = width > 0.0f ? width : CF_DEFAULT_W;
    f32 h = height > 0.0f ? height : CF_DEFAULT_H;
    f32 statusH = (!cfHideStatusField(cf) && h > 64.0f) ? CF_STATUS_H : 0.0f;
    f32 edH = h - statusH;
    if (edH < 24.0f)
        edH = 24.0f;

    Label gl = cfGutterLabelField(cf);
    f32 fontPx = gl.pointer ? Label_fontSize(gl) : CF_FONT_SIZE;
    f32 wantGutW = fontPx * 3.4f;
    if (wantGutW < CF_GUTTER_W)
        wantGutW = CF_GUTTER_W;

    f32 gutW = w > 120.0f ? wantGutW : 32.0f;
    f32 edW = w - gutW;
    if (edW < 32.0f)
        edW = 32.0f;

    Panel gp = cfGutterPanelField(cf);
    if (gp.pointer) {
        (Panel_setLocation)(gp, 0.0f, 0.0f);
        (Panel_setSize)(gp, gutW, edH);
    }

    TextInput ed = cfEditorField(cf);
    if (ed.pointer) {
        Panel ep = TextInput_panel(ed);
        (Panel_setLocation)(ep, gutW, 0.0f);
        (Panel_setSize)(ep, edW, edH);
        if (gl.pointer) {
            f32 sy = TextInput_scrollY(ed);
            f32 py = TextInput_padY(ed);
            Label_setOffset(gl, 8.0f, py - sy);
        }
    }

    Panel sp = cfStatusPanelField(cf);
    Label sl = cfStatusLabelField(cf);
    if (sp.pointer) {
        (Panel_setVisible)(sp, statusH > 0.0f);
        (Panel_setLocation)(sp, 0.0f, edH);
        (Panel_setSize)(sp, w, statusH);
        if (sl.pointer && statusH > 0.0f) {
            f32 lh = Label_height(sl);
            Label_setOffset(sl, 12.0f, (statusH - lh) * 0.5f);
        }
    }
}

static fn cfObservedChange([[maybe_unused]] TextInput ti, string text, any ud)
{
    CodeField cf = CodeField_zero();
    cf.id = TYPE_BYTE_ARRAY;
    cf.pointer = (CodeFieldData*) ud;
    if (!cf.pointer)
        return;

    cfSyncGutterAndStatus(cf);
    CodeFieldChangeFn cb = cfOnChangeFn(cf);
    if (cb)
        cb(cf, text, cfOnChangeUd(cf));
}

static fn cfObservedState([[maybe_unused]] TextInput ti, any ud)
{
    CodeField _h = CodeField_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (CodeFieldData*) ud;
    cfSyncGutterAndStatus(_h);
}

static bool cfOnKey([[maybe_unused]] Panel panel, i32 keyCode, u32 modifiers, bool isRepeat, any ud)
{
    CodeField cf = CodeField_zero();
    cf.id = TYPE_BYTE_ARRAY;
    cf.pointer = (CodeFieldData*) ud;
    TextInput ed = cfEditorField(cf);
    if (!ed.pointer)
        return false;

    return Panel_dispatchKey(TextInput_panel(ed), keyCode, modifiers, isRepeat);
}

static bool cfOnChar([[maybe_unused]] Panel panel, u32 codepoint, any ud)
{
    CodeField cf = CodeField_zero();
    cf.id = TYPE_BYTE_ARRAY;
    cf.pointer = (CodeFieldData*) ud;
    TextInput ed = cfEditorField(cf);
    if (!ed.pointer)
        return false;

    return Panel_dispatchChar(TextInput_panel(ed), codepoint);
}

static fn cfLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    CodeField _h = CodeField_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (CodeFieldData*) ud;
    cfSyncLayout(_h, resolvedRect.width, resolvedRect.height);
}

static fn cfCleanupHook([[maybe_unused]] Panel panel, any ud)
{
    CodeField cf = CodeField_zero();
    cf.id = TYPE_BYTE_ARRAY;
    cf.pointer = (CodeFieldData*) ud;
    if (!cf.pointer)
        return;

    utf8 *gbuf = cfGutterBufField(cf);
    if (gbuf) {
        MemoryArena_free(Darling_arena(), gbuf);
        cfSetGutterBufStorage(cf, nullptr, 0u);
    }
}

static CodeField CodeField_init(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : CF_DEFAULT_W;
    f32 h = (isfinite(height) && height > 0.0f) ? height : CF_DEFAULT_H;
    if (w < CF_MIN_W)
        w = CF_MIN_W;

    if (h < CF_MIN_H)
        h = CF_MIN_H;

    CodeFieldData *d = (CodeFieldData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CodeFieldData));
    if (!d)
        return CodeField_zero();

    memset(d, 0, sizeof(CodeFieldData));
    CodeField cf = CodeField_zero();
    cf.id = TYPE_BYTE_ARRAY;
    cf.pointer = d;
    Panel p = cfBaseMut(cf);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = cf.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, handler)) {
        MemoryArena_free(Darling_arena(), cf.pointer);
        return CodeField_zero();
    }

    (Panel_setOnCleanup)(p, cfCleanupHook, cf.pointer);

    utf8 *gbuf = (utf8*) MemoryArena_alloc(Darling_arena(), 0, CF_GUTTER_CAP_MIN);
    if (!gbuf) {
        Panel_destroy(&p);
        return CodeField_zero();
    }
    gbuf[0] = '\0';
    cfSetGutterBufStorage(cf, gbuf, CF_GUTTER_CAP_MIN);
    cfSetLangField(cf, "C23");

    Panel gp = Panel(CF_GUTTER_W, h - CF_STATUS_H);
    Label gl = Label("  1", Theme_color(THEME_COLOR_TEXT_MUTED));
    TextInput ed = TextInput(TEXT_INPUT_MULTILINE, w - CF_GUTTER_W, h - CF_STATUS_H);
    Panel sp = Panel(w, CF_STATUS_H);
    Label sl = Label("", Theme_color(THEME_COLOR_TEXT_MUTED));
    if (!gp.pointer || !gl.pointer || !ed.pointer || !sp.pointer || !sl.pointer) {
        Label_destroy(&gl);
        Label_destroy(&sl);
        Panel_destroy(&gp);
        TextInput_destroy(&ed);
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }

    (Panel_setClipsChildren)(gp, true);
    (Panel_setBackground)(gp, 0u);
    (Panel_setBorderWidth)(gp, 0.0f);
    (Panel_setPointerEvents)(gp, PANEL_POINTER_NONE);
    Label_setFont(gl, "Menlo", CF_FONT_SIZE, false);
    Label_setWrap(gl, LABEL_WRAP_NONE);

    (Panel_setRadius)(TextInput_panel(ed), 0.0f);
    (Panel_setBorderWidth)(TextInput_panel(ed), 0.0f);
    TextInput_setFrameless(ed, true);
    TextInput_setFont(ed, "Menlo", CF_FONT_SIZE, false);
    TextInput_setPlaceholder(ed, "Enter code...");
    TextInput_setObserver(ed, cfObservedChange, nullptr, cfObservedState, cf.pointer);

    (Panel_setClipsChildren)(sp, true);
    (Panel_setBackground)(sp, Theme_color(THEME_COLOR_SURFACE_ALT));
    (Panel_setBorderWidth)(sp, 0.0f);
    (Panel_setPointerEvents)(sp, PANEL_POINTER_NONE);
    Label_setFont(sl, "Menlo", 11.5f, false);

    if (!(Panel_addLabel)(gp, gl)) {
        Label_destroy(&gl);
        Label_destroy(&sl);
        Panel_destroy(&gp);
        TextInput_destroy(&ed);
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }
    if (!(Panel_addLabel)(sp, sl)) {
        Label_destroy(&sl);
        Panel_destroy(&gp);
        TextInput_destroy(&ed);
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }
    if (!(Panel_add)(p, gp)) {
        Panel_destroy(&gp);
        TextInput_destroy(&ed);
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }
    if (!(Panel_add)(p, TextInput_panel(ed))) {
        TextInput_destroy(&ed);
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }
    if (!(Panel_add)(p, sp)) {
        Panel_destroy(&sp);
        Panel_destroy(&p);
        return CodeField_zero();
    }

    cfSetGutterFields(cf, gp, gl);
    cfSetEditorField(cf, ed);
    cfSetStatusFields(cf, sp, sl);

    (Panel_setClipsChildren)(p, true);
    (Panel_setBackground)(p, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.5f);
    (Panel_setRadius)(p, Theme_radius(Theme_zero(), 1u));
    (Panel_setOnKey)(p, cfOnKey, cf.pointer);
    (Panel_setOnChar)(p, cfOnChar, cf.pointer);
    (Panel_setOnLayout)(p, cfLayoutHook, cf.pointer);

    cfSyncLayout(cf, w, h);
    cfSyncGutterAndStatus(cf);
    return cf;
}

;;CONSTRUCTOR
CodeField CodeField_0()
{
    return CodeField_init(CF_DEFAULT_W, CF_DEFAULT_H);
}

;;CONSTRUCTOR
CodeField CodeField_2(f32 width, f32 height)
{
    return CodeField_init(width, height);
}

;;DECONSTRUCT
fn CodeField_destroy(CodeField *cf)
{
    if (!cf)
        return;

    Panel p = CodeField_panel(*cf);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel CodeField_panel(CodeField cf)
{
    return (Panel ) cfBaseConst(cf);
}

fn CodeField_setText(CodeField cf, string text)
{
    if (!cf.pointer)
        return;

    TextInput_setText(cfEditorField(cf), text);
    cfSyncGutterAndStatus(cf);
}

string CodeField_text(CodeField cf)
{
    if (!cf.pointer)
        return "";

    return TextInput_text(cfEditorField(cf));
}

fn CodeField_setLanguage(CodeField cf, string lang)
{
    if (!cf.pointer)
        return;

    cfSetLangField(cf, lang);
    cfSyncGutterAndStatus(cf);
}

string CodeField_language(CodeField cf)
{
    return cfLangField(cf);
}

fn CodeField_setFont(CodeField cf, string family, f32 sizePx, bool bold)
{
    if (!cf.pointer)
        return;

    TextInput ed = cfEditorField(cf);
    Label gl = cfGutterLabelField(cf);
    Label sl = cfStatusLabelField(cf);
    if (ed.pointer)
        TextInput_setFont(ed, family, sizePx, bold);

    if (gl.pointer)
        Label_setFont(gl, family, sizePx, bold);

    if (sl.pointer) {
        f32 statusPx = sizePx * 0.68f;
        if (statusPx < 11.0f)
            statusPx = 11.0f;

        if (statusPx > 13.0f)
            statusPx = 13.0f;

        Label_setFont(sl, family, statusPx, false);
    }

    Panel p = cfBaseMut(cf);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    cfSyncLayout(cf, w, h);
}

fn CodeField_setLigatures(CodeField cf, bool enabled)
{
    if (!cf.pointer)
        return;

    TextInput ed = cfEditorField(cf);
    if (ed.pointer)
        TextInput_setLigatures(ed, enabled);
}

/**
 * Shows or hides CodeField's built-in bottom status footer.
 * @param cf   target CodeField @param show true to show built-in status footer, false to hide it
 */
fn CodeField_setShowStatus(CodeField cf, bool show)
{
    if (!cf.pointer)
        return;

    cfSetHideStatusField(cf, !show);
    Panel p = cfBaseMut(cf);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    cfSyncLayout(cf, w, h);
}

u32 CodeField_lineCount(CodeField cf)
{
    if (!cf.pointer)
        return 0u;

    return TextInput_lineCount(cfEditorField(cf));
}

TextInput CodeField_editor(CodeField cf)
{
    return cfEditorField(cf);
}

fn CodeField_onChange(CodeField cf, CodeFieldChangeFn cb, any userdata)
{
    cfSetOnChangeFields(cf, cb, userdata);
}
