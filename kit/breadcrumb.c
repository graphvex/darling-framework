/** darling/kit/breadcrumb.c -- hierarchical Breadcrumb trail inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/breadcrumb_internal.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <string.h>

#define BC_DEFAULT_WIDTH  420.0f
#define BC_DEFAULT_HEIGHT 32.0f
#define BC_INIT_CAP       8u
#define BC_FONT_SIZE      13.0f
#define BC_ITEM_PAD_X     6.0f
#define BC_SEP_GAP        4.0f

_Static_assert(offsetof(BreadcrumbData, base) == 0, "Breadcrumb must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Breadcrumb (graphvex/darling/kit/breadcrumb.c)
 * ============================================================================
 * Hierarchical navigation trail inheriting Panel at offset 0. Renders an
 * ordered sequence of items separated by '/' delimiters; ancestor items are
 * clickable with hover highlights while the trailing current item is active
 * and bold, respecting Theme tokens.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Breadcrumb (kit/breadcrumb.c)
 * ============================================================================
 * Dynamic navigation Breadcrumb trail with clickable ancestors and cleanup.
 *
 * --CONSTANTS----------------------------
 * private  BC_DEFAULT_WIDTH    default trail width (420.0)
 * private  BC_DEFAULT_HEIGHT   default trail height (32.0)
 * private  BC_INIT_CAP         initial item capacity (8)
 * private  BC_FONT_SIZE        default font size (13.0)
 * private  BC_ITEM_PAD_X       horizontal item padding (6.0)
 * private  BC_SEP_GAP          gap around '/' separators (4.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  BreadcrumbItem *items owned dynamic item array
 * private  u32 count           active item count
 * private  u32 capacity        allocated item capacity
 * private  f32 lastLayoutH     height of last rebuild
 * private  bool dirty          rebuild pending flag
 *
 * --CONSTRUCTORS-------------------------
 * public   Breadcrumb(...)     0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Breadcrumb_destroy  destroys detached Breadcrumb public   Breadcrumb_pushItem appends an item and rebuilds trail
 * public   Breadcrumb_clear    clears all items and child panels
 * public   Breadcrumb_popTo    truncates trail to index + 1
 * private  bcCleanupHook       Panel_setOnCleanup releases owned items array
 * private  bcRebuild           rebuilds child item and separator panels
 * private  bcOnItemHover       ancestor hover highlight
 * private  bcOnItemRelease     invokes ancestor callback
 * private  bcLayoutHook        Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Breadcrumb_panel    returns base Panel pointer
 * public   Breadcrumb_count    returns item count
 * public   Breadcrumb_itemAt   returns item string at index
 * ============================================================================
 */

;;GETTER
static Panel Breadcrumb_baseMut(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = bc.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Breadcrumb_baseConst(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = bc.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static BreadcrumbItem *Breadcrumb_itemsField(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).items;
}

;;GETTER
static u32 Breadcrumb_countField(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}

;;SETTER
static fn Breadcrumb_setCountField(Breadcrumb bc, u32 count)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return;

    (*d).count = count;
}

;;GETTER
static u32 Breadcrumb_capField(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).capacity;
}

;;SETTER
static fn Breadcrumb_setStorage(Breadcrumb bc, BreadcrumbItem *items, u32 cap)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return;

    (*d).items = items;
    (*d).capacity = cap;
}

;;GETTER
static f32 Breadcrumb_lastHField(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lastLayoutH;
}

;;SETTER
static fn Breadcrumb_setLastHField(Breadcrumb bc, f32 h)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return;

    (*d).lastLayoutH = h;
}

;;GETTER
static bool Breadcrumb_dirtyField(Breadcrumb bc)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dirty;
}

;;SETTER
static fn Breadcrumb_setDirtyField(Breadcrumb bc, bool v)
{
    BreadcrumbData *d = bc.pointer;
    if (!d || d == FREED)
        return;

    (*d).dirty = v;
}

;;GETTER
static Breadcrumb BreadcrumbItem_ownerField(const BreadcrumbItem *it)
{
    if (!it)
        return Breadcrumb_zero();

    return (*it).owner;
}

;;GETTER
static u32 BreadcrumbItem_indexField(const BreadcrumbItem *it)
{
    if (!it)
        return 0u;

    return (*it).index;
}

;;GETTER
static string BreadcrumbItem_textPtr(const BreadcrumbItem *it)
{
    if (!it)
        return "";

    return (*it).text;
}

;;GETTER
static utf8 *BreadcrumbItem_textBuf(BreadcrumbItem *it)
{
    if (!it)
        return nullptr;

    return (*it).text;
}

;;GETTER
static BreadcrumbClickFn BreadcrumbItem_cbField(const BreadcrumbItem *it)
{
    if (!it)
        return nullptr;

    return (*it).cb;
}

