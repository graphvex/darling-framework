#ifndef DARLING_BUTTON_BUTTON_H
#define DARLING_BUTTON_BUTTON_H

/**
 * darling/button/button.h -- Swing-style clickable Button widget over Panel + Label.
 *
 * Constructors use Button(...):
 * Button()                              -- empty auto-sized button
 * Button("Click")                       -- auto-sized button (SIZE_AUTO)
 * Button("Click", w, h)                 -- explicit width/height (or SIZE_AUTO per axis)
 * Button(atlas, "Click", w, h)          -- explicit TextAtlas override
 */

#include "vex.h"
#include "panel/panel.h"
#include "label/label.h"

;;CLASSNAME("Button")

typedef struct Button Button;
typedef fn (*ButtonClickFn)(Button *button, any userdata);

Button *Button_0();
Button *Button_1(string text);
Button *Button_3(string text, f32 width, f32 height);
Button *Button_4(const TextAtlas *atlas, string text, f32 width, f32 height);
#define Button(...) CONSTRUCTOR_DISPATCH(Button, __VA_ARGS__)

fn Button_destroy(Button *button);

Panel *Button_panel(const Button *button);
Label *Button_label(const Button *button);

fn Button_setText(Button *button, string text);
fn Button_setTextArgs(Button *button, const PrintArg *args, bytes count);
#define Button_setText(button, ...) \
    Button_setTextArgs((button), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn Button_setFontSize(Button *button, f32 size);
fn Button_setFont(Button *button, string family, f32 size, bool bold);
fn Button_setSize(Button *button, f32 width, f32 height);
fn Button_setColors(Button *button, u32 normalRGBA, u32 hoverRGBA, u32 pressRGBA);
fn Button_setBorderColors(Button *button, u32 normalRGBA, u32 hoverRGBA, f32 width);
fn Button_setTextColor(Button *button, u32 rgba);
fn Button_setActive(Button *button, bool active);
bool Button_isActive(const Button *button);
fn Button_onClick(Button *button, ButtonClickFn cb, any userdata);
fn Button_syncReactiveLayout(Button *button);

#endif
