/** darling/label/rich_label.c -- multi-span RichLabel inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "label/rich_label_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define RICH_DEFAULT_WIDTH  420.0f
#define RICH_DEFAULT_HEIGHT 64.0f
#define RICH_INIT_SPANS     8u
#define RICH_INIT_FRAGS     16u

_Static_assert(offsetof(RichLabelData, base) == 0, "RichLabel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: RichLabel (graphvex/darling/label/rich_label.c)
 * ============================================================================
 * Multi-span inline rich text widget inheriting Panel at offset 0. Supports
 * ordered plain, bold, italic, code, strikethrough, underline, link, mention,
 * and interactive click-to-reveal spoiler spans with automatic word wrapping
 * and fragment-level hit testing.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: RichLabel (label/rich_label.c)
 * ============================================================================
 * Ordered inline span layout container with clickable links and spoilers.
 *
 * --CONSTANTS----------------------------
 * private  RICH_DEFAULT_WIDTH  default width (420.0)
 * private  RICH_DEFAULT_HEIGHT default height (64.0)
 * private  RICH_INIT_SPANS     initial span array capacity (8)
 * private  RICH_INIT_FRAGS     initial fragment array capacity (16)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  RichSpan *spans     owned span array
 * private  u32 spanCount       active span count
 * private  u32 spanCap         allocated span capacity
 * private  RichFrag *frags     owned fragment array
 * private  u32 fragCount       active fragment count
 * private  u32 fragCap         allocated fragment capacity
 * private  utf8 fontFamily[]   proportional font family
 * private  utf8 monoFamily[]   monospace font family
 * private  f32 fontSize        base body font size
 * private  f32 contentHeight   total laid-out height
 * private  f32 lastLayoutW     width of last layout pass
 * private  RichLinkClickFn onLinkCb       link click callback
 * private  any onLinkUd                   link callback userdata
 * private  RichSpoilerToggleFn onSpoilerCb spoiler toggle callback
 * private  any onSpoilerUd                spoiler callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   RichLabel(...)      0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   RichLabel_destroy   destroys detached RichLabel public   RichLabel_clear     frees all spans, fragments, and child panels
 * public   RichLabel_addSpan   appends styled span and reflows
 * public   RichLabel_relayout  reflows inline fragments within current width
 * public   RichLabel_hitSpanAt hit-tests span index at local point
 * public   RichLabel_clickAt   triggers link or spoiler hit at local point
 * private  richCleanupHook     Panel_setOnCleanup callback
 * private  richRelayoutWidth   word-wrapping fragment builder
 * private  richSyncSpoilerSpan updates spoiler fragments in place on toggle
 * private  richOnFragRelease   handles link/spoiler fragment pointer click
 * private  richLayoutHook      Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   RichLabel_panel     returns base Panel pointer
 * public   RichLabel_spanCount returns span count
 * public   RichLabel_isSpoilerRevealed returns spoiler reveal flag
 * public   RichLabel_contentHeight returns computed content height
 *
 * --SETTERS------------------------------
 * public   RichLabel_setSpoilerRevealed toggles spoiler span reveal state
 * public   RichLabel_setFontFamily sets proportional font family
 * public   RichLabel_setMonoFamily sets monospace font family
 * public   RichLabel_setFontSize sets base font size
 * public   RichLabel_onLinkClick binds link click callback
 * public   RichLabel_onSpoilerToggle binds spoiler toggle callback
 * ============================================================================
 */

;;GETTER
static Panel RichLabel_baseMut(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = rl.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel RichLabel_baseConst(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = rl.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static RichSpan *RichLabel_spansField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).spans;
}

;;GETTER
static u32 RichLabel_spanCountField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).spanCount;
}

;;SETTER
static fn RichLabel_setSpanCountField(RichLabel rl, u32 n)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).spanCount = n;
}

;;GETTER
static u32 RichLabel_spanCapField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).spanCap;
}

