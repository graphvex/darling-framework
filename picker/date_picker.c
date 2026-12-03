/** darling/picker/date_picker.c -- interactive calendar DatePicker inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "picker/date_picker_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

#define DATE_PICKER_DEFAULT_WIDTH  280.0f
#define DATE_PICKER_DEFAULT_HEIGHT 272.0f
#define DATE_PICKER_PAD            10.0f
#define DATE_PICKER_HEADER_H       28.0f
#define DATE_PICKER_WEEKDAY_H      22.0f

_Static_assert(offsetof(DatePickerData, base) == 0, "DatePicker must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Interactive calendar DatePicker widget inheriting Panel at offset 0. Uses
 * Sakamoto's day-of-week algorithm and Gregorian leap-year rules to populate
 * a 6x7 calendar grid with prev/next month navigation, weekend and selection
 * highlights, and ISO-8601 formatting.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: DatePicker (picker/date_picker.c)
 * ============================================================================
 * Month-grid calendar selector over Panel + navigation Buttons + cell grid.
 *
 * --CONSTANTS----------------------------
 * private  DATE_PICKER_DEFAULT_WIDTH   default calendar width (280.0)
 * private  DATE_PICKER_DEFAULT_HEIGHT  default calendar height (272.0)
 * private  DATE_PICKER_PAD             outer container padding (10.0)
 * private  DATE_PICKER_HEADER_H        navigation header height (28.0)
 * private  DATE_PICKER_WEEKDAY_H       weekday header row height (22.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base                  embedded calendar Panel at offset 0
 * private  Button prevButton          owns "<" month button, 1:1
 * private  Button nextButton          owns ">" month button, 1:1
 * private  Label monthLabel           owns month/year title Label, 1:1
 * private  Label weekdayLabels[7]     owns weekday header Labels
 * private  DateCellSlot cells[42]      owns 6x7 day grid cell slots
 * private  i32 year/month/day          selected calendar date
 * private  i32 viewYear/viewMonth      currently viewed calendar month
 * private  DatePickerChangeFn onChangeCb  change callback
 * private  any onChangeUd              change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   DatePicker(...)             0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   DatePicker_destroy          destroys detached DatePicker public   DatePicker_prevMonth        steps displayed month backward
 * public   DatePicker_nextMonth        steps displayed month forward
 * public   DatePicker_formatIso        formats selected date as YYYY-MM-DD
 * public   DatePicker_isLeapYear       Gregorian leap-year check
 * public   DatePicker_daysInMonth      month length calculation
 * public   DatePicker_weekday          Sakamoto's day-of-week (0=Sun..6=Sat)
 *
 * --GETTERS------------------------------
 * public   DatePicker_panel            returns base Panel pointer
 * public   DatePicker_year/month/day   returns selected date components
 * public   DatePicker_viewYear/Month   returns viewed calendar month
 *
 * --SETTERS------------------------------
 * public   DatePicker_setDate          clamps and selects date
 * public   DatePicker_onChange         registers date change callback
 * ============================================================================
 */

;;GETTER
static Panel DatePicker_baseMut(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = dp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Button DatePicker_prevBtnField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).prevButton;
}

;;GETTER
static Button DatePicker_nextBtnField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).nextButton;
}

;;GETTER
static Label DatePicker_monthLabelField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).monthLabel;
}

;;SETTER
static fn DatePicker_setHeaderFields(DatePicker dp, Button prev, Button next, Label monthLbl)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return;

    (*d).prevButton = prev;
    (*d).nextButton = next;
    (*d).monthLabel = monthLbl;
}

;;GETTER
static Label DatePicker_weekdayLabelField(DatePicker dp, u32 idx)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED || idx >= 7u)
        return Label_zero();

    return (*d).weekdayLabels[idx];
}

;;SETTER
static fn DatePicker_setWeekdayLabelField(DatePicker dp, u32 idx, Label lbl)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED || idx >= 7u)
        return;

    (*d).weekdayLabels[idx] = lbl;
}

