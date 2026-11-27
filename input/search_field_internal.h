#ifndef DARLING_INPUT_SEARCH_FIELD_INTERNAL_H
#define DARLING_INPUT_SEARCH_FIELD_INTERNAL_H

/**
 * darling/input/search_field_internal.h -- internal storage layout for
 * SearchField inheriting TextInput at offset 0.
 */

#include "vex.h"
#include "input/search_field.h"
#include "input/text_input_internal.h"
#include "button/button.h"

/**
 * SearchField storage inheriting TextInput at offset 0.
 *
 * TextInput base                 - embedded TextInput at offset 0
 * Label *iconLbl                 - owned leading "Search" Label
 * Button *clearBtn               - owned trailing "x" clear child Button
 * SearchFieldSearchFn onSearchCb - search callback fired on Enter or change
 * any onSearchUd                 - search callback userdata
 * SearchFieldChangeFn onChangeCb - text change callback
 * any onChangeUd                 - change callback userdata
 */
struct SearchField {
    TextInput base;
    Label *iconLbl;
    Button *clearBtn;
    SearchFieldSearchFn onSearchCb;
    any onSearchUd;
    SearchFieldChangeFn onChangeCb;
    any onChangeUd;
};

#endif
