#include "vex.h"
#include "pages/toggles_pickers/toggles_pickers_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TogglesPickersPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing tri-state Checkboxes, animated
 * Switches, RadioGroup, segmented ToggleGroup, dual-thumb RangeSlider, rotary
 * Knob, ScrollBar synced to an embedded ScrollPanel, HSVA ColorPicker with
 * ColorSwatch presets, monthly DatePicker, ColorDialog, and FileDialog.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TogglesPickersPage (test/pages/toggles_pickers/toggles_pickers_page.c)
 * ============================================================================
 * Scrollable column hosting four cards: selection controls, range/dial/scroll
 * controls, interactive ColorPicker + Swatches + DatePicker, and modal dialog
 * launchers with live readout.
 *
 * --FIELDS-------------------------------
 * private  Panel root        owns Panel tree, 1:1
 * private  FlexPanel flow        borrows vertical FlexPanel child, 1:1
 * private  Frame frame       borrows host Frame for ColorDialog, 1:1
 * private  Checkbox cbChecked   borrows checked Checkbox child, 1:1
 * private  Checkbox cbMixed     borrows indeterminate Checkbox child, 1:1
 * private  Checkbox cbUnchecked borrows unchecked Checkbox child, 1:1
 * private  Switch swPrimary   borrows primary Switch child, 1:1
 * private  Switch swSecondary borrows secondary Switch child, 1:1
 * private  RadioGroup radioGroup  borrows RadioGroup child, 1:1
 * private  ToggleGroup toggleGroup borrows ToggleGroup child, 1:1
 * private  RangeSlider rangeSlider borrows RangeSlider child, 1:1
 * private  Knob knob        borrows rotary Knob child, 1:1
 * private  ScrollPanel miniScroll  borrows embedded ScrollPanel child, 1:1
 * private  ScrollBar scrollBar   borrows synced ScrollBar child, 1:1
 * private  ColorPicker colorPicker borrows HSVA ColorPicker child, 1:1
 * private  ColorSwatch swatches[]  borrows 6 preset ColorSwatch children, 1:N
 * private  DatePicker datePicker  borrows monthly DatePicker child, 1:1
 * private  ColorDialog colorDlg    owns ColorDialog (non-child), 1:1
 * private  FileDialog fileDlg     owns FileDialog (non-child), 1:1
 * private  Label readout     borrows readout Label child, 1:1
 * private  utf8         readoutBuf[] formatted readout buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   TogglesPickersPage_3(...)       builds the Toggles & Pickers exhibit
 *
 * --FUNCTIONS----------------------------
 * public   TogglesPickersPage_destroy(...) frees dialogs, page, unmounted root
 * public   TogglesPickersPage_panel(...)   returns root Panel  public   TogglesPickersPage_bindFrame(...) binds Frame for ColorDialog  private  tpSyncStatus(...)               writes status string to readout
 * private  addCardLabel(...)               adds styled caption Label  private  makeTpBtn(...)                  builds compact action Button  private  onCheckboxChange(...)           handles Checkbox tri-state click
 * private  onSwitchChange(...)             handles Switch toggle
 * private  onRadioChange(...)              handles RadioGroup selection
 * private  onToggleChange(...)             handles ToggleGroup button press
 * private  onRangeChange(...)              handles dual-thumb RangeSlider drag
 * private  onKnobChange(...)               handles rotary Knob drag/scroll
 * private  onScrollBarChange(...)          handles synced ScrollBar change
 * private  onColorPickerChange(...)        handles ColorPicker HSVA update
 * private  onSwatchClick(...)              applies clicked ColorSwatch preset
 * private  onDateChange(...)               handles DatePicker selection
 * private  onColorDialogApply(...)         applies ColorDialog color selection
 * private  onColorDialogCancel(...)        reports ColorDialog cancel
 * private  onOpenColorDialog(...)          presents ColorDialog inside Frame  private  onFileDialogSelect(...)         reports FileDialog selected path
 * private  onOpenFileDialog(...)           opens native/headless FileDialog 
 * --GETTERS------------------------------
 * private  tpGetRoot(...)                  borrows root Panel  private  tpGetFrame(...)                 borrows host Frame  private  tpGetColorPicker(...)           borrows ColorPicker  private  tpGetSwatch(...)                borrows preset ColorSwatch  private  tpGetColorDialog(...)           borrows owned ColorDialog  private  tpGetFileDialog(...)            borrows owned FileDialog  private  tpGetReadout(...)               borrows readout Label  private  tpGetBuf(...)                   borrows readoutBuf
 *
 * --SETTERS------------------------------
 * private  tpSetRoot(...)                  stores root Panel  private  tpSetFlow(...)                  stores flow FlexPanel  private  tpSetFrame(...)                 stores host Frame  private  tpSetCheckboxes(...)            stores 3 Checkbox pointers
 * private  tpSetSwitches(...)              stores 2 Switch pointers
 * private  tpSetRadioGroup(...)            stores RadioGroup  private  tpSetToggleGroup(...)           stores ToggleGroup  private  tpSetRangeSlider(...)           stores RangeSlider  private  tpSetKnob(...)                  stores Knob  private  tpSetScrollSync(...)            stores ScrollPanel & ScrollBar  private  tpSetColorPicker(...)           stores ColorPicker  private  tpSetSwatch(...)                stores preset ColorSwatch at index
 * private  tpSetDatePicker(...)            stores DatePicker  private  tpSetColorDialog(...)           stores owned ColorDialog  private  tpSetFileDialog(...)            stores owned FileDialog  private  tpSetReadout(...)               stores readout Label  ============================================================================
 */

