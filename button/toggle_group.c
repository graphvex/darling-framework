/** darling/button/toggle_group.c -- segmented Button bar inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "button/toggle_group_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

#define TOGGLE_DEFAULT_WIDTH   280.0f
#define TOGGLE_DEFAULT_HEIGHT  36.0f
#define TOGGLE_PAD             3.0f
#define TOGGLE_GAP             3.0f

_Static_assert(offsetof(ToggleGroupData, base) == 0, "ToggleGroup must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Segmented button bar widget inheriting Panel at offset 0. Hosts up to
 * TOGGLE_GROUP_MAX_OPTIONS Button children inside a bordered pill track,
 * supporting both single-select and multi-select toggle modes.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ToggleGroup (button/toggle_group.c)
 * ============================================================================
 * Segmented option bar over Panel + child Buttons with single/multi selection.
 *
 * --CONSTANTS----------------------------
 * private  TOGGLE_DEFAULT_WIDTH    default bar width (280.0)
 * private  TOGGLE_DEFAULT_HEIGHT   default bar height (36.0)
 * private  TOGGLE_PAD              inner track padding (3.0)
 * private  TOGGLE_GAP              spacing between segment buttons (3.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded bordered pill track at offset 0
 * private  ToggleOptionSlot options[]  segment option slots
 * private  u32 optionCount         active option count
 * private  bool multiSelect        multi-selection mode toggle
 * private  ToggleGroupChangeFn onChangeCb  change callback
 * private  any onChangeUd          change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   ToggleGroup(...)        0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   ToggleGroup_destroy     destroys detached ToggleGroup public   ToggleGroup_addOption   appends a new Button segment option
 *
 * --GETTERS------------------------------
 * public   ToggleGroup_panel       returns base Panel pointer
 * public   ToggleGroup_optionCount returns active option count
 * public   ToggleGroup_optionLabel returns option label text
 * public   ToggleGroup_optionButton returns option Button pointer
 * public   ToggleGroup_isMultiSelect returns multi-select flag
 * public   ToggleGroup_isSelected  returns whether option index is selected
 * public   ToggleGroup_selectedIndex returns first selected index or -1
 *
 * --SETTERS------------------------------
 * public   ToggleGroup_setMultiSelect toggles single/multi selection mode
 * public   ToggleGroup_setSelected sets option selection programmatically
 * public   ToggleGroup_onChange    registers selection change callback
 * ============================================================================
 */

;;GETTER
static Panel ToggleGroup_baseMut(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = tg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static u32 ToggleGroup_optionCountField(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).optionCount;
}

;;SETTER
static fn ToggleGroup_setOptionCountField(ToggleGroup tg, u32 count)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return;

    (*d).optionCount = count;
}

;;GETTER
static ToggleOptionSlot *ToggleGroup_slotMut(ToggleGroup tg, u32 idx)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED || idx >= TOGGLE_GROUP_MAX_OPTIONS)
        return nullptr;

    return &(*d).options[idx];
}

;;GETTER
static const ToggleOptionSlot *ToggleGroup_slotConst(ToggleGroup tg, u32 idx)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED || idx >= TOGGLE_GROUP_MAX_OPTIONS)
        return nullptr;

    return &(*d).options[idx];
}

;;GETTER
static ToggleGroup ToggleSlot_owner(const ToggleOptionSlot *slot)
{
    if (!slot)
        return ToggleGroup_zero();

    return (*slot).owner;
}

;;GETTER
static Button ToggleSlot_button(const ToggleOptionSlot *slot)
{
    if (!slot)
        return Button_zero();

    return (*slot).button;
}

;;GETTER
static u32 ToggleSlot_index(const ToggleOptionSlot *slot)
{
    if (!slot)
        return 0u;

    return (*slot).index;
}

;;GETTER
static bool ToggleSlot_selected(const ToggleOptionSlot *slot)
{
    if (!slot)
        return false;

    return (*slot).selected;
}

;;GETTER
static string ToggleSlot_labelText(const ToggleOptionSlot *slot)
{
    if (!slot)
        return "";

    return (*slot).label;
}

;;SETTER
static fn ToggleSlot_setSelected(ToggleOptionSlot *slot, bool selected)
{
    if (!slot)
        return;

    (*slot).selected = selected;
}

;;SETTER
static fn ToggleSlot_initFields(ToggleOptionSlot *slot, ToggleGroup owner,
                                Button button, u32 index, string label)
{
    if (!slot)
        return;

    (*slot).owner = owner;
    (*slot).button = button;
    (*slot).index = index;
    (*slot).selected = false;

    bytes i = 0u;
    if (label) {
        while (i + 1u < TOGGLE_OPTION_LABEL_CAP && label[i] != '\0') {
            (*slot).label[i] = label[i];
            i++;
        }
    }
    while (i < TOGGLE_OPTION_LABEL_CAP) {
        (*slot).label[i] = '\0';
        i++;
    }
}

