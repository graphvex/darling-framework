/** darling/button/button.c -- Swing-style clickable Button inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

#define BUTTON_AUTO_PAD_X 24.0f
#define BUTTON_AUTO_PAD_Y 14.0f

_Static_assert(offsetof(ButtonData, base) == 0, "Button must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Swing-style clickable Button widget inheriting Panel at offset 0 with a
 * centered Label, SIZE_AUTO padding, and hover, press, and active states.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Button (button/button.c)
 * ============================================================================
 * Clickable rounded button inheriting Panel and centering its caption Label  automatically whenever resized.
 *
 * --CONSTRUCTORS-------------------------
 * public   Button(...)             0/1/3/4-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Button_destroy          destroys detached Button 
 * --GETTERS------------------------------
 * public   Button_panel            returns base Panel pointer
 * public   Button_label            returns owned caption Label  public   Button_isActive         returns active state
 *
 * --SETTERS------------------------------
 * public   Button_setText          updates caption text
 * public   Button_setFontSize      updates caption font size
 * public   Button_setFont          updates caption font family/size/bold
 * public   Button_setSize          sets explicit or SIZE_AUTO dimensions
 * public   Button_setColors        sets normal/hover/press fill colors
 * public   Button_setBorderColors  sets normal/hover border colors and width
 * public   Button_setTextColor     sets caption color
 * public   Button_setActive        toggles active state
 * public   Button_onClick          binds click callback
 * ============================================================================
 */

;;LAYERS
/**
 * <border>
 * <caption label>
 * <panel>
 */

;;GETTER
static Panel Button_baseMut(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    LeafPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Panel Button_baseConst(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    LeafPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Label Button_labelField(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return Label_zero();

    return (*_d).label;
}

;;SETTER
static fn Button_setLabelField(Button b, Label l)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).label = l;
}

;;GETTER
static f32 Button_rawWField(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawWidth;
}

;;GETTER
static f32 Button_rawHField(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawHeight;
}

;;SETTER
static fn Button_setRawSizeFields(Button b, f32 w, f32 h)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).rawWidth = w;
    (*_d).rawHeight = h;
}

;;GETTER
static u32 Button_normalBg(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).normalBgRGBA;
}

;;GETTER
static u32 Button_hoverBg(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).hoverBgRGBA;
}

;;GETTER
static u32 Button_pressBg(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).pressBgRGBA;
}

;;GETTER
static u32 Button_activeBg(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).activeBgRGBA;
}

;;SETTER
static fn Button_setBgColors(Button b, u32 norm, u32 hov, u32 press, u32 act)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).normalBgRGBA = norm;
    (*_d).hoverBgRGBA = hov;
    (*_d).pressBgRGBA = press;
    (*_d).activeBgRGBA = act;
}

;;GETTER
static u32 Button_normalBorder(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).normalBorderRGBA;
}

;;GETTER
static u32 Button_hoverBorder(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).hoverBorderRGBA;
}

;;GETTER
static f32 Button_borderWidthField(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).borderWidth;
}

;;SETTER
static fn Button_setBorderFields(Button b, u32 norm, u32 hov, f32 w)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).normalBorderRGBA = norm;
    (*_d).hoverBorderRGBA = hov;
    (*_d).borderWidth = w;
}

;;GETTER
static bool Button_activeField(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).active;
}

;;SETTER
static fn Button_setActiveField(Button b, bool v)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).active = v;
}

;;GETTER
static ButtonClickFn Button_onClickFn(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onClickCb;
}

;;GETTER
static any Button_onClickData(Button b)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onClickUd;
}

;;SETTER
static fn Button_setOnClickFields(Button b, ButtonClickFn cb, any ud)
{
    ButtonData *_d = b.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onClickCb = cb;
    (*_d).onClickUd = ud;
}

