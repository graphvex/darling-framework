#ifndef DARLING_INPUT_PASSWORD_FIELD_H
#define DARLING_INPUT_PASSWORD_FIELD_H

/**
 * darling/input/password_field.h -- masked PasswordField inheriting TextInput
 * at offset 0 with an integrated Show/Hide toggle Button.
 */

#include "vex.h"
#include "input/text_input.h"

;;CLASSNAME("PasswordField")

typedef struct PasswordField PasswordField;

typedef fn (*PasswordFieldChangeFn)(PasswordField *pf, string text, any userdata);
typedef fn (*PasswordFieldSubmitFn)(PasswordField *pf, string text, any userdata);

PasswordField *PasswordField_0();
PasswordField *PasswordField_2(f32 width, f32 height);
#define PasswordField(...) CONSTRUCTOR_DISPATCH(PasswordField, __VA_ARGS__)

fn PasswordField_destroy(PasswordField *pf);
Panel *PasswordField_panel(const PasswordField *pf);

fn PasswordField_setText(PasswordField *pf, string text);
string PasswordField_text(const PasswordField *pf);
fn PasswordField_setPlaceholder(PasswordField *pf, string placeholder);
fn PasswordField_setRevealed(PasswordField *pf, bool revealed);
bool PasswordField_isRevealed(const PasswordField *pf);
fn PasswordField_setError(PasswordField *pf, bool err);
bool PasswordField_hasError(const PasswordField *pf);
fn PasswordField_setReadOnly(PasswordField *pf, bool ro);
bool PasswordField_isReadOnly(const PasswordField *pf);

fn PasswordField_onChange(PasswordField *pf, PasswordFieldChangeFn cb, any userdata);
fn PasswordField_onSubmit(PasswordField *pf, PasswordFieldSubmitFn cb, any userdata);

#endif
