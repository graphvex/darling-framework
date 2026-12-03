/** darling/radio/radio_group.c -- exclusive RadioGroup inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "radio/radio_group_internal.h"
#include "nio/darling_memory.h"
#include "input/key.h"

#include <string.h>

#define RADIO_DEFAULT_WIDTH   220.0f
#define RADIO_DEFAULT_HEIGHT  140.0f
#define RADIO_RING_SIZE       18.0f
#define RADIO_DOT_SIZE        8.0f
#define RADIO_ROW_HEIGHT      26.0f
#define RADIO_LABEL_GAP       10.0f
#define RADIO_DEFAULT_GAP     6.0f
#define RADIO_PAD_X           8.0f
#define RADIO_PAD_Y           6.0f

_Static_assert(offsetof(RadioGroupData, base) == 0, "RadioGroup must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Exclusive option-list RadioGroup widget inheriting Panel at offset 0.
 * Supports up to RADIO_GROUP_MAX_ITEMS (32) items with circular ring/dot
 * indicators, per-item enable state, vertical or horizontal orientation,
 * click selection, and Up/Down/Left/Right keyboard traversal.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: RadioGroup (radio/radio_group.c)
 * ============================================================================
 * Mutually exclusive radio selection group over Panel + ring/dot/Label items.
 *
 * --CONSTANTS----------------------------
 * private  RADIO_DEFAULT_WIDTH     default group width (220.0)
 * private  RADIO_DEFAULT_HEIGHT    default group height (140.0)
 * private  RADIO_RING_SIZE         outer circular ring diameter (18.0)
 * private  RADIO_DOT_SIZE          inner selection dot diameter (8.0)
 * private  RADIO_ROW_HEIGHT        item row height (26.0)
 * private  RADIO_LABEL_GAP         ring-to-label spacing (10.0)
 * private  RADIO_DEFAULT_GAP       default spacing between items (6.0)
 * private  RADIO_PAD_X             horizontal outer padding (8.0)
 * private  RADIO_PAD_Y             vertical outer padding (6.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded container Panel at offset 0
 * private  RadioItemSlot items[]   registered radio item slots
 * private  u32 itemCount           active item count (0..32)
 * private  i32 selectedIndex       active selection index (-1 = none)
 * private  bool horizontal         horizontal vs vertical layout toggle
 * private  f32 gap                 spacing between consecutive items
 * private  RadioGroupChangeFn onChangeCb  selection change callback
 * private  any onChangeUd          selection callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   RadioGroup(...)         0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   RadioGroup_destroy      destroys detached RadioGroup public   RadioGroup_addItem      appends a radio option up to 32 items
 *
 * --GETTERS------------------------------
 * public   RadioGroup_panel        returns base Panel pointer
 * public   RadioGroup_itemCount    returns active item count
 * public   RadioGroup_itemLabel    returns caption string for item index
 * public   RadioGroup_isItemEnabled returns per-item enabled state
 * public   RadioGroup_isHorizontal returns orientation mode
 * public   RadioGroup_selectedIndex returns active selected index (-1 if none)
 *
 * --SETTERS------------------------------
 * public   RadioGroup_setItemEnabled  sets per-item enabled state
 * public   RadioGroup_setHorizontal sets vertical vs horizontal layout
 * public   RadioGroup_setGap       sets inter-item gap
 * public   RadioGroup_setSelectedIndex updates active selection
 * public   RadioGroup_onChange     registers selection change callback
 * ============================================================================
 */

;;GETTER
static Panel RadioGroup_baseMut(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = rg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static u32 RadioGroup_itemCountField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).itemCount;
}

;;SETTER
static fn RadioGroup_setItemCountField(RadioGroup rg, u32 count)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return;

    (*d).itemCount = count;
}

;;GETTER
static RadioItemSlot *RadioGroup_slotMut(RadioGroup rg, u32 idx)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED || idx >= RADIO_GROUP_MAX_ITEMS)
        return nullptr;

    return &(*d).items[idx];
}

;;GETTER
static const RadioItemSlot *RadioGroup_slotConst(RadioGroup rg, u32 idx)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED || idx >= RADIO_GROUP_MAX_ITEMS)
        return nullptr;

    return &(*d).items[idx];
}