static fn buttonCenterLabel(Button b, f32 pw, f32 ph)
{
    Label l = Button_labelField(b);
    if (!l.pointer)
        return;

    f32 lw = Label_width(l);
    f32 lh = Label_height(l);
    f32 ox = pw > lw ? (pw - lw) * 0.5f : 6.0f;
    f32 oy = ph > lh ? (ph - lh) * 0.5f : 2.0f;
    Label_setOffset(l, ox, oy);
}

static fn buttonSyncGeometry(Button b)
{
    Panel p = Button_baseMut(b);
    Label l = Button_labelField(b);
    if (!p.pointer || !l.pointer)
        return;

    f32 lw = Label_width(l);
    f32 lh = Label_height(l);
    f32 rw = Button_rawWField(b);
    f32 rh = Button_rawHField(b);
    f32 pw = rw >= 0.0f ? rw : (lw + BUTTON_AUTO_PAD_X);
    f32 ph = rh >= 0.0f ? rh : (lh + BUTTON_AUTO_PAD_Y);
    Panel_setSize(p, pw, ph);
    buttonCenterLabel(b, pw, ph);
}

/**
 * Re-centers the button's caption Label whenever a parent container resizes it.
 * @param button       target Button  @param resolvedRect resolved rectangle of the Button
 */
fn Button_onResolveLayout(Button button, Rect resolvedRect)
{
    if (!button.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    f32 childUis = Panel_effectiveUiScale(Button_baseConst(button));
    if (childUis < 0.05f)
        childUis = 1.0f;

    buttonCenterLabel(button, resolvedRect.width / childUis, resolvedRect.height / childUis);
}

static fn buttonSyncVisual(Button b)
{
    Panel p = Button_baseMut(b);
    if (!b.pointer || !p.pointer)
        return;

    u32 bg = Button_activeField(b) ? Button_activeBg(b) : Button_normalBg(b);
    if (Panel_isPressed(p)) {
        bg = Button_pressBg(b);
    } else if (Panel_isHovered(p)) {
        bg = Button_hoverBg(b);
    }
    Panel_setBackground(p, bg);
    u32 border = Button_activeField(b) ? Button_hoverBorder(b) : Button_normalBorder(b);
    Panel_setBorder(p, border, Button_borderWidthField(b));
    Panel_setHoverStyle(p, Button_hoverBorder(b), Button_borderWidthField(b), 0.0f);
}

static fn buttonOnPanelHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    Button b = Button_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = (ButtonData*) ud;
    buttonSyncVisual(b);
}

static fn buttonOnPanelPress([[maybe_unused]] Panel panel,
                             [[maybe_unused]] f32 lx, [[maybe_unused]] f32 ly, any ud)
{
    Button b = Button_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = (ButtonData*) ud;
    buttonSyncVisual(b);
}

static fn buttonOnPanelRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    Button b = Button_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = (ButtonData*) ud;
    if (!b.pointer)
        return;

    buttonSyncVisual(b);
    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Button_onClickFn(b))
        Button_onClickFn(b)(b, Button_onClickData(b));
}

static Button Button_init(TextAtlas atlas, string text, f32 width, f32 height)
{
    ButtonData *d = (ButtonData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ButtonData));
    if (!d)
        return Button_zero();

    memset(d, 0, sizeof(ButtonData));
    Button b = Button_zero();
    b.id = TYPE_BYTE_ARRAY;
    b.pointer = d;
    Panel p = Button_baseMut(b);
    if (!LeafPanel_initBase(LeafPanel_fromPanel(Panel_as(p)), 0.0f, 0.0f, PanelHandler_fromButton(b))) {
        MemoryArena_free(Darling_arena(), b.pointer);
        return Button_zero();
    }

    Label l = atlas.pointer
        ? Label(atlas, text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u))
        : Label(text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!l.pointer || !Panel_addLabel(p, l)) {
        Label_destroy(&l);
        Panel_destroy(&p);
        return Button_zero();
    }

    Button_setLabelField(b, l);
    Button_setRawSizeFields(b, width, height);
    Button_setBgColors(b,
                       ColorRGBA_pack(28u, 36u, 54u, 255u),
                       ColorRGBA_pack(41u, 53u, 79u, 255u),
                       ColorRGBA_pack(20u, 27u, 42u, 255u),
                       ColorRGBA_pack(48u, 78u, 128u, 255u));
    Button_setBorderFields(b,
                           ColorRGBA_pack(72u, 92u, 130u, 255u),
                           ColorRGBA_pack(120u, 178u, 255u, 255u),
                           1.5f);
    Panel_setRadius(p, 5.0f);
    Panel_setPressLift(p, 1.0f);
    Panel_onHover(p, buttonOnPanelHover, b.pointer);
    Panel_onPress(p, buttonOnPanelPress, b.pointer);
    Panel_onRelease(p, buttonOnPanelRelease, b.pointer);

    buttonSyncGeometry(b);
    buttonSyncVisual(b);
    return b;
}

