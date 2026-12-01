#ifndef DARLING_CODE_CODE_FIELD_H
#define DARLING_CODE_CODE_FIELD_H

/**
 * darling/code/code_field.h -- monospace CodeField editor widget inheriting
 * Panel at offset 0 with line-number gutter, multiline TextInput, and token
 * status footer.
 */

#include "vex.h"
#include "panel/panel.h"
#include "input/text_input.h"

;;CLASSNAME("CodeField")

typedef struct CodeField CodeField;

typedef fn (*CodeFieldChangeFn)(CodeField *cf, string code, any userdata);

CodeField *CodeField_0();
CodeField *CodeField_2(f32 width, f32 height);
#define CodeField(...) CONSTRUCTOR_DISPATCH(CodeField, __VA_ARGS__)

fn CodeField_destroy(CodeField *cf);
Panel *CodeField_panel(const CodeField *cf);

fn CodeField_setText(CodeField *cf, string text);
string CodeField_text(const CodeField *cf);
fn CodeField_setLanguage(CodeField *cf, string lang);
string CodeField_language(const CodeField *cf);
fn CodeField_setFont(CodeField *cf, string family, f32 sizePx, bool bold);
fn CodeField_setLigatures(CodeField *cf, bool enabled);
fn CodeField_setShowStatus(CodeField *cf, bool show);
u32 CodeField_lineCount(const CodeField *cf);
TextInput *CodeField_editor(const CodeField *cf);

fn CodeField_onChange(CodeField *cf, CodeFieldChangeFn cb, any userdata);

#endif
