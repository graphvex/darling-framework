/** darling/button/checkbox.c -- tri-state Checkbox inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "button/checkbox_internal.h"
#include "nio/darling_memory.h"
#include "input/key.h"

#include <string.h>

#define CHECKBOX_BOX_SIZE      18.0f
#define CHECKBOX_GAP           10.0f
#define CHECKBOX_PAD_X         8.0f
#define CHECKBOX_PAD_Y         6.0f
#define CHECKBOX_MARK_SIZE     10.0f
#define CHECKBOX_DASH_HEIGHT   3.0f

_Static_assert(offsetof(CheckboxData, base) == 0, "Checkbox must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Tri-state Checkbox widget inheriting Panel at offset 0. Renders a rounded
 * square indicator box with an inner check square or indeterminate dash mark
 * beside a caption Label, supports focusable Space/Enter keyboard toggling,
 * and notifies listeners on state changes.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Checkbox (button/checkbox.c)
 * ============================================================================
 * Interactive tri-state checkbox control over Panel + indicator box + Label.
 *
 * --CONSTANTS----------------------------
 * private  CHECKBOX_BOX_SIZE       indicator square dimension (18.0)
 * private  CHECKBOX_GAP            spacing between box and label (10.0)
 * private  CHECKBOX_PAD_X          horizontal outer padding (8.0)
 * private  CHECKBOX_PAD_Y          vertical outer padding (6.0)
 * private  CHECKBOX_MARK_SIZE      inner check mark dimension (10.0)
 * private  CHECKBOX_DASH_HEIGHT    indeterminate dash thickness (3.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded host Panel at offset 0
 * private  Panel box              owns indicator box Panel, 1:1
 * private  Panel mark             owns inner mark Panel, 1:1
 * private  Label label            owns caption Label, 1:1
 * private  f32 rawWidth            requested width or SIZE_AUTO
 * private  f32 rawHeight           requested height or SIZE_AUTO
 * private  CheckState state        UNCHECKED, CHECKED, or INDETERMINATE
 * private  CheckboxChangeFn onChangeCb  change callback
 * private  any onChangeUd          change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Checkbox(...)           0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Checkbox_destroy        destroys detached Checkbox  public   Checkbox_toggle         advances state and fires onChange
 *
 * --GETTERS------------------------------
 * public   Checkbox_panel          returns base Panel pointer
 * public   Checkbox_box            returns indicator box Panel  public   Checkbox_label          returns caption Label  public   Checkbox_state          returns current CheckState
 * public   Checkbox_isChecked      returns true when CHECK_CHECKED
 * public   Checkbox_text           returns caption string
 *
 * --SETTERS------------------------------
 * public   Checkbox_setState       sets CheckState and syncs visuals
 * public   Checkbox_setChecked     maps bool to CHECK_CHECKED/UNCHECKED
 * public   Checkbox_setText        updates caption text and auto-size
 * public   Checkbox_onChange       registers state change callback
 * ============================================================================
 */

;;GETTER
static Panel Checkbox_baseMut(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    ContentPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Panel Checkbox_boxField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    return (*_d).box;
}

;;SETTER
static fn Checkbox_setBoxField(Checkbox cb, Panel box)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).box = box;
}

;;GETTER
static Panel Checkbox_markField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    return (*_d).mark;
}

;;SETTER
static fn Checkbox_setMarkField(Checkbox cb, Panel mark)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).mark = mark;
}

;;GETTER
static Label Checkbox_labelField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return Label_zero();

    return (*_d).label;
}

;;SETTER
static fn Checkbox_setLabelField(Checkbox cb, Label label)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).label = label;
}

;;GETTER
static f32 Checkbox_rawWidthField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawWidth;
}

;;GETTER
static f32 Checkbox_rawHeightField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawHeight;
}

;;SETTER
static fn Checkbox_setRawSizeFields(Checkbox cb, f32 width, f32 height)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).rawWidth = width;
    (*_d).rawHeight = height;
}

;;GETTER
static CheckState Checkbox_stateField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return CHECK_UNCHECKED;

    return (*_d).state;
}