;;GETTER
static DateCellSlot *DatePicker_cellMut(DatePicker dp, u32 idx)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED || idx >= DATE_PICKER_CELL_COUNT)
        return nullptr;

    return &(*d).cells[idx];
}

;;GETTER
static const DateCellSlot *DatePicker_cellConst(DatePicker dp, u32 idx)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED || idx >= DATE_PICKER_CELL_COUNT)
        return nullptr;

    return &(*d).cells[idx];
}

;;GETTER
static DatePicker DateCell_owner(const DateCellSlot *slot)
{
    if (!slot)
        return DatePicker_zero();

    return (*slot).owner;
}

;;GETTER
static Panel DateCell_panel(const DateCellSlot *slot)
{
    if (!slot)
        return Panel_zero();

    return (*slot).panel;
}

;;GETTER
static Label DateCell_label(const DateCellSlot *slot)
{
    if (!slot)
        return Label_zero();

    return (*slot).label;
}

;;GETTER
static i32 DateCell_day(const DateCellSlot *slot)
{
    if (!slot)
        return 0;

    return (*slot).day;
}

;;GETTER
static bool DateCell_weekend(const DateCellSlot *slot)
{
    if (!slot)
        return false;

    return (*slot).weekend;
}

;;SETTER
static fn DateCell_setDay(DateCellSlot *slot, i32 day)
{
    if (!slot)
        return;

    (*slot).day = day;
}

;;SETTER
static fn DateCell_initFields(DateCellSlot *slot, DatePicker owner,
                              Panel panel, Label label, u32 idx)
{
    if (!slot)
        return;

    (*slot).owner = owner;
    (*slot).panel = panel;
    (*slot).label = label;
    (*slot).day = 0;
    u32 col = idx % 7u;
    (*slot).weekend = (col == 0u || col == 6u);
    (*slot).index = idx;
}

;;GETTER
static i32 DatePicker_yearField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return 2026;

    return (*d).year;
}

;;GETTER
static i32 DatePicker_monthField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return 1;

    return (*d).month;
}

;;GETTER
static i32 DatePicker_dayField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return 1;

    return (*d).day;
}

;;SETTER
static fn DatePicker_setSelectedFields(DatePicker dp, i32 year, i32 month, i32 day)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return;

    (*d).year = year;
    (*d).month = month;
    (*d).day = day;
}

;;GETTER
static i32 DatePicker_viewYearField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return 2026;

    return (*d).viewYear;
}

;;GETTER
static i32 DatePicker_viewMonthField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return 1;

    return (*d).viewMonth;
}

;;SETTER
static fn DatePicker_setViewFields(DatePicker dp, i32 viewYear, i32 viewMonth)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return;

    (*d).viewYear = viewYear;
    (*d).viewMonth = viewMonth;
}

;;GETTER
static DatePickerChangeFn DatePicker_onChangeFnField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeCb;
}

;;GETTER
static any DatePicker_onChangeUdField(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).onChangeUd;
}

;;SETTER
static fn DatePicker_setOnChangeFields(DatePicker dp, DatePickerChangeFn cb, any userdata)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return;

    (*d).onChangeCb = cb;
    (*d).onChangeUd = userdata;
}

static string dateMonthName(i32 month)
{
    static string names[12] = {
        "January", "February", "March", "April",
        "May", "June", "July", "August",
        "September", "October", "November", "December"
    };
    if (month < 1 || month > 12)
        return "January";

    return names[month - 1];
}

