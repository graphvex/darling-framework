/** darling/list/list_panel.c -- indexed vertical/horizontal/wrap list container. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "list/list_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define LIST_DEFAULT_ROW_HEIGHT 32.0f
#define LIST_DEFAULT_WIDTH      240.0f
#define LIST_DEFAULT_HEIGHT     200.0f

_Static_assert(offsetof(ListPanelData, base) == 0, "ListPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ListPanel ============================================================================
 * Indexed list container inheriting Panel at offset 0. Arranges mounted
 * child Panels in vertical, horizontal, or wrapping flow with configurable
 * row/column spacing, container padding, selection state, and automatic
 * content-dimension sizing on base so ScrollPanel scrolls naturally.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ListPanel (list/list_panel.c)
 * ============================================================================
 * Manages a flat ordered collection of child Panels with selection tracking.
 *
 * --CONSTANTS----------------------------
 * private  const f32 LIST_DEFAULT_ROW_HEIGHT   default height for text items
 * private  const f32 LIST_DEFAULT_WIDTH        default 0-arity width
 * private  const f32 LIST_DEFAULT_HEIGHT       default 0-arity height
 *
 * --FIELDS-------------------------------
 * public   Panel           base                embedded Panel at offset 0
 * private  ListOrientation orient              LIST_VERTICAL / HORIZONTAL / WRAP
 * private  f32             spacingHeight       vertical row/item gap
 * private  f32             spacingWidth        horizontal item/column gap
 * private  f32             padX                horizontal container padding
 * private  f32             padY                vertical container padding
 * private  i32             selectedIndex       selected item index (-1 = none)
 * private  ListSelectFn    onSelectCb          optional selection callback
 * private  any             onSelectUd          selection callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ListPanel(...)                      0/2-arity constructors
 * private  ListPanel_init(...)                 shared arena-backed initializer
 *
 * --FUNCTIONS----------------------------
 * public   ListPanel_destroy                   destroys detached ListPanel public   ListPanel_addItemRaw                mounts child Panel and reflows
 * public   ListPanel_addTextItem               creates styled text row and mounts
 * public   ListPanel_clear                     destroys all items and resets index
 * public   ListPanel_onResolveLayout           reflows items and sizes content
 * private  listSanitizeNonNeg                  clamps negative or NaN to 0.0f
 * private  listPanelHandler                    builds PanelHandler for Panel_initBase
 * private  listSyncItemVisuals                 updates row hover/selection colors
 * private  listRowOnHover                      hover handler for text item rows
 * private  listRowOnRelease                    click handler for text item rows
 * private  listLayoutVertical                  arranges items top-to-bottom
 * private  listLayoutHorizontal                arranges items left-to-right
 * private  listLayoutWrap                      arranges items in wrapping grid
 *
 * --GETTERS------------------------------
 * public   ListPanel_panel                     returns base Panel pointer
 * public   ListPanel_count                     returns mounted item count
 * public   ListPanel_item                      returns mounted item at index
 * public   ListPanel_selectedIndex             returns selected item index
 *
 * --SETTERS------------------------------
 * public   ListPanel_setListSpacing            sets vertical and horizontal gaps
 * public   ListPanel_setPadding                sets horizontal and vertical padding
 * public   ListPanel_setOrientation            sets flow orientation and reflows
 * public   ListPanel_setSelectedIndex          updates selected index and visuals
 * public   ListPanel_onSelect                  registers selection callback
 * ============================================================================
 */

;;GETTER
static Panel ListPanel_baseMut(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = l.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel ListPanel_baseConst(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = l.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static ListOrientation ListPanel_orientField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return LIST_VERTICAL;

    return (*d).orient;
}

;;SETTER
static fn ListPanel_setOrientField(ListPanel l, ListOrientation o)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).orient = o;
}

;;GETTER
static f32 ListPanel_spacingHField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).spacingHeight;
}

;;GETTER
static f32 ListPanel_spacingWField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).spacingWidth;
}

;;SETTER
static fn ListPanel_setSpacingFields(ListPanel l, f32 h, f32 w)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).spacingHeight = h;
    (*d).spacingWidth = w;
}

;;GETTER
static f32 ListPanel_padXField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padX;
}

;;GETTER
static f32 ListPanel_padYField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padY;
}

;;SETTER
static fn ListPanel_setPadFields(ListPanel l, f32 px, f32 py)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).padX = px;
    (*d).padY = py;
}

