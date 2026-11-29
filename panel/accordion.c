/** darling/panel/accordion.c -- multi-section disclosure Accordion widget. */

#include "vex.h"
#include "panel/accordion_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <string.h>

#define ACC_DEFAULT_WIDTH  380.0f
#define ACC_DEFAULT_HEIGHT 320.0f
#define ACC_HEADER_HEIGHT  36.0f
#define ACC_SECTION_GAP    6.0f
#define ACC_INIT_CAP       8u

_Static_assert(offsetof(Accordion, base) == 0, "Accordion must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Accordion (graphvex/darling/panel/accordion.c)
 * ============================================================================
 * Multi-section collapsible disclosure container inheriting Panel at offset 0.
 * Manages an ordered list of titled sections with clickable 'v'/'>' headers,
 * single or multiple expansion policy, and dynamic vertical reflow.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Accordion (panel/accordion.c)
 * ============================================================================
 * Disclosure group managing collapsible titled sections.
 *
 * --CONSTANTS----------------------------
 * private  ACC_DEFAULT_WIDTH   default container width (380.0)
 * private  ACC_DEFAULT_HEIGHT  default container height (320.0)
 * private  ACC_HEADER_HEIGHT   header height per section (36.0)
 * private  ACC_SECTION_GAP     vertical gap between sections (6.0)
 * private  ACC_INIT_CAP        initial section array capacity (8)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  AccordionSection *sections owned section descriptor array
 * private  u32 count           active section count
 * private  u32 capacity        allocated section capacity
 * private  bool allowMultiple  multiple-expansion toggle
 * private  f32 contentHeight   total laid-out height across sections
 * private  AccordionChangeFn onChangeCb expansion change callback
 * private  any onChangeUd      callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Accordion(...)      0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Accordion_destroy   destroys detached Accordion
 * public   Accordion_addSection appends section with content and reflows
 * public   Accordion_clear     clears all sections and child panels
 * private  accCleanupHook      Panel_setOnCleanup frees sections array
 * private  accSyncLayout       reflows headers, chevrons, and contentWraps
 * private  accOnHeaderHover    header hover feedback
 * private  accOnHeaderRelease  toggles section and enforces allowMultiple
 * private  accLayoutHook       Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Accordion_panel     returns base Panel pointer
 * public   Accordion_allowMultiple returns multiple-expansion policy
 * public   Accordion_isExpanded returns section expansion state
 * public   Accordion_sectionCount returns active section count
 * public   Accordion_contentHeight returns total content height
 *
 * --SETTERS------------------------------
 * public   Accordion_setAllowMultiple sets single vs multiple expansion policy
 * public   Accordion_setExpanded expands or collapses section at index
 * public   Accordion_onChange  binds expansion change callback
 * ============================================================================
 */

;;GETTER
static Panel *Accordion_baseMut(Accordion *a)
{
    if (!a)
        return nullptr;

    return (Panel*) &(*a).base;
}

;;GETTER
static const Panel *Accordion_baseConst(const Accordion *a)
{
    if (!a)
        return nullptr;

    return (Panel*) &(*a).base;
}

;;GETTER
static AccordionSection *Accordion_sectionsField(const Accordion *a)
{
    if (!a)
        return nullptr;

    return (*a).sections;
}

;;GETTER
static u32 Accordion_countField(const Accordion *a)
{
    if (!a)
        return 0u;

    return (*a).count;
}

;;SETTER
static fn Accordion_setCountField(Accordion *a, u32 count)
{
    if (!a)
        return;

    (*a).count = count;
}

;;GETTER
static u32 Accordion_capField(const Accordion *a)
{
    if (!a)
        return 0u;

    return (*a).capacity;
}

;;SETTER
static fn Accordion_setStorage(Accordion *a, AccordionSection *secs, u32 cap)
{
    if (!a)
        return;

    (*a).sections = secs;
    (*a).capacity = cap;
}

;;GETTER
static bool Accordion_allowMultiField(const Accordion *a)
{
    if (!a)
        return false;

    return (*a).allowMultiple;
}

;;SETTER
static fn Accordion_setAllowMultiField(Accordion *a, bool v)
{
    if (!a)
        return;

    (*a).allowMultiple = v;
}

;;GETTER
static f32 Accordion_contentHField(const Accordion *a)
{
    if (!a)
        return 0.0f;

    return (*a).contentHeight;
}

;;SETTER
static fn Accordion_setContentHField(Accordion *a, f32 h)
{
    if (!a)
        return;

    (*a).contentHeight = h;
}

;;GETTER
static AccordionChangeFn Accordion_onChangeFnField(const Accordion *a)
{
    if (!a)
        return nullptr;

    return (*a).onChangeCb;
}

;;GETTER
static any Accordion_onChangeUdField(const Accordion *a)
{
    if (!a)
        return nullptr;

    return (*a).onChangeUd;
}

;;SETTER
static fn Accordion_setOnChangeFields(Accordion *a, AccordionChangeFn cb, any ud)
{
    if (!a)
        return;

    (*a).onChangeCb = cb;
    (*a).onChangeUd = ud;
}

;;GETTER
static Accordion *Sec_ownerField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).owner;
}