static fn dateSyncVisuals(DatePicker dp)
{
    if (!dp.pointer)
        return;

    i32 vy = DatePicker_viewYearField(dp);
    i32 vm = DatePicker_viewMonthField(dp);
    i32 sy = DatePicker_yearField(dp);
    i32 sm = DatePicker_monthField(dp);
    i32 sd = DatePicker_dayField(dp);

    Label monthLbl = DatePicker_monthLabelField(dp);
    if (monthLbl.pointer) {
        utf8 buf[48];
        memset(buf, 0, sizeof(buf));
        snprintf(buf, sizeof(buf), "%s %d", dateMonthName(vm), vy);
        Label_setText(monthLbl, buf);
    }

    i32 startDow = DatePicker_weekday(vy, vm, 1);
    i32 dim = DatePicker_daysInMonth(vy, vm);

    for (u32 i = 0u; i < DATE_PICKER_CELL_COUNT; i++) {
        DateCellSlot *slot = DatePicker_cellMut(dp, i);
        Panel cellP = DateCell_panel(slot);
        Label cellL = DateCell_label(slot);
        if (!cellP.pointer || !cellL.pointer)
            continue;

        i32 d = (i32) i - startDow + 1;
        bool validDay = (d >= 1 && d <= dim);
        DateCell_setDay(slot, validDay ? d : 0);

        if (!validDay) {
            Label_setText(cellL, "");
            Panel_setBackground(cellP, ColorRGBA_pack(19u, 25u, 38u, 0u));
            Panel_setBorder(cellP, ColorRGBA_pack(0u, 0u, 0u, 0u), 0.0f);
            Panel_setEnabled(cellP, false);
            continue;
        }

        Panel_setEnabled(cellP, true);
        utf8 dbuf[8];
        memset(dbuf, 0, sizeof(dbuf));
        snprintf(dbuf, sizeof(dbuf), "%d", d);
        Label_setText(cellL, dbuf);

        f32 cw = Panel_width(cellP);
        f32 ch = Panel_height(cellP);
        f32 lw = Label_width(cellL);
        f32 lh = Label_height(cellL);
        Label_setOffset(cellL, (cw - lw) * 0.5f, (ch - lh) * 0.5f);

        bool isSel = (vy == sy && vm == sm && d == sd);
        bool isWeekend = DateCell_weekend(slot);
        bool hov = Panel_isHovered(cellP);

        if (isSel) {
            Panel_setBackground(cellP, ColorRGBA_pack(37u, 99u, 235u, 255u));
            Panel_setBorder(cellP, ColorRGBA_pack(96u, 165u, 250u, 255u), 1.5f);
            Label_setColor(cellL, ColorRGBA_pack(255u, 255u, 255u, 255u));
        } else if (hov) {
            Panel_setBackground(cellP, ColorRGBA_pack(40u, 52u, 78u, 255u));
            Panel_setBorder(cellP, ColorRGBA_pack(120u, 178u, 255u, 255u), 1.0f);
            Label_setColor(cellL, ColorRGBA_pack(236u, 244u, 255u, 255u));
        } else if (isWeekend) {
            Panel_setBackground(cellP, ColorRGBA_pack(24u, 32u, 48u, 255u));
            Panel_setBorder(cellP, ColorRGBA_pack(0u, 0u, 0u, 0u), 0.0f);
            Label_setColor(cellL, ColorRGBA_pack(148u, 178u, 224u, 255u));
        } else {
            Panel_setBackground(cellP, ColorRGBA_pack(28u, 36u, 54u, 255u));
            Panel_setBorder(cellP, ColorRGBA_pack(0u, 0u, 0u, 0u), 0.0f);
            Label_setColor(cellL, ColorRGBA_pack(226u, 236u, 255u, 255u));
        }
    }
}