;;GETTER
static bool ToggleGroup_multiSelectField(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).multiSelect;
}

;;SETTER
static fn ToggleGroup_setMultiSelectField(ToggleGroup tg, bool multi)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return;

    (*d).multiSelect = multi;
}

;;GETTER
static ToggleGroupChangeFn ToggleGroup_onChangeFnField(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any ToggleGroup_onChangeUdField(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn ToggleGroup_setOnChangeFields(ToggleGroup tg, ToggleGroupChangeFn cb, any userdata)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = userdata;
}

static fn toggleSyncLayout(ToggleGroup tg, f32 width, f32 height)
{
    u32 count = ToggleGroup_optionCountField(tg);
    if (count == 0u)
        return;

    f32 availW = width - TOGGLE_PAD * 2.0f - TOGGLE_GAP * (f32) (count - 1u);
    if (availW < (f32) count)
        availW = (f32) count;

    f32 btnW = availW / (f32) count;
    f32 btnH = height - TOGGLE_PAD * 2.0f;
    if (btnH < 12.0f)
        btnH = 12.0f;

    for (u32 i = 0u; i < count; i++) {
        ToggleOptionSlot *slot = ToggleGroup_slotMut(tg, i);
        Button btn = ToggleSlot_button(slot);
        if (!btn.pointer)
            continue;

        f32 bx = TOGGLE_PAD + (f32) i * (btnW + TOGGLE_GAP);
        Panel_setLocation(Button_panel(btn), bx, TOGGLE_PAD);
        Button_setSize(btn, btnW, btnH);
    }
}

static fn toggleSyncVisuals(ToggleGroup tg)
{
    u32 count = ToggleGroup_optionCountField(tg);
    for (u32 i = 0u; i < count; i++) {
        const ToggleOptionSlot *slot = ToggleGroup_slotConst(tg, i);
        Button btn = ToggleSlot_button(slot);
        if (!btn.pointer)
            continue;

        bool sel = ToggleSlot_selected(slot);
        Button_setActive(btn, sel);
        Button_setTextColor(btn, sel
            ? ColorRGBA_pack(255u, 255u, 255u, 255u)
            : ColorRGBA_pack(194u, 208u, 232u, 255u));
    }
}

static fn toggleApplySelection(ToggleGroup tg, u32 idx, bool selected, bool fireChange)
{
    if (!tg.pointer)
        return;

    u32 count = ToggleGroup_optionCountField(tg);
    if (idx >= count)
        return;

    ToggleOptionSlot *target = ToggleGroup_slotMut(tg, idx);
    if (!target)
        return;

    bool prev = ToggleSlot_selected(target);
    bool multi = ToggleGroup_multiSelectField(tg);

    if (!multi) {
        for (u32 i = 0u; i < count; i++) {
            ToggleOptionSlot *other = ToggleGroup_slotMut(tg, i);
            ToggleSlot_setSelected(other, (i == idx) ? selected : false);
        }
    } else {
        ToggleSlot_setSelected(target, selected);
    }

    toggleSyncVisuals(tg);

    bool nowSel = ToggleSlot_selected(target);
    if (fireChange && prev != nowSel) {
        ToggleGroupChangeFn cb = ToggleGroup_onChangeFnField(tg);
        if (cb)
            cb(tg, (i32) idx, nowSel, ToggleGroup_onChangeUdField(tg));
    }
}

static fn toggleOnButtonClick([[maybe_unused]] Button btn, any userdata)
{
    ToggleOptionSlot *slot = (ToggleOptionSlot*) userdata;
    ToggleGroup tg = ToggleSlot_owner(slot);
    if (!tg.pointer)
        return;

    u32 idx = ToggleSlot_index(slot);
    bool next = ToggleGroup_multiSelectField(tg) ? !ToggleSlot_selected(slot) : true;
    toggleApplySelection(tg, idx, next, true);
}

static fn toggleOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    ToggleGroup tg = ToggleGroup_zero();
    tg.id = TYPE_BYTE_ARRAY;
    tg.pointer = (ToggleGroupData*) ud;
    if (!tg.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    toggleSyncLayout(tg, resolvedRect.width, resolvedRect.height);
}

static ToggleGroup ToggleGroup_init(f32 width, f32 height)
{
    ToggleGroupData *d = (ToggleGroupData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ToggleGroupData));
    if (!d)
        return ToggleGroup_zero();

    memset(d, 0, sizeof(ToggleGroupData));
    ToggleGroup tg = ToggleGroup_zero();
    tg.id = TYPE_BYTE_ARRAY;
    tg.pointer = d;
    f32 w = width > 0.0f ? width : TOGGLE_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : TOGGLE_DEFAULT_HEIGHT;
    Panel p = ToggleGroup_baseMut(tg);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), tg.pointer);
        return ToggleGroup_zero();
    }

    Panel_setBackground(p, ColorRGBA_pack(19u, 25u, 38u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(62u, 78u, 110u, 255u), 1.5f);
    Panel_setRadius(p, 10.0f);
    Panel_setClipsChildren(p, true);
    Panel_setOnLayout(p, toggleOnLayout, tg.pointer);

    return tg;
}