;;GETTER
static u32 Sec_indexField(const AccordionSection *s)
{
    if (!s)
        return 0u;

    return (*s).index;
}

;;GETTER
static string Sec_titlePtr(const AccordionSection *s)
{
    if (!s)
        return "";

    return (*s).title;
}

;;GETTER
static utf8 *Sec_titleBuf(AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).title;
}

;;GETTER
static Panel *Sec_headerField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).header;
}

;;GETTER
static Label *Sec_chevronField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).chevronLabel;
}

;;GETTER
static Label *Sec_titleLabelField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).titleLabel;
}

;;GETTER
static Panel *Sec_wrapField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).contentWrap;
}

;;GETTER
static Panel *Sec_contentField(const AccordionSection *s)
{
    if (!s)
        return nullptr;

    return (*s).content;
}

;;GETTER
static f32 Sec_contentHField(const AccordionSection *s)
{
    if (!s)
        return 80.0f;

    return (*s).contentH;
}

;;GETTER
static bool Sec_expandedField(const AccordionSection *s)
{
    if (!s)
        return false;

    return (*s).expanded;
}

;;SETTER
static fn Sec_setExpandedField(AccordionSection *s, bool v)
{
    if (!s)
        return;

    (*s).expanded = v;
}

;;SETTER
static fn Sec_initRecord(AccordionSection *s, Accordion *owner, u32 idx,
                         string title, Panel *hdr, Label *chev, Label *tl,
                         Panel *wrap, Panel *content, f32 contentH, bool expanded)
{
    if (!s)
        return;

    memset(s, 0, sizeof(AccordionSection));
    (*s).owner = owner;
    (*s).index = idx;
    (*s).header = hdr;
    (*s).chevronLabel = chev;
    (*s).titleLabel = tl;
    (*s).contentWrap = wrap;
    (*s).content = content;
    (*s).contentH = contentH;
    (*s).expanded = expanded;

    utf8 *dst = Sec_titleBuf(s);
    if (title && dst) {
        bytes n = strlen(title);
        if (n >= ACCORDION_TITLE_CAP)
            n = ACCORDION_TITLE_CAP - 1u;

        if (n > 0u)
            memcpy(dst, title, n);

        dst[n] = '\0';
    }
}

static fn accSyncLayout(Accordion *acc, f32 w)
{
    if (!acc)
        return;

    f32 useW = w > 40.0f ? w : ACC_DEFAULT_WIDTH;
    AccordionSection *secs = Accordion_sectionsField(acc);
    u32 count = Accordion_countField(acc);
    f32 curY = 0.0f;

    for (u32 i = 0u; i < count; i++) {
        AccordionSection *s = &secs[i];
        Panel *hdr = Sec_headerField(s);
        Label *chev = Sec_chevronField(s);
        Label *tl = Sec_titleLabelField(s);
        Panel *wrap = Sec_wrapField(s);
        Panel *content = Sec_contentField(s);
        bool exp = Sec_expandedField(s);

        if (hdr) {
            (Panel_setLocation)(hdr, 0.0f, curY);
            (Panel_setSize)(hdr, useW, ACC_HEADER_HEIGHT);
            (Panel_setBackground)(hdr, Theme_color(THEME_COLOR_SURFACE));
            (Panel_setBorder)(hdr, Theme_color(THEME_COLOR_BORDER), 1.0f);
        }
        if (chev) {
            Label_setText(chev, exp ? "v" : ">");
            f32 ch = 0.0f;
            Label_measure(chev, nullptr, &ch);
            Label_setOffset(chev, 12.0f, (ACC_HEADER_HEIGHT - ch) * 0.5f);
        }
        if (tl) {
            f32 th = 0.0f;
            Label_measure(tl, nullptr, &th);
            Label_setOffset(tl, 30.0f, (ACC_HEADER_HEIGHT - th) * 0.5f);
            Label_setMaxWidth(tl, useW - 44.0f);
        }

        curY += ACC_HEADER_HEIGHT;
        if (wrap) {
            f32 ch = Sec_contentHField(s);
            (Panel_setVisible)(wrap, exp);
            if (exp) {
                (Panel_setLocation)(wrap, 0.0f, curY);
                (Panel_setSize)(wrap, useW, ch);
                (Panel_setBackground)(wrap, Theme_color(THEME_COLOR_SURFACE_ALT));
                (Panel_setBorder)(wrap, Theme_color(THEME_COLOR_BORDER), 1.0f);
                if (content) {
                    (Panel_setLocation)(content, 0.0f, 0.0f);
                    (Panel_setSize)(content, useW, ch);
                }
                curY += ch;
            }
        }
        curY += ACC_SECTION_GAP;
    }

    Accordion_setContentHField(acc, curY);
}

