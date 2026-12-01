#ifndef DARLING_INPUT_TEXT_INPUT_H
#define DARLING_INPUT_TEXT_INPUT_H

/**
 * darling/input/text_input.h -- unified single-line and multiline text input
 * widget inheriting Panel at offset 0 with selection, undo/redo history,
 * clipboard integration, caret blink, and masking support.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("TextInputMode")

/**
 * Operating mode for TextInput.
 *
 * TEXT_INPUT_SINGLE    - single-line input; Enter submits via onSubmit
 * TEXT_INPUT_MULTILINE - multiline editor; Enter inserts '\n' and scrolls
 */
typedef enum TextInputMode {
    TEXT_INPUT_SINGLE    = 0,
    TEXT_INPUT_MULTILINE = 1
} TextInputMode;

;;CLASSNAME("TextInput")

typedef struct TextInput TextInput;

typedef fn (*TextInputChangeFn)(TextInput *ti, string text, any userdata);
typedef fn (*TextInputSubmitFn)(TextInput *ti, string text, any userdata);

TextInput *TextInput_0();
TextInput *TextInput_2(f32 width, f32 height);
TextInput *TextInput_3(TextInputMode mode, f32 width, f32 height);
#define TextInput(...) CONSTRUCTOR_DISPATCH(TextInput, __VA_ARGS__)

fn TextInput_destroy(TextInput *ti);
Panel *TextInput_panel(const TextInput *ti);

fn TextInput_setText(TextInput *ti, string text);
string TextInput_text(const TextInput *ti);
fn TextInput_setPlaceholder(TextInput *ti, string placeholder);
string TextInput_placeholder(const TextInput *ti);

fn TextInput_setMode(TextInput *ti, TextInputMode mode);
TextInputMode TextInput_mode(const TextInput *ti);
fn TextInput_setMaxLength(TextInput *ti, u32 maxLen);
u32 TextInput_maxLength(const TextInput *ti);
fn TextInput_setReadOnly(TextInput *ti, bool ro);
bool TextInput_isReadOnly(const TextInput *ti);
fn TextInput_setError(TextInput *ti, bool err);
bool TextInput_hasError(const TextInput *ti);
fn TextInput_setMasked(TextInput *ti, bool masked);
bool TextInput_isMasked(const TextInput *ti);
fn TextInput_setFont(TextInput *ti, string family, f32 sizePx, bool bold);
fn TextInput_setLigatures(TextInput *ti, bool enabled);

fn TextInput_setSelection(TextInput *ti, u32 start, u32 end);
fn TextInput_selectAll(TextInput *ti);
u32 TextInput_selectionStart(const TextInput *ti);
u32 TextInput_selectionEnd(const TextInput *ti);
u32 TextInput_lineCount(const TextInput *ti);
u32 TextInput_caretLine(const TextInput *ti);
u32 TextInput_caretCol(const TextInput *ti);

fn TextInput_onChange(TextInput *ti, TextInputChangeFn cb, any userdata);
fn TextInput_onSubmit(TextInput *ti, TextInputSubmitFn cb, any userdata);

#endif
