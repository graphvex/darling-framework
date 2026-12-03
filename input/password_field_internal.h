#ifndef DARLING_INPUT_PASSWORD_FIELD_INTERNAL_H
#define DARLING_INPUT_PASSWORD_FIELD_INTERNAL_H

/**
 * darling/input/password_field_internal.h -- internal storage layout for
 * PasswordField inheriting TextInput at offset 0.
 */

#include "vex.h"
#include "input/password_field.h"
#include "input/text_input_internal.h"
#include "button/button.h"

/**
 * PasswordField storage inheriting TextInput at offset 0.
 *
 * TextInput base                   - embedded masked TextInput at offset 0
 * Button revealBtn                - owned Show/Hide toggle child Button PasswordFieldChangeFn onChangeCb - change notification callback
 * any onChangeUd                   - change callback userdata
 * PasswordFieldSubmitFn onSubmitCb - Enter submit callback
 * any onSubmitUd                   - submit callback userdata
 */
struct PasswordFieldData {
    TextInputData base;
    Button revealBtn;
    PasswordFieldChangeFn onChangeCb;
    any onChangeUd;
    PasswordFieldSubmitFn onSubmitCb;
    any onSubmitUd;
};

#endif