;;GETTER
static i32 ListPanel_selField(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return -1;

    return (*d).selectedIndex;
}

;;SETTER
static fn ListPanel_setSelField(ListPanel l, i32 idx)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).selectedIndex = idx;
}

;;GETTER
static ListSelectFn ListPanel_onSelectFn(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectCb;
}

;;GETTER
static any ListPanel_onSelectData(ListPanel l)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSelectUd;
}

;;SETTER
static fn ListPanel_setOnSelectFields(ListPanel l, ListSelectFn cb, any ud)
{
    ListPanelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSelectCb = cb;
    (*d).onSelectUd = ud;
}

static f32 listSanitizeNonNeg(f32 v)
{
    if (!isfinite(v) || v < 0.0f)
        return 0.0f;

    return v;
}

static PanelHandler listPanelHandler(ListPanel l)
{
    PanelHandler h;
    memset(&h, 0, sizeof(PanelHandler));
    h.panel = ListPanel_baseMut(l);
    h.instance = l.pointer;
    h.kind = l.pointer ? PANEL_KIND_LIST : PANEL_KIND_NONE;
    return h;
}

static fn listSyncItemVisuals(ListPanel l)
{
    Panel base = ListPanel_baseMut(l);
    if (!base.pointer)
        return;

    i32 count = Panel_childCount(base);
    i32 sel = ListPanel_selField(l);
    u32 bgNormal = ColorRGBA_pack(26u, 32u, 46u, 255u);
    u32 bgHover = ColorRGBA_pack(36u, 45u, 64u, 255u);
    u32 bgSelected = ColorRGBA_pack(48u, 78u, 128u, 255u);
    u32 borderNormal = ColorRGBA_pack(44u, 54u, 76u, 255u);
    u32 borderSelected = ColorRGBA_pack(110u, 168u, 255u, 255u);

    for (i32 i = 0; i < count; i++) {
        Panel row = Panel_child(base, i);
        if (!row.pointer)
            continue;

        string tag = Panel_tag(row);
        if (!tag || tag[0] != 'L' || tag[1] != 'I' || tag[2] != '\0')
            continue;

        if (i == sel) {
            Panel_setBackground(row, bgSelected);
            Panel_setBorder(row, borderSelected, 1.0f);
        } else if (Panel_isHovered(row)) {
            Panel_setBackground(row, bgHover);
            Panel_setBorder(row, borderNormal, 1.0f);
        } else {
            Panel_setBackground(row, bgNormal);
            Panel_setBorder(row, borderNormal, 1.0f);
        }
    }
}

static fn listRowOnHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    ListPanel _h = ListPanel_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (ListPanelData*) ud;
    listSyncItemVisuals(_h);
}

static fn listRowOnRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    ListPanel l = ListPanel_zero();
    l.id = TYPE_BYTE_ARRAY;
    l.pointer = (ListPanelData*) ud;
    Panel base = ListPanel_baseMut(l);
    if (!l.pointer || !base.pointer || !panel.pointer)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    i32 count = Panel_childCount(base);
    i32 found = -1;
    for (i32 i = 0; i < count; i++) {
        if (Panel_child(base, i).pointer == panel.pointer) {
            found = i;
            break;
        }
    }

    if (found < 0)
        return;

    ListPanel_setSelectedIndex(l, found);
    ListSelectFn cb = ListPanel_onSelectFn(l);
    if (cb)
        cb(l, found, ListPanel_onSelectData(l));
}

static fn listLayoutVertical(ListPanel l, f32 availW)
{
    Panel base = ListPanel_baseMut(l);
    f32 padX = ListPanel_padXField(l);
    f32 padY = ListPanel_padYField(l);
    f32 gapY = ListPanel_spacingHField(l);
    i32 count = Panel_childCount(base);

    f32 innerW = availW - 2.0f * padX;
    if (innerW < 0.0f)
        innerW = 0.0f;

    f32 curY = padY;
    f32 maxRight = padX;
    u32 visibleCount = 0u;

    for (i32 i = 0; i < count; i++) {
        Panel c = Panel_child(base, i);
        if (!c.pointer || !Panel_isVisible(c) || Panel_visibility(c) == PANEL_COLLAPSED)
            continue;

        f32 cw = Panel_width(c);
        f32 ch = Panel_height(c);
        string tag = Panel_tag(c);
        bool isTextItem = (tag && tag[0] == 'L' && tag[1] == 'I' && tag[2] == '\0');
        if (cw <= 0.0f || isTextItem) {
            cw = innerW;
            Panel_setWidth(c, cw);
        }

        if (ch <= 0.0f) {
            ch = LIST_DEFAULT_ROW_HEIGHT;
            Panel_setHeight(c, ch);
        }

        Panel_setLocation(c, padX, curY);
        if (padX + cw > maxRight)
            maxRight = padX + cw;

        curY += ch + gapY;
        visibleCount++;
    }

    f32 totalH = visibleCount > 0u ? (curY - gapY + padY) : (2.0f * padY);
    Panel_setHeight(base, totalH);
    if (availW <= 0.0f)
        Panel_setWidth(base, maxRight + padX);
}