;;CONSTRUCTOR
ToggleGroup ToggleGroup_0()
{
    return ToggleGroup_init(TOGGLE_DEFAULT_WIDTH, TOGGLE_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
ToggleGroup ToggleGroup_2(f32 width, f32 height)
{
    return ToggleGroup_init(width, height);
}

;;DECONSTRUCT
fn ToggleGroup_destroy(ToggleGroup *tg)
{
    if (!tg)
        return;

    Panel p = ToggleGroup_panel(*tg);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel ToggleGroup_panel(ToggleGroup tg)
{
    ToggleGroupData *d = tg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = tg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

i32 ToggleGroup_addOption(ToggleGroup tg, string label)
{
    if (!tg.pointer || !label)
        return -1;

    u32 count = ToggleGroup_optionCountField(tg);
    if (count >= TOGGLE_GROUP_MAX_OPTIONS)
        return -1;

    Button btn = Button(label, 60.0f, TOGGLE_DEFAULT_HEIGHT - TOGGLE_PAD * 2.0f);
    if (!btn.pointer)
        return -1;

    Panel p = ToggleGroup_panel(tg);
    Panel_setRadius(Button_panel(btn), 7.0f);
    Button_setColors(btn,
                     ColorRGBA_pack(24u, 31u, 46u, 255u),
                     ColorRGBA_pack(36u, 47u, 70u, 255u),
                     ColorRGBA_pack(18u, 24u, 36u, 255u));
    Button_setBorderColors(btn,
                           ColorRGBA_pack(40u, 52u, 78u, 255u),
                           ColorRGBA_pack(96u, 165u, 250u, 255u),
                           1.0f);

    if (!Panel_add(p, Button_panel(btn))) {
        Button_destroy(&btn);
        return -1;
    }

    ToggleOptionSlot *slot = ToggleGroup_slotMut(tg, count);
    ToggleSlot_initFields(slot, tg, btn, count, label);
    Button_onClick(btn, toggleOnButtonClick, slot);
    ToggleGroup_setOptionCountField(tg, count + 1u);

    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    toggleSyncLayout(tg, w, h);
    toggleSyncVisuals(tg);
    return (i32) count;
}

u32 ToggleGroup_optionCount(ToggleGroup tg)
{
    return ToggleGroup_optionCountField(tg);
}

string ToggleGroup_optionLabel(ToggleGroup tg, u32 idx)
{
    if (!tg.pointer || idx >= ToggleGroup_optionCountField(tg))
        return "";

    return ToggleSlot_labelText(ToggleGroup_slotConst(tg, idx));
}

Button ToggleGroup_optionButton(ToggleGroup tg, u32 idx)
{
    if (!tg.pointer || idx >= ToggleGroup_optionCountField(tg))
        return Button_zero();

    return ToggleSlot_button(ToggleGroup_slotConst(tg, idx));
}

fn ToggleGroup_setMultiSelect(ToggleGroup tg, bool multi)
{
    if (!tg.pointer)
        return;

    ToggleGroup_setMultiSelectField(tg, multi);
    if (!multi) {
        i32 first = ToggleGroup_selectedIndex(tg);
        if (first >= 0)
            toggleApplySelection(tg, (u32) first, true, false);
    }
}

bool ToggleGroup_isMultiSelect(ToggleGroup tg)
{
    return ToggleGroup_multiSelectField(tg);
}

fn ToggleGroup_setSelected(ToggleGroup tg, u32 idx, bool selected)
{
    toggleApplySelection(tg, idx, selected, false);
}

bool ToggleGroup_isSelected(ToggleGroup tg, u32 idx)
{
    if (!tg.pointer || idx >= ToggleGroup_optionCountField(tg))
        return false;

    return ToggleSlot_selected(ToggleGroup_slotConst(tg, idx));
}

i32 ToggleGroup_selectedIndex(ToggleGroup tg)
{
    if (!tg.pointer)
        return -1;

    u32 count = ToggleGroup_optionCountField(tg);
    for (u32 i = 0u; i < count; i++) {
        if (ToggleSlot_selected(ToggleGroup_slotConst(tg, i)))
            return (i32) i;
    }

    return -1;
}

fn ToggleGroup_onChange(ToggleGroup tg, ToggleGroupChangeFn callback, any userdata)
{
    ToggleGroup_setOnChangeFields(tg, callback, userdata);
}
