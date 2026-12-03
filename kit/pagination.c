/** darling/kit/pagination.c -- page-navigation Pagination inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/pagination_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

#define PG_DEFAULT_WIDTH  360.0f
#define PG_DEFAULT_HEIGHT 36.0f
#define PG_BTN_GAP        6.0f
#define PG_FONT_SIZE      13.0f

_Static_assert(offsetof(PaginationData, base) == 0, "Pagination must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Pagination (graphvex/darling/kit/pagination.c)
 * ============================================================================
 * Page-navigation bar inheriting Panel at offset 0. Pre-allocates up to 11
 * reusable button slots ('<', page numbers with smart '...' ellipsis when
 * totalPages > 7, and '>'), updating slot labels, active highlights, and
 * boundary states in place without per-click allocations.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Pagination (kit/pagination.c)
 * ============================================================================
 * Interactive page bar with '<', numbered pages, ellipsis, and '>'.
 *
 * --CONSTANTS----------------------------
 * private  PG_DEFAULT_WIDTH    default bar width (360.0)
 * private  PG_DEFAULT_HEIGHT   default bar height (36.0)
 * private  PG_BTN_GAP          gap between buttons (6.0)
 * private  PG_FONT_SIZE        default font size (13.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  PaginationSlot slots[] fixed button slot descriptors
 * private  u32 totalPages      total page count (>= 1)
 * private  u32 currentPage     active 1-based page index
 * private  PaginationChangeFn onChangeCb page-change callback
 * private  any onChangeUd      callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Pagination(...)     0/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Pagination_destroy  destroys detached Pagination private  pgConfigureSlot     configures one slot's role, page, and text
 * private  pgSyncSlots         recomputes visible slots and centers bar
 * private  pgOnSlotHover       hover feedback on enabled buttons
 * private  pgOnSlotRelease     activates target page and emits onChange
 * private  pgLayoutHook        Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Pagination_panel    returns base Panel pointer
 * public   Pagination_page     returns active 1-based page index
 * public   Pagination_totalPages returns total page count
 *
 * --SETTERS------------------------------
 * public   Pagination_setPage  clamps and activates page
 * public   Pagination_setTotalPages updates total pages and re-clamps page
 * public   Pagination_onChange binds page change callback
 * ============================================================================
 */

;;GETTER
static Panel Pagination_baseMut(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = pg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Pagination_baseConst(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = pg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static PaginationSlot *Pagination_slotAt(Pagination pg, u32 idx)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED || idx >= PAGINATION_MAX_SLOTS)
        return nullptr;

    return &(*d).slots[idx];
}

;;GETTER
static u32 Pagination_totalField(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return 1u;

    return (*d).totalPages;
}

;;SETTER
static fn Pagination_setTotalField(Pagination pg, u32 total)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return;

    (*d).totalPages = total;
}

;;GETTER
static u32 Pagination_pageField(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return 1u;

    return (*d).currentPage;
}

;;SETTER
static fn Pagination_setPageField(Pagination pg, u32 page)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return;

    (*d).currentPage = page;
}