static fn accOnHeaderHover(Panel *panel, bool hovered, [[maybe_unused]] any ud)
{
    if (!panel)
        return;

    (Panel_setBackground)(panel,
                          hovered ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SURFACE));
}

static fn accOnHeaderRelease(Panel *panel, f32 lx, f32 ly, any ud)
{
    AccordionSection *s = (AccordionSection*) ud;
    if (!s || !panel)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    Accordion *acc = Sec_ownerField(s);
    u32 idx = Sec_indexField(s);
    bool next = !Sec_expandedField(s);
    Accordion_setExpanded(acc, idx, next);

    AccordionChangeFn cb = Accordion_onChangeFnField(acc);
    if (cb)
        cb(acc, idx, Accordion_isExpanded(acc, idx), Accordion_onChangeUdField(acc));
}

static fn accRebindCallbacks(Accordion *acc)
{
    AccordionSection *secs = Accordion_sectionsField(acc);
    u32 count = Accordion_countField(acc);
    for (u32 i = 0u; i < count; i++) {
        Panel *hdr = Sec_headerField(&secs[i]);
        if (hdr) {
            (Panel_onHover)(hdr, accOnHeaderHover, &secs[i]);
            (Panel_onRelease)(hdr, accOnHeaderRelease, &secs[i]);
        }
    }
}

static fn accLayoutHook([[maybe_unused]] Panel *panel, Rect resolvedRect, any ud)
{
    Accordion *acc = (Accordion*) ud;
    if (!acc || resolvedRect.width <= 0.0f)
        return;

    accSyncLayout(acc, resolvedRect.width);
}

static fn accCleanupHook(Panel *panel, any ud)
{
    Accordion *acc = (Accordion*) ud;
    if (panel)
        Panel_clearChildren(panel);

    if (!acc)
        return;

    AccordionSection *secs = Accordion_sectionsField(acc);
    if (secs)
        MemoryArena_free(Darling_arena(), secs);

    Accordion_setStorage(acc, nullptr, 0u);
    Accordion_setCountField(acc, 0u);
}

;;CONSTRUCTOR
Accordion *Accordion_2(f32 width, f32 height)
{
    Accordion *acc = (Accordion*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Accordion));
    if (!acc)
        return nullptr;

    memset(acc, 0, sizeof(Accordion));
    f32 w = width > 0.0f ? width : ACC_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : ACC_DEFAULT_HEIGHT;
    Panel *base = Accordion_baseMut(acc);
    if (!ContentPanel_initBase((ContentPanel*) base, w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), acc);
        return nullptr;
    }

    (Panel_setBackground)(base, 0u);
    (Panel_setClipsChildren)(base, true);
    (Panel_setOnCleanup)(base, accCleanupHook, acc);
    (Panel_setOnLayout)(base, accLayoutHook, acc);
    return acc;
}