;;GETTER
static RadioGroup RadioSlot_owner(const RadioItemSlot *slot)
{
    if (!slot)
        return RadioGroup_zero();

    return (*slot).owner;
}

;;GETTER
static Panel RadioSlot_row(const RadioItemSlot *slot)
{
    if (!slot)
        return Panel_zero();

    return (*slot).row;
}

;;GETTER
static Panel RadioSlot_ring(const RadioItemSlot *slot)
{
    if (!slot)
        return Panel_zero();

    return (*slot).ring;
}

;;GETTER
static Panel RadioSlot_dot(const RadioItemSlot *slot)
{
    if (!slot)
        return Panel_zero();

    return (*slot).dot;
}

;;GETTER
static Label RadioSlot_label(const RadioItemSlot *slot)
{
    if (!slot)
        return Label_zero();

    return (*slot).label;
}

;;GETTER
static u32 RadioSlot_index(const RadioItemSlot *slot)
{
    if (!slot)
        return 0u;

    return (*slot).index;
}

;;GETTER
static bool RadioSlot_enabled(const RadioItemSlot *slot)
{
    if (!slot)
        return false;

    return (*slot).enabled;
}

;;GETTER
static string RadioSlot_text(const RadioItemSlot *slot)
{
    if (!slot)
        return "";

    return (*slot).text;
}

;;SETTER
static fn RadioSlot_setEnabled(RadioItemSlot *slot, bool enabled)
{
    if (!slot)
        return;

    (*slot).enabled = enabled;
}

;;SETTER
static fn RadioSlot_initFields(RadioItemSlot *slot, RadioGroup owner,
                               Panel row, Panel ring, Panel dot,
                               Label label, u32 index, string text)
{
    if (!slot)
        return;

    (*slot).owner = owner;
    (*slot).row = row;
    (*slot).ring = ring;
    (*slot).dot = dot;
    (*slot).label = label;
    (*slot).index = index;
    (*slot).enabled = true;

    bytes i = 0u;
    if (text) {
        while (i + 1u < RADIO_ITEM_LABEL_CAP && text[i] != '\0') {
            (*slot).text[i] = text[i];
            i++;
        }
    }
    while (i < RADIO_ITEM_LABEL_CAP) {
        (*slot).text[i] = '\0';
        i++;
    }
}

;;GETTER
static i32 RadioGroup_selectedField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return -1;

    return (*d).selectedIndex;
}

;;SETTER
static fn RadioGroup_setSelectedField(RadioGroup rg, i32 idx)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return;

    (*d).selectedIndex = idx;
}

;;GETTER
static bool RadioGroup_horizontalField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).horizontal;
}

;;SETTER
static fn RadioGroup_setHorizontalField(RadioGroup rg, bool horiz)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return;

    (*d).horizontal = horiz;
}

;;GETTER
static f32 RadioGroup_gapField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return RADIO_DEFAULT_GAP;

    return (*d).gap;
}

;;SETTER
static fn RadioGroup_setGapField(RadioGroup rg, f32 gap)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return;

    (*d).gap = gap;
}

;;GETTER
static RadioGroupChangeFn RadioGroup_onChangeFnField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any RadioGroup_onChangeUdField(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn RadioGroup_setOnChangeFields(RadioGroup rg, RadioGroupChangeFn cb, any userdata)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = userdata;
}

static fn radioSyncVisuals(RadioGroup rg)
{
    if (!rg.pointer)
        return;

    u32 count = RadioGroup_itemCountField(rg);
    i32 sel = RadioGroup_selectedField(rg);
    for (u32 i = 0u; i < count; i++) {
        const RadioItemSlot *slot = RadioGroup_slotConst(rg, i);
        Panel row = RadioSlot_row(slot);
        Panel ring = RadioSlot_ring(slot);
        Panel dot = RadioSlot_dot(slot);
        Label lbl = RadioSlot_label(slot);
        if (!ring.pointer || !dot.pointer || !lbl.pointer)
            continue;

        bool isSel = ((i32) i == sel);
        bool en = RadioSlot_enabled(slot);
        bool hovered = row.pointer ? Panel_isHovered(row) : false;

        u32 ringBg = isSel
            ? ColorRGBA_pack(30u, 64u, 130u, 255u)
            : ColorRGBA_pack(24u, 31u, 46u, 255u);
        u32 ringBorder = isSel
            ? ColorRGBA_pack(96u, 165u, 250u, 255u)
            : (hovered && en ? ColorRGBA_pack(120u, 178u, 255u, 255u)
                             : ColorRGBA_pack(72u, 92u, 130u, 255u));
        u32 textColor = en
            ? ColorRGBA_pack(226u, 236u, 255u, 255u)
            : ColorRGBA_pack(110u, 124u, 150u, 255u);

        Panel_setBackground(ring, ringBg);
        Panel_setBorder(ring, ringBorder, 1.5f);
        Panel_setVisible(dot, isSel);
        Panel_setBackground(dot, en
            ? ColorRGBA_pack(248u, 250u, 252u, 255u)
            : ColorRGBA_pack(148u, 163u, 184u, 255u));
        Label_setColor(lbl, textColor);
    }
}

