#ifndef DARLING_INPUT_SEARCH_FIELD_H
#define DARLING_INPUT_SEARCH_FIELD_H

/**
 * darling/input/search_field.h -- SearchField widget inheriting TextInput at
 * offset 0 with a leading search badge Label, trailing clear Button, and
 * search/change callbacks.
 */

#include "vex.h"
#include "input/text_input.h"

;;CLASSNAME("SearchField")

typedef struct SearchField SearchField;

typedef fn (*SearchFieldSearchFn)(SearchField *sf, string query, any userdata);
typedef fn (*SearchFieldChangeFn)(SearchField *sf, string query, any userdata);

SearchField *SearchField_0();
SearchField *SearchField_2(f32 width, f32 height);
#define SearchField(...) CONSTRUCTOR_DISPATCH(SearchField, __VA_ARGS__)

fn SearchField_destroy(SearchField *sf);
Panel *SearchField_panel(const SearchField *sf);

fn SearchField_setText(SearchField *sf, string text);
string SearchField_text(const SearchField *sf);
fn SearchField_setPlaceholder(SearchField *sf, string placeholder);
fn SearchField_clear(SearchField *sf);

fn SearchField_onSearch(SearchField *sf, SearchFieldSearchFn cb, any userdata);
fn SearchField_onChange(SearchField *sf, SearchFieldChangeFn cb, any userdata);

#endif