;;GETTER
static Panel tpGetRoot(const TogglesPickersPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn tpSetRoot(TogglesPickersPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn tpSetFlow(TogglesPickersPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Frame tpGetFrame(const TogglesPickersPage *p)
{
    if (!p)
        return Frame_zero();

    return (*p).frame;
}

;;SETTER
static fn tpSetFrame(TogglesPickersPage *p, Frame frame)
{
    if (!p)
        return;

    (*p).frame = frame;
}

;;SETTER
static fn tpSetCheckboxes(TogglesPickersPage *p, Checkbox a, Checkbox b, Checkbox c)
{
    if (!p)
        return;

    (*p).cbChecked = a;
    (*p).cbMixed = b;
    (*p).cbUnchecked = c;
}

;;SETTER
static fn tpSetSwitches(TogglesPickersPage *p, Switch a, Switch b)
{
    if (!p)
        return;

    (*p).swPrimary = a;
    (*p).swSecondary = b;
}

;;SETTER
static fn tpSetRadioGroup(TogglesPickersPage *p, RadioGroup rg)
{
    if (!p)
        return;

    (*p).radioGroup = rg;
}

;;SETTER
static fn tpSetToggleGroup(TogglesPickersPage *p, ToggleGroup tg)
{
    if (!p)
        return;

    (*p).toggleGroup = tg;
}

;;SETTER
static fn tpSetRangeSlider(TogglesPickersPage *p, RangeSlider rs)
{
    if (!p)
        return;

    (*p).rangeSlider = rs;
}

;;SETTER
static fn tpSetKnob(TogglesPickersPage *p, Knob k)
{
    if (!p)
        return;

    (*p).knob = k;
}

;;SETTER
static fn tpSetScrollSync(TogglesPickersPage *p, ScrollPanel sp, ScrollBar sb)
{
    if (!p)
        return;

    (*p).miniScroll = sp;
    (*p).scrollBar = sb;
}

;;GETTER
static ColorPicker tpGetColorPicker(const TogglesPickersPage *p)
{
    if (!p)
        return ColorPicker_zero();

    return (*p).colorPicker;
}

;;SETTER
static fn tpSetColorPicker(TogglesPickersPage *p, ColorPicker cp)
{
    if (!p)
        return;

    (*p).colorPicker = cp;
}

;;GETTER
static ColorSwatch tpGetSwatch(const TogglesPickersPage *p, u32 idx)
{
    if (!p || idx >= 6u)
        return ColorSwatch_zero();

    return (*p).swatches[idx];
}

;;SETTER
static fn tpSetSwatch(TogglesPickersPage *p, u32 idx, ColorSwatch sw)
{
    if (!p || idx >= 6u)
        return;

    (*p).swatches[idx] = sw;
}

;;SETTER
static fn tpSetDatePicker(TogglesPickersPage *p, DatePicker dp)
{
    if (!p)
        return;

    (*p).datePicker = dp;
}

;;GETTER
static ColorDialog tpGetColorDialog(const TogglesPickersPage *p)
{
    if (!p)
        return ColorDialog_zero();

    return (*p).colorDlg;
}

;;SETTER
static fn tpSetColorDialog(TogglesPickersPage *p, ColorDialog cd)
{
    if (!p)
        return;

    (*p).colorDlg = cd;
}

;;GETTER
static FileDialog tpGetFileDialog(const TogglesPickersPage *p)
{
    if (!p)
        return FileDialog_zero();

    return (*p).fileDlg;
}

;;SETTER
static fn tpSetFileDialog(TogglesPickersPage *p, FileDialog fd)
{
    if (!p)
        return;

    (*p).fileDlg = fd;
}

;;GETTER
static Label tpGetReadout(const TogglesPickersPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn tpSetReadout(TogglesPickersPage *p, Label label)
{
    if (!p)
        return;

    (*p).readout = label;
}

;;GETTER
static utf8 *tpGetBuf(TogglesPickersPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn tpSyncStatus(TogglesPickersPage *p, string msg)
{
    if (!p)
        return;

    Label ro = tpGetReadout(p);
    utf8 *buf = tpGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 256u, "%s", msg ? msg : "");
        Label_setText(ro, buf);
    }
}

static fn addCardLabel(Panel parent, string text, f32 x, f32 y)
{
    if (!parent.pointer || !text)
        return;

    Label lbl = Label(text, ColorRGBA_pack(190u, 215u, 250u, 255u));
    if (!lbl.pointer)
        return;

    Label_setFont(lbl, "Helvetica Neue", 15.0f, true);
    Label_setOffset(lbl, x, y);
    Panel_addLabel(parent, lbl);
}

static Button makeTpBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, 210.0f, 38.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Helvetica Neue", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static fn onCheckboxChange(Checkbox cb, CheckState state, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    string name = Checkbox_text(cb);
    string sStr = "UNCHECKED";
    if (state == CHECK_CHECKED)
        sStr = "CHECKED";
    else if (state == CHECK_INDETERMINATE)
        sStr = "INDETERMINATE";

    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Checkbox \"%s\" = %s", name ? name : "", sStr);
    tpSyncStatus(p, msg);
}

static fn onSwitchChange(Switch sw, bool on, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    string name = Switch_text(sw);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Switch \"%s\" = %s", name ? name : "", on ? "ON" : "OFF");
    tpSyncStatus(p, msg);
}

