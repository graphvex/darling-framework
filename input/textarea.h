#ifndef DARLING_INPUT_TEXTAREA_H
#define DARLING_INPUT_TEXTAREA_H

/**
 * darling/input/textarea.h -- multiline TextArea widget aliasing TextInput
 * in TEXT_INPUT_MULTILINE mode.
 */

#include "vex.h"
#include "input/text_input.h"

;;CLASSNAME("TextArea")

typedef struct TextInput TextArea;

typedef fn (*TextAreaChangeFn)(TextArea *area, string text, any userdata);
typedef fn (*TextAreaSubmitFn)(TextArea *area, string text, any userdata);

TextArea *TextArea_0();
TextArea *TextArea_2(f32 width, f32 height);
#define TextArea(...) CONSTRUCTOR_DISPATCH(TextArea, __VA_ARGS__)

fn TextArea_destroy(TextArea *area);
Panel *TextArea_panel(const TextArea *area);

fn TextArea_setText(TextArea *area, string text);
string TextArea_text(const TextArea *area);
fn TextArea_setPlaceholder(TextArea *area, string placeholder);
string TextArea_placeholder(const TextArea *area);

fn TextArea_setMaxLength(TextArea *area, u32 maxLen);
fn TextArea_setReadOnly(TextArea *area, bool ro);
bool TextArea_isReadOnly(const TextArea *area);
fn TextArea_setError(TextArea *area, bool err);
bool TextArea_hasError(const TextArea *area);
fn TextArea_setFont(TextArea *area, string family, f32 sizePx, bool bold);
fn TextArea_setSelection(TextArea *area, u32 start, u32 end);
fn TextArea_selectAll(TextArea *area);
u32 TextArea_lineCount(const TextArea *area);

fn TextArea_onChange(TextArea *area, TextAreaChangeFn cb, any userdata);
fn TextArea_onSubmit(TextArea *area, TextAreaSubmitFn cb, any userdata);

#endif
