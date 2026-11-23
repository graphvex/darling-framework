/** darling/button/button.c -- Swing-style clickable Button widget composed from Panel + Label. */

#include "vex.h"
#include "button/button.h"
#include "nio/darling_memory.h"

#include <string.h>

#define BUTTON_AUTO_PAD_X 24.0f
#define BUTTON_AUTO_PAD_Y 14.0f

struct Button {
    Panel *panel;
    Label *label;
    f32 rawWidth;
    f32 rawHeight;
    u32 normalBgRGBA;
    u32 hoverBgRGBA;
    u32 pressBgRGBA;
    u32 activeBgRGBA;
    u32 normalBorderRGBA;
    u32 hoverBorderRGBA;
    f32 borderWidth;
    bool active;
    ButtonClickFn onClickCb;
    any onClickUd;
};

;;DEFINITION
/**
 * Swing-style clickable Button widget composed from a rounded Panel and
 * centered Label, supporting hover, press, and active visual states.
 */

;;OVERVIEW
/**
 * CLASS: Button (button/button.c)
 * Owns a Panel and child Label, resolves SIZE_AUTO padding around label
 * dimensions, and fires ButtonClickFn when pointer release lands inside bounds.
 */

;;GETTER
static Panel *Button_panelField(const Button *b)
{
    return b ? (*b).panel : nullptr;
}
;;SETTER
static fn Button_setPanelField(Button *b, Panel *p)
{
    if (b)
        (*b).panel = p;
}
;;GETTER
static Label *Button_labelField(const Button *b)
{
    return b ? (*b).label : nullptr;
}
;;SETTER
static fn Button_setLabelField(Button *b, Label *l)
{
    if (b)
        (*b).label = l;
}
;;GETTER
static f32 Button_rawWField(const Button *b)
{
    return b ? (*b).rawWidth : SIZE_AUTO;
}
;;GETTER
static f32 Button_rawHField(const Button *b)
{
    return b ? (*b).rawHeight : SIZE_AUTO;
}
;;SETTER
static fn Button_setRawSizeFields(Button *b, f32 w, f32 h) {
    if (!b)
        return;
    (*b).rawWidth = w;
    (*b).rawHeight = h;
}
;;GETTER
static u32 Button_normalBg(const Button *b)
{
    return b ? (*b).normalBgRGBA : 0u;
}
;;GETTER
static u32 Button_hoverBg(const Button *b)
{
    return b ? (*b).hoverBgRGBA : 0u;
}
;;GETTER
static u32 Button_pressBg(const Button *b)
{
    return b ? (*b).pressBgRGBA : 0u;
}
;;GETTER
static u32 Button_activeBg(const Button *b)
{
    return b ? (*b).activeBgRGBA : 0u;
}
;;SETTER
static fn Button_setBgColors(Button *b, u32 norm, u32 hov, u32 press, u32 act) {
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
    return b ? (*b).normalBorderRGBA : 0u;
}
;;GETTER
static u32 Button_hoverBorder(const Button *b)
{
    return b ? (*b).hoverBorderRGBA : 0u;
}
;;GETTER
static f32 Button_borderWidthField(const Button *b)
{
    return b ? (*b).borderWidth : 0.0f;
}
;;SETTER
static fn Button_setBorderFields(Button *b, u32 norm, u32 hov, f32 w) {
    if (!b)
        return;
    (*b).normalBorderRGBA = norm;
    (*b).hoverBorderRGBA = hov;
    (*b).borderWidth = w;
}
;;GETTER
static bool Button_activeField(const Button *b)
{
    return b ? (*b).active : false;
}
;;SETTER
static fn Button_setActiveField(Button *b, bool v)
{
    if (b)
        (*b).active = v;
}
;;GETTER
static ButtonClickFn Button_onClickFn(const Button *b)
{
    return b ? (*b).onClickCb : nullptr;
}
;;GETTER
static any Button_onClickData(const Button *b)
{
    return b ? (*b).onClickUd : nullptr;
}
;;SETTER
static fn Button_setOnClickFields(Button *b, ButtonClickFn cb, any ud) {
    if (!b)
        return;
    (*b).onClickCb = cb;
    (*b).onClickUd = ud;
}

static fn buttonSyncGeometry(Button *b) {
    Panel *p = Button_panelField(b);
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
    f32 ox = pw > lw ? (pw - lw) * 0.5f : 6.0f;
    f32 oy = ph > lh ? (ph - lh) * 0.5f : 2.0f;
    Label_setOffset(l, ox, oy);
}