static fn onRadioChange(RadioGroup rg, i32 index, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    string item = index >= 0 ? RadioGroup_itemLabel(rg, (u32) index) : "(none)";
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "RadioGroup selected[%d]: %s", index, item ? item : "");
    tpSyncStatus(p, msg);
}

static fn onToggleChange(ToggleGroup tg, i32 index, bool selected, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    string opt = index >= 0 ? ToggleGroup_optionLabel(tg, (u32) index) : "";
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "ToggleGroup \"%s\" = %s",
             opt ? opt : "", selected ? "active" : "off");
    tpSyncStatus(p, msg);
}

static fn onRangeChange([[maybe_unused]] RangeSlider rs, f32 lo, f32 hi, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "RangeSlider interval: [%.1f, %.1f]", (d64) lo, (d64) hi);
    tpSyncStatus(p, msg);
}

static fn onKnobChange([[maybe_unused]] Knob knob, f32 value, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Rotary Knob value: %.1f", (d64) value);
    tpSyncStatus(p, msg);
}

static fn onScrollBarChange([[maybe_unused]] ScrollBar sb, f32 offset, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "Synced ScrollBar offset = %.1f px", (d64) offset);
    tpSyncStatus(p, msg);
}

static fn onColorPickerChange(ColorPicker cp, u32 rgba, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    string hex = ColorPicker_hex(cp);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "ColorPicker HSVA updated: %s (0x%08X)", hex ? hex : "", rgba);
    tpSyncStatus(p, msg);
}