static fn dateSyncLayout(DatePicker dp, f32 width, f32 height)
{
    if (!dp.pointer)
        return;

    f32 innerW = width - DATE_PICKER_PAD * 2.0f;
    if (innerW < 140.0f)
        innerW = 140.0f;

    Button prevBtn = DatePicker_prevBtnField(dp);
    Button nextBtn = DatePicker_nextBtnField(dp);
    Label monthLbl = DatePicker_monthLabelField(dp);

    if (prevBtn.pointer)
        Panel_setLocation(Button_panel(prevBtn), DATE_PICKER_PAD, DATE_PICKER_PAD);

    if (nextBtn.pointer)
        Panel_setLocation(Button_panel(nextBtn), width - DATE_PICKER_PAD - 28.0f, DATE_PICKER_PAD);

    if (monthLbl.pointer) {
        f32 lw = Label_width(monthLbl);
        f32 lh = Label_height(monthLbl);
        Label_setOffset(monthLbl, (width - lw) * 0.5f,
                        DATE_PICKER_PAD + (DATE_PICKER_HEADER_H - lh) * 0.5f);
    }

    f32 cellGap = 2.0f;
    f32 cellW = (innerW - cellGap * 6.0f) / 7.0f;
    if (cellW < 16.0f)
        cellW = 16.0f;

    f32 weekdayY = DATE_PICKER_PAD + DATE_PICKER_HEADER_H + 6.0f;
    for (u32 c = 0u; c < 7u; c++) {
        Label wl = DatePicker_weekdayLabelField(dp, c);
        if (!wl.pointer)
            continue;

        f32 lw = Label_width(wl);
        f32 cx = DATE_PICKER_PAD + (f32) c * (cellW + cellGap);
        Label_setOffset(wl, cx + (cellW - lw) * 0.5f, weekdayY);
    }

    f32 gridTop = weekdayY + DATE_PICKER_WEEKDAY_H + 4.0f;
    f32 availH = height - gridTop - DATE_PICKER_PAD;
    f32 cellH = (availH - cellGap * 5.0f) / 6.0f;
    if (cellH < 18.0f)
        cellH = 18.0f;

    for (u32 i = 0u; i < DATE_PICKER_CELL_COUNT; i++) {
        const DateCellSlot *slot = DatePicker_cellConst(dp, i);
        Panel cellP = DateCell_panel(slot);
        Label cellL = DateCell_label(slot);
        if (!cellP.pointer)
            continue;

        u32 row = i / 7u;
        u32 col = i % 7u;
        f32 cx = DATE_PICKER_PAD + (f32) col * (cellW + cellGap);
        f32 cy = gridTop + (f32) row * (cellH + cellGap);
        Panel_setLocation(cellP, cx, cy);
        Panel_setSize(cellP, cellW, cellH);

        if (cellL.pointer) {
            f32 lw = Label_width(cellL);
            f32 lh = Label_height(cellL);
            Label_setOffset(cellL, (cellW - lw) * 0.5f, (cellH - lh) * 0.5f);
        }
    }

    dateSyncVisuals(dp);
}

static fn dateApplySelection(DatePicker dp, i32 year, i32 month, i32 day, bool fireChange)
{
    if (!dp.pointer)
        return;

    i32 y = year < 1 ? 1 : (year > 9999 ? 9999 : year);
    i32 m = month < 1 ? 1 : (month > 12 ? 12 : month);
    i32 dim = DatePicker_daysInMonth(y, m);
    i32 d = day < 1 ? 1 : (day > dim ? dim : day);

    bool changed = (y != DatePicker_yearField(dp) ||
                    m != DatePicker_monthField(dp) ||
                    d != DatePicker_dayField(dp));

    DatePicker_setSelectedFields(dp, y, m, d);
    DatePicker_setViewFields(dp, y, m);
    dateSyncVisuals(dp);

    Panel p = DatePicker_panel(dp);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    dateSyncLayout(dp, w, h);

    if (fireChange && changed) {
        DatePickerChangeFn cb = DatePicker_onChangeFnField(dp);
        if (cb)
            cb(dp, y, m, d, DatePicker_onChangeUdField(dp));
    }
}

static fn dateOnPrevClick([[maybe_unused]] Button btn, any ud)
{
    DatePicker _h = DatePicker_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (DatePickerData*) ud;
    DatePicker_prevMonth(_h);
}

static fn dateOnNextClick([[maybe_unused]] Button btn, any ud)
{
    DatePicker _h = DatePicker_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (DatePickerData*) ud;
    DatePicker_nextMonth(_h);
}

static fn dateOnCellHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    DateCellSlot *slot = (DateCellSlot*) ud;
    DatePicker dp = DateCell_owner(slot);
    if (dp.pointer)
        dateSyncVisuals(dp);
}

static fn dateOnCellRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    DateCellSlot *slot = (DateCellSlot*) ud;
    DatePicker dp = DateCell_owner(slot);
    i32 day = DateCell_day(slot);
    if (!dp.pointer || !panel.pointer || day <= 0)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside)
        dateApplySelection(dp, DatePicker_viewYearField(dp), DatePicker_viewMonthField(dp), day, true);
}

