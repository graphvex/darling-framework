#ifndef DARLING_INPUT_INPUT_H
#define DARLING_INPUT_INPUT_H

/**
 * darling/input/input.h -- single-line TextField widget aliasing TextInput
 * in TEXT_INPUT_SINGLE mode.
 */

#include "vex.h"
#include "input/text_input.h"

;;CLASSNAME("TextField")

typedef struct TextInput TextField;

typedef fn (*TextFieldChangeFn)(TextField *field, string text, any userdata);
typedef fn (*TextFieldSubmitFn)(TextField *field, string text, any userdata);

TextField *TextField_0();
TextField *TextField_2(f32 width, f32 height);
#define TextField(...) CONSTRUCTOR_DISPATCH(TextField, __VA_ARGS__)

fn TextField_destroy(TextField *field);
Panel *TextField_panel(const TextField *field);

fn TextField_setText(TextField *field, string text);
string TextField_text(const TextField *field);
fn TextField_setPlaceholder(TextField *field, string placeholder);
string TextField_placeholder(const TextField *field);

fn TextField_setMaxLength(TextField *field, u32 maxLen);
fn TextField_setReadOnly(TextField *field, bool ro);
bool TextField_isReadOnly(const TextField *field);
fn TextField_setError(TextField *field, bool err);
bool TextField_hasError(const TextField *field);
fn TextField_setFont(TextField *field, string family, f32 sizePx, bool bold);
fn TextField_setSelection(TextField *field, u32 start, u32 end);
fn TextField_selectAll(TextField *field);

fn TextField_onChange(TextField *field, TextFieldChangeFn cb, any userdata);
fn TextField_onSubmit(TextField *field, TextFieldSubmitFn cb, any userdata);

#endif
