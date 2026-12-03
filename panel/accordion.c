/** darling/panel/accordion.c -- multi-section disclosure Accordion widget. */

#include "vex.h"
#include "re/type/re_type.h"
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

_Static_assert(offsetof(AccordionData, base) == 0, "Accordion must inherit Panel at offset 0");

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
 * public   Accordion_destroy   destroys detached Accordion public   Accordion_addSection appends section with content and reflows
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
static Panel Accordion_baseMut(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = a.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Accordion_baseConst(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = a.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static AccordionSection *Accordion_sectionsField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).sections;
}

;;GETTER
static u32 Accordion_countField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}

;;SETTER
static fn Accordion_setCountField(Accordion a, u32 count)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).count = count;
}

;;GETTER
static u32 Accordion_capField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).capacity;
}

;;SETTER
static fn Accordion_setStorage(Accordion a, AccordionSection *secs, u32 cap)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).sections = secs;
    (*d).capacity = cap;
}

;;GETTER
static bool Accordion_allowMultiField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).allowMultiple;
}

;;SETTER
static fn Accordion_setAllowMultiField(Accordion a, bool v)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).allowMultiple = v;
}

;;GETTER
static f32 Accordion_contentHField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentHeight;
}

;;SETTER
static fn Accordion_setContentHField(Accordion a, f32 h)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).contentHeight = h;
}