static fn onSwatchClick(ColorSwatch sw, u32 rgba, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    for (u32 i = 0u; i < 6u; i++) {
        ColorSwatch item = tpGetSwatch(p, i);
        if (item.pointer)
            ColorSwatch_setSelected(item, item.pointer == sw.pointer);
    }

    ColorPicker cp = tpGetColorPicker(p);
    if (cp.pointer)
        ColorPicker_setRGBA(cp, rgba);

    utf8 msg[256];
    snprintf(msg, sizeof(msg), "ColorSwatch preset applied: 0x%08X", rgba);
    tpSyncStatus(p, msg);
}

static fn onDateChange(DatePicker dp, [[maybe_unused]] i32 year,
                       [[maybe_unused]] i32 month, [[maybe_unused]] i32 day, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    utf8 iso[32];
    if (!DatePicker_formatIso(dp, iso, sizeof(iso)))
        snprintf(iso, sizeof(iso), "0000-00-00");

    utf8 msg[256];
    snprintf(msg, sizeof(msg), "DatePicker ISO-8601 date: %s", iso);
    tpSyncStatus(p, msg);
}

static fn onColorDialogApply([[maybe_unused]] ColorDialog cd, u32 rgba, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    ColorPicker cp = tpGetColorPicker(p);
    if (cp.pointer)
        ColorPicker_setRGBA(cp, rgba);

    utf8 msg[256];
    snprintf(msg, sizeof(msg), "ColorDialog applied RGBA 0x%08X", rgba);
    tpSyncStatus(p, msg);
}

static fn onColorDialogCancel([[maybe_unused]] ColorDialog cd, any ud)
{
    tpSyncStatus((TogglesPickersPage*) ud, "ColorDialog cancelled");
}

static fn onOpenColorDialog([[maybe_unused]] Button b, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    Frame f = tpGetFrame(p);
    if (!f.pointer) {
        tpSyncStatus(p, "Frame not bound yet for ColorDialog");
        return;
    }

    ColorDialog cd = tpGetColorDialog(p);
    ColorPicker cp = tpGetColorPicker(p);
    if (cd.pointer && cp.pointer)
        ColorDialog_setColor(cd, ColorPicker_rgba(cp));

    if (cd.pointer && ColorDialog_show(cd, f))
        tpSyncStatus(p, "Opened modal ColorDialog");
}

static fn onFileDialogSelect([[maybe_unused]] FileDialog fd, string path, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "FileDialog selected: %s", path ? path : "");
    tpSyncStatus(p, msg);
}

static fn onOpenFileDialog([[maybe_unused]] Button b, any ud)
{
    TogglesPickersPage *p = (TogglesPickersPage*) ud;
    FileDialog fd = tpGetFileDialog(p);
    if (!fd.pointer)
        return;

    if (!FileDialog_show(fd))
        tpSyncStatus(p, "FileDialog cancelled or headless without mock path");
}