static fn radioSyncLayout(RadioGroup rg, f32 width)
{
    if (!rg.pointer)
        return;

    u32 count = RadioGroup_itemCountField(rg);
    bool horiz = RadioGroup_horizontalField(rg);
    f32 gap = RadioGroup_gapField(rg);
    f32 curX = RADIO_PAD_X;
    f32 curY = RADIO_PAD_Y;

    for (u32 i = 0u; i < count; i++) {
        const RadioItemSlot *slot = RadioGroup_slotConst(rg, i);
        Panel row = RadioSlot_row(slot);
        Panel ring = RadioSlot_ring(slot);
        Label lbl = RadioSlot_label(slot);
        if (!row.pointer || !ring.pointer || !lbl.pointer)
            continue;

        f32 lw = Label_width(lbl);
        f32 lh = Label_height(lbl);
        f32 rowH = lh > RADIO_ROW_HEIGHT ? lh : RADIO_ROW_HEIGHT;
        f32 contentW = RADIO_RING_SIZE + RADIO_LABEL_GAP + lw + 6.0f;
        f32 rowW = horiz ? contentW : (width > RADIO_PAD_X * 2.0f ? width - RADIO_PAD_X * 2.0f : contentW);
        if (rowW < contentW)
            rowW = contentW;

        Panel_setSize(row, rowW, rowH);
        Panel_setLocation(row, curX, curY);
        Panel_setLocation(ring, 0.0f, (rowH - RADIO_RING_SIZE) * 0.5f);
        Label_setOffset(lbl, RADIO_RING_SIZE + RADIO_LABEL_GAP, (rowH - lh) * 0.5f);

        if (horiz)
            curX += rowW + gap;
        else
            curY += rowH + gap;
    }
}

static fn radioApplySelection(RadioGroup rg, i32 index, bool fireChange)
{
    if (!rg.pointer)
        return;

    u32 count = RadioGroup_itemCountField(rg);
    if (index < -1 || (index >= 0 && (u32) index >= count))
        return;

    if (index >= 0) {
        const RadioItemSlot *slot = RadioGroup_slotConst(rg, (u32) index);
        if (!slot || !RadioSlot_enabled(slot))
            return;
    }

    i32 prev = RadioGroup_selectedField(rg);
    RadioGroup_setSelectedField(rg, index);
    radioSyncVisuals(rg);

    if (fireChange && prev != index) {
        RadioGroupChangeFn cb = RadioGroup_onChangeFnField(rg);
        if (cb)
            cb(rg, index, RadioGroup_onChangeUdField(rg));
    }
}

static fn radioOnRowHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    RadioItemSlot *slot = (RadioItemSlot*) ud;
    RadioGroup rg = RadioSlot_owner(slot);
    if (rg.pointer)
        radioSyncVisuals(rg);
}

static fn radioOnRowRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    RadioItemSlot *slot = (RadioItemSlot*) ud;
    RadioGroup rg = RadioSlot_owner(slot);
    if (!rg.pointer || !panel.pointer)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && RadioSlot_enabled(slot) && Panel_isEnabled(RadioGroup_panel(rg)))
        radioApplySelection(rg, (i32) RadioSlot_index(slot), true);
}