;;SETTER
static fn RichLabel_setSpanStorage(RichLabel rl, RichSpan *spans, u32 cap)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).spans = spans;
    (*d).spanCap = cap;
}

;;GETTER
static RichFrag *RichLabel_fragsField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).frags;
}

;;GETTER
static u32 RichLabel_fragCountField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).fragCount;
}

;;SETTER
static fn RichLabel_setFragCountField(RichLabel rl, u32 n)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).fragCount = n;
}

;;GETTER
static u32 RichLabel_fragCapField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).fragCap;
}

;;SETTER
static fn RichLabel_setFragStorage(RichLabel rl, RichFrag *frags, u32 cap)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).frags = frags;
    (*d).fragCap = cap;
}

;;GETTER
static string RichLabel_fontFamilyField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return "Helvetica";

    return (*d).fontFamily;
}

;;GETTER
static utf8 *RichLabel_fontFamilyBuf(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).fontFamily;
}

;;GETTER
static string RichLabel_monoFamilyField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return "Menlo";

    return (*d).monoFamily;
}

;;GETTER
static utf8 *RichLabel_monoFamilyBuf(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).monoFamily;
}

;;GETTER
static f32 RichLabel_fontSizeField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 14.0f;

    return (*d).fontSize;
}

;;SETTER
static fn RichLabel_setFontSizeField(RichLabel rl, f32 px)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).fontSize = px;
}

;;GETTER
static f32 RichLabel_contentHField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentHeight;
}

;;SETTER
static fn RichLabel_setContentHField(RichLabel rl, f32 h)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).contentHeight = h;
}

;;GETTER
static f32 RichLabel_lastWField(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lastLayoutW;
}

;;SETTER
static fn RichLabel_setLastWField(RichLabel rl, f32 w)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).lastLayoutW = w;
}

;;GETTER
static RichLinkClickFn RichLabel_onLinkFn(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onLinkCb;
}

;;GETTER
static any RichLabel_onLinkData(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onLinkUd;
}

;;SETTER
static fn RichLabel_setOnLinkFields(RichLabel rl, RichLinkClickFn cb, any ud)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).onLinkCb = cb;
    (*d).onLinkUd = ud;
}

;;GETTER
static RichSpoilerToggleFn RichLabel_onSpoilerFn(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSpoilerCb;
}

;;GETTER
static any RichLabel_onSpoilerData(RichLabel rl)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSpoilerUd;
}

;;SETTER
static fn RichLabel_setOnSpoilerFields(RichLabel rl, RichSpoilerToggleFn cb, any ud)
{
    RichLabelData *d = rl.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSpoilerCb = cb;
    (*d).onSpoilerUd = ud;
}

;;GETTER
static RichSpanKind RichSpan_kindField(const RichSpan *sp)
{
    if (!sp)
        return RICH_SPAN_TEXT;

    return (*sp).kind;
}

;;GETTER
static utf8 *RichSpan_textField(const RichSpan *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).text;
}

;;GETTER
static utf8 *RichSpan_urlField(const RichSpan *sp)
{
    if (!sp)
        return nullptr;

    return (*sp).url;
}

;;GETTER
static u32 RichSpan_colorField(const RichSpan *sp)
{
    if (!sp)
        return 0u;

    return (*sp).colorRGBA;
}

;;GETTER
static bool RichSpan_revealedField(const RichSpan *sp)
{
    if (!sp)
        return false;

    return (*sp).revealed;
}

;;SETTER
static fn RichSpan_setRevealedField(RichSpan *sp, bool v)
{
    if (!sp)
        return;

    (*sp).revealed = v;
}

;;SETTER
static fn RichSpan_initRecord(RichSpan *sp, RichSpanKind kind, utf8 *text, utf8 *url, u32 colorRGBA)
{
    if (!sp)
        return;

    memset(sp, 0, sizeof(RichSpan));
    (*sp).kind = kind;
    (*sp).text = text;
    (*sp).url = url;
    (*sp).colorRGBA = colorRGBA;
    (*sp).revealed = false;
}

