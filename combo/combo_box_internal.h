#ifndef DARLING_COMBO_COMBO_BOX_INTERNAL_H
#define DARLING_COMBO_COMBO_BOX_INTERNAL_H

/**
 * darling/combo/combo_box_internal.h -- internal storage layout for ComboBox
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "combo/combo_box.h"
#include "panel/panel_element.h"

/**
 * Row binding stored inside each popup row Panel's userdata via ComboBox.
 *
 * ComboBox *box - borrowed owning ComboBox
 * u32 index     - item index represented by this row
 */
typedef struct ComboBoxRowContext {
    ComboBox *box;
    u32 index;
} ComboBoxRowContext;

/**
 * ComboBox storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded clickable trigger Panel
 * Frame *frame                - borrowed Frame providing OverlayRoot for popup
 * Label *displayLabel         - owned Label showing selected text or placeholder
 * Label *chevronLabel         - owned Label showing dropdown indicator
 * Panel *popup                - owned popup list Panel mounted into OverlayRoot
 * utf8 **items                - owned growable array of arena-copied item strings
 * ComboBoxRowContext *rowCtxs - owned array of row callback contexts
 * u32 itemCount               - active number of items
 * u32 itemCap                 - allocated capacity of items array
 * i32 selectedIndex           - active selection index (-1 when none selected)
 * utf8 *placeholder           - owned arena-copied placeholder string
 * bool open                   - true while popup is mounted in OverlayRoot
 * ComboBoxSelectFn onSelectCb - optional selection callback
 * any onSelectUd              - caller context forwarded to onSelectCb
 */
struct ComboBox {
    ContentPanel base;
    Frame *frame;
    Label *displayLabel;
    Label *chevronLabel;
    Panel *popup;
    utf8 **items;
    ComboBoxRowContext *rowCtxs;
    u32 itemCount;
    u32 itemCap;
    i32 selectedIndex;
    utf8 *placeholder;
    bool open;
    ComboBoxSelectFn onSelectCb;
    any onSelectUd;
};

#endif