static i32 radioStepEnabled(RadioGroup rg, i32 start, i32 dir)
{
    u32 count = RadioGroup_itemCountField(rg);
    if (count == 0u)
        return -1;

    for (u32 step = 1u; step <= count; step++) {
        i32 cand = (start + dir * (i32) step) % (i32) count;
        if (cand < 0)
            cand += (i32) count;

        const RadioItemSlot *slot = RadioGroup_slotConst(rg, (u32) cand);
        if (slot && RadioSlot_enabled(slot))
            return cand;
    }

    return -1;
}

static bool radioOnKey(Panel panel, i32 keyCode, [[maybe_unused]] u32 modifiers,
                       [[maybe_unused]] bool isRepeat, any ud)
{
    RadioGroup rg = RadioGroup_zero();
    rg.id = TYPE_BYTE_ARRAY;
    rg.pointer = (RadioGroupData*) ud;
    if (!rg.pointer || !panel.pointer || !Panel_isEnabled(panel))
        return false;

    u32 count = RadioGroup_itemCountField(rg);
    if (count == 0u)
        return false;

    i32 cur = RadioGroup_selectedField(rg);
    if (keyCode == KEY_DOWN || keyCode == KEY_RIGHT) {
        i32 start = cur >= 0 ? cur : -1;
        i32 next = radioStepEnabled(rg, start, 1);
        if (next >= 0) {
            radioApplySelection(rg, next, true);
            return true;
        }
    } else if (keyCode == KEY_UP || keyCode == KEY_LEFT) {
        i32 start = cur >= 0 ? cur : 0;
        i32 prev = radioStepEnabled(rg, start, -1);
        if (prev >= 0) {
            radioApplySelection(rg, prev, true);
            return true;
        }
    } else if (keyCode == KEY_SPACE || keyCode == KEY_ENTER) {
        if (cur < 0) {
            i32 first = radioStepEnabled(rg, -1, 1);
            if (first >= 0) {
                radioApplySelection(rg, first, true);
                return true;
            }
        }
    }

    return false;
}

static fn radioOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    RadioGroup rg = RadioGroup_zero();
    rg.id = TYPE_BYTE_ARRAY;
    rg.pointer = (RadioGroupData*) ud;
    if (!rg.pointer || resolvedRect.width <= 0.0f)
        return;

    radioSyncLayout(rg, resolvedRect.width);
}

static RadioGroup RadioGroup_init(f32 width, f32 height)
{
    RadioGroupData *d = (RadioGroupData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(RadioGroupData));
    if (!d)
        return RadioGroup_zero();

    memset(d, 0, sizeof(RadioGroupData));
    RadioGroup rg = RadioGroup_zero();
    rg.id = TYPE_BYTE_ARRAY;
    rg.pointer = d;
    f32 w = width > 0.0f ? width : RADIO_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : RADIO_DEFAULT_HEIGHT;
    Panel p = RadioGroup_baseMut(rg);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), rg.pointer);
        return RadioGroup_zero();
    }

    Panel_setBackground(p, ColorRGBA_pack(19u, 25u, 38u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.0f);
    Panel_setRadius(p, 8.0f);
    Panel_setFocusable(p, true);
    Panel_setOnKey(p, radioOnKey, rg.pointer);
    Panel_setOnLayout(p, radioOnLayout, rg.pointer);

    RadioGroup_setSelectedField(rg, -1);
    RadioGroup_setHorizontalField(rg, false);
    RadioGroup_setGapField(rg, RADIO_DEFAULT_GAP);
    return rg;
}