;;SETTER
static fn RichSpan_clearOwned(RichSpan *sp)
{
    if (!sp)
        return;

    (*sp).text = nullptr;
    (*sp).url = nullptr;
}

;;GETTER
static RichLabel RichFrag_ownerField(const RichFrag *f)
{
    if (!f)
        return RichLabel_zero();

    return (*f).owner;
}

;;GETTER
static u32 RichFrag_spanIdxField(const RichFrag *f)
{
    if (!f)
        return 0u;

    return (*f).spanIndex;
}

;;GETTER
static Panel RichFrag_panelField(const RichFrag *f)
{
    if (!f)
        return Panel_zero();

    return (*f).panel;
}

;;GETTER
static Label RichFrag_labelField(const RichFrag *f)
{
    if (!f)
        return Label_zero();

    return (*f).label;
}

;;GETTER
static utf8 *RichFrag_textField(const RichFrag *f)
{
    if (!f)
        return nullptr;

    return (*f).text;
}

;;GETTER
static Rect RichFrag_boundsField(const RichFrag *f)
{
    if (!f)
        return Rect_0();

    return (*f).bounds;
}

;;SETTER
static fn RichFrag_initRecord(RichFrag *f, RichLabel owner, u32 spanIdx,
                              Panel p, Label l, utf8 *txt, Rect bounds)
{
    if (!f)
        return;

    memset(f, 0, sizeof(RichFrag));
    (*f).owner = owner;
    (*f).spanIndex = spanIdx;
    (*f).panel = p;
    (*f).label = l;
    (*f).text = txt;
    (*f).bounds = bounds;
}

;;SETTER
static fn RichFrag_clearText(RichFrag *f)
{
    if (!f)
        return;

    (*f).text = nullptr;
}

static utf8 *richDupSlice(string s, bytes len)
{
    utf8 *copy = (utf8*) MemoryArena_alloc(Darling_arena(), 0, len + 1u);
    if (!copy)
        return nullptr;

    if (len > 0u && s)
        memcpy(copy, s, len);

    copy[len] = '\0';
    return copy;
}

static fn richCopyFamily(utf8 *dst, string src)
{
    if (!dst || !src)
        return;

    bytes n = strlen(src);
    if (n >= RICH_FAMILY_CAP)
        n = RICH_FAMILY_CAP - 1u;

    if (n > 0u)
        memcpy(dst, src, n);

    dst[n] = '\0';
}

static fn richFreeFrags(RichLabel rl)
{
    Panel base = RichLabel_baseMut(rl);
    if (base.pointer)
        Panel_clearChildren(base);

    RichFrag *frags = RichLabel_fragsField(rl);
    u32 count = RichLabel_fragCountField(rl);
    for (u32 i = 0u; i < count; i++) {
        utf8 *txt = RichFrag_textField(&frags[i]);
        if (txt) {
            MemoryArena_free(Darling_arena(), txt);
            RichFrag_clearText(&frags[i]);
        }
    }
    RichLabel_setFragCountField(rl, 0u);
}

static u32 richSpanColor(const RichSpan *sp)
{
    u32 custom = RichSpan_colorField(sp);
    if (custom != 0u)
        return custom;

    RichSpanKind kind = RichSpan_kindField(sp);
    if (kind == RICH_SPAN_LINK)
        return Theme_color(THEME_COLOR_ACCENT);

    if (kind == RICH_SPAN_CODE)
        return Theme_color(THEME_COLOR_WARNING);

    if (kind == RICH_SPAN_STRIKE)
        return Theme_color(THEME_COLOR_TEXT_MUTED);

    if (kind == RICH_SPAN_MENTION)
        return Theme_color(THEME_COLOR_ACCENT);

    return Theme_color(THEME_COLOR_TEXT);
}

