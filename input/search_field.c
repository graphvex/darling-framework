/** darling/input/search_field.c -- SearchField inheriting TextInput. */

#include "vex.h"
#include "re/type/re_type.h"
#include "input/search_field_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define SF_DEFAULT_W   280.0f
#define SF_DEFAULT_H   38.0f
#define SF_ICON_PAD_L  12.0f
#define SF_ICON_GAP    4.0f
#define SF_CLEAR_SIZE  24.0f
#define SF_CLEAR_PAD_R 6.0f

_Static_assert(offsetof(SearchFieldData, base) == 0, "SearchField must inherit TextInput at offset 0");

;;INHERITS(TextInput)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SearchField ============================================================================
 * Compound search input inheriting TextInput at offset 0 with a leading
 * "Search" indicator Label, an auto-hiding trailing clear ("x") Button, and
 * SearchField_onSearch notifications triggered on Enter submit or text change.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SearchField (input/search_field.c)
 * ============================================================================
 * Search input extending TextInput with leading label, clear button, and
 * search callback dispatch.
 *
 * --CONSTANTS----------------------------
 * private  SF_DEFAULT_W           default search field width (280.0)
 * private  SF_DEFAULT_H           default search field height (38.0)
 * private  SF_CLEAR_SIZE          clear button dimension (24.0)
 *
 * --FIELDS-------------------------------
 * public   TextInput base         embedded TextInput at offset 0
 * private  Label iconLbl         owns leading "Search" Label, 1:1
 * private  Button clearBtn       owns trailing "x" clear Button, 1:1
 * private  SearchFieldSearchFn onSearchCb  search callback
 * private  any onSearchUd         search callback userdata
 * private  SearchFieldChangeFn onChangeCb  change callback
 * private  any onChangeUd         change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   SearchField(...)       0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   SearchField_destroy    destroys detached SearchField public   SearchField_clear      clears query text and notifies observers
 *
 * --GETTERS------------------------------
 * public   SearchField_panel      returns base Panel pointer
 * public   SearchField_text       returns current query string
 *
 * --SETTERS------------------------------
 * public   SearchField_setText    replaces query text programmatically
 * public   SearchField_setPlaceholder  sets placeholder prompt
 * public   SearchField_onSearch   binds search callback (Enter or change)
 * public   SearchField_onChange   binds text change callback
 * ============================================================================
 */

;;GETTER
static TextInput sfBaseMut(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return TextInput_zero();

    TextInput out = TextInput_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static TextInput sfBaseConst(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return TextInput_zero();

    TextInput out = TextInput_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*d).base;
    return out;
}

;;GETTER
static Label sfIconField(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).iconLbl;
}

;;SETTER
static fn sfSetIconField(SearchField sf, Label lbl)
{
    SearchFieldData *d = sf.pointer;
    if (d && d != FREED)
        (*d).iconLbl = lbl;
}

;;GETTER
static Button sfClearBtnField(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).clearBtn;
}

;;SETTER
static fn sfSetClearBtnField(SearchField sf, Button btn)
{
    SearchFieldData *d = sf.pointer;
    if (d && d != FREED)
        (*d).clearBtn = btn;
}

;;GETTER
static SearchFieldSearchFn sfOnSearchFn(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSearchCb;
}

;;GETTER
static any sfOnSearchUd(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onSearchUd;
}

;;SETTER
static fn sfSetOnSearchFields(SearchField sf, SearchFieldSearchFn cb, any ud)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return;

    (*d).onSearchCb = cb;
    (*d).onSearchUd = ud;
}