static fn dateOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    DatePicker dp = DatePicker_zero();
    dp.id = TYPE_BYTE_ARRAY;
    dp.pointer = (DatePickerData*) ud;
    if (!dp.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    dateSyncLayout(dp, resolvedRect.width, resolvedRect.height);
}

static DatePicker DatePicker_init(f32 width, f32 height)
{
    DatePickerData *d = (DatePickerData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(DatePickerData));
    if (!d)
        return DatePicker_zero();

    memset(d, 0, sizeof(DatePickerData));
    DatePicker dp = DatePicker_zero();
    dp.id = TYPE_BYTE_ARRAY;
    dp.pointer = d;
    f32 w = width > 0.0f ? width : DATE_PICKER_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : DATE_PICKER_DEFAULT_HEIGHT;
    Panel p = DatePicker_baseMut(dp);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), dp.pointer);
        return DatePicker_zero();
    }

    Button prevBtn = Button("<", 28.0f, DATE_PICKER_HEADER_H);
    Button nextBtn = Button(">", 28.0f, DATE_PICKER_HEADER_H);
    Label monthLbl = Label("November 2026", ColorRGBA_pack(236u, 244u, 255u, 255u));
    if (!prevBtn.pointer || !nextBtn.pointer || !monthLbl.pointer) {
        Label_destroy(&monthLbl);
        Button_destroy(&nextBtn);
        Button_destroy(&prevBtn);
        Panel_destroy(&p);
        return DatePicker_zero();
    }

    Label_setFontSize(monthLbl, 13.0f);
    Label_setBold(monthLbl, true);
    Button_onClick(prevBtn, dateOnPrevClick, dp.pointer);
    Button_onClick(nextBtn, dateOnNextClick, dp.pointer);

    Panel_add(p, Button_panel(prevBtn));
    Panel_add(p, Button_panel(nextBtn));
    Panel_addLabel(p, monthLbl);
    DatePicker_setHeaderFields(dp, prevBtn, nextBtn, monthLbl);

    static string dayNames[7] = { "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa" };
    for (u32 c = 0u; c < 7u; c++) {
        u32 wColor = (c == 0u || c == 6u)
            ? ColorRGBA_pack(134u, 168u, 222u, 255u)
            : ColorRGBA_pack(148u, 163u, 184u, 255u);
        Label wl = Label(dayNames[c], wColor);
        if (wl.pointer) {
            Label_setFontSize(wl, 11.0f);
            Panel_addLabel(p, wl);
        }
        DatePicker_setWeekdayLabelField(dp, c, wl);
    }

    for (u32 i = 0u; i < DATE_PICKER_CELL_COUNT; i++) {
        Panel cellP = Panel(32.0f, 26.0f);
        Label cellL = Label("", ColorRGBA_pack(226u, 236u, 255u, 255u));
        DateCellSlot *slot = DatePicker_cellMut(dp, i);
        if (cellP.pointer && cellL.pointer) {
            Panel_setRadius(cellP, 6.0f);
            Label_setFontSize(cellL, 12.0f);
            Panel_addLabel(cellP, cellL);
            Panel_add(p, cellP);
            DateCell_initFields(slot, dp, cellP, cellL, i);
            Panel_onHover(cellP, dateOnCellHover, slot);
            Panel_onRelease(cellP, dateOnCellRelease, slot);
        } else {
            Label_destroy(&cellL);
            Panel_destroy(&cellP);
        }
    }

    Panel_setBackground(p, ColorRGBA_pack(19u, 25u, 38u, 255u));
    Panel_setBorder(p, ColorRGBA_pack(56u, 72u, 104u, 255u), 1.0f);
    Panel_setRadius(p, 10.0f);
    Panel_setClipsChildren(p, true);
    Panel_setOnLayout(p, dateOnLayout, dp.pointer);

    DatePicker_setSelectedFields(dp, 2026, 11, 27);
    DatePicker_setViewFields(dp, 2026, 11);
    dateSyncLayout(dp, w, h);
    return dp;
}