static fn richSyncSpoilerSpan(RichLabel rl, u32 spanIndex)
{
    RichSpan *spans = RichLabel_spansField(rl);
    if (!spans || spanIndex >= RichLabel_spanCountField(rl))
        return;

    bool rev = RichSpan_revealedField(&spans[spanIndex]);
    u32 bg = rev ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SPOILER);
    u32 fg = richSpanColor(&spans[spanIndex]);

    RichFrag *frags = RichLabel_fragsField(rl);
    u32 fcount = RichLabel_fragCountField(rl);
    for (u32 i = 0u; i < fcount; i++) {
        if (RichFrag_spanIdxField(&frags[i]) != spanIndex)
            continue;

        Panel fp = RichFrag_panelField(&frags[i]);
        Label fl = RichFrag_labelField(&frags[i]);
        if (fp.pointer)
            (Panel_setBackground)(fp, bg);

        if (fl.pointer) {
            Label_setVisible(fl, rev);
            Label_setColor(fl, fg);
        }
    }
}

static fn richActivateSpan(RichLabel rl, u32 spanIndex)
{
    RichSpan *spans = RichLabel_spansField(rl);
    if (!rl.pointer || !spans || spanIndex >= RichLabel_spanCountField(rl))
        return;

    RichSpan *sp = &spans[spanIndex];
    RichSpanKind kind = RichSpan_kindField(sp);
    if (kind == RICH_SPAN_SPOILER) {
        bool next = !RichSpan_revealedField(sp);
        RichSpan_setRevealedField(sp, next);
        richSyncSpoilerSpan(rl, spanIndex);
        RichSpoilerToggleFn cb = RichLabel_onSpoilerFn(rl);
        if (cb)
            cb(rl, spanIndex, next, RichLabel_onSpoilerData(rl));
    } else if (kind == RICH_SPAN_LINK) {
        RichLinkClickFn cb = RichLabel_onLinkFn(rl);
        if (cb) {
            cb(rl, spanIndex,
               RichSpan_textField(sp) ? RichSpan_textField(sp) : "",
               RichSpan_urlField(sp) ? RichSpan_urlField(sp) : "",
               RichLabel_onLinkData(rl));
        }
    }
}

static fn richOnFragRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    RichFrag *f = (RichFrag*) ud;
    if (!f || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    richActivateSpan(RichFrag_ownerField(f), RichFrag_spanIdxField(f));
}

static bool richPushFragRecord(RichLabel rl, u32 spanIdx, Panel fp, Label fl,
                               utf8 *txt, Rect bounds)
{
    u32 count = RichLabel_fragCountField(rl);
    u32 cap = RichLabel_fragCapField(rl);
    RichFrag *frags = RichLabel_fragsField(rl);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : RICH_INIT_FRAGS;
        RichFrag *next = (RichFrag*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(RichFrag));
        if (!next)
            return false;

        if (frags && count > 0u)
            memcpy(next, frags, (bytes) count * sizeof(RichFrag));

        if (frags)
            MemoryArena_free(Darling_arena(), frags);

        RichLabel_setFragStorage(rl, next, nextCap);
        frags = next;
    }

    RichFrag_initRecord(&frags[count], rl, spanIdx, fp, fl, txt, bounds);
    RichLabel_setFragCountField(rl, count + 1u);
    return true;
}

static fn richBindFragCallbacks(RichLabel rl)
{
    RichSpan *spans = RichLabel_spansField(rl);
    RichFrag *frags = RichLabel_fragsField(rl);
    u32 fcount = RichLabel_fragCountField(rl);
    u32 scount = RichLabel_spanCountField(rl);

    for (u32 i = 0u; i < fcount; i++) {
        u32 sIdx = RichFrag_spanIdxField(&frags[i]);
        if (sIdx >= scount)
            continue;

        RichSpanKind kind = RichSpan_kindField(&spans[sIdx]);
        Panel fp = RichFrag_panelField(&frags[i]);
        if (!fp.pointer)
            continue;

        if (kind == RICH_SPAN_LINK || kind == RICH_SPAN_SPOILER) {
            (Panel_setCursor)(fp, WINDOW_CURSOR_POINTING_HAND);
            (Panel_onRelease)(fp, richOnFragRelease, &frags[i]);
        } else {
            (Panel_setPointerEvents)(fp, PANEL_POINTER_NONE);
        }
    }
}

