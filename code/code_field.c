/** darling/code/code_field.c -- monospace CodeField editor inheriting Panel. */

#include "vex.h"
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

_Static_assert(offsetof(CodeField, base) == 0, "CodeField must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CodeField
 * ============================================================================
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
 * private  Panel *gutterPanel     owns line-number gutter Panel, 1:1
 * private  Label *gutterLabel     owns line-number Label, 1:1
 * private  TextInput *editor      owns Menlo multiline TextInput, 1:1
 * private  Panel *statusPanel     owns bottom status footer Panel, 1:1
 * private  Label *statusLabel     owns token/line summary Label, 1:1
 * private  utf8 *gutterBuf        owns formatted line-number text, 1:N
 * private  utf8 language[]        active language label (default "C23")
 *
 * --CONSTRUCTORS-------------------------
 * public   CodeField(...)         0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   CodeField_destroy      destroys detached CodeField
 *
 * --GETTERS------------------------------
 * public   CodeField_panel        returns base Panel pointer
 * public   CodeField_text         returns editor source text
 * public   CodeField_language     returns active language tag
 * public   CodeField_lineCount    returns total line count
 * public   CodeField_editor       returns underlying multiline TextInput
 *
 * --SETTERS------------------------------
 * public   CodeField_setText      replaces editor text and refreshes gutter
 * public   CodeField_setLanguage  sets status footer language tag
 * public   CodeField_onChange     binds code change callback
 * ============================================================================
 */

;;GETTER
static Panel *cfBaseMut(CodeField *cf)
{
    if (!cf)
        return nullptr;

    return (Panel*) &(*cf).base;
}

;;GETTER
static const Panel *cfBaseConst(const CodeField *cf)
{
    if (!cf)
        return nullptr;

    return (Panel*) &(*cf).base;
}

;;GETTER
static Panel *cfGutterPanelField(const CodeField *cf)
{
    return cf ? (*cf).gutterPanel : nullptr;
}

;;GETTER
static Label *cfGutterLabelField(const CodeField *cf)
{
    return cf ? (*cf).gutterLabel : nullptr;
}

;;SETTER
static fn cfSetGutterFields(CodeField *cf, Panel *gp, Label *gl)
{
    if (!cf)
        return;

    (*cf).gutterPanel = gp;
    (*cf).gutterLabel = gl;
}

;;GETTER
static TextInput *cfEditorField(const CodeField *cf)
{
    return cf ? (*cf).editor : nullptr;
}

;;SETTER
static fn cfSetEditorField(CodeField *cf, TextInput *ed)
{
    if (cf)
        (*cf).editor = ed;
}

;;GETTER
static Panel *cfStatusPanelField(const CodeField *cf)
{
    return cf ? (*cf).statusPanel : nullptr;
}

;;GETTER
static Label *cfStatusLabelField(const CodeField *cf)
{
    return cf ? (*cf).statusLabel : nullptr;
}

;;SETTER
static fn cfSetStatusFields(CodeField *cf, Panel *sp, Label *sl)
{
    if (!cf)
        return;

    (*cf).statusPanel = sp;
    (*cf).statusLabel = sl;
}

;;GETTER
static utf8 *cfGutterBufField(const CodeField *cf)
{
    return cf ? (*cf).gutterBuf : nullptr;
}

;;GETTER
static u32 cfGutterCapField(const CodeField *cf)
{
    return cf ? (*cf).gutterCap : 0u;
}

;;SETTER
static fn cfSetGutterBufStorage(CodeField *cf, utf8 *buf, u32 cap)
{
    if (!cf)
        return;

    (*cf).gutterBuf = buf;
    (*cf).gutterCap = cap;
}

;;GETTER
static string cfLangField(const CodeField *cf)
{
    return cf ? (*cf).language : "C23";
}

;;SETTER
static fn cfSetLangField(CodeField *cf, string lang)
{
    if (!cf)
        return;

    string src = (lang && lang[0] != '\0') ? lang : "C23";
    bytes i = 0u;
    while (i + 1u < CODE_FIELD_LANG_CAP && src[i] != '\0') {
        (*cf).language[i] = src[i];
        i = i + 1u;
    }
    (*cf).language[i] = '\0';
}

;;GETTER
static utf8 *cfStatusBufMut(CodeField *cf)
{
    return cf ? (*cf).statusBuf : nullptr;
}

;;GETTER
static CodeFieldChangeFn cfOnChangeFn(const CodeField *cf)
{
    return cf ? (*cf).onChangeCb : nullptr;
}

;;GETTER
static any cfOnChangeUd(const CodeField *cf)
{
    return cf ? (*cf).onChangeUd : nullptr;
}

;;SETTER
static fn cfSetOnChangeFields(CodeField *cf, CodeFieldChangeFn cb, any ud)
{
    if (!cf)
        return;

    (*cf).onChangeCb = cb;
    (*cf).onChangeUd = ud;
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
static bool cfHideStatusField(const CodeField *cf)
{
    if (!cf)
        return false;

    return (*cf).hideStatus;
}

;;SETTER
static fn cfSetHideStatusField(CodeField *cf, bool hide)
{
    if (cf)
        (*cf).hideStatus = hide;
}

static fn cfSyncGutterAndStatus(CodeField *cf)
{
    if (!cf)
        return;

    TextInput *ed = cfEditorField(cf);
    Label *gl = cfGutterLabelField(cf);
    Label *sl = cfStatusLabelField(cf);
    if (!ed)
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
    if (gbuf && gcap > 0u && gl) {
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
    if (sbuf && sl && !cfHideStatusField(cf)) {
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

static fn cfSyncLayout(CodeField *cf, f32 width, f32 height)
{
    if (!cf)
        return;

    f32 w = width > 0.0f ? width : CF_DEFAULT_W;
    f32 h = height > 0.0f ? height : CF_DEFAULT_H;
    f32 statusH = (!cfHideStatusField(cf) && h > 64.0f) ? CF_STATUS_H : 0.0f;
    f32 edH = h - statusH;
    if (edH < 24.0f)
        edH = 24.0f;

    Label *gl = cfGutterLabelField(cf);
    f32 fontPx = gl ? Label_fontSize(gl) : CF_FONT_SIZE;
    f32 wantGutW = fontPx * 3.4f;
    if (wantGutW < CF_GUTTER_W)
        wantGutW = CF_GUTTER_W;

    f32 gutW = w > 120.0f ? wantGutW : 32.0f;
    f32 edW = w - gutW;
    if (edW < 32.0f)
        edW = 32.0f;

    Panel *gp = cfGutterPanelField(cf);
    if (gp) {
        (Panel_setLocation)(gp, 0.0f, 0.0f);
        (Panel_setSize)(gp, gutW, edH);
    }

    TextInput *ed = cfEditorField(cf);
    if (ed) {
        Panel *ep = TextInput_panel(ed);
        (Panel_setLocation)(ep, gutW, 0.0f);
        (Panel_setSize)(ep, edW, edH);
        if (gl) {
            f32 sy = TextInput_scrollY(ed);
            f32 py = TextInput_padY(ed);
            Label_setOffset(gl, 8.0f, py - sy);
        }
    }

    Panel *sp = cfStatusPanelField(cf);
    Label *sl = cfStatusLabelField(cf);
    if (sp) {
        (Panel_setVisible)(sp, statusH > 0.0f);
        (Panel_setLocation)(sp, 0.0f, edH);
        (Panel_setSize)(sp, w, statusH);
        if (sl && statusH > 0.0f) {
            f32 lh = Label_height(sl);
            Label_setOffset(sl, 12.0f, (statusH - lh) * 0.5f);
        }
    }
}

static fn cfObservedChange([[maybe_unused]] TextInput *ti, string text, any ud)
{
    CodeField *cf = (CodeField*) ud;
    if (!cf)
        return;

    cfSyncGutterAndStatus(cf);
    CodeFieldChangeFn cb = cfOnChangeFn(cf);
    if (cb)
        cb(cf, text, cfOnChangeUd(cf));
}

static fn cfObservedState([[maybe_unused]] TextInput *ti, any ud)
{
    cfSyncGutterAndStatus((CodeField*) ud);
}

static bool cfOnKey([[maybe_unused]] Panel *panel, i32 keyCode, u32 modifiers, bool isRepeat, any ud)
{
    CodeField *cf = (CodeField*) ud;
    TextInput *ed = cfEditorField(cf);
    if (!ed)
        return false;

    return Panel_dispatchKey(TextInput_panel(ed), keyCode, modifiers, isRepeat);
}

static bool cfOnChar([[maybe_unused]] Panel *panel, u32 codepoint, any ud)
{
    CodeField *cf = (CodeField*) ud;
    TextInput *ed = cfEditorField(cf);
    if (!ed)
        return false;

    return Panel_dispatchChar(TextInput_panel(ed), codepoint);
}

static fn cfLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    cfSyncLayout((CodeField*) ud, resolvedRect.width, resolvedRect.height);
}

static fn cfCleanupHook([[maybe_unused]] Panel *panel, any ud)
{
    CodeField *cf = (CodeField*) ud;
    if (!cf)
        return;

    utf8 *gbuf = cfGutterBufField(cf);
    if (gbuf) {
        MemoryArena_free(Darling_arena(), gbuf);
        cfSetGutterBufStorage(cf, nullptr, 0u);
    }
}

static CodeField *CodeField_init(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : CF_DEFAULT_W;
    f32 h = (isfinite(height) && height > 0.0f) ? height : CF_DEFAULT_H;
    if (w < CF_MIN_W)
        w = CF_MIN_W;

    if (h < CF_MIN_H)
        h = CF_MIN_H;

    CodeField *cf = (CodeField*) MemoryArena_alloc(Darling_arena(), 0, sizeof(CodeField));
    if (!cf)
        return nullptr;

    memset(cf, 0, sizeof(CodeField));
    Panel *p = cfBaseMut(cf);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = cf;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase((ContentPanel*) p, w, h, handler)) {
        MemoryArena_free(Darling_arena(), cf);
        return nullptr;
    }

    (Panel_setOnCleanup)(p, cfCleanupHook, cf);

    utf8 *gbuf = (utf8*) MemoryArena_alloc(Darling_arena(), 0, CF_GUTTER_CAP_MIN);
    if (!gbuf) {
        Panel_destroy(p);
        return nullptr;
    }
    gbuf[0] = '\0';
    cfSetGutterBufStorage(cf, gbuf, CF_GUTTER_CAP_MIN);
    cfSetLangField(cf, "C23");

    Panel *gp = Panel(CF_GUTTER_W, h - CF_STATUS_H);
    Label *gl = Label("  1", Theme_color(THEME_COLOR_TEXT_MUTED));
    TextInput *ed = TextInput(TEXT_INPUT_MULTILINE, w - CF_GUTTER_W, h - CF_STATUS_H);
    Panel *sp = Panel(w, CF_STATUS_H);
    Label *sl = Label("", Theme_color(THEME_COLOR_TEXT_MUTED));
    if (!gp || !gl || !ed || !sp || !sl) {
        Label_destroy(gl);
        Label_destroy(sl);
        Panel_destroy(gp);
        TextInput_destroy(ed);
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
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
    TextInput_setObserver(ed, cfObservedChange, nullptr, cfObservedState, cf);

    (Panel_setClipsChildren)(sp, true);
    (Panel_setBackground)(sp, Theme_color(THEME_COLOR_SURFACE_ALT));
    (Panel_setBorderWidth)(sp, 0.0f);
    (Panel_setPointerEvents)(sp, PANEL_POINTER_NONE);
    Label_setFont(sl, "Menlo", 11.5f, false);

    if (!(Panel_addLabel)(gp, gl)) {
        Label_destroy(gl);
        Label_destroy(sl);
        Panel_destroy(gp);
        TextInput_destroy(ed);
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
    }
    if (!(Panel_addLabel)(sp, sl)) {
        Label_destroy(sl);
        Panel_destroy(gp);
        TextInput_destroy(ed);
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
    }
    if (!(Panel_add)(p, gp)) {
        Panel_destroy(gp);
        TextInput_destroy(ed);
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
    }
    if (!(Panel_add)(p, TextInput_panel(ed))) {
        TextInput_destroy(ed);
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
    }
    if (!(Panel_add)(p, sp)) {
        Panel_destroy(sp);
        Panel_destroy(p);
        return nullptr;
    }

    cfSetGutterFields(cf, gp, gl);
    cfSetEditorField(cf, ed);
    cfSetStatusFields(cf, sp, sl);

    (Panel_setClipsChildren)(p, true);
    (Panel_setBackground)(p, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.5f);
    (Panel_setRadius)(p, Theme_radius(nullptr, 1u));
    (Panel_setOnKey)(p, cfOnKey, cf);
    (Panel_setOnChar)(p, cfOnChar, cf);
    (Panel_setOnLayout)(p, cfLayoutHook, cf);

    cfSyncLayout(cf, w, h);
    cfSyncGutterAndStatus(cf);
    return cf;
}

;;CONSTRUCTOR
CodeField *CodeField_0()
{
    return CodeField_init(CF_DEFAULT_W, CF_DEFAULT_H);
}

;;CONSTRUCTOR
CodeField *CodeField_2(f32 width, f32 height)
{
    return CodeField_init(width, height);
}

;;DECONSTRUCT
fn CodeField_destroy(CodeField *cf)
{
    if (!cf)
        return;

    Panel *p = CodeField_panel(cf);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

;;GETTER
Panel *CodeField_panel(const CodeField *cf)
{
    return (Panel*) cfBaseConst(cf);
}

fn CodeField_setText(CodeField *cf, string text)
{
    if (!cf)
        return;

    TextInput_setText(cfEditorField(cf), text);
    cfSyncGutterAndStatus(cf);
}

string CodeField_text(const CodeField *cf)
{
    if (!cf)
        return "";

    return TextInput_text(cfEditorField(cf));
}

fn CodeField_setLanguage(CodeField *cf, string lang)
{
    if (!cf)
        return;

    cfSetLangField(cf, lang);
    cfSyncGutterAndStatus(cf);
}

string CodeField_language(const CodeField *cf)
{
    return cfLangField(cf);
}

fn CodeField_setFont(CodeField *cf, string family, f32 sizePx, bool bold)
{
    if (!cf)
        return;

    TextInput *ed = cfEditorField(cf);
    Label *gl = cfGutterLabelField(cf);
    Label *sl = cfStatusLabelField(cf);
    if (ed)
        TextInput_setFont(ed, family, sizePx, bold);

    if (gl)
        Label_setFont(gl, family, sizePx, bold);

    if (sl) {
        f32 statusPx = sizePx * 0.68f;
        if (statusPx < 11.0f)
            statusPx = 11.0f;

        if (statusPx > 13.0f)
            statusPx = 13.0f;

        Label_setFont(sl, family, statusPx, false);
    }

    Panel *p = cfBaseMut(cf);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    cfSyncLayout(cf, w, h);
}

fn CodeField_setLigatures(CodeField *cf, bool enabled)
{
    if (!cf)
        return;

    TextInput *ed = cfEditorField(cf);
    if (ed)
        TextInput_setLigatures(ed, enabled);
}

/**
 * Shows or hides CodeField's built-in bottom status footer.
 * @param cf   target CodeField
 * @param show true to show built-in status footer, false to hide it
 */
fn CodeField_setShowStatus(CodeField *cf, bool show)
{
    if (!cf)
        return;

    cfSetHideStatusField(cf, !show);
    Panel *p = cfBaseMut(cf);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    cfSyncLayout(cf, w, h);
}

u32 CodeField_lineCount(const CodeField *cf)
{
    if (!cf)
        return 0u;

    return TextInput_lineCount(cfEditorField(cf));
}

TextInput *CodeField_editor(const CodeField *cf)
{
    return cfEditorField(cf);
}

fn CodeField_onChange(CodeField *cf, CodeFieldChangeFn cb, any userdata)
{
    cfSetOnChangeFields(cf, cb, userdata);
}