;;CONSTRUCTOR
TogglesPickersPage *TogglesPickersPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    TogglesPickersPage *page = (TogglesPickersPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TogglesPickersPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TogglesPickersPage));

    f32 pageH = height > 1120.0f ? height : 1120.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_toggles_pickers");
    tpSetRoot(page, root);
    tpSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Toggles, Dials & Pickers",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Tri-state Checkboxes, animated Switches, RadioGroup, ToggleGroup, RangeSlider, Knob, ScrollBar, Color & Date Pickers",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel roBar = Panel(innerW, 46.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Toggle switches, drag the dual-thumb range or knob, pick colors/dates, or open a dialog",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 13.0f);
            Panel_addLabel(roBar, ro);
            tpSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Panel boolCard = Panel(innerW, 224.0f);
    if (boolCard.pointer) {
        Panel_setRadius(boolCard, 6.0f);
        Panel_setBackground(boolCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(boolCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addCardLabel(boolCard, "Tri-State Checkboxes & Animated Switches", 18.0f, 14.0f);

        Checkbox cb1 = Checkbox("Checked Option");
        Checkbox cb2 = Checkbox("Indeterminate Mixed");
        Checkbox cb3 = Checkbox("Unchecked Option");
        if (cb1.pointer) {
            Panel_setLocation(Checkbox_panel(cb1), 18.0f, 48.0f);
            Checkbox_setState(cb1, CHECK_CHECKED);
            Checkbox_onChange(cb1, onCheckboxChange, page);
            Panel_add(boolCard, cb1);
        }
        if (cb2.pointer) {
            Panel_setLocation(Checkbox_panel(cb2), 18.0f, 82.0f);
            Checkbox_setState(cb2, CHECK_INDETERMINATE);
            Checkbox_onChange(cb2, onCheckboxChange, page);
            Panel_add(boolCard, cb2);
        }
        if (cb3.pointer) {
            Panel_setLocation(Checkbox_panel(cb3), 18.0f, 116.0f);
            Checkbox_setState(cb3, CHECK_UNCHECKED);
            Checkbox_onChange(cb3, onCheckboxChange, page);
            Panel_add(boolCard, cb3);
        }
        tpSetCheckboxes(page, cb1, cb2, cb3);

        Switch sw1 = Switch("GPU Filtering");
        Switch sw2 = Switch("Snap to Grid");
        if (sw1.pointer) {
            Panel_setLocation(Switch_panel(sw1), 24.0f, 152.0f);
            Switch_setOn(sw1, true);
            Switch_onChange(sw1, onSwitchChange, page);
            Panel_add(boolCard, sw1);
        }
        if (sw2.pointer) {
            Panel_setLocation(Switch_panel(sw2), 210.0f, 152.0f);
            Switch_setOn(sw2, false);
            Switch_onChange(sw2, onSwitchChange, page);
            Panel_add(boolCard, sw2);
        }
        tpSetSwitches(page, sw1, sw2);

        f32 rightColX = innerW * 0.48f;
        addCardLabel(boolCard, "RadioGroup & Segmented ToggleGroup", rightColX, 14.0f);

        RadioGroup rg = RadioGroup(innerW - rightColX - 20.0f, 114.0f);
        if (rg.pointer) {
            Panel_setStickiness(RadioGroup_panel(rg), true, true, false, false);
            Panel_setPaddingEdges(RadioGroup_panel(rg), 0.0f, 20.0f, 0.0f, rightColX);
            Panel_setLocation(RadioGroup_panel(rg), 0.0f, 44.0f);
            RadioGroup_addItem(rg, "Metal Backend (Apple Silicon)");
            RadioGroup_addItem(rg, "Vulkan 1.3 Cross-Platform");
            RadioGroup_addItem(rg, "Software Reference Raster");
            RadioGroup_setSelectedIndex(rg, 0);
            RadioGroup_onChange(rg, onRadioChange, page);
            Panel_add(boolCard, rg);
            tpSetRadioGroup(page, rg);
        }

        ToggleGroup tg = ToggleGroup(innerW - rightColX - 20.0f, 38.0f);
        if (tg.pointer) {
            Panel_setStickiness(ToggleGroup_panel(tg), true, true, false, false);
            Panel_setPaddingEdges(ToggleGroup_panel(tg), 0.0f, 20.0f, 0.0f, rightColX);
            Panel_setLocation(ToggleGroup_panel(tg), 0.0f, 170.0f);
            ToggleGroup_addOption(tg, "Day");
            ToggleGroup_addOption(tg, "Week");
            ToggleGroup_addOption(tg, "Month");
            ToggleGroup_addOption(tg, "Year");
            ToggleGroup_setSelected(tg, 1u, true);
            ToggleGroup_onChange(tg, onToggleChange, page);
            Panel_add(boolCard, tg);
            tpSetToggleGroup(page, tg);
        }

        FlexPanel_add(flow, boolCard);
    }

    Panel dialCard = Panel(innerW, 212.0f);
    if (dialCard.pointer) {
        Panel_setRadius(dialCard, 6.0f);
        Panel_setBackground(dialCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(dialCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addCardLabel(dialCard, "Dual-Thumb RangeSlider & Rotary Knob", 18.0f, 14.0f);

        RangeSlider rs = RangeSlider(300.0f, 24.0f);
        if (rs.pointer) {
            Panel_setLocation(RangeSlider_panel(rs), 18.0f, 54.0f);
            RangeSlider_setRange(rs, 0.0f, 100.0f);
            RangeSlider_setValues(rs, 20.0f, 75.0f);
            RangeSlider_onChange(rs, onRangeChange, page);
            Panel_add(dialCard, rs);
            tpSetRangeSlider(page, rs);
        }

        Knob knob = Knob(88.0f);
        if (knob.pointer) {
            Panel_setLocation(Knob_panel(knob), 110.0f, 100.0f);
            Knob_setRange(knob, 0.0f, 100.0f);
            Knob_setValue(knob, 64.0f);
            Knob_onChange(knob, onKnobChange, page);
            Panel_add(dialCard, knob);
            tpSetKnob(page, knob);
        }

        f32 scrollColX = innerW * 0.48f;
        addCardLabel(dialCard, "ScrollBar Synced with Mini ScrollPanel", scrollColX, 14.0f);

        f32 boxW = innerW - scrollColX - 42.0f;
        ScrollPanel mini = ScrollPanel(boxW, 146.0f);
        ScrollBar sb = ScrollBar(SCROLLBAR_VERTICAL, 14.0f, 146.0f);
        if (mini.pointer) {
            Panel_setStickiness(ScrollPanel_panel(mini), true, true, false, false);
            Panel_setPaddingEdges(ScrollPanel_panel(mini), 0.0f, 42.0f, 0.0f, scrollColX);
            Panel_setLocation(ScrollPanel_panel(mini), 0.0f, 46.0f);
            Panel_setRadius(mini, 8.0f);
            Panel_setBackground(mini, ColorRGBA_pack(13u, 18u, 30u, 255u));
            Panel_setBorder(mini, ColorRGBA_pack(50u, 68u, 102u, 255u), 1.0f);
            ScrollPanel_setFitWidth(mini, true);
            ScrollPanel_setContentSize(mini, boxW - 12.0f, 360.0f);

            Panel content = ScrollPanel_content(mini);
            if (content.pointer) {
                for (u32 i = 0u; i < 8u; i++) {
                    Panel row = Panel(boxW - 28.0f, 34.0f);
                    if (!row.pointer)
                        continue;

                    Panel_setStickiness(row, true, true, false, false);
                    Panel_setPaddingEdges(row, 0.0f, 8.0f, 0.0f, 8.0f);
                    Panel_setLocation(row, 0.0f, 8.0f + (f32) i * 42.0f);
                    Panel_setRadius(row, 6.0f);
                    Panel_setBackground(row, ColorRGBA_pack(24u, 34u, 54u, 255u));
                    utf8 txt[48];
                    snprintf(txt, sizeof(txt), "Synced Scroll Row #%u", i + 1u);
                    Label rl = Label(txt, ColorRGBA_pack(216u, 232u, 255u, 255u));
                    if (rl.pointer) {
                        Label_setFont(rl, "Menlo", 13.0f, false);
                        Label_setOffset(rl, 12.0f, 8.0f);
                        Panel_addLabel(row, rl);
                    }
                    Panel_add(content, row);
                }
            }
            Panel_add(dialCard, mini);
        }

        if (sb.pointer) {
            Panel_setAnchor(ScrollBar_panel(sb), PART_TOP_RIGHT);
            Panel_setPivot(ScrollBar_panel(sb), PART_TOP_RIGHT);
            Panel_setLocation(ScrollBar_panel(sb), -20.0f, 46.0f);
            ScrollBar_bindScrollPanel(sb, mini);
            ScrollBar_onChange(sb, onScrollBarChange, page);
            Panel_add(dialCard, sb);
        }
        tpSetScrollSync(page, mini, sb);

        FlexPanel_add(flow, dialCard);
    }

    Panel pickCard = Panel(innerW, 386.0f);
    if (pickCard.pointer) {
        Panel_setRadius(pickCard, 6.0f);
        Panel_setBackground(pickCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(pickCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addCardLabel(pickCard, "HSVA ColorPicker & ColorSwatch Presets", 18.0f, 14.0f);

        ColorPicker cp = ColorPicker(350.0f, 276.0f);
        if (cp.pointer) {
            Panel_setLocation(ColorPicker_panel(cp), 18.0f, 44.0f);
            ColorPicker_setRGBA(cp, 0x38BDF8FFu);
            ColorPicker_onChange(cp, onColorPickerChange, page);
            Panel_add(pickCard, cp);
            tpSetColorPicker(page, cp);
        }

        static const u32 presetColors[6] = {
            0x38BDF8FFu, 0x34D399FFu, 0xA78BFAFFu,
            0xF472B6FFu, 0xFBBF24FFu, 0xF43F5EFFu
        };
        for (u32 i = 0u; i < 6u; i++) {
            ColorSwatch sw = ColorSwatch(presetColors[i], 32.0f);
            if (sw.pointer) {
                Panel_setLocation(ColorSwatch_panel(sw), 18.0f + (f32) i * 42.0f, 334.0f);
                if (i == 0u)
                    ColorSwatch_setSelected(sw, true);
                ColorSwatch_onClick(sw, onSwatchClick, page);
                Panel_add(pickCard, sw);
                tpSetSwatch(page, i, sw);
            }
        }

        f32 dateX = 410.0f;
        addCardLabel(pickCard, "Interactive Monthly DatePicker", dateX, 14.0f);
        DatePicker dp = DatePicker(innerW - dateX - 20.0f, 286.0f);
        if (dp.pointer) {
            Panel_setStickiness(DatePicker_panel(dp), true, true, false, false);
            Panel_setPaddingEdges(DatePicker_panel(dp), 0.0f, 20.0f, 0.0f, dateX);
            Panel_setLocation(DatePicker_panel(dp), 0.0f, 44.0f);
            DatePicker_setDate(dp, 2026, 11, 27);
            DatePicker_onChange(dp, onDateChange, page);
            Panel_add(pickCard, dp);
            tpSetDatePicker(page, dp);
        }

        FlexPanel_add(flow, pickCard);
    }

    ColorDialog cd = ColorDialog("Choose Accent Color", 0x38BDF8FFu);
    if (cd.pointer) {
        ColorDialog_setMode(cd, DIALOG_MODE_IN_FRAME);
        ColorDialog_setModal(cd, true);
        ColorDialog_onApply(cd, onColorDialogApply, page);
        ColorDialog_onCancel(cd, onColorDialogCancel, page);
        tpSetColorDialog(page, cd);
    }

    FileDialog fd = FileDialog(FILE_DIALOG_OPEN, "Choose Workspace Asset");
    if (fd.pointer) {
        FileDialog_setFilterExt(fd, "png");
        FileDialog_onSelect(fd, onFileDialogSelect, page);
        tpSetFileDialog(page, fd);
    }

    Panel dlgCard = Panel(innerW, 82.0f);
    if (dlgCard.pointer) {
        Panel_setRadius(dlgCard, 6.0f);
        Panel_setBackground(dlgCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(dlgCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        FlexPanel btnRow = FlexPanel(FLEX_ROW, innerW - 36.0f, 44.0f);
        if (btnRow.pointer) {
            Panel_setLocation(btnRow, 18.0f, 19.0f);
            Panel_setBackground(btnRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(btnRow, 16.0f);
            FlexPanel_setAlign(btnRow, FLEX_CENTER);

            Button bColor = makeTpBtn("Open ColorDialog", onOpenColorDialog, page);
            Button bFile = makeTpBtn("Open FileDialog", onOpenFileDialog, page);
            if (bColor.pointer)
                FlexPanel_add(btnRow, bColor);
            if (bFile.pointer)
                FlexPanel_add(btnRow, bFile);

            Panel_add(dlgCard, btnRow);
        }

        FlexPanel_add(flow, dlgCard);
    }

    return page;
}

;;DECONSTRUCT
fn TogglesPickersPage_destroy(TogglesPickersPage *page)
{
    if (!page)
        return;

    ColorDialog cd = tpGetColorDialog(page);
    if (cd.pointer) {
        ColorDialog_destroy(&cd);
        tpSetColorDialog(page, ColorDialog_zero());
    }

    FileDialog fd = tpGetFileDialog(page);
    if (fd.pointer) {
        FileDialog_destroy(&fd);
        tpSetFileDialog(page, FileDialog_zero());
    }

    Panel root = tpGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel TogglesPickersPage_panel(const TogglesPickersPage *page)
{
    return tpGetRoot(page);
}

fn TogglesPickersPage_bindFrame(TogglesPickersPage *page, Frame frame)
{
    if (!page)
        return;

    tpSetFrame(page, frame);
}