static fn richEmitFragment(RichLabel rl, u32 spanIdx, string slice, bytes sliceLen,
                           f32 availW, f32 *curX, f32 *curY, f32 *lineH)
{
    if (!rl.pointer || !slice || sliceLen == 0u)
        return;

    RichSpan *spans = RichLabel_spansField(rl);
    RichSpan *sp = &spans[spanIdx];
    RichSpanKind kind = RichSpan_kindField(sp);
    f32 fs = RichLabel_fontSizeField(rl);
    bool isMono = (kind == RICH_SPAN_CODE);
    bool isBold = (kind == RICH_SPAN_BOLD || kind == RICH_SPAN_MENTION);
    string fam = isMono ? RichLabel_monoFamilyField(rl) : RichLabel_fontFamilyField(rl);
    u32 fg = richSpanColor(sp);

    utf8 *owned = richDupSlice(slice, sliceLen);
    if (!owned)
        return;

    Label lbl = Label(owned, fg);
    if (!lbl.pointer) {
        MemoryArena_free(Darling_arena(), owned);
        return;
    }

    Label_setFont(lbl, fam, isMono ? fs * 0.92f : fs, isBold);
    if (kind == RICH_SPAN_LINK || kind == RICH_SPAN_UNDERLINE)
        Label_setUnderline(lbl, true);

    Label_setHighlightable(lbl, kind != RICH_SPAN_SPOILER);

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(lbl, &lw, &lh);
    if (lh < fs * 1.25f)
        lh = fs * 1.25f;

    bool isPill = (kind == RICH_SPAN_CODE || kind == RICH_SPAN_SPOILER || kind == RICH_SPAN_MENTION);
    f32 padX = isPill ? 5.0f : 0.0f;
    f32 padY = isPill ? 1.5f : 0.0f;
    f32 fw = lw + padX * 2.0f;
    f32 fh = lh + padY * 2.0f;

    if (*curX > 0.0f && *curX + fw > availW) {
        *curX = 0.0f;
        *curY += *lineH + 2.0f;
        *lineH = fs * 1.4f;
    }

    Panel fp = Panel(fw, fh);
    if (!fp.pointer) {
        Label_destroy(&lbl);
        MemoryArena_free(Darling_arena(), owned);
        return;
    }

    (Panel_setLocation)(fp, *curX, *curY);
    u32 bg = 0u;
    if (kind == RICH_SPAN_CODE) {
        bg = Theme_color(THEME_COLOR_SURFACE_ALT);
        (Panel_setBorder)(fp, Theme_color(THEME_COLOR_BORDER), 1.0f);
        (Panel_setRadius)(fp, 4.0f);
    } else if (kind == RICH_SPAN_SPOILER) {
        bool rev = RichSpan_revealedField(sp);
        bg = rev ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SPOILER);
        (Panel_setRadius)(fp, 4.0f);
        Label_setVisible(lbl, rev);
    } else if (kind == RICH_SPAN_MENTION) {
        bg = (Theme_color(THEME_COLOR_ACCENT) & 0xFFFFFF00u) | 0x33u;
        (Panel_setRadius)(fp, 4.0f);
    }
    (Panel_setBackground)(fp, bg);
    Label_setOffset(lbl, padX, padY);

    if (!(Panel_addLabel)(fp, lbl)) {
        Label_destroy(&lbl);
        Panel_destroy(&fp);
        MemoryArena_free(Darling_arena(), owned);
        return;
    }

    if (kind == RICH_SPAN_STRIKE) {
        Panel strikeBar = Panel(lw > 2.0f ? lw : 2.0f, 1.5f);
        if (strikeBar.pointer) {
            (Panel_setLocation)(strikeBar, padX, padY + lh * 0.5f);
            (Panel_setBackground)(strikeBar, fg);
            (Panel_setPointerEvents)(strikeBar, PANEL_POINTER_NONE);
            if (!(Panel_add)(fp, strikeBar))
                Panel_destroy(&strikeBar);
        }
    }

    Panel base = RichLabel_baseMut(rl);
    if (!(Panel_add)(base, fp)) {
        Panel_destroy(&fp);
        MemoryArena_free(Darling_arena(), owned);
        return;
    }

    Rect bounds = Rect_4(*curX, *curY, fw, fh);
    if (!richPushFragRecord(rl, spanIdx, fp, lbl, owned, bounds)) {
        (Panel_remove)(base, fp);
        Panel_destroy(&fp);
        MemoryArena_free(Darling_arena(), owned);
        return;
    }

    *curX += fw;
    if (isPill)
        *curX += 2.0f;

    if (fh > *lineH)
        *lineH = fh;
}

