/** darling/panel/section_panel.c -- collapsible SectionPanel inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "panel/section_panel_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <string.h>

#define SECTION_DEFAULT_WIDTH  360.0f
#define SECTION_DEFAULT_HEIGHT 180.0f
#define SECTION_HEADER_HEIGHT  36.0f

_Static_assert(offsetof(SectionPanelData, base) == 0, "SectionPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SectionPanel (graphvex/darling/panel/section_panel.c)
 * ============================================================================
 * Collapsible titled card container inheriting Panel at offset 0. Pairs a
 * clickable header bar with a 'v'/'>' chevron indicator and a collapsible
 * body slot whose height collapses to headerHeight when closed and restores to
 * expandedHeight when opened.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SectionPanel (panel/section_panel.c)
 * ============================================================================
 * Collapsible card container with header toggle and replaceable content slot.
 *
 * --CONSTANTS----------------------------
 * private  SECTION_DEFAULT_WIDTH  default card width (360.0)
 * private  SECTION_DEFAULT_HEIGHT default expanded height (180.0)
 * private  SECTION_HEADER_HEIGHT  header bar height (36.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base             embedded Panel at offset 0
 * private  Panel header          clickable header child Panel private  Label chevronLabel    owned 'v'/'>' indicator Label private  Label titleLabel      owned header title Label private  Panel body            collapsible content host Panel private  Panel content         mounted content Panel inside body
 * private  utf8 title[]           owned NUL-terminated title string
 * private  f32 headerHeight       header bar height
 * private  f32 expandedHeight     expanded card height
 * private  bool expanded          disclosure state
 * private  SectionToggleFn onToggleCb toggle callback
 * private  any onToggleUd         toggle callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   SectionPanel(...)      1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   SectionPanel_destroy   destroys detached SectionPanel public   SectionPanel_setContent mounts or replaces content inside body
 * private  secCopyTitle           copies bounded title text
 * private  secSyncLayout          syncs header/body visibility and heights
 * private  secOnHeaderHover       header hover highlight
 * private  secOnHeaderRelease     toggles expanded state and fires onToggle
 * private  secLayoutHook          Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   SectionPanel_panel     returns base Panel pointer
 * public   SectionPanel_contentSlot returns body host Panel public   SectionPanel_title     returns owned title string
 * public   SectionPanel_isExpanded returns expansion state
 *
 * --SETTERS------------------------------
 * public   SectionPanel_setTitle  updates section title text
 * public   SectionPanel_setExpanded opens or collapses section
 * public   SectionPanel_onToggle  binds toggle callback
 * ============================================================================
 */

;;GETTER
static Panel Section_baseMut(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = s.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Section_baseConst(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = s.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Section_headerField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).header;
}

;;SETTER
static fn Section_setHeaderField(SectionPanel s, Panel h)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).header = h;
}

;;GETTER
static Label Section_chevronField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).chevronLabel;
}

;;SETTER
static fn Section_setChevronField(SectionPanel s, Label l)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).chevronLabel = l;
}

;;GETTER
static Label Section_titleLabelField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn Section_setTitleLabelField(SectionPanel s, Label l)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).titleLabel = l;
}

;;GETTER
static Panel Section_bodyField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).body;
}

;;SETTER
static fn Section_setBodyField(SectionPanel s, Panel b)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).body = b;
}

;;GETTER
static Panel Section_contentField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).content;
}

;;SETTER
static fn Section_setContentField(SectionPanel s, Panel c)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).content = c;
}

;;GETTER
static string Section_titlePtr(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;GETTER
static utf8 *Section_titleBuf(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).title;
}

;;GETTER
static f32 Section_headerHField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SECTION_HEADER_HEIGHT;

    return (*d).headerHeight;
}

;;SETTER
static fn Section_setHeaderHField(SectionPanel s, f32 h)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).headerHeight = h;
}

;;GETTER
static f32 Section_expandedHField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return SECTION_DEFAULT_HEIGHT;

    return (*d).expandedHeight;
}

;;SETTER
static fn Section_setExpandedHField(SectionPanel s, f32 h)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).expandedHeight = h;
}

;;GETTER
static bool Section_expandedField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).expanded;
}

;;SETTER
static fn Section_setExpandedField(SectionPanel s, bool v)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).expanded = v;
}

