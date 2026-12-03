#ifndef DARLING_PICKER_DATE_PICKER_H
#define DARLING_PICKER_DATE_PICKER_H

/**
 * darling/picker/date_picker.h -- interactive calendar DatePicker widget
 * inheriting Panel at offset 0 with month navigation, Sakamoto's day-of-week
 * month grid, leap-year handling, and ISO-8601 date formatting.
 */

#include "vex.h"
#include "panel/panel.h"

#define DATE_PICKER_CELL_COUNT 42u

;;CLASSNAME("DatePicker")


typedef fn (*DatePickerChangeFn)(DatePicker picker, i32 year, i32 month, i32 day, any userdata);

DatePicker DatePicker_0();
DatePicker DatePicker_2(f32 width, f32 height);
#define DatePicker(...) CONSTRUCTOR_DISPATCH(DatePicker, __VA_ARGS__)

fn DatePicker_destroy(DatePicker *dp);

Panel DatePicker_panel(DatePicker dp);

fn DatePicker_setDate(DatePicker dp, i32 year, i32 month, i32 day);
i32 DatePicker_year(DatePicker dp);
i32 DatePicker_month(DatePicker dp);
i32 DatePicker_day(DatePicker dp);
i32 DatePicker_viewYear(DatePicker dp);
i32 DatePicker_viewMonth(DatePicker dp);

fn DatePicker_prevMonth(DatePicker dp);
fn DatePicker_nextMonth(DatePicker dp);

bool DatePicker_formatIso(DatePicker dp, utf8 *buf, bytes cap);
bool DatePicker_isLeapYear(i32 year);
i32 DatePicker_daysInMonth(i32 year, i32 month);
i32 DatePicker_weekday(i32 year, i32 month, i32 day);

fn DatePicker_onChange(DatePicker dp, DatePickerChangeFn callback, any userdata);

#endif