;;GETTER
static SearchFieldChangeFn sfOnChangeFn(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any sfOnChangeUd(SearchField sf)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn sfSetOnChangeFields(SearchField sf, SearchFieldChangeFn cb, any ud)
{
    SearchFieldData *d = sf.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = ud;
}

static fn sfSyncClearVisible(SearchField sf)
{
    Button btn = sfClearBtnField(sf);
    if (!btn.pointer)
        return;

    string txt = TextInput_text(sfBaseConst(sf));
    bool hasText = txt && txt[0] != '\0';
    (Panel_setVisible)(Button_panel(btn), hasText);
}

static fn sfSyncChromeLayout(SearchField sf, f32 width, f32 height)
{
    if (!sf.pointer)
        return;

    f32 w = width > 0.0f ? width : SF_DEFAULT_W;
    f32 h = height > 0.0f ? height : SF_DEFAULT_H;

    f32 leftInset = 0.0f;
    Label icon = sfIconField(sf);
    if (icon.pointer) {
        f32 iw = Label_width(icon);
        f32 ih = Label_height(icon);
        Label_setOffset(icon, SF_ICON_PAD_L, (h - ih) * 0.5f);
        leftInset = iw + SF_ICON_GAP;
    }

    f32 rightInset = 0.0f;
    Button btn = sfClearBtnField(sf);
    if (btn.pointer) {
        f32 sz = SF_CLEAR_SIZE;
        if (sz > h - 10.0f)
            sz = h - 10.0f;

        if (sz < 16.0f)
            sz = 16.0f;

        Button_setSize(btn, sz, sz);
        Panel bp = Button_panel(btn);
        f32 bx = w - sz - SF_CLEAR_PAD_R;
        if (bx < 2.0f)
            bx = 2.0f;

        (Panel_setLocation)(bp, bx, (h - sz) * 0.5f);
        rightInset = sz + SF_CLEAR_PAD_R;
    }

    TextInput_setContentInsets(sfBaseMut(sf), leftInset, rightInset);
}

static fn sfObservedChange([[maybe_unused]] TextInput ti, string text, any ud)
{
    SearchField sf = SearchField_zero();
    sf.id = TYPE_BYTE_ARRAY;
    sf.pointer = (SearchFieldData*) ud;
    if (!sf.pointer)
        return;

    sfSyncClearVisible(sf);

    SearchFieldChangeFn ccb = sfOnChangeFn(sf);
    if (ccb)
        ccb(sf, text, sfOnChangeUd(sf));

    SearchFieldSearchFn scb = sfOnSearchFn(sf);
    if (scb)
        scb(sf, text, sfOnSearchUd(sf));
}

static fn sfObservedSubmit([[maybe_unused]] TextInput ti, string text, any ud)
{
    SearchField sf = SearchField_zero();
    sf.id = TYPE_BYTE_ARRAY;
    sf.pointer = (SearchFieldData*) ud;
    if (!sf.pointer)
        return;

    SearchFieldSearchFn scb = sfOnSearchFn(sf);
    if (scb)
        scb(sf, text, sfOnSearchUd(sf));
}

static fn sfOnClearClick([[maybe_unused]] Button btn, any ud)
{
    SearchField _h = SearchField_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (SearchFieldData*) ud;
    SearchField_clear(_h);
}

static fn sfLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    SearchField sf = SearchField_zero();
    sf.id = TYPE_BYTE_ARRAY;
    sf.pointer = (SearchFieldData*) ud;
    if (!sf.pointer)
        return;

    f32 childUis = panel.pointer ? Panel_effectiveUiScale(panel) : 1.0f;
    if (childUis < 0.05f)
        childUis = 1.0f;

    sfSyncChromeLayout(sf, resolvedRect.width / childUis, resolvedRect.height / childUis);
    TextInput_onResolveLayout(sfBaseMut(sf), resolvedRect);
}

static fn sfCleanupHook([[maybe_unused]] Panel panel, any ud)
{
    SearchField sf = SearchField_zero();
    sf.id = TYPE_BYTE_ARRAY;
    sf.pointer = (SearchFieldData*) ud;
    if (sf.pointer)
        TextInput_cleanup(sfBaseMut(sf));
}