;;GETTER
static SectionToggleFn Section_onToggleFnField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onToggleCb;
}

;;GETTER
static any Section_onToggleUdField(SectionPanel s)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onToggleUd;
}

;;SETTER
static fn Section_setOnToggleFields(SectionPanel s, SectionToggleFn cb, any ud)
{
    SectionPanelData *d = s.pointer;
    if (!d || d == FREED)
        return;

    (*d).onToggleCb = cb;
    (*d).onToggleUd = ud;
}

static fn secCopyTitle(SectionPanel s, string title)
{
    utf8 *dst = Section_titleBuf(s);
    if (!dst)
        return;

    if (!title) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(title);
    if (n >= SECTION_TITLE_CAP)
        n = SECTION_TITLE_CAP - 1u;

    if (n > 0u)
        memcpy(dst, title, n);

    dst[n] = '\0';
}

static fn secSyncLayout(SectionPanel s, f32 w)
{
    Panel base = Section_baseMut(s);
    Panel hdr = Section_headerField(s);
    Panel body = Section_bodyField(s);
    Label chev = Section_chevronField(s);
    Label tl = Section_titleLabelField(s);
    if (!base.pointer || !hdr.pointer || !body.pointer)
        return;

    f32 useW = w > 40.0f ? w : SECTION_DEFAULT_WIDTH;
    f32 hdrH = Section_headerHField(s);
    f32 expH = Section_expandedHField(s);
    bool exp = Section_expandedField(s);
    f32 totalH = exp ? expH : hdrH;

    (Panel_setSize)(base, useW, totalH);
    (Panel_setSize)(hdr, useW, hdrH);
    (Panel_setLocation)(hdr, 0.0f, 0.0f);

    if (chev.pointer) {
        Label_setText(chev, exp ? "v" : ">");
        f32 ch = 0.0f;
        Label_measure(chev, nullptr, &ch);
        Label_setOffset(chev, 14.0f, (hdrH - ch) * 0.5f);
    }
    if (tl.pointer) {
        f32 th = 0.0f;
        Label_measure(tl, nullptr, &th);
        Label_setOffset(tl, 32.0f, (hdrH - th) * 0.5f);
        Label_setMaxWidth(tl, useW - 46.0f);
    }

    f32 bodyH = expH > hdrH ? expH - hdrH : 0.0f;
    (Panel_setVisible)(body, exp);
    (Panel_setLocation)(body, 0.0f, hdrH);
    (Panel_setSize)(body, useW, bodyH);

    Panel content = Section_contentField(s);
    if (content.pointer) {
        (Panel_setLocation)(content, 0.0f, 0.0f);
        (Panel_setSize)(content, useW, bodyH);
    }
}

static fn secOnHeaderHover(Panel panel, bool hovered, [[maybe_unused]] any ud)
{
    if (!panel.pointer)
        return;

    (Panel_setBackground)(panel,
                          hovered ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SURFACE));
}

static fn secOnHeaderRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    SectionPanel s = SectionPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SectionPanelData*) ud;
    if (!s.pointer || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    bool next = !Section_expandedField(s);
    SectionPanel_setExpanded(s, next);
    SectionToggleFn cb = Section_onToggleFnField(s);
    if (cb)
        cb(s, next, Section_onToggleUdField(s));
}

static fn secLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    SectionPanel s = SectionPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = (SectionPanelData*) ud;
    if (!s.pointer || resolvedRect.width <= 0.0f)
        return;

    if (Section_expandedField(s) && resolvedRect.height > Section_headerHField(s))
        Section_setExpandedHField(s, resolvedRect.height);

    secSyncLayout(s, resolvedRect.width);
}