static fn richRelayoutWidth(RichLabel rl, f32 availW)
{
    if (!rl.pointer)
        return;

    richFreeFrags(rl);
    f32 useW = availW > 24.0f ? availW : RICH_DEFAULT_WIDTH;
    f32 fs = RichLabel_fontSizeField(rl);
    f32 curX = 0.0f;
    f32 curY = 0.0f;
    f32 lineH = fs * 1.4f;

    RichSpan *spans = RichLabel_spansField(rl);
    u32 scount = RichLabel_spanCountField(rl);

    for (u32 si = 0u; si < scount; si++) {
        utf8 *txt = RichSpan_textField(&spans[si]);
        if (!txt || txt[0] == '\0')
            continue;

        RichSpanKind kind = RichSpan_kindField(&spans[si]);
        bytes len = strlen(txt);
        bool keepWhole = (kind == RICH_SPAN_CODE || kind == RICH_SPAN_SPOILER || kind == RICH_SPAN_MENTION);
        if (keepWhole) {
            bool hasNewline = false;
            for (bytes ci = 0u; ci < len; ci++) {
                if (txt[ci] == '\n') {
                    hasNewline = true;
                    break;
                }
            }
            if (!hasNewline && len < 80u) {
                richEmitFragment(rl, si, txt, len, useW, &curX, &curY, &lineH);
                continue;
            }
        }

        bytes pos = 0u;
        while (pos < len) {
            if (txt[pos] == '\n') {
                curX = 0.0f;
                curY += lineH + 2.0f;
                lineH = fs * 1.4f;
                pos++;
                continue;
            }

            bytes chunkEnd = pos;
            while (chunkEnd < len && txt[chunkEnd] != '\n' && txt[chunkEnd] != ' ')
                chunkEnd++;

            while (chunkEnd < len && txt[chunkEnd] == ' ')
                chunkEnd++;

            if (chunkEnd > pos) {
                richEmitFragment(rl, si, txt + pos, chunkEnd - pos,
                                 useW, &curX, &curY, &lineH);
            }
            pos = chunkEnd;
        }
    }

    richBindFragCallbacks(rl);

    f32 totalH = (scount > 0u) ? (curY + lineH + 2.0f) : 0.0f;
    RichLabel_setContentHField(rl, totalH);
    RichLabel_setLastWField(rl, useW);
}

static fn richLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    RichLabel rl = RichLabel_zero();
    rl.id = TYPE_BYTE_ARRAY;
    rl.pointer = (RichLabelData*) ud;
    if (!rl.pointer || resolvedRect.width < 1.0f)
        return;

    if (fabsf(resolvedRect.width - RichLabel_lastWField(rl)) > 0.5f)
        richRelayoutWidth(rl, resolvedRect.width);
}