;;SETTER
static fn Checkbox_setStateField(Checkbox cb, CheckState state)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).state = state;
}

;;GETTER
static CheckboxChangeFn Checkbox_onChangeFnField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onChangeCb;
}

;;GETTER
static any Checkbox_onChangeUdField(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onChangeUd;
}

;;SETTER
static fn Checkbox_setOnChangeFields(Checkbox cb, CheckboxChangeFn cbFn, any userdata)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onChangeCb = cbFn;
    (*_d).onChangeUd = userdata;
}

static fn checkboxSyncLayout(Checkbox cb, f32 width, f32 height)
{
    Panel box = Checkbox_boxField(cb);
    Label lbl = Checkbox_labelField(cb);
    f32 h = height > CHECKBOX_BOX_SIZE ? height : CHECKBOX_BOX_SIZE;
    f32 boxX = CHECKBOX_PAD_X * 0.5f;
    f32 boxY = (h - CHECKBOX_BOX_SIZE) * 0.5f;

    if (box.pointer)
        Panel_setLocation(box, boxX, boxY);

    if (lbl.pointer) {
        string text = Label_text(lbl);
        bool hasText = text && text[0] != '\0';
        Label_setVisible(lbl, hasText);
        if (hasText) {
            f32 lh = Label_height(lbl);
            f32 lx = boxX + CHECKBOX_BOX_SIZE + CHECKBOX_GAP;
            f32 ly = (h - lh) * 0.5f;
            Label_setOffset(lbl, lx, ly);
        }
    }

    (discard) width;
}

static fn checkboxSyncGeometry(Checkbox cb)
{
    Panel p = Checkbox_baseMut(cb);
    Label lbl = Checkbox_labelField(cb);
    if (!p.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    if (lbl.pointer) {
        string text = Label_text(lbl);
        if (text && text[0] != '\0') {
            lw = Label_width(lbl);
            lh = Label_height(lbl);
        }
    }

    f32 autoW = CHECKBOX_PAD_X + CHECKBOX_BOX_SIZE + (lw > 0.0f ? CHECKBOX_GAP + lw : 0.0f);
    f32 autoH = (lh > CHECKBOX_BOX_SIZE ? lh : CHECKBOX_BOX_SIZE) + CHECKBOX_PAD_Y;
    f32 rw = Checkbox_rawWidthField(cb);
    f32 rh = Checkbox_rawHeightField(cb);
    f32 pw = rw >= 0.0f ? rw : autoW;
    f32 ph = rh >= 0.0f ? rh : autoH;

    Panel_setSize(p, pw, ph);
    checkboxSyncLayout(cb, pw, ph);
}

static fn checkboxSyncVisual(Checkbox cb)
{
    Panel p = Checkbox_baseMut(cb);
    Panel box = Checkbox_boxField(cb);
    Panel mark = Checkbox_markField(cb);
    if (!p.pointer || !box.pointer || !mark.pointer)
        return;

    CheckState st = Checkbox_stateField(cb);
    bool hovered = Panel_isHovered(p);
    bool active = st != CHECK_UNCHECKED;

    u32 boxBg = active
        ? ColorRGBA_pack(37u, 99u, 235u, 255u)
        : ColorRGBA_pack(24u, 31u, 46u, 255u);
    u32 boxBorder = active
        ? ColorRGBA_pack(96u, 165u, 250u, 255u)
        : (hovered ? ColorRGBA_pack(120u, 178u, 255u, 255u) : ColorRGBA_pack(72u, 92u, 130u, 255u));

    Panel_setBackground(box, boxBg);
    Panel_setBorder(box, boxBorder, 1.5f);

    if (st == CHECK_CHECKED) {
        f32 inset = (CHECKBOX_BOX_SIZE - CHECKBOX_MARK_SIZE) * 0.5f;
        Panel_setVisible(mark, true);
        Panel_setSize(mark, CHECKBOX_MARK_SIZE, CHECKBOX_MARK_SIZE);
        Panel_setLocation(mark, inset, inset);
        Panel_setRadius(mark, 2.5f);
        Panel_setBackground(mark, ColorRGBA_pack(248u, 250u, 252u, 255u));
    } else if (st == CHECK_INDETERMINATE) {
        f32 mx = (CHECKBOX_BOX_SIZE - CHECKBOX_MARK_SIZE) * 0.5f;
        f32 my = (CHECKBOX_BOX_SIZE - CHECKBOX_DASH_HEIGHT) * 0.5f;
        Panel_setVisible(mark, true);
        Panel_setSize(mark, CHECKBOX_MARK_SIZE, CHECKBOX_DASH_HEIGHT);
        Panel_setLocation(mark, mx, my);
        Panel_setRadius(mark, 1.5f);
        Panel_setBackground(mark, ColorRGBA_pack(248u, 250u, 252u, 255u));
    } else {
        Panel_setVisible(mark, false);
    }
}

static fn checkboxApplyState(Checkbox cb, CheckState next, bool fireChange)
{
    if (!cb.pointer)
        return;

    CheckState sanitized = CHECK_UNCHECKED;
    if (next == CHECK_CHECKED)
        sanitized = CHECK_CHECKED;
    else if (next == CHECK_INDETERMINATE)
        sanitized = CHECK_INDETERMINATE;

    CheckState prev = Checkbox_stateField(cb);
    Checkbox_setStateField(cb, sanitized);
    checkboxSyncVisual(cb);

    if (fireChange && prev != sanitized) {
        CheckboxChangeFn fnCb = Checkbox_onChangeFnField(cb);
        if (fnCb)
            fnCb(cb, sanitized, Checkbox_onChangeUdField(cb));
    }
}

static fn checkboxOnHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    Checkbox cb = Checkbox_zero();
    cb.id = TYPE_BYTE_ARRAY;
    cb.pointer = (CheckboxData*) ud;
    checkboxSyncVisual(cb);
}

