/** darling/input/input.c -- single-line TextField facade over TextInput. */

#include "vex.h"
#include "input/input.h"

#define TEXT_FIELD_DEFAULT_W 260.0f
#define TEXT_FIELD_DEFAULT_H 38.0f

;;INHERITS("TextInput")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TextField
 * ============================================================================
 * Single-line text entry facade over TextInput configured in TEXT_INPUT_SINGLE
 * mode. Provides concise Swing/Web-familiar TextField(...) constructors and
 * forwarding wrappers without duplicating text buffer, caret, or history state.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TextField (input/input.c)
 * ============================================================================
 * Single-line TextInput wrapper exposing TextField_* constructors and setters.
 *
 * --CONSTANTS----------------------------
 * private  TEXT_FIELD_DEFAULT_W   default field width (260.0)
 * private  TEXT_FIELD_DEFAULT_H   default field height (38.0)
 *
 * --CONSTRUCTORS-------------------------
 * public   TextField(...)         0/2-arity single-line constructors
 *
 * --FUNCTIONS----------------------------
 * public   TextField_destroy      destroys detached TextField
 * public   TextField_selectAll    selects entire text value
 *
 * --GETTERS------------------------------
 * public   TextField_panel        returns base Panel pointer
 * public   TextField_text         returns NUL-terminated field value
 * public   TextField_placeholder  returns placeholder string
 * public   TextField_isReadOnly   returns read-only state
 * public   TextField_hasError     returns error highlight state
 *
 * --SETTERS------------------------------
 * public   TextField_setText      replaces field value
 * public   TextField_setPlaceholder  sets placeholder text
 * public   TextField_setMaxLength sets max codepoint limit
 * public   TextField_setReadOnly  toggles read-only mode
 * public   TextField_setError     toggles error border
 * public   TextField_setFont      updates font family/size/bold
 * public   TextField_setSelection sets caret/selection byte range
 * public   TextField_onChange     binds text change callback
 * public   TextField_onSubmit     binds Enter submit callback
 * ============================================================================
 */

;;CONSTRUCTOR
TextField *TextField_0()
{
    return TextInput_3(TEXT_INPUT_SINGLE, TEXT_FIELD_DEFAULT_W, TEXT_FIELD_DEFAULT_H);
}

;;CONSTRUCTOR
TextField *TextField_2(f32 width, f32 height)
{
    return TextInput_3(TEXT_INPUT_SINGLE, width, height);
}

;;DECONSTRUCT
fn TextField_destroy(TextField *field)
{
    TextInput_destroy(field);
}

Panel *TextField_panel(const TextField *field)
{
    return TextInput_panel(field);
}

fn TextField_setText(TextField *field, string text)
{
    TextInput_setText(field, text);
}

string TextField_text(const TextField *field)
{
    return TextInput_text(field);
}

fn TextField_setPlaceholder(TextField *field, string placeholder)
{
    TextInput_setPlaceholder(field, placeholder);
}

string TextField_placeholder(const TextField *field)
{
    return TextInput_placeholder(field);
}

fn TextField_setMaxLength(TextField *field, u32 maxLen)
{
    TextInput_setMaxLength(field, maxLen);
}

fn TextField_setReadOnly(TextField *field, bool ro)
{
    TextInput_setReadOnly(field, ro);
}

bool TextField_isReadOnly(const TextField *field)
{
    return TextInput_isReadOnly(field);
}

fn TextField_setError(TextField *field, bool err)
{
    TextInput_setError(field, err);
}

bool TextField_hasError(const TextField *field)
{
    return TextInput_hasError(field);
}

fn TextField_setFont(TextField *field, string family, f32 sizePx, bool bold)
{
    TextInput_setFont(field, family, sizePx, bold);
}

fn TextField_setSelection(TextField *field, u32 start, u32 end)
{
    TextInput_setSelection(field, start, end);
}

fn TextField_selectAll(TextField *field)
{
    TextInput_selectAll(field);
}

fn TextField_onChange(TextField *field, TextFieldChangeFn cb, any userdata)
{
    TextInput_onChange(field, cb, userdata);
}

fn TextField_onSubmit(TextField *field, TextFieldSubmitFn cb, any userdata)
{
    TextInput_onSubmit(field, cb, userdata);
}
