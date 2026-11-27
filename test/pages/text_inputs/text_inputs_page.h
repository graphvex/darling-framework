#ifndef DARLING_TEST_PAGES_TEXT_INPUTS_PAGE_H
#define DARLING_TEST_PAGES_TEXT_INPUTS_PAGE_H

/**
 * darling/test/pages/text_inputs/text_inputs_page.h -- showcase for unified
 * TextInput (TextField + TextArea), PasswordField, SearchField, InputOTP,
 * NumberInput stepper, and monospace CodeField editor.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "input/text_input.h"
#include "input/input.h"
#include "input/textarea.h"
#include "input/password_field.h"
#include "input/search_field.h"
#include "input/input_otp.h"
#include "input/number_input.h"
#include "code/code_field.h"

;;CLASSNAME("TextInputsPage")

/**
 * State container for the Text Inputs & Code Editor exhibit.
 *
 * Panel *root              - scrollable root panel
 * FlexPanel *flow          - vertical page flow
 * TextField *textField     - single-line TextField input
 * TextArea *textArea       - multiline TextArea editor
 * PasswordField *passField - masked PasswordField with Show/Hide toggle
 * SearchField *searchField - SearchField with leading badge and clear button
 * InputOTP *inputOTP       - 6-digit one-time passcode input
 * NumberInput *numberInput - numeric stepper with range and step controls
 * CodeField *codeField     - monospace C23 snippet editor with line gutter
 * Label *readout           - live change and submit readout label
 * bool errorMode           - whether validation error styling is active
 * utf8 readoutBuf[]        - formatted readout string buffer
 */
typedef struct TextInputsPage {
    Panel *root;
    FlexPanel *flow;
    TextField *textField;
    TextArea *textArea;
    PasswordField *passField;
    SearchField *searchField;
    InputOTP *inputOTP;
    NumberInput *numberInput;
    CodeField *codeField;
    Label *readout;
    bool errorMode;
    utf8 readoutBuf[256];
} TextInputsPage;

/**
 * Constructs the Text Inputs showcase exhibit.
 * @param theme  shared DemoTheme assets and atlases
 * @param width  initial page width in logical pixels
 * @param height initial page height in logical pixels
 * @return newly allocated TextInputsPage, or nullptr on failure
 */
TextInputsPage *TextInputsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TextInputsPage(theme, w, h) TextInputsPage_3((theme), (w), (h))

/**
 * Destroys the TextInputsPage wrapper and unmounted root panel tree.
 * @param page page instance to destroy
 */
fn TextInputsPage_destroy(TextInputsPage *page);

/**
 * Returns the root Panel of the exhibit.
 * @param page page instance
 * @return root Panel pointer, or nullptr if page is nullptr
 */
Panel *TextInputsPage_panel(const TextInputsPage *page);

/**
 * Returns the primary single-line TextField widget.
 * @param page page instance
 * @return TextField pointer, or nullptr if page is nullptr
 */
TextField *TextInputsPage_textField(const TextInputsPage *page);

/**
 * Returns the masked PasswordField widget.
 * @param page page instance
 * @return PasswordField pointer, or nullptr if page is nullptr
 */
PasswordField *TextInputsPage_passwordField(const TextInputsPage *page);

/**
 * Returns the 6-digit InputOTP widget.
 * @param page page instance
 * @return InputOTP pointer, or nullptr if page is nullptr
 */
InputOTP *TextInputsPage_inputOTP(const TextInputsPage *page);

/**
 * Returns the numeric stepper NumberInput widget.
 * @param page page instance
 * @return NumberInput pointer, or nullptr if page is nullptr
 */
NumberInput *TextInputsPage_numberInput(const TextInputsPage *page);

#endif