static fn buttonSyncVisual(Button *b) {
    Panel *p = Button_panelField(b);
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

static fn buttonOnPanelHover([[maybe_unused]] Panel *panel, [[maybe_unused]] bool hovered, any ud) {
    buttonSyncVisual((Button*) ud);
}

static fn buttonOnPanelPress([[maybe_unused]] Panel *panel,
                             [[maybe_unused]] f32 lx, [[maybe_unused]] f32 ly, any ud) {
    buttonSyncVisual((Button*) ud);
}

static fn buttonOnPanelRelease(Panel *panel, f32 lx, f32 ly, any ud) {
    Button *b = (Button*) ud;
    if (!b)
        return;
    buttonSyncVisual(b);
    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Button_onClickFn(b)) {
        Button_onClickFn(b)(b, Button_onClickData(b));
    }
}

static Button *Button_init(const TextAtlas *atlas, const utf8 *text, f32 width, f32 height) {
    Button *b = (Button*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Button));
    if (!b)
        return nullptr;
    memset(b, 0, sizeof(Button));

    Panel *p = Panel(0.0f, 0.0f);
    Label *l = atlas
        ? Label(atlas, text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u))
        : Label(text ? text : "", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!p || !l || !Panel_addLabel(p, l)) {
        if (p)
            Panel_destroy(p);
        else
            Label_destroy(l);
        MemoryArena_free(Darling_arena(), b);
        return nullptr;
    }

    Button_setPanelField(b, p);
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
    Panel_setRadius(p, 8.0f);
    Panel_setPressLift(p, 1.0f);
    Panel_onHover(p, buttonOnPanelHover, b);
    Panel_onPress(p, buttonOnPanelPress, b);
    Panel_onRelease(p, buttonOnPanelRelease, b);

    buttonSyncGeometry(b);
    buttonSyncVisual(b);
    return b;
}

Button *Button_0()
{
    return Button_init(nullptr, "", SIZE_AUTO, SIZE_AUTO);
}
Button *Button_1(const utf8 *text)
{
    return Button_init(nullptr, text, SIZE_AUTO, SIZE_AUTO);
}
Button *Button_3(const utf8 *text, f32 width, f32 height)
{
    return Button_init(nullptr, text, width, height);
}
Button *Button_4(const TextAtlas *atlas, const utf8 *text, f32 width, f32 height) {
    return Button_init(atlas, text, width, height);
}

;;DECONSTRUCT
fn Button_destroy(Button *button) {
    if (!button)
        return;
    Panel *p = Button_panelField(button);
    if (p && !Panel_parent(p) && !Panel_isOwnedByFrame(p)) {
        Panel_destroy(p);
    }
    MemoryArena_free(Darling_arena(), button);
}

Panel *Button_panel(const Button *button)
{
    return Button_panelField(button);
}
Label *Button_label(const Button *button)
{
    return Button_labelField(button);
}

fn Button_setText(Button *button, const utf8 *text) {
    if (!button)
        return;
    Label_setText(Button_labelField(button), text);
    buttonSyncGeometry(button);
}

fn Button_setFontSize(Button *button, f32 size) {
    if (!button)
        return;
    Label_setFontSize(Button_labelField(button), size);
    buttonSyncGeometry(button);
}

fn Button_setFont(Button *button, const utf8 *family, f32 size, bool bold) {
    if (!button)
        return;
    Label_setFont(Button_labelField(button), family, size, bold);
    buttonSyncGeometry(button);
}

fn Button_setSize(Button *button, f32 width, f32 height) {
    if (!button)
        return;
    Button_setRawSizeFields(button, width, height);
    buttonSyncGeometry(button);
}

fn Button_setColors(Button *button, u32 normalRGBA, u32 hoverRGBA, u32 pressRGBA) {
    if (!button)
        return;
    Button_setBgColors(button, normalRGBA, hoverRGBA, pressRGBA, Button_activeBg(button));
    buttonSyncVisual(button);
}

fn Button_setBorderColors(Button *button, u32 normalRGBA, u32 hoverRGBA, f32 width) {
    if (!button)
        return;
    Button_setBorderFields(button, normalRGBA, hoverRGBA, width);
    buttonSyncVisual(button);
}

fn Button_setTextColor(Button *button, u32 rgba) {
    if (!button)
        return;
    Label_setColor(Button_labelField(button), rgba);
}

fn Button_setActive(Button *button, bool active) {
    if (!button)
        return;
    Button_setActiveField(button, active);
    buttonSyncVisual(button);
}

bool Button_isActive(const Button *button)
{
    return Button_activeField(button);
}

fn Button_onClick(Button *button, ButtonClickFn cb, any userdata) {
    Button_setOnClickFields(button, cb, userdata);
}