;;GETTER
static any BreadcrumbItem_udField(const BreadcrumbItem *it)
{
    if (!it)
        return nullptr;

    return (*it).ud;
}

;;SETTER
static fn BreadcrumbItem_initRecord(BreadcrumbItem *it, Breadcrumb owner, u32 index,
                                    string label, BreadcrumbClickFn cb, any ud)
{
    if (!it)
        return;

    memset(it, 0, sizeof(BreadcrumbItem));
    (*it).owner = owner;
    (*it).index = index;
    (*it).cb = cb;
    (*it).ud = ud;

    utf8 *dst = BreadcrumbItem_textBuf(it);
    if (label && dst) {
        bytes n = strlen(label);
        if (n >= BREADCRUMB_TEXT_CAP)
            n = BREADCRUMB_TEXT_CAP - 1u;

        if (n > 0u)
            memcpy(dst, label, n);

        dst[n] = '\0';
    }
}

static fn bcOnItemHover(Panel panel, bool hovered, [[maybe_unused]] any ud)
{
    if (!panel.pointer)
        return;

    (Panel_setBackground)(panel, hovered ? Theme_color(THEME_COLOR_SURFACE_ALT) : 0u);
    Label l = Panel_label(panel, 0u);
    if (l.pointer)
        Label_setColor(l, hovered ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_TEXT_MUTED));
}

static fn bcOnItemRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    BreadcrumbItem *it = (BreadcrumbItem*) ud;
    if (!it || !panel.pointer)
        return;

    f32 w = (Panel_width)(panel);
    f32 h = (Panel_height)(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    BreadcrumbClickFn cb = BreadcrumbItem_cbField(it);
    if (cb)
        cb(BreadcrumbItem_ownerField(it), BreadcrumbItem_indexField(it), BreadcrumbItem_udField(it));
}

static fn bcRebuild(Breadcrumb bc)
{
    Panel base = Breadcrumb_baseMut(bc);
    if (!base.pointer)
        return;

    Panel_clearChildren(base);
    u32 count = Breadcrumb_countField(bc);
    BreadcrumbItem *items = Breadcrumb_itemsField(bc);
    f32 h = (Panel_height)(base);
    if (h < 22.0f)
        h = BC_DEFAULT_HEIGHT;

    f32 curX = 4.0f;
    for (u32 i = 0u; i < count; i++) {
        bool isLast = (i + 1u == count);
        string text = BreadcrumbItem_textPtr(&items[i]);
        u32 fg = isLast ? Theme_color(THEME_COLOR_TEXT) : Theme_color(THEME_COLOR_TEXT_MUTED);

        Label lbl = Label(text, fg);
        if (!lbl.pointer)
            continue;

        Label_setFont(lbl, "Helvetica", BC_FONT_SIZE, isLast);
        f32 lw = 0.0f;
        f32 lh = 0.0f;
        Label_measure(lbl, &lw, &lh);
        f32 iw = lw + BC_ITEM_PAD_X * 2.0f;
        f32 ih = lh + 8.0f;
        if (ih > h)
            ih = h;

        Panel btn = Panel(iw, ih);
        if (!btn.pointer) {
            Label_destroy(&lbl);
            continue;
        }

        (Panel_setLocation)(btn, curX, (h - ih) * 0.5f);
        (Panel_setRadius)(btn, 6.0f);
        (Panel_setBackground)(btn, 0u);
        Label_setOffset(lbl, BC_ITEM_PAD_X, (ih - lh) * 0.5f);
        if (!(Panel_addLabel)(btn, lbl)) {
            Label_destroy(&lbl);
            Panel_destroy(&btn);
            continue;
        }

        if (!isLast) {
            (Panel_setCursor)(btn, WINDOW_CURSOR_POINTING_HAND);
            (Panel_onHover)(btn, bcOnItemHover, &items[i]);
            (Panel_onRelease)(btn, bcOnItemRelease, &items[i]);
        }

        if (!(Panel_add)(base, btn)) {
            Panel_destroy(&btn);
            continue;
        }

        curX += iw + BC_SEP_GAP;

        if (!isLast) {
            Label sepLbl = Label("/", Theme_color(THEME_COLOR_TEXT_MUTED));
            if (sepLbl.pointer) {
                Label_setFont(sepLbl, "Helvetica", BC_FONT_SIZE, false);
                f32 sw = 0.0f;
                f32 sh = 0.0f;
                Label_measure(sepLbl, &sw, &sh);
                Panel sep = Panel(sw + 4.0f, ih);
                if (sep.pointer) {
                    (Panel_setLocation)(sep, curX, (h - ih) * 0.5f);
                    (Panel_setBackground)(sep, 0u);
                    (Panel_setPointerEvents)(sep, PANEL_POINTER_NONE);
                    Label_setOffset(sepLbl, 2.0f, (ih - sh) * 0.5f);
                    if ((Panel_addLabel)(sep, sepLbl) && (Panel_add)(base, sep)) {
                        curX += sw + 4.0f + BC_SEP_GAP;
                    } else {
                        if (!Panel_parent(sep).pointer)
                            Panel_destroy(&sep);
                    }
                } else {
                    Label_destroy(&sepLbl);
                }
            }
        }
    }
    Breadcrumb_setLastHField(bc, h);
    Breadcrumb_setDirtyField(bc, false);
}