static SearchField SearchField_init(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : SF_DEFAULT_W;
    f32 h = (isfinite(height) && height > 0.0f) ? height : SF_DEFAULT_H;

    SearchFieldData *d = (SearchFieldData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SearchFieldData));
    if (!d)
        return SearchField_zero();

    memset(d, 0, sizeof(SearchFieldData));
    SearchField sf = SearchField_zero();
    sf.id = TYPE_BYTE_ARRAY;
    sf.pointer = d;
    TextInput ti = sfBaseMut(sf);
    Panel p = TextInput_panel(ti);

    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = p;
    handler.instance = sf.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!TextInput_initInPlace(ti, TEXT_INPUT_SINGLE, w, h, handler)) {
        MemoryArena_free(Darling_arena(), sf.pointer);
        return SearchField_zero();
    }

    (Panel_setOnCleanup)(p, sfCleanupHook, sf.pointer);

    Label icon = Label("Search", Theme_color(THEME_COLOR_TEXT_MUTED));
    Button clr = Button("x", SF_CLEAR_SIZE, SF_CLEAR_SIZE);
    if (!icon.pointer || !clr.pointer) {
        Button_destroy(&clr);
        Label_destroy(&icon);
        Panel_destroy(&p);
        return SearchField_zero();
    }
    if (!(Panel_addLabel)(p, icon)) {
        Button_destroy(&clr);
        Label_destroy(&icon);
        Panel_destroy(&p);
        return SearchField_zero();
    }
    if (!(Panel_add)(p, Button_panel(clr))) {
        Button_destroy(&clr);
        Panel_destroy(&p);
        return SearchField_zero();
    }

    Label_setFont(icon, "Helvetica Neue", 12.0f, true);
    Button_setFont(clr, "Helvetica Neue", 12.0f, true);
    Button_setColors(clr,
                     Theme_color(THEME_COLOR_SURFACE_ALT),
                     Theme_color(THEME_COLOR_BORDER),
                     Theme_color(THEME_COLOR_ACCENT));
    Button_setBorderColors(clr, Theme_color(THEME_COLOR_BORDER), Theme_color(THEME_COLOR_ACCENT), 1.0f);
    Button_setTextColor(clr, Theme_color(THEME_COLOR_TEXT_MUTED));
    (Panel_setRadius)(Button_panel(clr), SF_CLEAR_SIZE * 0.5f);
    (Panel_setVisible)(Button_panel(clr), false);
    Button_onClick(clr, sfOnClearClick, sf.pointer);

    sfSetIconField(sf, icon);
    sfSetClearBtnField(sf, clr);
    TextInput_setPlaceholder(ti, "Search...");
    TextInput_setObserver(ti, sfObservedChange, sfObservedSubmit, nullptr, sf.pointer);
    (Panel_setOnLayout)(p, sfLayoutHook, sf.pointer);

    sfSyncChromeLayout(sf, w, h);
    return sf;
}

;;CONSTRUCTOR
SearchField SearchField_0()
{
    return SearchField_init(SF_DEFAULT_W, SF_DEFAULT_H);
}

;;CONSTRUCTOR
SearchField SearchField_2(f32 width, f32 height)
{
    return SearchField_init(width, height);
}

;;DECONSTRUCT
fn SearchField_destroy(SearchField *sf)
{
    if (!sf)
        return;

    Panel p = SearchField_panel(*sf);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

Panel SearchField_panel(SearchField sf)
{
    return TextInput_panel(sfBaseConst(sf));
}

fn SearchField_setText(SearchField sf, string text)
{
    if (!sf.pointer)
        return;

    TextInput_setText(sfBaseMut(sf), text);
    sfSyncClearVisible(sf);
}

string SearchField_text(SearchField sf)
{
    return TextInput_text(sfBaseConst(sf));
}

fn SearchField_setPlaceholder(SearchField sf, string placeholder)
{
    TextInput_setPlaceholder(sfBaseMut(sf), placeholder);
}

fn SearchField_clear(SearchField sf)
{
    if (!sf.pointer)
        return;

    TextInput_setText(sfBaseMut(sf), "");
    sfSyncClearVisible(sf);

    SearchFieldChangeFn ccb = sfOnChangeFn(sf);
    if (ccb)
        ccb(sf, "", sfOnChangeUd(sf));

    SearchFieldSearchFn scb = sfOnSearchFn(sf);
    if (scb)
        scb(sf, "", sfOnSearchUd(sf));
}

fn SearchField_onSearch(SearchField sf, SearchFieldSearchFn cb, any userdata)
{
    sfSetOnSearchFields(sf, cb, userdata);
}

fn SearchField_onChange(SearchField sf, SearchFieldChangeFn cb, any userdata)
{
    sfSetOnChangeFields(sf, cb, userdata);
}