;;CONSTRUCTOR
Accordion *Accordion_0()
{
    return Accordion_2(ACC_DEFAULT_WIDTH, ACC_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Accordion_destroy(Accordion *acc)
{
    if (!acc)
        return;

    Panel *p = Accordion_panel(acc);
    if (p && !(Panel_parent)(p) && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(p);
}

;;GETTER
Panel *Accordion_panel(const Accordion *acc)
{
    return (Panel*) Accordion_baseConst(acc);
}

i32 (Accordion_addSection)(Accordion *acc, string title, Panel *content, bool expanded)
{
    if (!acc || !title)
        return -1;

    u32 count = Accordion_countField(acc);
    u32 cap = Accordion_capField(acc);
    AccordionSection *secs = Accordion_sectionsField(acc);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : ACC_INIT_CAP;
        AccordionSection *next = (AccordionSection*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(AccordionSection));
        if (!next)
            return -1;

        if (secs && count > 0u)
            memcpy(next, secs, (bytes) count * sizeof(AccordionSection));

        if (secs)
            MemoryArena_free(Darling_arena(), secs);

        Accordion_setStorage(acc, next, nextCap);
        secs = next;
    }

    f32 w = (Panel_width)(Accordion_baseConst(acc));
    if (w < 40.0f)
        w = ACC_DEFAULT_WIDTH;

    f32 ch = (content && (Panel_height)(content) > 4.0f) ? (Panel_height)(content) : 80.0f;

    Panel *hdr = Panel(w, ACC_HEADER_HEIGHT);
    Label *chev = Label(expanded ? "v" : ">", Theme_color(THEME_COLOR_TEXT_MUTED));
    Label *tl = Label(title, Theme_color(THEME_COLOR_TEXT));
    Panel *wrap = Panel(w, ch);
    Panel *base = Accordion_baseMut(acc);

    if (!hdr || !chev || !tl || !wrap ||
        !(Panel_addLabel)(hdr, chev) ||
        !(Panel_addLabel)(hdr, tl) ||
        !(Panel_add)(base, hdr) ||
        !(Panel_add)(base, wrap)) {
        Panel_destroy(wrap);
        Label_destroy(tl);
        Label_destroy(chev);
        Panel_destroy(hdr);
        return -1;
    }

    if (content && !(Panel_add)(wrap, content)) {
        (Panel_remove)(base, hdr);
        (Panel_remove)(base, wrap);
        Panel_destroy(wrap);
        Panel_destroy(hdr);
        return -1;
    }

    Label_setFont(chev, "Menlo", 12.0f, true);
    Label_setFont(tl, "Helvetica", 13.5f, true);
    (Panel_setRadius)(hdr, 6.0f);
    (Panel_setCursor)(hdr, WINDOW_CURSOR_POINTING_HAND);
    (Panel_setRadius)(wrap, 6.0f);
    (Panel_setClipsChildren)(wrap, true);

    if (expanded && !Accordion_allowMultiField(acc)) {
        for (u32 i = 0u; i < count; i++)
            Sec_setExpandedField(&secs[i], false);
    }

    Sec_initRecord(&secs[count], acc, count, title, hdr, chev, tl, wrap, content, ch, expanded);
    Label_setText(tl, Sec_titlePtr(&secs[count]));
    Accordion_setCountField(acc, count + 1u);

    accRebindCallbacks(acc);
    accSyncLayout(acc, w);
    return (i32) count;
}

fn Accordion_setAllowMultiple(Accordion *acc, bool allowMulti)
{
    if (!acc)
        return;

    Accordion_setAllowMultiField(acc, allowMulti);
    if (!allowMulti) {
        AccordionSection *secs = Accordion_sectionsField(acc);
        u32 count = Accordion_countField(acc);
        bool seenOpen = false;
        for (u32 i = 0u; i < count; i++) {
            if (Sec_expandedField(&secs[i])) {
                if (!seenOpen)
                    seenOpen = true;
                else
                    Sec_setExpandedField(&secs[i], false);
            }
        }
        accSyncLayout(acc, (Panel_width)(Accordion_baseConst(acc)));
    }
}

bool Accordion_allowMultiple(const Accordion *acc)
{
    return Accordion_allowMultiField(acc);
}

fn Accordion_setExpanded(Accordion *acc, u32 index, bool expanded)
{
    if (!acc || index >= Accordion_countField(acc))
        return;

    AccordionSection *secs = Accordion_sectionsField(acc);
    u32 count = Accordion_countField(acc);
    if (expanded && !Accordion_allowMultiField(acc)) {
        for (u32 i = 0u; i < count; i++)
            Sec_setExpandedField(&secs[i], i == index);
    } else {
        Sec_setExpandedField(&secs[index], expanded);
    }

    accSyncLayout(acc, (Panel_width)(Accordion_baseConst(acc)));
}

bool Accordion_isExpanded(const Accordion *acc, u32 index)
{
    if (!acc || index >= Accordion_countField(acc))
        return false;

    AccordionSection *secs = Accordion_sectionsField(acc);
    return Sec_expandedField(&secs[index]);
}

u32 Accordion_sectionCount(const Accordion *acc)
{
    return Accordion_countField(acc);
}

f32 Accordion_contentHeight(const Accordion *acc)
{
    return Accordion_contentHField(acc);
}

fn Accordion_clear(Accordion *acc)
{
    if (!acc)
        return;

    Panel *base = Accordion_baseMut(acc);
    if (base)
        Panel_clearChildren(base);

    Accordion_setCountField(acc, 0u);
    Accordion_setContentHField(acc, 0.0f);
}

fn Accordion_onChange(Accordion *acc, AccordionChangeFn cb, any userdata)
{
    Accordion_setOnChangeFields(acc, cb, userdata);
}