;;CONSTRUCTOR
Button Button_0()
{
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return Button_init(z, "", SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Button Button_1(string text)
{
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return Button_init(z, text, SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Button Button_3(string text, f32 width, f32 height)
{
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return Button_init(z, text, width, height);
}

;;CONSTRUCTOR
Button Button_4(TextAtlas atlas, string text, f32 width, f32 height)
{
    return Button_init(atlas, text, width, height);
}

;;DECONSTRUCT
fn Button_destroy(Button *button)
{
    if (!button)
        return;

    Panel p = Button_baseMut(*button);
    if (!Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

Panel Button_panel(Button button)
{
    return (Panel ) Button_baseConst(button);
}

Label Button_label(Button button)
{
    return Button_labelField(button);
}

fn (Button_setText)(Button button, string text)
{
    if (!button.pointer)
        return;

    (Label_setText)(Button_labelField(button), text);
    buttonSyncGeometry(button);
}

fn Button_setTextArgs(Button button, const PrintArg *args, bytes count)
{
    if (!button.pointer)
        return;

    Label_setTextArgs(Button_labelField(button), args, count);
    buttonSyncGeometry(button);
}

fn Button_setFontSize(Button button, f32 size)
{
    if (!button.pointer)
        return;

    Label_setFontSize(Button_labelField(button), size);
    buttonSyncGeometry(button);
}

fn Button_setFont(Button button, string family, f32 size, bool bold)
{
    if (!button.pointer)
        return;

    Label_setFont(Button_labelField(button), family, size, bold);
    buttonSyncGeometry(button);
}

fn Button_setSize(Button button, f32 width, f32 height)
{
    if (!button.pointer)
        return;

    Button_setRawSizeFields(button, width, height);
    buttonSyncGeometry(button);
}

fn Button_setColors(Button button, u32 normalRGBA, u32 hoverRGBA, u32 pressRGBA)
{
    if (!button.pointer)
        return;

    Button_setBgColors(button, normalRGBA, hoverRGBA, pressRGBA, Button_activeBg(button));
    buttonSyncVisual(button);
}

fn Button_setBorderColors(Button button, u32 normalRGBA, u32 hoverRGBA, f32 width)
{
    if (!button.pointer)
        return;

    Button_setBorderFields(button, normalRGBA, hoverRGBA, width);
    buttonSyncVisual(button);
}

fn Button_setTextColor(Button button, u32 rgba)
{
    if (!button.pointer)
        return;

    Label_setColor(Button_labelField(button), rgba);
}

fn Button_setActive(Button button, bool active)
{
    if (!button.pointer)
        return;

    Button_setActiveField(button, active);
    buttonSyncVisual(button);
}

bool Button_isActive(Button button)
{
    return Button_activeField(button);
}

fn Button_onClick(Button button, ButtonClickFn cb, any userdata)
{
    Button_setOnClickFields(button, cb, userdata);
}

fn Button_syncReactiveLayout(Button button)
{
    if (!button.pointer)
        return;

    buttonSyncGeometry(button);
}