;;CONSTRUCTOR
SectionPanel SectionPanel_3(string title, f32 width, f32 height)
{
    SectionPanelData *d = (SectionPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SectionPanelData));
    if (!d)
        return SectionPanel_zero();

    memset(d, 0, sizeof(SectionPanelData));
    SectionPanel s = SectionPanel_zero();
    s.id = TYPE_BYTE_ARRAY;
    s.pointer = d;
    f32 w = width > 0.0f ? width : SECTION_DEFAULT_WIDTH;
    f32 h = height > SECTION_HEADER_HEIGHT ? height : SECTION_DEFAULT_HEIGHT;
    Panel base = Section_baseMut(s);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), s.pointer);
        return SectionPanel_zero();
    }

    secCopyTitle(s, title);
    Section_setHeaderHField(s, SECTION_HEADER_HEIGHT);
    Section_setExpandedHField(s, h);
    Section_setExpandedField(s, true);

    Panel hdr = Panel(w, SECTION_HEADER_HEIGHT);
    Label chev = Label("v", Theme_color(THEME_COLOR_TEXT_MUTED));
    Label tl = Label(Section_titlePtr(s), Theme_color(THEME_COLOR_TEXT));
    Panel body = Panel(w, h - SECTION_HEADER_HEIGHT);

    if (!hdr.pointer || !chev.pointer || !tl.pointer || !body.pointer ||
        !(Panel_addLabel)(hdr, chev) ||
        !(Panel_addLabel)(hdr, tl) ||
        !(Panel_add)(base, hdr) ||
        !(Panel_add)(base, body)) {
        Panel_destroy(&body);
        Label_destroy(&tl);
        Label_destroy(&chev);
        Panel_destroy(&hdr);
        Panel_destroy(&base);
        return SectionPanel_zero();
    }

    Label_setFont(chev, "Menlo", 12.0f, true);
    Label_setFont(tl, "Helvetica", 14.0f, true);

    (Panel_setBackground)(base, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setBorder)(base, Theme_color(THEME_COLOR_BORDER), 1.0f);
    (Panel_setRadius)(base, 8.0f);
    (Panel_setClipsChildren)(base, true);

    (Panel_setBackground)(hdr, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setCursor)(hdr, WINDOW_CURSOR_POINTING_HAND);
    (Panel_onHover)(hdr, secOnHeaderHover, s.pointer);
    (Panel_onRelease)(hdr, secOnHeaderRelease, s.pointer);

    (Panel_setBackground)(body, 0u);
    (Panel_setClipsChildren)(body, true);

    Section_setHeaderField(s, hdr);
    Section_setChevronField(s, chev);
    Section_setTitleLabelField(s, tl);
    Section_setBodyField(s, body);

    (Panel_setOnLayout)(base, secLayoutHook, s.pointer);
    secSyncLayout(s, w);
    return s;
}

;;CONSTRUCTOR
SectionPanel SectionPanel_1(string title)
{
    return SectionPanel_3(title, SECTION_DEFAULT_WIDTH, SECTION_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn SectionPanel_destroy(SectionPanel *sec)
{
    if (!sec)
        return;

    Panel p = SectionPanel_panel(*sec);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel SectionPanel_panel(SectionPanel sec)
{
    return (Panel ) Section_baseConst(sec);
}

;;GETTER
Panel SectionPanel_contentSlot(SectionPanel sec)
{
    return Section_bodyField(sec);
}

fn (SectionPanel_setContent)(SectionPanel sec, Panel content)
{
    if (!sec.pointer)
        return;

    Panel body = Section_bodyField(sec);
    Panel prev = Section_contentField(sec);
    if (prev.pointer == content.pointer)
        return;

    if (prev.pointer) {
        (Panel_remove)(body, prev);
        Panel_destroy(&prev);
        Section_setContentField(sec, Panel_zero());
    }

    if (content.pointer && (Panel_add)(body, content))
        Section_setContentField(sec, content);

    secSyncLayout(sec, (Panel_width)(Section_baseConst(sec)));
}

fn SectionPanel_setTitle(SectionPanel sec, string title)
{
    if (!sec.pointer)
        return;

    secCopyTitle(sec, title);
    Label tl = Section_titleLabelField(sec);
    if (tl.pointer)
        Label_setText(tl, Section_titlePtr(sec));
}

string SectionPanel_title(SectionPanel sec)
{
    return Section_titlePtr(sec);
}

fn SectionPanel_setExpanded(SectionPanel sec, bool expanded)
{
    if (!sec.pointer)
        return;

    Section_setExpandedField(sec, expanded);
    secSyncLayout(sec, (Panel_width)(Section_baseConst(sec)));
}

bool SectionPanel_isExpanded(SectionPanel sec)
{
    return Section_expandedField(sec);
}

fn SectionPanel_onToggle(SectionPanel sec, SectionToggleFn cb, any userdata)
{
    Section_setOnToggleFields(sec, cb, userdata);
}