;;GETTER
static PaginationChangeFn Pagination_onChangeFnField(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any Pagination_onChangeUdField(Pagination pg)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn Pagination_setOnChangeFields(Pagination pg, PaginationChangeFn cb, any ud)
{
    PaginationData *d = pg.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

;;GETTER
static Pagination Slot_ownerField(const PaginationSlot *s)
{
    if (!s)
        return Pagination_zero();

    return (*s).owner;
}

;;GETTER
static Panel Slot_btnField(const PaginationSlot *s)
{
    if (!s)
        return Panel_zero();

    return (*s).btn;
}

;;GETTER
static Label Slot_lblField(const PaginationSlot *s)
{
    if (!s)
        return Label_zero();

    return (*s).lbl;
}

;;GETTER
static PaginationSlotKind Slot_kindField(const PaginationSlot *s)
{
    if (!s)
        return PG_SLOT_HIDDEN;

    return (*s).kind;
}

;;GETTER
static u32 Slot_targetField(const PaginationSlot *s)
{
    if (!s)
        return 1u;

    return (*s).targetPage;
}

;;GETTER
static bool Slot_activeField(const PaginationSlot *s)
{
    if (!s)
        return false;

    return (*s).active;
}

;;GETTER
static bool Slot_enabledField(const PaginationSlot *s)
{
    if (!s)
        return false;

    return (*s).enabled;
}

;;GETTER
static string Slot_textPtr(const PaginationSlot *s)
{
    if (!s)
        return "";

    return (*s).text;
}

;;GETTER
static utf8 *Slot_textBuf(PaginationSlot *s)
{
    if (!s)
        return nullptr;

    return (*s).text;
}

;;SETTER
static fn Slot_initHandles(PaginationSlot *s, Pagination owner, Panel btn, Label lbl)
{
    if (!s)
        return;

    memset(s, 0, sizeof(PaginationSlot));
    (*s).owner = owner;
    (*s).btn = btn;
    (*s).lbl = lbl;
}

;;SETTER
static fn Slot_setState(PaginationSlot *s, PaginationSlotKind kind, u32 targetPage,
                        bool active, bool enabled, string txt)
{
    if (!s)
        return;

    (*s).kind = kind;
    (*s).targetPage = targetPage;
    (*s).active = active;
    (*s).enabled = enabled;
    utf8 *dst = Slot_textBuf(s);
    if (dst && txt) {
        bytes n = strlen(txt);
        if (n >= PAGINATION_SLOT_TXT_CAP)
            n = PAGINATION_SLOT_TXT_CAP - 1u;

        if (n > 0u)
            memcpy(dst, txt, n);

        dst[n] = '\0';
    } else if (dst) {
        dst[0] = '\0';
    }
}

static fn pgConfigureSlot(PaginationSlot *s, PaginationSlotKind kind, u32 targetPage,
                          bool active, bool enabled, string labelOverride)
{
    if (!s)
        return;

    utf8 numBuf[PAGINATION_SLOT_TXT_CAP];
    string text = labelOverride;
    if (!text) {
        snprintf(numBuf, sizeof(numBuf), "%u", targetPage);
        text = numBuf;
    }
    Slot_setState(s, kind, targetPage, active, enabled, text);
}

static fn pgSyncSlots(Pagination pg)
{
    Panel base = Pagination_baseMut(pg);
    if (!base.pointer)
        return;

    u32 total = Pagination_totalField(pg);
    u32 cur = Pagination_pageField(pg);
    if (total < 1u)
        total = 1u;

    if (cur < 1u)
        cur = 1u;

    if (cur > total)
        cur = total;

    u32 count = 0u;
    pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PREV,
                    cur > 1u ? cur - 1u : 1u, false, cur > 1u, "<");

    if (total <= 7u) {
        for (u32 p = 1u; p <= total; p++) {
            pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE,
                            p, p == cur, true, nullptr);
        }
    } else if (cur <= 4u) {
        for (u32 p = 1u; p <= 5u; p++) {
            pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE,
                            p, p == cur, true, nullptr);
        }
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_ELLIPSIS, 0u, false, false, "...");
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, total, total == cur, true, nullptr);
    } else if (cur >= total - 3u) {
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, 1u, 1u == cur, true, nullptr);
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_ELLIPSIS, 0u, false, false, "...");
        for (u32 p = total - 4u; p <= total; p++) {
            pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE,
                            p, p == cur, true, nullptr);
        }
    } else {
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, 1u, false, true, nullptr);
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_ELLIPSIS, 0u, false, false, "...");
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, cur - 1u, false, true, nullptr);
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, cur, true, true, nullptr);
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, cur + 1u, false, true, nullptr);
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_ELLIPSIS, 0u, false, false, "...");
        pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_PAGE, total, false, true, nullptr);
    }

    pgConfigureSlot(Pagination_slotAt(pg, count++), PG_SLOT_NEXT,
                    cur < total ? cur + 1u : total, false, cur < total, ">");

    for (u32 i = count; i < PAGINATION_MAX_SLOTS; i++)
        pgConfigureSlot(Pagination_slotAt(pg, i), PG_SLOT_HIDDEN, 0u, false, false, "");

    f32 h = (Panel_height)(base);
    if (h < 24.0f)
        h = PG_DEFAULT_HEIGHT;

    f32 btnH = h > 32.0f ? 32.0f : h;
    f32 widths[PAGINATION_MAX_SLOTS];
    f32 totalW = 0.0f;
    for (u32 i = 0u; i < count; i++) {
        PaginationSlot *s = Pagination_slotAt(pg, i);
        Panel btn = Slot_btnField(s);
        Label lbl = Slot_lblField(s);
        if (!btn.pointer || !lbl.pointer)
            continue;

        Label_setText(lbl, Slot_textPtr(s));
        Label_setFont(lbl, "Helvetica", PG_FONT_SIZE, Slot_activeField(s));
        f32 lw = 0.0f;
        f32 lh = 0.0f;
        Label_measure(lbl, &lw, &lh);
        f32 bw = lw + 16.0f;
        if (bw < btnH)
            bw = btnH;

        widths[i] = bw;
        totalW += bw;
        if (i + 1u < count)
            totalW += PG_BTN_GAP;
    }

    f32 barW = (Panel_width)(base);
    f32 curX = barW > totalW ? (barW - totalW) * 0.5f : 0.0f;
    f32 cy = (h - btnH) * 0.5f;

    for (u32 i = 0u; i < PAGINATION_MAX_SLOTS; i++) {
        PaginationSlot *s = Pagination_slotAt(pg, i);
        Panel btn = Slot_btnField(s);
        Label lbl = Slot_lblField(s);
        if (!btn.pointer || !lbl.pointer)
            continue;

        PaginationSlotKind kind = Slot_kindField(s);
        if (kind == PG_SLOT_HIDDEN) {
            (Panel_setVisible)(btn, false);
            continue;
        }

        (Panel_setVisible)(btn, true);
        (Panel_setSize)(btn, widths[i], btnH);
        (Panel_setLocation)(btn, curX, cy);
        curX += widths[i] + PG_BTN_GAP;

        f32 lw = 0.0f;
        f32 lh = 0.0f;
        Label_measure(lbl, &lw, &lh);
        Label_setOffset(lbl, (widths[i] - lw) * 0.5f, (btnH - lh) * 0.5f);

        bool active = Slot_activeField(s);
        bool enabled = Slot_enabledField(s);
        if (kind == PG_SLOT_ELLIPSIS) {
            (Panel_setBackground)(btn, 0u);
            (Panel_setBorder)(btn, 0u, 0.0f);
            (Panel_setCursor)(btn, WINDOW_CURSOR_DEFAULT);
            Label_setColor(lbl, Theme_color(THEME_COLOR_TEXT_MUTED));
        } else if (active) {
            (Panel_setBackground)(btn, Theme_color(THEME_COLOR_ACCENT));
            (Panel_setBorder)(btn, Theme_color(THEME_COLOR_ACCENT), 1.0f);
            (Panel_setCursor)(btn, WINDOW_CURSOR_POINTING_HAND);
            Label_setColor(lbl, Theme_color(THEME_COLOR_ACCENT_FG));
        } else if (!enabled) {
            (Panel_setBackground)(btn, Theme_color(THEME_COLOR_SURFACE));
            (Panel_setBorder)(btn, Theme_color(THEME_COLOR_BORDER), 1.0f);
            (Panel_setCursor)(btn, WINDOW_CURSOR_NOT_ALLOWED);
            Label_setColor(lbl, Theme_color(THEME_COLOR_TEXT_MUTED));
        } else {
            (Panel_setBackground)(btn, Theme_color(THEME_COLOR_SURFACE_ALT));
            (Panel_setBorder)(btn, Theme_color(THEME_COLOR_BORDER), 1.0f);
            (Panel_setCursor)(btn, WINDOW_CURSOR_POINTING_HAND);
            Label_setColor(lbl, Theme_color(THEME_COLOR_TEXT));
        }
    }
}

