#ifndef DARLING_INPUT_TEXT_INPUT_INTERNAL_H
#define DARLING_INPUT_TEXT_INPUT_INTERNAL_H

/**
 * darling/input/text_input_internal.h -- internal storage layout for TextInput
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "input/text_input.h"
#include "panel/panel_element.h"
#include "history/history.h"

#define TEXT_INPUT_FONT_FAMILY_CAP 64u

typedef fn (*TextInputStateFn)(TextInput *ti, any userdata);

/**
 * TextInput storage inheriting Panel at offset 0.
 *
 * Panel base                      - embedded host Panel at offset 0
 * Panel *viewport                 - clipped inner Panel hosting labels and caret
 * Label *textLabel                - rendered text Label (owned by viewport)
 * Label *placeholderLabel         - placeholder Label (owned by viewport)
 * Panel *caretPanel               - blinking caret bar Panel (owned by viewport)
 * History *history                - undo/redo text snapshot stack
 * utf8 *textBuf                   - owned NUL-terminated UTF-8 text buffer
 * u32 textLen                     - byte length excluding NUL
 * u32 textCap                     - allocated byte capacity of textBuf
 * utf8 *displayBuf                - owned '*' mask buffer when masked
 * u32 displayCap                  - allocated byte capacity of displayBuf
 * utf8 *placeholderBuf            - owned NUL-terminated placeholder buffer
 * u32 placeholderCap              - allocated byte capacity of placeholderBuf
 * utf8 fontFamilyBuf[]            - owned font family string
 * f32 fontSize                    - font height in logical pixels
 * bool fontBold                   - true for bold face
 * TextInputMode mode              - single-line or multiline mode
 * u32 maxLength                   - max UTF-8 codepoint limit (0 = unlimited)
 * u32 selStart                    - selection anchor byte offset
 * u32 selEnd                      - active caret byte offset
 * f32 scrollX                     - horizontal scroll offset in pixels
 * f32 scrollY                     - vertical scroll offset in pixels
 * f32 leftInset                   - extra left inset for subclass chrome
 * f32 rightInset                  - extra right inset for subclass chrome
 * f32 blinkTimer                  - caret blink accumulator in seconds
 * bool caretBlinkOn               - current blink phase visibility
 * bool readOnly                   - disables text mutations when true
 * bool hasError                   - danger border highlight flag
 * bool masked                     - renders '*' and blocks copy/cut when true
 * bool dragging                   - true while pointer drag-selection is active
 * f32 dragScreenX                 - last pointer screen X during drag
 * f32 dragScreenY                 - last pointer screen Y during drag
 * TextInputChangeFn onChangeCb    - user text change callback
 * any onChangeUd                  - user change callback userdata
 * TextInputSubmitFn onSubmitCb    - user single-line submit callback
 * any onSubmitUd                  - user submit callback userdata
 * TextInputChangeFn observerChangeCb - subclass change observer
 * TextInputSubmitFn observerSubmitCb - subclass submit observer
 * TextInputStateFn observerStateCb - subclass caret/scroll observer
 * any observerUd                  - subclass observer userdata
 */
struct TextInput {
    ContentPanel base;
    Panel *viewport;
    Label *textLabel;
    Label *placeholderLabel;
    Panel *caretPanel;
    History *history;
    utf8 *textBuf;
    u32 textLen;
    u32 textCap;
    utf8 *displayBuf;
    u32 displayCap;
    utf8 *placeholderBuf;
    u32 placeholderCap;
    utf8 fontFamilyBuf[TEXT_INPUT_FONT_FAMILY_CAP];
    f32 fontSize;
    bool fontBold;
    TextInputMode mode;
    u32 maxLength;
    u32 selStart;
    u32 selEnd;
    f32 scrollX;
    f32 scrollY;
    f32 leftInset;
    f32 rightInset;
    f32 blinkTimer;
    bool caretBlinkOn;
    bool readOnly;
    bool hasError;
    bool masked;
    bool frameless;
    bool dragging;
    f32 dragScreenX;
    f32 dragScreenY;
    TextInputChangeFn onChangeCb;
    any onChangeUd;
    TextInputSubmitFn onSubmitCb;
    any onSubmitUd;
    TextInputChangeFn observerChangeCb;
    TextInputSubmitFn observerSubmitCb;
    TextInputStateFn observerStateCb;
    any observerUd;
};

bool TextInput_initInPlace(TextInput *ti, TextInputMode mode, f32 width, f32 height, PanelHandler handler);
fn TextInput_cleanup(TextInput *ti);
fn TextInput_onResolveLayout(TextInput *ti, Rect resolvedRect);
fn TextInput_setContentInsets(TextInput *ti, f32 leftInset, f32 rightInset);
fn TextInput_setFrameless(TextInput *ti, bool frameless);
fn TextInput_setObserver(TextInput *ti, TextInputChangeFn onChange,
                         TextInputSubmitFn onSubmit, TextInputStateFn onState, any ud);
f32 TextInput_scrollY(const TextInput *ti);
f32 TextInput_lineHeight(const TextInput *ti);
f32 TextInput_padY(const TextInput *ti);
u32 TextInput_caretLine(const TextInput *ti);
u32 TextInput_caretCol(const TextInput *ti);

#endif