static fn listLayoutHorizontal(ListPanel l, f32 availH)
{
    Panel base = ListPanel_baseMut(l);
    f32 padX = ListPanel_padXField(l);
    f32 padY = ListPanel_padYField(l);
    f32 gapX = ListPanel_spacingWField(l);
    i32 count = Panel_childCount(base);

    f32 innerH = availH - 2.0f * padY;
    if (innerH < 0.0f)
        innerH = 0.0f;

    f32 curX = padX;
    f32 maxBottom = padY;
    u32 visibleCount = 0u;

    for (i32 i = 0; i < count; i++) {
        Panel c = Panel_child(base, i);
        if (!c.pointer || !Panel_isVisible(c) || Panel_visibility(c) == PANEL_COLLAPSED)
            continue;

        f32 cw = Panel_width(c);
        f32 ch = Panel_height(c);
        if (cw <= 0.0f) {
            cw = 120.0f;
            Panel_setWidth(c, cw);
        }

        if (ch <= 0.0f) {
            ch = innerH > 0.0f ? innerH : LIST_DEFAULT_ROW_HEIGHT;
            Panel_setHeight(c, ch);
        }

        Panel_setLocation(c, curX, padY);
        if (padY + ch > maxBottom)
            maxBottom = padY + ch;

        curX += cw + gapX;
        visibleCount++;
    }

    f32 totalW = visibleCount > 0u ? (curX - gapX + padX) : (2.0f * padX);
    Panel_setWidth(base, totalW);
    if (availH <= 0.0f)
        Panel_setHeight(base, maxBottom + padY);
}

static fn listLayoutWrap(ListPanel l, f32 availW)
{
    Panel base = ListPanel_baseMut(l);
    f32 padX = ListPanel_padXField(l);
    f32 padY = ListPanel_padYField(l);
    f32 gapX = ListPanel_spacingWField(l);
    f32 gapY = ListPanel_spacingHField(l);
    i32 count = Panel_childCount(base);

    f32 curX = padX;
    f32 curY = padY;
    f32 rowH = 0.0f;
    u32 visibleCount = 0u;

    for (i32 i = 0; i < count; i++) {
        Panel c = Panel_child(base, i);
        if (!c.pointer || !Panel_isVisible(c) || Panel_visibility(c) == PANEL_COLLAPSED)
            continue;

        f32 cw = Panel_width(c);
        f32 ch = Panel_height(c);
        if (cw <= 0.0f) {
            cw = 120.0f;
            Panel_setWidth(c, cw);
        }

        if (ch <= 0.0f) {
            ch = LIST_DEFAULT_ROW_HEIGHT;
            Panel_setHeight(c, ch);
        }

        if (availW > 0.0f && curX > padX && curX + cw + padX > availW) {
            curX = padX;
            curY += rowH + gapY;
            rowH = 0.0f;
        }

        Panel_setLocation(c, curX, curY);
        curX += cw + gapX;
        if (ch > rowH)
            rowH = ch;

        visibleCount++;
    }

    f32 totalH = visibleCount > 0u ? (curY + rowH + padY) : (2.0f * padY);
    Panel_setHeight(base, totalH);
}

/**
 * Reflows mounted items and updates content size on base so ScrollPanel scrolls naturally.
 * @param list         target ListPanel @param resolvedRect resolved rectangle of the ListPanel
 */