static fn pgOnSlotHover(Panel panel, bool hovered, any ud)
{
    PaginationSlot *s = (PaginationSlot*) ud;
    if (!s || !panel.pointer || !Slot_enabledField(s) || Slot_activeField(s))
        return;

    (Panel_setBorder)(panel,
                      hovered ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER),
                      1.0f);
}

static fn pgOnSlotRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    PaginationSlot *s = (PaginationSlot*) ud;
    if (!s || !panel.pointer || !Slot_enabledField(s))
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    Pagination pg = Slot_ownerField(s);
    u32 target = Slot_targetField(s);
    if (!pg.pointer || target == Pagination_pageField(pg))
        return;

    Pagination_setPage(pg, target);
    PaginationChangeFn cb = Pagination_onChangeFnField(pg);
    if (cb)
        cb(pg, Pagination_pageField(pg), Pagination_onChangeUdField(pg));
}

static fn pgLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Pagination pg = Pagination_zero();
    pg.id = TYPE_BYTE_ARRAY;
    pg.pointer = (PaginationData*) ud;
    if (!pg.pointer || resolvedRect.width <= 0.0f)
        return;

    pgSyncSlots(pg);
}

;;CONSTRUCTOR
Pagination Pagination_3(u32 totalPages, f32 width, f32 height)
{
    PaginationData *d = (PaginationData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(PaginationData));
    if (!d)
        return Pagination_zero();

    memset(d, 0, sizeof(PaginationData));
    Pagination pg = Pagination_zero();
    pg.id = TYPE_BYTE_ARRAY;
    pg.pointer = d;
    f32 w = width > 0.0f ? width : PG_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : PG_DEFAULT_HEIGHT;
    Panel base = Pagination_baseMut(pg);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), pg.pointer);
        return Pagination_zero();
    }

    Pagination_setTotalField(pg, totalPages >= 1u ? totalPages : 1u);
    Pagination_setPageField(pg, 1u);
    (Panel_setBackground)(base, 0u);

    for (u32 i = 0u; i < PAGINATION_MAX_SLOTS; i++) {
        PaginationSlot *s = Pagination_slotAt(pg, i);
        Panel btn = Panel(32.0f, 32.0f);
        Label lbl = Label("", Theme_color(THEME_COLOR_TEXT));
        if (!btn.pointer || !lbl.pointer || !(Panel_addLabel)(btn, lbl) || !(Panel_add)(base, btn)) {
            Label_destroy(&lbl);
            Panel_destroy(&btn);
            Panel_destroy(&base);
            return Pagination_zero();
        }
        (Panel_setRadius)(btn, 6.0f);
        Slot_initHandles(s, pg, btn, lbl);
        (Panel_onHover)(btn, pgOnSlotHover, s);
        (Panel_onRelease)(btn, pgOnSlotRelease, s);
    }

    (Panel_setOnLayout)(base, pgLayoutHook, pg.pointer);
    pgSyncSlots(pg);
    return pg;
}

