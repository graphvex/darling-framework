/** darling/button/button.c -- Swing-style clickable Button inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

#define BUTTON_AUTO_PAD_X 24.0f
#define BUTTON_AUTO_PAD_Y 14.0f

_Static_assert(offsetof(Button, base) == 0, "Button must inherit Panel at offset 0");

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
 * Clickable rounded button inheriting Panel and centering its caption Label
 * automatically whenever resized.
 *
 * --CONSTRUCTORS-------------------------
 * public   Button(...)             0/1/3/4-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Button_destroy          destroys detached Button
 *
 * --GETTERS------------------------------
 * public   Button_panel            returns base Panel pointer
 * public   Button_label            returns owned caption Label
 * public   Button_isActive         returns active state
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
static Panel *Button_baseMut(Button *b)
{
    if (!b)
        return nullptr;

    return (Panel*) &(*b).base;
}

;;GETTER
static const Panel *Button_baseConst(const Button *b)
{
    if (!b)
        return nullptr;

    return (Panel*) &(*b).base;
}

;;GETTER
static Label *Button_labelField(const Button *b)
{
    if (!b)
        return nullptr;

    return (*b).label;
}

;;SETTER
static fn Button_setLabelField(Button *b, Label *l)
{
    if (!b)
        return;

    (*b).label = l;
}

;;GETTER
static f32 Button_rawWField(const Button *b)
{
    if (!b)
        return SIZE_AUTO;

    return (*b).rawWidth;
}

;;GETTER
static f32 Button_rawHField(const Button *b)
{
    if (!b)
        return SIZE_AUTO;

    return (*b).rawHeight;
}

;;SETTER
static fn Button_setRawSizeFields(Button *b, f32 w, f32 h)
{
    if (!b)
        return;

    (*b).rawWidth = w;
    (*b).rawHeight = h;
}

;;GETTER
static u32 Button_normalBg(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).normalBgRGBA;
}

;;GETTER
static u32 Button_hoverBg(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).hoverBgRGBA;
}

;;GETTER
static u32 Button_pressBg(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).pressBgRGBA;
}

;;GETTER
static u32 Button_activeBg(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).activeBgRGBA;
}

;;SETTER
static fn Button_setBgColors(Button *b, u32 norm, u32 hov, u32 press, u32 act)
{
    if (!b)
        return;

    (*b).normalBgRGBA = norm;
    (*b).hoverBgRGBA = hov;
    (*b).pressBgRGBA = press;
    (*b).activeBgRGBA = act;
}

;;GETTER
static u32 Button_normalBorder(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).normalBorderRGBA;
}

;;GETTER
static u32 Button_hoverBorder(const Button *b)
{
    if (!b)
        return 0u;

    return (*b).hoverBorderRGBA;
}

;;GETTER
static f32 Button_borderWidthField(const Button *b)
{
    if (!b)
        return 0.0f;

    return (*b).borderWidth;
}

;;SETTER
static fn Button_setBorderFields(Button *b, u32 norm, u32 hov, f32 w)
{
    if (!b)
        return;

    (*b).normalBorderRGBA = norm;
    (*b).hoverBorderRGBA = hov;
    (*b).borderWidth = w;
}

;;GETTER
static bool Button_activeField(const Button *b)
{
    if (!b)
        return false;

    return (*b).active;
}

;;SETTER
static fn Button_setActiveField(Button *b, bool v)
{
    if (!b)
        return;

    (*b).active = v;
}

;;GETTER
static ButtonClickFn Button_onClickFn(const Button *b)
{
    if (!b)
        return nullptr;

    return (*b).onClickCb;
}

;;GETTER
static any Button_onClickData(const Button *b)
{
    if (!b)
        return nullptr;

    return (*b).onClickUd;
}

;;SETTER
static fn Button_setOnClickFields(Button *b, ButtonClickFn cb, any ud)
{
    if (!b)
        return;

    (*b).onClickCb = cb;
    (*b).onClickUd = ud;
}

static fn buttonCenterLabel(Button *b, f32 pw, f32 ph)
{
    Label *l = Button_labelField(b);
    if (!l)
        return;

    f32 lw = Label_width(l);
    f32 lh = Label_height(l);
    f32 ox = pw > lw ? (pw - lw) * 0.5f : 6.0f;
    f32 oy = ph > lh ? (ph - lh) * 0.5f : 2.0f;
    Label_setOffset(l, ox, oy);
}

static fn buttonSyncGeometry(Button *b)
{
    Panel *p = Button_baseMut(b);
    Label *l = Button_labelField(b);
    if (!p || !l)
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
 * @param button       target Button
 * @param resolvedRect resolved rectangle of the Button
 */
