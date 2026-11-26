#ifndef DARLING_COMBO_COMBO_BOX_H
#define DARLING_COMBO_COMBO_BOX_H

/**
 * darling/combo/combo_box.h -- dropdown ComboBox widget inheriting Panel
 * at offset 0 and mounting its popup menu into Frame_overlay.
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"
#include "label/label.h"

;;CLASSNAME("ComboBox")

typedef struct ComboBox ComboBox;

typedef fn (*ComboBoxSelectFn)(ComboBox *box, i32 index, string text, any userdata);

ComboBox *ComboBox_0();
ComboBox *ComboBox_2(f32 width, f32 height);
#define ComboBox(...) CONSTRUCTOR_DISPATCH(ComboBox, __VA_ARGS__)

fn ComboBox_destroy(ComboBox *box);

Panel *ComboBox_panel(const ComboBox *box);
fn ComboBox_bindFrame(ComboBox *box, Frame *frame);

i32 ComboBox_addItem(ComboBox *box, string label);
fn ComboBox_clearItems(ComboBox *box);
u32 ComboBox_itemCount(const ComboBox *box);
string ComboBox_itemAt(const ComboBox *box, u32 index);

fn ComboBox_setSelectedIndex(ComboBox *box, i32 index);
i32 ComboBox_selectedIndex(const ComboBox *box);
string ComboBox_selectedText(const ComboBox *box);
fn ComboBox_setPlaceholder(ComboBox *box, string placeholder);

fn ComboBox_open(ComboBox *box);
fn ComboBox_close(ComboBox *box);
bool ComboBox_isOpen(const ComboBox *box);

fn ComboBox_onSelect(ComboBox *box, ComboBoxSelectFn cb, any userdata);
fn ComboBox_onResolveLayout(ComboBox *box, Rect resolvedRect);
fn ComboBox_onCleanup(ComboBox *box);

#endif