;;CONSTRUCTOR
DatePicker DatePicker_0()
{
    return DatePicker_init(DATE_PICKER_DEFAULT_WIDTH, DATE_PICKER_DEFAULT_HEIGHT);
}

;;CONSTRUCTOR
DatePicker DatePicker_2(f32 width, f32 height)
{
    return DatePicker_init(width, height);
}

;;DECONSTRUCT
fn DatePicker_destroy(DatePicker *dp)
{
    if (!dp)
        return;

    Panel p = DatePicker_panel(*dp);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel DatePicker_panel(DatePicker dp)
{
    DatePickerData *d = dp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = dp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

bool DatePicker_isLeapYear(i32 year)
{
    if (year <= 0)
        return false;

    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

i32 DatePicker_daysInMonth(i32 year, i32 month)
{
    static const i32 days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12)
        return 30;

    if (month == 2 && DatePicker_isLeapYear(year))
        return 29;

    return days[month - 1];
}

i32 DatePicker_weekday(i32 year, i32 month, i32 day)
{
    static const i32 t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    i32 y = year < 1 ? 1 : year;
    i32 m = month < 1 ? 1 : (month > 12 ? 12 : month);
    i32 d = day < 1 ? 1 : day;
    if (m < 3)
        y = y - 1;

    i32 dow = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
    if (dow < 0)
        dow += 7;

    return dow;
}

fn DatePicker_setDate(DatePicker dp, i32 year, i32 month, i32 day)
{
    dateApplySelection(dp, year, month, day, false);
}

i32 DatePicker_year(DatePicker dp)
{
    return DatePicker_yearField(dp);
}

i32 DatePicker_month(DatePicker dp)
{
    return DatePicker_monthField(dp);
}

i32 DatePicker_day(DatePicker dp)
{
    return DatePicker_dayField(dp);
}

i32 DatePicker_viewYear(DatePicker dp)
{
    return DatePicker_viewYearField(dp);
}

i32 DatePicker_viewMonth(DatePicker dp)
{
    return DatePicker_viewMonthField(dp);
}

fn DatePicker_prevMonth(DatePicker dp)
{
    if (!dp.pointer)
        return;

    i32 vy = DatePicker_viewYearField(dp);
    i32 vm = DatePicker_viewMonthField(dp) - 1;
    if (vm < 1) {
        if (vy > 1) {
            vy = vy - 1;
            vm = 12;
        } else {
            vm = 1;
        }
    }

    DatePicker_setViewFields(dp, vy, vm);
    Panel p = DatePicker_panel(dp);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    dateSyncLayout(dp, w, h);
}

fn DatePicker_nextMonth(DatePicker dp)
{
    if (!dp.pointer)
        return;

    i32 vy = DatePicker_viewYearField(dp);
    i32 vm = DatePicker_viewMonthField(dp) + 1;
    if (vm > 12) {
        if (vy < 9999) {
            vy = vy + 1;
            vm = 1;
        } else {
            vm = 12;
        }
    }

    DatePicker_setViewFields(dp, vy, vm);
    Panel p = DatePicker_panel(dp);
    Rect r = Panel_resolvedRect(p);
    f32 w = r.width > 0.0f ? r.width : Panel_width(p);
    f32 h = r.height > 0.0f ? r.height : Panel_height(p);
    dateSyncLayout(dp, w, h);
}

bool DatePicker_formatIso(DatePicker dp, utf8 *buf, bytes cap)
{
    if (!buf || cap == 0u)
        return false;

    buf[0] = 0;
    if (!dp.pointer || cap < 11u)
        return false;

    i32 written = snprintf(buf, cap, "%04d-%02d-%02d",
                           DatePicker_yearField(dp),
                           DatePicker_monthField(dp),
                           DatePicker_dayField(dp));
    return written >= 10 && (bytes) written < cap;
}

fn DatePicker_onChange(DatePicker dp, DatePickerChangeFn callback, any userdata)
{
    DatePicker_setOnChangeFields(dp, callback, userdata);
}
