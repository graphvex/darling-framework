#ifndef DARLING_CODE_CODE_FIELD_INTERNAL_H
#define DARLING_CODE_CODE_FIELD_INTERNAL_H

/**
 * darling/code/code_field_internal.h -- internal storage layout for CodeField
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "code/code_field.h"
#include "panel/panel_element.h"
#include "input/text_input_internal.h"

#define CODE_FIELD_LANG_CAP   32u
#define CODE_FIELD_STATUS_CAP 128u

/**
 * CodeField storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded outer editor Panel at offset 0
 * Panel *gutterPanel          - owned left line-number gutter Panel
 * Label *gutterLabel          - owned multiline line-number Label
 * TextInput *editor           - owned multiline Menlo TextInput
 * Panel *statusPanel          - owned bottom status bar Panel
 * Label *statusLabel          - owned line/char/token/language summary Label
 * utf8 *gutterBuf             - owned NUL-terminated line-number string
 * u32 gutterCap               - allocated byte capacity of gutterBuf
 * utf8 language[]             - NUL-terminated language tag (default "C23")
 * utf8 statusBuf[]            - NUL-terminated status bar text buffer
 * bool hideStatus             - true when caller hides built-in status footer
 * CodeFieldChangeFn onChangeCb - code change callback
 * any onChangeUd              - change callback userdata
 */
struct CodeField {
    ContentPanel base;
    Panel *gutterPanel;
    Label *gutterLabel;
    TextInput *editor;
    Panel *statusPanel;
    Label *statusLabel;
    utf8 *gutterBuf;
    u32 gutterCap;
    utf8 language[CODE_FIELD_LANG_CAP];
    utf8 statusBuf[CODE_FIELD_STATUS_CAP];
    bool hideStatus;
    CodeFieldChangeFn onChangeCb;
    any onChangeUd;
};

#endif