static fn bcLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Breadcrumb bc = Breadcrumb_zero();
    bc.id = TYPE_BYTE_ARRAY;
    bc.pointer = (BreadcrumbData*) ud;
    if (!bc.pointer || resolvedRect.height <= 0.0f)
        return;

    f32 prevH = Breadcrumb_lastHField(bc);
    f32 diff = resolvedRect.height > prevH ? (resolvedRect.height - prevH) : (prevH - resolvedRect.height);
    if (Breadcrumb_dirtyField(bc) || diff > 0.5f)
        bcRebuild(bc);
}

static fn bcCleanupHook(Panel panel, any ud)
{
    Breadcrumb bc = Breadcrumb_zero();
    bc.id = TYPE_BYTE_ARRAY;
    bc.pointer = (BreadcrumbData*) ud;
    if (panel.pointer)
        Panel_clearChildren(panel);

    if (!bc.pointer)
        return;

    BreadcrumbItem *items = Breadcrumb_itemsField(bc);
    if (items)
        MemoryArena_free(Darling_arena(), items);

    Breadcrumb_setStorage(bc, nullptr, 0u);
    Breadcrumb_setCountField(bc, 0u);
}

;;CONSTRUCTOR
Breadcrumb Breadcrumb_2(f32 width, f32 height)
{
    BreadcrumbData *d = (BreadcrumbData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(BreadcrumbData));
    if (!d)
        return Breadcrumb_zero();

    memset(d, 0, sizeof(BreadcrumbData));
    Breadcrumb bc = Breadcrumb_zero();
    bc.id = TYPE_BYTE_ARRAY;
    bc.pointer = d;
    f32 w = width > 0.0f ? width : BC_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : BC_DEFAULT_HEIGHT;
    Panel p = Breadcrumb_baseMut(bc);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), bc.pointer);
        return Breadcrumb_zero();
    }

    (Panel_setBackground)(p, 0u);
    (Panel_setOnCleanup)(p, bcCleanupHook, bc.pointer);
    (Panel_setOnLayout)(p, bcLayoutHook, bc.pointer);
    return bc;
}

;;CONSTRUCTOR
Breadcrumb Breadcrumb_0()
{
    return Breadcrumb_2(BC_DEFAULT_WIDTH, BC_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Breadcrumb_destroy(Breadcrumb *bc)
{
    if (!bc)
        return;

    Panel p = Breadcrumb_panel(*bc);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Breadcrumb_panel(Breadcrumb bc)
{
    return (Panel ) Breadcrumb_baseConst(bc);
}

i32 Breadcrumb_pushItem(Breadcrumb bc, string label, BreadcrumbClickFn cb, any ud)
{
    if (!bc.pointer || !label)
        return -1;

    u32 count = Breadcrumb_countField(bc);
    u32 cap = Breadcrumb_capField(bc);
    BreadcrumbItem *items = Breadcrumb_itemsField(bc);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : BC_INIT_CAP;
        BreadcrumbItem *next = (BreadcrumbItem*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(BreadcrumbItem));
        if (!next)
            return -1;

        if (items && count > 0u)
            memcpy(next, items, (bytes) count * sizeof(BreadcrumbItem));

        if (items)
            MemoryArena_free(Darling_arena(), items);

        Breadcrumb_setStorage(bc, next, nextCap);
        items = next;
    }

    BreadcrumbItem_initRecord(&items[count], bc, count, label, cb, ud);
    Breadcrumb_setCountField(bc, count + 1u);
    bcRebuild(bc);
    return (i32) count;
}

fn Breadcrumb_clear(Breadcrumb bc)
{
    if (!bc.pointer)
        return;

    Breadcrumb_setCountField(bc, 0u);
    bcRebuild(bc);
}

fn Breadcrumb_popTo(Breadcrumb bc, u32 index)
{
    if (!bc.pointer)
        return;

    u32 count = Breadcrumb_countField(bc);
    if (index >= count)
        return;

    Breadcrumb_setCountField(bc, index + 1u);
    bcRebuild(bc);
}

u32 Breadcrumb_count(Breadcrumb bc)
{
    return Breadcrumb_countField(bc);
}

string Breadcrumb_itemAt(Breadcrumb bc, u32 index)
{
    if (!bc.pointer || index >= Breadcrumb_countField(bc))
        return "";

    BreadcrumbItem *items = Breadcrumb_itemsField(bc);
    return items ? BreadcrumbItem_textPtr(&items[index]) : "";
}