fn ListPanel_onResolveLayout(ListPanel list, Rect resolvedRect)
{
    Panel base = ListPanel_baseMut(list);
    if (!list.pointer || !base.pointer)
        return;

    f32 availW = resolvedRect.width > 0.0f ? resolvedRect.width : Panel_width(base);
    f32 availH = resolvedRect.height > 0.0f ? resolvedRect.height : Panel_height(base);
    ListOrientation orient = ListPanel_orientField(list);

    if (orient == LIST_HORIZONTAL)
        listLayoutHorizontal(list, availH);
    else if (orient == LIST_WRAP)
        listLayoutWrap(list, availW);
    else
        listLayoutVertical(list, availW);
}

static ListPanel ListPanel_init(f32 width, f32 height)
{
    ListPanelData *d = (ListPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ListPanelData));
    if (!d)
        return ListPanel_zero();

    memset(d, 0, sizeof(ListPanelData));
    ListPanel l = ListPanel_zero();
    l.id = TYPE_BYTE_ARRAY;
    l.pointer = d;
    Panel base = ListPanel_baseMut(l);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, listPanelHandler(l))) {
        MemoryArena_free(Darling_arena(), l.pointer);
        return ListPanel_zero();
    }

    ListPanel_setOrientField(l, LIST_VERTICAL);
    ListPanel_setSpacingFields(l, 4.0f, 4.0f);
    ListPanel_setPadFields(l, 4.0f, 4.0f);
    ListPanel_setSelField(l, -1);
    Panel_setBackground(base, ColorRGBA_pack(18u, 22u, 32u, 255u));
    return l;
}

;;CONSTRUCTOR
/**
 * Constructs a ListPanel with default dimensions.
 * @return newly allocated ListPanel, or nullptr on allocation failure
 */
