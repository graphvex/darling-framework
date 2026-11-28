#ifndef DARLING_PICKER_DATE_PICKER_INTERNAL_H
#define DARLING_PICKER_DATE_PICKER_INTERNAL_H

/**
 * darling/picker/date_picker_internal.h -- internal storage layout for
 * DatePicker inheriting Panel at offset 0.
 */

#include "vex.h"
#include "picker/date_picker.h"
#include "panel/panel_element.h"
#include "button/button.h"

/**
 * Single calendar grid day cell owned by a DatePicker.
 *
 * DatePicker *owner - borrowed parent DatePicker
 * Panel *panel      - owned clickable cell Panel
 * Label *label      - owned day number Label
 * i32 day           - day of month (1..31, or 0 for blank cell)
 * bool weekend      - true for Sunday/Saturday columns
 * u32 index         - grid slot index (0..41)
 */
typedef struct DateCellSlot {
    DatePicker *owner;
    Panel *panel;
    Label *label;
    i32 day;
    bool weekend;
    u32 index;
} DateCellSlot;

/**
 * DatePicker storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded calendar container Panel
 * Button *prevButton          - owned "<" previous month Button
 * Button *nextButton          - owned ">" next month Button
 * Label *monthLabel           - owned "Month YYYY" header Label
 * Label *weekdayLabels[7]     - owned "Su Mo Tu We Th Fr Sa" header Labels
 * DateCellSlot cells[42]      - owned 6x7 day grid cell slots
 * i32 year                    - selected year (1..9999)
 * i32 month                   - selected month (1..12)
 * i32 day                     - selected day (1..31)
 * i32 viewYear                - currently displayed calendar year
 * i32 viewMonth               - currently displayed calendar month
 * DatePickerChangeFn onChangeCb - optional date change callback
 * any onChangeUd              - caller context forwarded to onChangeCb
 */
struct DatePicker {
    ContentPanel base;
    Button *prevButton;
    Button *nextButton;
    Label *monthLabel;
    Label *weekdayLabels[7];
    DateCellSlot cells[DATE_PICKER_CELL_COUNT];
    i32 year;
    i32 month;
    i32 day;
    i32 viewYear;
    i32 viewMonth;
    DatePickerChangeFn onChangeCb;
    any onChangeUd;
};

#endif