static fn checkboxOnRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    Checkbox cb = Checkbox_zero();
    cb.id = TYPE_BYTE_ARRAY;
    cb.pointer = (CheckboxData*) ud;
    if (!cb.pointer || !panel.pointer)
        return;

    checkboxSyncVisual(cb);
    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Panel_isEnabled(panel))
        Checkbox_toggle(cb);
}

static bool checkboxOnKey(Panel panel, i32 keyCode, [[maybe_unused]] u32 modifiers,
                          bool isRepeat, any ud)
{
    Checkbox cb = Checkbox_zero();
    cb.id = TYPE_BYTE_ARRAY;
    cb.pointer = (CheckboxData*) ud;
    if (!cb.pointer || !panel.pointer || isRepeat || !Panel_isEnabled(panel))
        return false;

    if (keyCode == KEY_SPACE || keyCode == KEY_ENTER) {
        Checkbox_toggle(cb);
        return true;
    }

    return false;
}

static fn checkboxOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Checkbox cb = Checkbox_zero();
    cb.id = TYPE_BYTE_ARRAY;
    cb.pointer = (CheckboxData*) ud;
    if (!cb.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    checkboxSyncLayout(cb, resolvedRect.width, resolvedRect.height);
}

static Checkbox Checkbox_init(string label, f32 width, f32 height)
{
    CheckboxData *d = (CheckboxData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CheckboxData));
    if (!d)
        return Checkbox_zero();

    memset(d, 0, sizeof(CheckboxData));
    Checkbox cb = Checkbox_zero();
    cb.id = TYPE_BYTE_ARRAY;
    cb.pointer = d;
    Panel p = Checkbox_baseMut(cb);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), 0.0f, 0.0f, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), cb.pointer);
        return Checkbox_zero();
    }

    Panel box = Panel(CHECKBOX_BOX_SIZE, CHECKBOX_BOX_SIZE);
    Panel mark = Panel(CHECKBOX_MARK_SIZE, CHECKBOX_MARK_SIZE);
    Label lbl = Label(label ? label : "", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!box.pointer || !mark.pointer || !lbl.pointer) {
        Label_destroy(&lbl);
        Panel_destroy(&mark);
        Panel_destroy(&box);
        Panel_destroy(&p);
        return Checkbox_zero();
    }

    Panel_setRadius(box, 5.0f);
    Panel_setPointerEvents(box, PANEL_POINTER_NONE);
    Panel_setPointerEvents(mark, PANEL_POINTER_NONE);
    Panel_setVisible(mark, false);

    if (!Panel_add(box, mark) || !Panel_add(p, box) || !Panel_addLabel(p, lbl)) {
        if (Panel_labelCount(p) == 0u)
            Label_destroy(&lbl);
        if (!Panel_parent(mark).pointer)
            Panel_destroy(&mark);
        if (!Panel_parent(box).pointer)
            Panel_destroy(&box);
        Panel_destroy(&p);
        return Checkbox_zero();
    }

    Panel_setBackground(p, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFocusable(p, true);

    Checkbox_setBoxField(cb, box);
    Checkbox_setMarkField(cb, mark);
    Checkbox_setLabelField(cb, lbl);
    Checkbox_setRawSizeFields(cb, width, height);
    Checkbox_setStateField(cb, CHECK_UNCHECKED);

    Panel_onHover(p, checkboxOnHover, cb.pointer);
    Panel_onRelease(p, checkboxOnRelease, cb.pointer);
    Panel_setOnKey(p, checkboxOnKey, cb.pointer);
    Panel_setOnLayout(p, checkboxOnLayout, cb.pointer);

    checkboxSyncGeometry(cb);
    checkboxSyncVisual(cb);
    return cb;
}