ListPanel ListPanel_0()
{
    return ListPanel_init(LIST_DEFAULT_WIDTH, LIST_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
/**
 * Constructs a ListPanel with explicit width and height.
 * @param width  initial width in Frame units
 * @param height initial height in Frame units
 * @return newly allocated ListPanel, or nullptr on allocation failure
 */
ListPanel ListPanel_2(f32 width, f32 height)
{
    return ListPanel_init(width, height);
}

;;DECONSTRUCT
/**
 * Destroys a detached ListPanel and its child Panels.
 * @param list target ListPanel
 */
fn ListPanel_destroy(ListPanel *list)
{
    if (!list)
        return;

    Panel lp = ListPanel_baseMut(*list);
    Panel_destroy(&lp);
}

;;GETTER
/**
 * Returns the embedded base Panel pointer for a ListPanel.
 * @param list target ListPanel @return base Panel pointer, or nullptr
 */
Panel ListPanel_panel(ListPanel list)
{
    return (Panel ) ListPanel_baseConst(list);
}

;;SETTER
/**
 * Sets vertical row gap (height) and horizontal item/column gap (width).
 * Negative or non-finite values are sanitized to 0.0f.
 * @param list   target ListPanel @param height vertical row spacing in Frame units
 * @param width  horizontal item/column spacing in Frame units
 */
fn ListPanel_setListSpacing(ListPanel list, f32 height, f32 width)
{
    if (!list.pointer)
        return;

    f32 sh = listSanitizeNonNeg(height);
    f32 sw = listSanitizeNonNeg(width);
    ListPanel_setSpacingFields(list, sh, sw);

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(ListPanel_baseConst(list));
    r.height = Panel_height(ListPanel_baseConst(list));
    ListPanel_onResolveLayout(list, r);
}

;;SETTER
/**
 * Sets outer horizontal and vertical container padding.
 * @param list target ListPanel @param padX horizontal padding in Frame units
 * @param padY vertical padding in Frame units
 */
fn ListPanel_setPadding(ListPanel list, f32 padX, f32 padY)
{
    if (!list.pointer)
        return;

    ListPanel_setPadFields(list, listSanitizeNonNeg(padX), listSanitizeNonNeg(padY));

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(ListPanel_baseConst(list));
    r.height = Panel_height(ListPanel_baseConst(list));
    ListPanel_onResolveLayout(list, r);
}

;;SETTER
/**
 * Sets the flow orientation (LIST_VERTICAL, LIST_HORIZONTAL, or LIST_WRAP).
 * @param list   target ListPanel @param orient target ListOrientation
 */
fn ListPanel_setOrientation(ListPanel list, ListOrientation orient)
{
    if (!list.pointer)
        return;

    ListPanel_setOrientField(list, orient);

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(ListPanel_baseConst(list));
    r.height = Panel_height(ListPanel_baseConst(list));
    ListPanel_onResolveLayout(list, r);
}

/**
 * Appends an arbitrary child Panel to the list and reflows layout.
 * @param list target ListPanel @param item child Panel to mount
 * @return true on success, false on invalid arguments
 */
bool ListPanel_addItemRaw(ListPanel list, Panel item)
{
    Panel base = ListPanel_baseMut(list);
    if (!base.pointer || !item.pointer)
        return false;

    if (!Panel_add(base, item))
        return false;

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(base);
    r.height = Panel_height(base);
    ListPanel_onResolveLayout(list, r);
    return true;
}

/**
 * Creates a styled selectable text row and appends it to the list.
 * @param list target ListPanel @param text UTF-8 label string
 * @return 0-based item index, or -1 on failure
 */
i32 ListPanel_addTextItem(ListPanel list, string text)
{
    Panel base = ListPanel_baseMut(list);
    if (!list.pointer || !base.pointer)
        return -1;

    Panel row = Panel(0.0f, LIST_DEFAULT_ROW_HEIGHT);
    if (!row.pointer)
        return -1;

    Label lbl = Label(text ? text : "", ColorRGBA_pack(226u, 234u, 248u, 255u));
    if (!lbl.pointer) {
        Panel_destroy(&row);
        return -1;
    }

    Label_setOffset(lbl, 10.0f, 8.0f);
    if (!Panel_addLabel(row, lbl)) {
        Label_destroy(&lbl);
        Panel_destroy(&row);
        return -1;
    }

    Panel_setTag(row, "LI");
    Panel_setRadius(row, 4.0f);
    Panel_onHover(row, listRowOnHover, list.pointer);
    Panel_onRelease(row, listRowOnRelease, list.pointer);

    if (!ListPanel_addItemRaw(list, row)) {
        Panel_destroy(&row);
        return -1;
    }

    listSyncItemVisuals(list);
    return Panel_childCount(base) - 1;
}

/**
 * Destroys all mounted items and resets selectedIndex to -1.
 * @param list target ListPanel
 */
fn ListPanel_clear(ListPanel list)
{
    Panel base = ListPanel_baseMut(list);
    if (!list.pointer || !base.pointer)
        return;

    Panel_clearChildren(base);
    ListPanel_setSelField(list, -1);

    Rect r;
    memset(&r, 0, sizeof(Rect));
    r.width = Panel_width(base);
    r.height = Panel_height(base);
    ListPanel_onResolveLayout(list, r);
}

;;GETTER
/**
 * Returns the number of mounted items in the list.
 * @param list target ListPanel @return item count (0 when null)
 */
u32 ListPanel_count(ListPanel list)
{
    Panel base = ListPanel_baseConst(list);
    if (!base.pointer)
        return 0u;

    i32 n = Panel_childCount(base);
    if (n < 0)
        return 0u;

    return (u32) n;
}

;;GETTER
/**
 * Returns the mounted item Panel at the given index.
 * @param list  target ListPanel @param index 0-based item index
 * @return child Panel pointer, or nullptr if out of bounds
 */
Panel ListPanel_item(ListPanel list, u32 index)
{
    Panel base = ListPanel_baseConst(list);
    if (!base.pointer)
        return Panel_zero();

    return Panel_child(base, (i32) index);
}

;;SETTER
/**
 * Sets the selected item index (-1 clears selection) and refreshes row visuals.
 * @param list  target ListPanel @param index 0-based item index or -1
 */
fn ListPanel_setSelectedIndex(ListPanel list, i32 index)
{
    if (!list.pointer)
        return;

    i32 count = (i32) ListPanel_count(list);
    if (index < -1 || index >= count)
        index = -1;

    ListPanel_setSelField(list, index);
    listSyncItemVisuals(list);
}

;;GETTER
/**
 * Returns the currently selected item index, or -1 if none.
 * @param list target ListPanel @return selected item index
 */
i32 ListPanel_selectedIndex(ListPanel list)
{
    return ListPanel_selField(list);
}

;;SETTER
/**
 * Registers a callback invoked when a text item is selected by the user.
 * @param list     target ListPanel @param cb       callback function pointer
 * @param userdata caller context pointer
 */
fn ListPanel_onSelect(ListPanel list, ListSelectFn cb, any userdata)
{
    ListPanel_setOnSelectFields(list, cb, userdata);
}
