/** darling/input/textarea.c -- multiline TextArea facade over TextInput. */

#include "vex.h"
#include "input/textarea.h"

#define TEXT_AREA_DEFAULT_W 320.0f
#define TEXT_AREA_DEFAULT_H 120.0f

;;INHERITS("TextInput")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TextArea
 * ============================================================================
 * Multiline text entry facade over TextInput configured in TEXT_INPUT_MULTILINE
 * mode. Preserves Enter newline insertion, vertical/horizontal scroll, line
 * navigation, selection, clipboard, and undo/redo history via TextInput.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TextArea (input/textarea.c)
 * ============================================================================
 * Multiline TextInput wrapper exposing TextArea_* constructors and setters.
 *
 * --CONSTANTS----------------------------
 * private  TEXT_AREA_DEFAULT_W    default textarea width (320.0)
 * private  TEXT_AREA_DEFAULT_H    default textarea height (120.0)
 *
 * --CONSTRUCTORS-------------------------
 * public   TextArea(...)          0/2-arity multiline constructors
 *
 * --FUNCTIONS----------------------------
 * public   TextArea_destroy       destroys detached TextArea
 * public   TextArea_selectAll     selects entire document text
 *
 * --GETTERS------------------------------
 * public   TextArea_panel         returns base Panel pointer
 * public   TextArea_text          returns NUL-terminated document text
 * public   TextArea_placeholder   returns placeholder string
 * public   TextArea_isReadOnly    returns read-only state
 * public   TextArea_hasError      returns error highlight state
 * public   TextArea_lineCount     returns hard-newline line count
 *
 * --SETTERS------------------------------
 * public   TextArea_setText       replaces document text
 * public   TextArea_setPlaceholder  sets placeholder text
 * public   TextArea_setMaxLength  sets max codepoint limit
 * public   TextArea_setReadOnly   toggles read-only mode
 * public   TextArea_setError      toggles error border
 * public   TextArea_setFont       updates font family/size/bold
 * public   TextArea_setSelection  sets caret/selection byte range
 * public   TextArea_onChange      binds text change callback
 * public   TextArea_onSubmit      binds submit callback
 * ============================================================================
 */

;;CONSTRUCTOR
TextArea *TextArea_0()
{
    return TextInput_3(TEXT_INPUT_MULTILINE, TEXT_AREA_DEFAULT_W, TEXT_AREA_DEFAULT_H);
}

;;CONSTRUCTOR
TextArea *TextArea_2(f32 width, f32 height)
{
    return TextInput_3(TEXT_INPUT_MULTILINE, width, height);
}

;;DECONSTRUCT
fn TextArea_destroy(TextArea *area)
{
    TextInput_destroy(area);
}

Panel *TextArea_panel(const TextArea *area)
{
    return TextInput_panel(area);
}

fn TextArea_setText(TextArea *area, string text)
{
    TextInput_setText(area, text);
}

string TextArea_text(const TextArea *area)
{
    return TextInput_text(area);
}

fn TextArea_setPlaceholder(TextArea *area, string placeholder)
{
    TextInput_setPlaceholder(area, placeholder);
}

string TextArea_placeholder(const TextArea *area)
{
    return TextInput_placeholder(area);
}

fn TextArea_setMaxLength(TextArea *area, u32 maxLen)
{
    TextInput_setMaxLength(area, maxLen);
}

fn TextArea_setReadOnly(TextArea *area, bool ro)
{
    TextInput_setReadOnly(area, ro);
}

bool TextArea_isReadOnly(const TextArea *area)
{
    return TextInput_isReadOnly(area);
}

fn TextArea_setError(TextArea *area, bool err)
{
    TextInput_setError(area, err);
}

bool TextArea_hasError(const TextArea *area)
{
    return TextInput_hasError(area);
}

fn TextArea_setFont(TextArea *area, string family, f32 sizePx, bool bold)
{
    TextInput_setFont(area, family, sizePx, bold);
}

fn TextArea_setSelection(TextArea *area, u32 start, u32 end)
{
    TextInput_setSelection(area, start, end);
}

fn TextArea_selectAll(TextArea *area)
{
    TextInput_selectAll(area);
}

u32 TextArea_lineCount(const TextArea *area)
{
    return TextInput_lineCount(area);
}

fn TextArea_onChange(TextArea *area, TextAreaChangeFn cb, any userdata)
{
    TextInput_onChange(area, cb, userdata);
}

fn TextArea_onSubmit(TextArea *area, TextAreaSubmitFn cb, any userdata)
{
    TextInput_onSubmit(area, cb, userdata);
}