;;CONSTRUCTOR
RadioGroup RadioGroup_0()
{
    return RadioGroup_init(RADIO_DEFAULT_WIDTH, RADIO_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
RadioGroup RadioGroup_2(f32 width, f32 height)
{
    return RadioGroup_init(width, height);
}

;;DECONSTRUCT
fn RadioGroup_destroy(RadioGroup *rg)
{
    if (!rg)
        return;

    Panel p = RadioGroup_panel(*rg);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel RadioGroup_panel(RadioGroup rg)
{
    RadioGroupData *d = rg.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = rg.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

i32 RadioGroup_addItem(RadioGroup rg, string label)
{
    if (!rg.pointer || !label)
        return -1;

    u32 count = RadioGroup_itemCountField(rg);
    if (count >= RADIO_GROUP_MAX_ITEMS)
        return -1;

    Panel row = Panel(120.0f, RADIO_ROW_HEIGHT);
    Panel ring = Panel(RADIO_RING_SIZE, RADIO_RING_SIZE);
    Panel dot = Panel(RADIO_DOT_SIZE, RADIO_DOT_SIZE);
    Label lbl = Label(label, ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!row.pointer || !ring.pointer || !dot.pointer || !lbl.pointer) {
        Label_destroy(&lbl);
        Panel_destroy(&dot);
        Panel_destroy(&ring);
        Panel_destroy(&row);
        return -1;
    }

    Panel_setBackground(row, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setRadius(ring, RADIO_RING_SIZE * 0.5f);
    Panel_setPointerEvents(ring, PANEL_POINTER_NONE);

    f32 dotInset = (RADIO_RING_SIZE - RADIO_DOT_SIZE) * 0.5f;
    Panel_setRadius(dot, RADIO_DOT_SIZE * 0.5f);
    Panel_setLocation(dot, dotInset, dotInset);
    Panel_setPointerEvents(dot, PANEL_POINTER_NONE);
    Panel_setVisible(dot, false);

    Panel p = RadioGroup_panel(rg);
    if (!Panel_add(ring, dot) || !Panel_add(row, ring) || !Panel_addLabel(row, lbl) || !Panel_add(p, row)) {
        if (!Panel_parent(dot).pointer)
            Panel_destroy(&dot);
        if (!Panel_parent(ring).pointer)
            Panel_destroy(&ring);
        if (!Panel_parent(row).pointer) {
            if (Panel_labelCount(row) == 0u)
                Label_destroy(&lbl);
            Panel_destroy(&row);
        }
        return -1;
    }

    RadioItemSlot *slot = RadioGroup_slotMut(rg, count);
    RadioSlot_initFields(slot, rg, row, ring, dot, lbl, count, label);

    Panel_onHover(row, radioOnRowHover, slot);
    Panel_onRelease(row, radioOnRowRelease, slot);
    RadioGroup_setItemCountField(rg, count + 1u);

    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    radioSyncLayout(rg, w);
    radioSyncVisuals(rg);
    return (i32) count;
}

u32 RadioGroup_itemCount(RadioGroup rg)
{
    return RadioGroup_itemCountField(rg);
}

string RadioGroup_itemLabel(RadioGroup rg, u32 index)
{
    if (!rg.pointer || index >= RadioGroup_itemCountField(rg))
        return "";

    return RadioSlot_text(RadioGroup_slotConst(rg, index));
}

fn RadioGroup_setItemEnabled(RadioGroup rg, u32 index, bool enabled)
{
    if (!rg.pointer || index >= RadioGroup_itemCountField(rg))
        return;

    RadioItemSlot *slot = RadioGroup_slotMut(rg, index);
    RadioSlot_setEnabled(slot, enabled);
    Panel row = RadioSlot_row(slot);
    if (row.pointer)
        Panel_setEnabled(row, enabled);

    radioSyncVisuals(rg);
}

bool RadioGroup_isItemEnabled(RadioGroup rg, u32 index)
{
    if (!rg.pointer || index >= RadioGroup_itemCountField(rg))
        return false;

    return RadioSlot_enabled(RadioGroup_slotConst(rg, index));
}

fn RadioGroup_setHorizontal(RadioGroup rg, bool horizontal)
{
    if (!rg.pointer)
        return;

    RadioGroup_setHorizontalField(rg, horizontal);
    Panel p = RadioGroup_panel(rg);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    radioSyncLayout(rg, w);
}

bool RadioGroup_isHorizontal(RadioGroup rg)
{
    return RadioGroup_horizontalField(rg);
}

fn RadioGroup_setGap(RadioGroup rg, f32 gap)
{
    if (!rg.pointer)
        return;

    f32 g = gap >= 0.0f ? gap : 0.0f;
    RadioGroup_setGapField(rg, g);
    Panel p = RadioGroup_panel(rg);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    radioSyncLayout(rg, w);
}

fn RadioGroup_setSelectedIndex(RadioGroup rg, i32 index)
{
    radioApplySelection(rg, index, false);
}

i32 RadioGroup_selectedIndex(RadioGroup rg)
{
    return RadioGroup_selectedField(rg);
}

fn RadioGroup_onChange(RadioGroup rg, RadioGroupChangeFn callback, any userdata)
{
    RadioGroup_setOnChangeFields(rg, callback, userdata);
}