static fn richCleanupHook(Panel panel, any ud)
{
    RichLabel rl = RichLabel_zero();
    rl.id = TYPE_BYTE_ARRAY;
    rl.pointer = (RichLabelData*) ud;
    if (panel.pointer)
        Panel_clearChildren(panel);

    if (!rl.pointer)
        return;

    richFreeFrags(rl);
    RichFrag *frags = RichLabel_fragsField(rl);
    if (frags)
        MemoryArena_free(Darling_arena(), frags);

    RichLabel_setFragStorage(rl, nullptr, 0u);

    RichSpan *spans = RichLabel_spansField(rl);
    u32 scount = RichLabel_spanCountField(rl);
    for (u32 i = 0u; i < scount; i++) {
        utf8 *t = RichSpan_textField(&spans[i]);
        utf8 *u = RichSpan_urlField(&spans[i]);
        if (t)
            MemoryArena_free(Darling_arena(), t);

        if (u)
            MemoryArena_free(Darling_arena(), u);

        RichSpan_clearOwned(&spans[i]);
    }
    if (spans)
        MemoryArena_free(Darling_arena(), spans);

    RichLabel_setSpanStorage(rl, nullptr, 0u);
    RichLabel_setSpanCountField(rl, 0u);
}

;;CONSTRUCTOR
RichLabel RichLabel_2(f32 width, f32 height)
{
    RichLabelData *d = (RichLabelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(RichLabelData));
    if (!d)
        return RichLabel_zero();

    memset(d, 0, sizeof(RichLabelData));
    RichLabel rl = RichLabel_zero();
    rl.id = TYPE_BYTE_ARRAY;
    rl.pointer = d;
    f32 w = width > 0.0f ? width : RICH_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : RICH_DEFAULT_HEIGHT;
    Panel base = RichLabel_baseMut(rl);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), rl.pointer);
        return RichLabel_zero();
    }

    richCopyFamily(RichLabel_fontFamilyBuf(rl), "Helvetica");
    richCopyFamily(RichLabel_monoFamilyBuf(rl), "Menlo");
    RichLabel_setFontSizeField(rl, 14.0f);
    (Panel_setBackground)(base, 0u);
    (Panel_setOnCleanup)(base, richCleanupHook, rl.pointer);
    (Panel_setOnLayout)(base, richLayoutHook, rl.pointer);
    return rl;
}