fn Button_onResolveLayout(Button *button, Rect resolvedRect)
{
    if (!button || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    f32 childUis = Panel_effectiveUiScale(Button_baseConst(button));
    if (childUis < 0.05f)
        childUis = 1.0f;

    buttonCenterLabel(button, resolvedRect.width / childUis, resolvedRect.height / childUis);
}

static fn buttonSyncVisual(Button *b)
{
    Panel *p = Button_baseMut(b);
    if (!b || !p)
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

static fn buttonOnPanelHover([[maybe_unused]] Panel *panel, [[maybe_unused]] bool hovered, any ud)
{
    buttonSyncVisual((Button*) ud);
}

static fn buttonOnPanelPress([[maybe_unused]] Panel *panel,
                             [[maybe_unused]] f32 lx, [[maybe_unused]] f32 ly, any ud)
{
    buttonSyncVisual((Button*) ud);
}

static fn buttonOnPanelRelease(Panel *panel, f32 lx, f32 ly, any ud)
{
    Button *b = (Button*) ud;
    if (!b)
        return;

    buttonSyncVisual(b);
    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Button_onClickFn(b))
        Button_onClickFn(b)(b, Button_onClickData(b));
}

static Button *Button_init(const TextAtlas *atlas, string text, f32 width, f32 height)
{
    Button *b = (Button*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Button));
    if (!b)
        return nullptr;

    memset(b, 0, sizeof(Button));
    Panel *p = Button_baseMut(b);
    if (!LeafPanel_initBase((LeafPanel*) p, 0.0f, 0.0f, PanelHandler_fromButton(b))) {
        MemoryArena_free(Darling_arena(), b);
        return nullptr;
    }

    Label *l = atlas
        ? Label(atlas, text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u))
        : Label(text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!l || !Panel_addLabel(p, l)) {
        Label_destroy(l);
        Panel_destroy(p);
        return nullptr;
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
    Panel_onHover(p, buttonOnPanelHover, b);
    Panel_onPress(p, buttonOnPanelPress, b);
    Panel_onRelease(p, buttonOnPanelRelease, b);

    buttonSyncGeometry(b);
    buttonSyncVisual(b);
    return b;
}

;;CONSTRUCTOR
Button *Button_0()
{
    return Button_init(nullptr, "", SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Button *Button_1(string text)
{
    return Button_init(nullptr, text, SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Button *Button_3(string text, f32 width, f32 height)
{
    return Button_init(nullptr, text, width, height);
}

;;CONSTRUCTOR
Button *Button_4(const TextAtlas *atlas, string text, f32 width, f32 height)
{
    return Button_init(atlas, text, width, height);
}

;;DECONSTRUCT
fn Button_destroy(Button *button)
{
    if (!button)
        return;

    Panel *p = Button_baseMut(button);
    if (!Panel_parent(p) && !Panel_isOwnedByFrame(p))
        Panel_destroy(p);
}

Panel *Button_panel(const Button *button)
{
    return (Panel*) Button_baseConst(button);
}

Label *Button_label(const Button *button)
{
    return Button_labelField(button);
}

fn (Button_setText)(Button *button, string text)
{
    if (!button)
        return;

    (Label_setText)(Button_labelField(button), text);
    buttonSyncGeometry(button);
}

fn Button_setTextArgs(Button *button, const PrintArg *args, bytes count)
{
    if (!button)
        return;

    Label_setTextArgs(Button_labelField(button), args, count);
    buttonSyncGeometry(button);
}

fn Button_setFontSize(Button *button, f32 size)
{
    if (!button)
        return;

    Label_setFontSize(Button_labelField(button), size);
    buttonSyncGeometry(button);
}

fn Button_setFont(Button *button, string family, f32 size, bool bold)
{
    if (!button)
        return;

    Label_setFont(Button_labelField(button), family, size, bold);
    buttonSyncGeometry(button);
}

fn Button_setSize(Button *button, f32 width, f32 height)
{
    if (!button)
        return;

    Button_setRawSizeFields(button, width, height);
    buttonSyncGeometry(button);
}

fn Button_setColors(Button *button, u32 normalRGBA, u32 hoverRGBA, u32 pressRGBA)
{
    if (!button)
        return;

    Button_setBgColors(button, normalRGBA, hoverRGBA, pressRGBA, Button_activeBg(button));
    buttonSyncVisual(button);
}

fn Button_setBorderColors(Button *button, u32 normalRGBA, u32 hoverRGBA, f32 width)
{
    if (!button)
        return;

    Button_setBorderFields(button, normalRGBA, hoverRGBA, width);
    buttonSyncVisual(button);
}

fn Button_setTextColor(Button *button, u32 rgba)
{
    if (!button)
        return;

    Label_setColor(Button_labelField(button), rgba);
}

fn Button_setActive(Button *button, bool active)
{
    if (!button)
        return;

    Button_setActiveField(button, active);
    buttonSyncVisual(button);
}

bool Button_isActive(const Button *button)
{
    return Button_activeField(button);
}

fn Button_onClick(Button *button, ButtonClickFn cb, any userdata)
{
    Button_setOnClickFields(button, cb, userdata);
}

fn Button_syncReactiveLayout(Button *button)
{
    if (!button)
        return;

    buttonSyncGeometry(button);
}