;;CONSTRUCTOR
Checkbox Checkbox_0()
{
    return Checkbox_init("", SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Checkbox Checkbox_1(string label)
{
    return Checkbox_init(label, SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Checkbox Checkbox_3(string label, f32 width, f32 height)
{
    return Checkbox_init(label, width, height);
}

;;DECONSTRUCT
fn Checkbox_destroy(Checkbox *cb)
{
    if (!cb)
        return;

    Panel p = Checkbox_panel(*cb);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Checkbox_panel(Checkbox cb)
{
    CheckboxData *_d = cb.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    ContentPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

Panel Checkbox_box(Checkbox cb)
{
    return Checkbox_boxField(cb);
}

Label Checkbox_label(Checkbox cb)
{
    return Checkbox_labelField(cb);
}

fn Checkbox_setState(Checkbox cb, CheckState state)
{
    checkboxApplyState(cb, state, false);
}

CheckState Checkbox_state(Checkbox cb)
{
    return Checkbox_stateField(cb);
}

fn Checkbox_setChecked(Checkbox cb, bool checked)
{
    checkboxApplyState(cb, checked ? CHECK_CHECKED : CHECK_UNCHECKED, false);
}

bool Checkbox_isChecked(Checkbox cb)
{
    return Checkbox_stateField(cb) == CHECK_CHECKED;
}

fn Checkbox_toggle(Checkbox cb)
{
    if (!cb.pointer)
        return;

    CheckState next = (Checkbox_stateField(cb) == CHECK_CHECKED) ? CHECK_UNCHECKED : CHECK_CHECKED;
    checkboxApplyState(cb, next, true);
}

fn (Checkbox_setText)(Checkbox cb, string label)
{
    if (!cb.pointer)
        return;

    Label_setText(Checkbox_labelField(cb), label ? label : "");
    checkboxSyncGeometry(cb);
}

fn Checkbox_setTextArgs(Checkbox cb, const PrintArg *args, bytes count)
{
    if (!cb.pointer)
        return;

    Label_setTextArgs(Checkbox_labelField(cb), args, count);
    checkboxSyncGeometry(cb);
}

string Checkbox_text(Checkbox cb)
{
    Label lbl = Checkbox_labelField(cb);
    if (!lbl.pointer)
        return "";

    return Label_text(lbl);
}

fn Checkbox_onChange(Checkbox cb, CheckboxChangeFn callback, any userdata)
{
    Checkbox_setOnChangeFields(cb, callback, userdata);
}