;;CONSTRUCTOR
Pagination Pagination_0()
{
    return Pagination_3(1u, PG_DEFAULT_WIDTH, PG_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Pagination_destroy(Pagination *pg)
{
    if (!pg)
        return;

    Panel p = Pagination_panel(*pg);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Pagination_panel(Pagination pg)
{
    return (Panel ) Pagination_baseConst(pg);
}

fn Pagination_setPage(Pagination pg, u32 page)
{
    if (!pg.pointer)
        return;

    u32 total = Pagination_totalField(pg);
    u32 clamped = page;
    if (clamped < 1u)
        clamped = 1u;

    if (clamped > total)
        clamped = total;

    Pagination_setPageField(pg, clamped);
    pgSyncSlots(pg);
}

u32 Pagination_page(Pagination pg)
{
    return Pagination_pageField(pg);
}

fn Pagination_setTotalPages(Pagination pg, u32 totalPages)
{
    if (!pg.pointer)
        return;

    u32 total = totalPages >= 1u ? totalPages : 1u;
    Pagination_setTotalField(pg, total);
    if (Pagination_pageField(pg) > total)
        Pagination_setPageField(pg, total);

    pgSyncSlots(pg);
}

u32 Pagination_totalPages(Pagination pg)
{
    return Pagination_totalField(pg);
}

fn Pagination_onChange(Pagination pg, PaginationChangeFn cb, any userdata)
{
    Pagination_setOnChangeFields(pg, cb, userdata);
}