;;GETTER
static AccordionChangeFn Accordion_onChangeFnField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any Accordion_onChangeUdField(Accordion a)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn Accordion_setOnChangeFields(Accordion a, AccordionChangeFn cb, any ud)
{
    AccordionData *d = a.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

;;GETTER
static Accordion Sec_ownerField(const AccordionSection *s)
{
    if (!s)
        return Accordion_zero();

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
static Panel Sec_headerField(const AccordionSection *s)
{
    if (!s)
        return Panel_zero();

    return (*s).header;
}

;;GETTER
static Label Sec_chevronField(const AccordionSection *s)
{
    if (!s)
        return Label_zero();

    return (*s).chevronLabel;
}

;;GETTER
static Label Sec_titleLabelField(const AccordionSection *s)
{
    if (!s)
        return Label_zero();

    return (*s).titleLabel;
}

;;GETTER
static Panel Sec_wrapField(const AccordionSection *s)
{
    if (!s)
        return Panel_zero();

    return (*s).contentWrap;
}

;;GETTER
static Panel Sec_contentField(const AccordionSection *s)
{
    if (!s)
        return Panel_zero();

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
static fn Sec_initRecord(AccordionSection *s, Accordion owner, u32 idx,
                         string title, Panel hdr, Label chev, Label tl,
                         Panel wrap, Panel content, f32 contentH, bool expanded)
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

static fn accSyncLayout(Accordion acc, f32 w)
{
    if (!acc.pointer)
        return;

    f32 useW = w > 40.0f ? w : ACC_DEFAULT_WIDTH;
    AccordionSection *secs = Accordion_sectionsField(acc);
    u32 count = Accordion_countField(acc);
    f32 curY = 0.0f;

    for (u32 i = 0u; i < count; i++) {
        AccordionSection *s = &secs[i];
        Panel hdr = Sec_headerField(s);
        Label chev = Sec_chevronField(s);
        Label tl = Sec_titleLabelField(s);
        Panel wrap = Sec_wrapField(s);
        Panel content = Sec_contentField(s);
        bool exp = Sec_expandedField(s);

        if (hdr.pointer) {
            (Panel_setLocation)(hdr, 0.0f, curY);
            (Panel_setSize)(hdr, useW, ACC_HEADER_HEIGHT);
            (Panel_setBackground)(hdr, Theme_color(THEME_COLOR_SURFACE));
            (Panel_setBorder)(hdr, Theme_color(THEME_COLOR_BORDER), 1.0f);
        }
        if (chev.pointer) {
            Label_setText(chev, exp ? "v" : ">");
            f32 ch = 0.0f;
            Label_measure(chev, nullptr, &ch);
            Label_setOffset(chev, 12.0f, (ACC_HEADER_HEIGHT - ch) * 0.5f);
        }
        if (tl.pointer) {
            f32 th = 0.0f;
            Label_measure(tl, nullptr, &th);
            Label_setOffset(tl, 30.0f, (ACC_HEADER_HEIGHT - th) * 0.5f);
            Label_setMaxWidth(tl, useW - 44.0f);
        }

        curY += ACC_HEADER_HEIGHT;
        if (wrap.pointer) {
            f32 ch = Sec_contentHField(s);
            (Panel_setVisible)(wrap, exp);
            if (exp) {
                (Panel_setLocation)(wrap, 0.0f, curY);
                (Panel_setSize)(wrap, useW, ch);
                (Panel_setBackground)(wrap, Theme_color(THEME_COLOR_SURFACE_ALT));
                (Panel_setBorder)(wrap, Theme_color(THEME_COLOR_BORDER), 1.0f);
                if (content.pointer) {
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

static fn accOnHeaderHover(Panel panel, bool hovered, [[maybe_unused]] any ud)
{
    if (!panel.pointer)
        return;

    (Panel_setBackground)(panel,
                          hovered ? Theme_color(THEME_COLOR_SURFACE_ALT) : Theme_color(THEME_COLOR_SURFACE));
}

static fn accOnHeaderRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    AccordionSection *s = (AccordionSection*) ud;
    if (!s || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    Accordion acc = Sec_ownerField(s);
    u32 idx = Sec_indexField(s);
    bool next = !Sec_expandedField(s);
    Accordion_setExpanded(acc, idx, next);

    AccordionChangeFn cb = Accordion_onChangeFnField(acc);
    if (cb)
        cb(acc, idx, Accordion_isExpanded(acc, idx), Accordion_onChangeUdField(acc));
}

static fn accRebindCallbacks(Accordion acc)
{
    AccordionSection *secs = Accordion_sectionsField(acc);
    u32 count = Accordion_countField(acc);
    for (u32 i = 0u; i < count; i++) {
        Panel hdr = Sec_headerField(&secs[i]);
        if (hdr.pointer) {
            (Panel_onHover)(hdr, accOnHeaderHover, &secs[i]);
            (Panel_onRelease)(hdr, accOnHeaderRelease, &secs[i]);
        }
    }
}

static fn accLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Accordion acc = Accordion_zero();
    acc.id = TYPE_BYTE_ARRAY;
    acc.pointer = (AccordionData*) ud;
    if (!acc.pointer || resolvedRect.width <= 0.0f)
        return;

    accSyncLayout(acc, resolvedRect.width);
}

static fn accCleanupHook(Panel panel, any ud)
{
    Accordion acc = Accordion_zero();
    acc.id = TYPE_BYTE_ARRAY;
    acc.pointer = (AccordionData*) ud;
    if (panel.pointer)
        Panel_clearChildren(panel);

    if (!acc.pointer)
        return;

    AccordionSection *secs = Accordion_sectionsField(acc);
    if (secs)
        MemoryArena_free(Darling_arena(), secs);

    Accordion_setStorage(acc, nullptr, 0u);
    Accordion_setCountField(acc, 0u);
}

;;CONSTRUCTOR
Accordion Accordion_2(f32 width, f32 height)
{
    AccordionData *d = (AccordionData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(AccordionData));
    if (!d)
        return Accordion_zero();

    memset(d, 0, sizeof(AccordionData));
    Accordion acc = Accordion_zero();
    acc.id = TYPE_BYTE_ARRAY;
    acc.pointer = d;
    f32 w = width > 0.0f ? width : ACC_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : ACC_DEFAULT_HEIGHT;
    Panel base = Accordion_baseMut(acc);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), acc.pointer);
        return Accordion_zero();
    }

    (Panel_setBackground)(base, 0u);
    (Panel_setClipsChildren)(base, true);
    (Panel_setOnCleanup)(base, accCleanupHook, acc.pointer);
    (Panel_setOnLayout)(base, accLayoutHook, acc.pointer);
    return acc;
}

;;CONSTRUCTOR
Accordion Accordion_0()
{
    return Accordion_2(ACC_DEFAULT_WIDTH, ACC_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Accordion_destroy(Accordion *acc)
{
    if (!acc)
        return;

    Panel p = Accordion_panel(*acc);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Accordion_panel(Accordion acc)
{
    return (Panel ) Accordion_baseConst(acc);
}

i32 (Accordion_addSection)(Accordion acc, string title, Panel content, bool expanded)
{
    if (!acc.pointer || !title)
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

    f32 ch = (content.pointer && (Panel_height)(content) > 4.0f) ? (Panel_height)(content) : 80.0f;

    Panel hdr = Panel(w, ACC_HEADER_HEIGHT);
    Label chev = Label(expanded ? "v" : ">", Theme_color(THEME_COLOR_TEXT_MUTED));
    Label tl = Label(title, Theme_color(THEME_COLOR_TEXT));
    Panel wrap = Panel(w, ch);
    Panel base = Accordion_baseMut(acc);

    if (!hdr.pointer || !chev.pointer || !tl.pointer || !wrap.pointer ||
        !(Panel_addLabel)(hdr, chev) ||
        !(Panel_addLabel)(hdr, tl) ||
        !(Panel_add)(base, hdr) ||
        !(Panel_add)(base, wrap)) {
        Panel_destroy(&wrap);
        Label_destroy(&tl);
        Label_destroy(&chev);
        Panel_destroy(&hdr);
        return -1;
    }

    if (content.pointer && !(Panel_add)(wrap, content)) {
        (Panel_remove)(base, hdr);
        (Panel_remove)(base, wrap);
        Panel_destroy(&wrap);
        Panel_destroy(&hdr);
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

fn Accordion_setAllowMultiple(Accordion acc, bool allowMulti)
{
    if (!acc.pointer)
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

bool Accordion_allowMultiple(Accordion acc)
{
    return Accordion_allowMultiField(acc);
}

fn Accordion_setExpanded(Accordion acc, u32 index, bool expanded)
{
    if (!acc.pointer || index >= Accordion_countField(acc))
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

bool Accordion_isExpanded(Accordion acc, u32 index)
{
    if (!acc.pointer || index >= Accordion_countField(acc))
        return false;

    AccordionSection *secs = Accordion_sectionsField(acc);
    return Sec_expandedField(&secs[index]);
}

u32 Accordion_sectionCount(Accordion acc)
{
    return Accordion_countField(acc);
}

f32 Accordion_contentHeight(Accordion acc)
{
    return Accordion_contentHField(acc);
}

fn Accordion_clear(Accordion acc)
{
    if (!acc.pointer)
        return;

    Panel base = Accordion_baseMut(acc);
    if (base.pointer)
        Panel_clearChildren(base);

    Accordion_setCountField(acc, 0u);
    Accordion_setContentHField(acc, 0.0f);
}

fn Accordion_onChange(Accordion acc, AccordionChangeFn cb, any userdata)
{
    Accordion_setOnChangeFields(acc, cb, userdata);
}