;;CONSTRUCTOR
RichLabel RichLabel_0()
{
    return RichLabel_2(RICH_DEFAULT_WIDTH, RICH_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn RichLabel_destroy(RichLabel *rl)
{
    if (!rl)
        return;

    Panel p = RichLabel_panel(*rl);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel RichLabel_panel(RichLabel rl)
{
    return (Panel ) RichLabel_baseConst(rl);
}

fn RichLabel_clear(RichLabel rl)
{
    if (!rl.pointer)
        return;

    richFreeFrags(rl);
    RichSpan *spans = RichLabel_spansField(rl);
    u32 scount = RichLabel_spanCountField(rl);
    for (u32 i = 0u; i < scount; i++) {
        utf8 *t = RichSpan_textField(&spans[i]);
        utf8 *u = RichSpan_urlField(&spans[i]);
        if (t)
            MemoryArena_free(Darling_arena(), t);

        if (u)
            MemoryArena_free(Darling_arena(), u);

        RichSpan_clearOwned(&spans[i]);
    }
    RichLabel_setSpanCountField(rl, 0u);
    RichLabel_setContentHField(rl, 0.0f);
}

i32 RichLabel_addSpan(RichLabel rl, RichSpanKind kind, string text, string url, u32 colorRGBA)
{
    if (!rl.pointer)
        return -1;

    u32 count = RichLabel_spanCountField(rl);
    u32 cap = RichLabel_spanCapField(rl);
    RichSpan *spans = RichLabel_spansField(rl);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : RICH_INIT_SPANS;
        RichSpan *next = (RichSpan*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(RichSpan));
        if (!next)
            return -1;

        if (spans && count > 0u)
            memcpy(next, spans, (bytes) count * sizeof(RichSpan));

        if (spans)
            MemoryArena_free(Darling_arena(), spans);

        RichLabel_setSpanStorage(rl, next, nextCap);
        spans = next;
    }

    string safeTxt = text ? text : "";
    utf8 *tCopy = richDupSlice(safeTxt, strlen(safeTxt));
    utf8 *uCopy = url ? richDupSlice(url, strlen(url)) : nullptr;
    if (!tCopy) {
        if (uCopy)
            MemoryArena_free(Darling_arena(), uCopy);

        return -1;
    }

    RichSpan_initRecord(&spans[count], kind, tCopy, uCopy, colorRGBA);
    RichLabel_setSpanCountField(rl, count + 1u);

    f32 w = (Panel_width)(RichLabel_baseConst(rl));
    if (w > 1.0f)
        richRelayoutWidth(rl, w);

    return (i32) count;
}

u32 RichLabel_spanCount(RichLabel rl)
{
    return RichLabel_spanCountField(rl);
}

fn RichLabel_setSpoilerRevealed(RichLabel rl, u32 spanIndex, bool revealed)
{
    RichSpan *spans = RichLabel_spansField(rl);
    if (!rl.pointer || !spans || spanIndex >= RichLabel_spanCountField(rl))
        return;

    RichSpan_setRevealedField(&spans[spanIndex], revealed);
    richSyncSpoilerSpan(rl, spanIndex);
}

bool RichLabel_isSpoilerRevealed(RichLabel rl, u32 spanIndex)
{
    RichSpan *spans = RichLabel_spansField(rl);
    if (!rl.pointer || !spans || spanIndex >= RichLabel_spanCountField(rl))
        return false;

    return RichSpan_revealedField(&spans[spanIndex]);
}

fn RichLabel_setFontFamily(RichLabel rl, string family)
{
    if (!rl.pointer || !family)
        return;

    richCopyFamily(RichLabel_fontFamilyBuf(rl), family);
    RichLabel_relayout(rl);
}

fn RichLabel_setMonoFamily(RichLabel rl, string family)
{
    if (!rl.pointer || !family)
        return;

    richCopyFamily(RichLabel_monoFamilyBuf(rl), family);
    RichLabel_relayout(rl);
}

fn RichLabel_setFontSize(RichLabel rl, f32 px)
{
    if (!rl.pointer || !isfinite(px) || px < 6.0f)
        return;

    RichLabel_setFontSizeField(rl, px);
    RichLabel_relayout(rl);
}

f32 RichLabel_contentHeight(RichLabel rl)
{
    return RichLabel_contentHField(rl);
}

fn RichLabel_relayout(RichLabel rl)
{
    if (!rl.pointer)
        return;

    f32 w = (Panel_width)(RichLabel_baseConst(rl));
    if (w > 1.0f)
        richRelayoutWidth(rl, w);
}

i32 RichLabel_hitSpanAt(RichLabel rl, f32 localX, f32 localY)
{
    if (!rl.pointer || !isfinite(localX) || !isfinite(localY))
        return -1;

    RichFrag *frags = RichLabel_fragsField(rl);
    u32 fcount = RichLabel_fragCountField(rl);
    for (u32 i = 0u; i < fcount; i++) {
        Rect r = RichFrag_boundsField(&frags[i]);
        if (localX >= r.x && localY >= r.y &&
            localX <= r.x + r.width && localY <= r.y + r.height) {
            return (i32) RichFrag_spanIdxField(&frags[i]);
        }
    }
    return -1;
}

bool RichLabel_clickAt(RichLabel rl, f32 localX, f32 localY)
{
    i32 idx = RichLabel_hitSpanAt(rl, localX, localY);
    if (idx < 0)
        return false;

    richActivateSpan(rl, (u32) idx);
    return true;
}

fn RichLabel_onLinkClick(RichLabel rl, RichLinkClickFn cb, any userdata)
{
    RichLabel_setOnLinkFields(rl, cb, userdata);
}

fn RichLabel_onSpoilerToggle(RichLabel rl, RichSpoilerToggleFn cb, any userdata)
{
    RichLabel_setOnSpoilerFields(rl, cb, userdata);
}
