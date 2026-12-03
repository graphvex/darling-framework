#include "vex.h"
#include "pages/text_inputs/text_inputs_page.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TextInputsPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing the full text and numeric input
 * family: single-line TextField, multiline TextArea, PasswordField with
 * Show/Hide reveal toggle, SearchField with live query filtering, 6-digit
 * InputOTP, NumberInput stepper, and monospace CodeField editor.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TextInputsPage (test/pages/text_inputs/text_inputs_page.c)
 * ============================================================================
 * Scrollable column hosting two structured dark cards for form fields, OTP,
 * numeric stepper, multiline notes, and a C23 CodeField snippet editor.
 *
 * --FIELDS-------------------------------
 * private  Panel root         owns Panel tree, 1:1
 * private  FlexPanel flow         borrows vertical FlexPanel child, 1:1
 * private  TextField textField    borrows single-line TextField child, 1:1
 * private  TextArea textArea     borrows multiline TextArea child, 1:1
 * private  PasswordField passField    borrows PasswordField child, 1:1
 * private  SearchField searchField  borrows SearchField child, 1:1
 * private  InputOTP inputOTP     borrows 6-digit InputOTP child, 1:1
 * private  NumberInput numberInput  borrows NumberInput child, 1:1
 * private  CodeField codeField    borrows CodeField child, 1:1
 * private  Label readout      borrows readout Label child, 1:1
 * private  bool           errorMode    attribute, active validation error flag
 * private  utf8           readoutBuf[] formatted status readout buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   TextInputsPage_3(...)       builds the Text Inputs exhibit
 *
 * --FUNCTIONS----------------------------
 * public   TextInputsPage_destroy(...) frees page wrapper and unmounted root
 * public   TextInputsPage_panel(...)   returns root Panel  private  tiSyncStatus(...)           formats status text into readout Label  private  addFieldCaption(...)        adds styled caption Label onto parent
 * private  makeInputActionBtn(...)     builds compact action Button  private  onTextFieldChange(...)      handles TextField live edits
 * private  onTextFieldSubmit(...)      handles TextField Enter submit
 * private  onPasswordChange(...)       handles PasswordField live edits
 * private  onPasswordSubmit(...)       handles PasswordField Enter submit
 * private  onSearchChange(...)         handles SearchField incremental query
 * private  onSearchSubmit(...)         handles SearchField Enter search
 * private  onOtpChange(...)            handles InputOTP partial digits
 * private  onOtpComplete(...)          handles InputOTP 6-digit completion
 * private  onNumberChange(...)         handles NumberInput stepper changes
 * private  onTextAreaChange(...)       handles TextArea multiline edits
 * private  onCodeChange(...)           handles CodeField source edits
 * private  onToggleErrors(...)         toggles error state on form fields
 * private  onClearOtp(...)             clears the 6-digit InputOTP slots
 * private  onClearSearch(...)          clears SearchField query text
 * private  onResetCode(...)            restores sample C23 snippet in CodeField 
 * --GETTERS------------------------------
 * public   TextInputsPage_textField(...)     borrows TextField widget
 * public   TextInputsPage_passwordField(...) borrows PasswordField widget
 * public   TextInputsPage_inputOTP(...)      borrows InputOTP widget
 * public   TextInputsPage_numberInput(...)   borrows NumberInput widget
 * private  tiGetRoot(...)                    borrows root Panel  private  tiGetTextField(...)               borrows TextField  private  tiGetTextArea(...)                borrows TextArea  private  tiGetPassField(...)               borrows PasswordField  private  tiGetSearchField(...)             borrows SearchField  private  tiGetInputOTP(...)                borrows InputOTP  private  tiGetNumberInput(...)             borrows NumberInput  private  tiGetCodeField(...)               borrows CodeField  private  tiGetReadout(...)                 borrows readout Label  private  tiGetErrorMode(...)               returns errorMode flag
 * private  tiGetBuf(...)                     borrows readoutBuf
 *
 * --SETTERS------------------------------
 * private  tiSetRoot(...)                    stores root Panel  private  tiSetFlow(...)                    stores flow FlexPanel  private  tiSetTextField(...)               stores TextField  private  tiSetTextArea(...)                stores TextArea  private  tiSetPassField(...)               stores PasswordField  private  tiSetSearchField(...)             stores SearchField  private  tiSetInputOTP(...)                stores InputOTP  private  tiSetNumberInput(...)             stores NumberInput  private  tiSetCodeField(...)               stores CodeField  private  tiSetReadout(...)                 stores readout Label  private  tiSetErrorMode(...)               stores errorMode flag
 * ============================================================================
 */

static string kCodeSample =
    "fn Widget_configure(Panel root, f32 radius)\n"
    "{\n"
    "    if (!root)\n"
    "        return;\n"
    "\n"
    "    Panel_setCornerRadii(root, radius, 6.0f, radius, 6.0f);\n"
    "    Panel_setBackground(root, ColorRGBA_pack(19u, 26u, 42u, 255u));\n"
    "}\n";

;;GETTER
static Panel tiGetRoot(const TextInputsPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn tiSetRoot(TextInputsPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn tiSetFlow(TextInputsPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static TextField tiGetTextField(const TextInputsPage *p)
{
    if (!p)
        return TextInput_zero();

    return (*p).textField;
}

;;SETTER
static fn tiSetTextField(TextInputsPage *p, TextField tf)
{
    if (!p)
        return;

    (*p).textField = tf;
}

;;GETTER
static TextArea tiGetTextArea(const TextInputsPage *p)
{
    if (!p)
        return TextInput_zero();

    return (*p).textArea;
}

;;SETTER
static fn tiSetTextArea(TextInputsPage *p, TextArea ta)
{
    if (!p)
        return;

    (*p).textArea = ta;
}

;;GETTER
static PasswordField tiGetPassField(const TextInputsPage *p)
{
    if (!p)
        return PasswordField_zero();

    return (*p).passField;
}

;;SETTER
static fn tiSetPassField(TextInputsPage *p, PasswordField pf)
{
    if (!p)
        return;

    (*p).passField = pf;
}

;;GETTER
static SearchField tiGetSearchField(const TextInputsPage *p)
{
    if (!p)
        return SearchField_zero();

    return (*p).searchField;
}

;;SETTER
static fn tiSetSearchField(TextInputsPage *p, SearchField sf)
{
    if (!p)
        return;

    (*p).searchField = sf;
}

;;GETTER
static InputOTP tiGetInputOTP(const TextInputsPage *p)
{
    if (!p)
        return InputOTP_zero();

    return (*p).inputOTP;
}

;;SETTER
static fn tiSetInputOTP(TextInputsPage *p, InputOTP otp)
{
    if (!p)
        return;

    (*p).inputOTP = otp;
}

;;GETTER
static NumberInput tiGetNumberInput(const TextInputsPage *p)
{
    if (!p)
        return NumberInput_zero();

    return (*p).numberInput;
}

;;SETTER
static fn tiSetNumberInput(TextInputsPage *p, NumberInput ni)
{
    if (!p)
        return;

    (*p).numberInput = ni;
}

;;GETTER
static CodeField tiGetCodeField(const TextInputsPage *p)
{
    if (!p)
        return CodeField_zero();

    return (*p).codeField;
}

;;SETTER
static fn tiSetCodeField(TextInputsPage *p, CodeField cf)
{
    if (!p)
        return;

    (*p).codeField = cf;
}

;;GETTER
static Label tiGetReadout(const TextInputsPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn tiSetReadout(TextInputsPage *p, Label label)
{
    if (!p)
        return;

    (*p).readout = label;
}

;;GETTER
static bool tiGetErrorMode(const TextInputsPage *p)
{
    if (!p)
        return false;

    return (*p).errorMode;
}

;;SETTER
static fn tiSetErrorMode(TextInputsPage *p, bool err)
{
    if (!p)
        return;

    (*p).errorMode = err;
}

;;GETTER
static utf8 *tiGetBuf(TextInputsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn tiSyncStatus(TextInputsPage *p, string msg)
{
    if (!p)
        return;

    Label ro = tiGetReadout(p);
    utf8 *buf = tiGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 256u, "%s", msg ? msg : "");
        Label_setText(ro, buf);
    }
}

static fn addFieldCaption(Panel parent, string text, f32 x, f32 y)
{
    if (!parent.pointer || !text)
        return;

    Label lbl = Label(text, ColorRGBA_pack(186u, 206u, 236u, 255u));
    if (!lbl.pointer)
        return;

    Label_setFont(lbl, "Helvetica Neue", 14.0f, true);
    Label_setOffset(lbl, x, y);
    Panel_addLabel(parent, lbl);
}

static Button makeInputActionBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 32.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 13.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static fn onTextFieldChange([[maybe_unused]] TextField field, string text, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "TextField edit: \"%s\"", text ? text : "");
    tiSyncStatus(p, msg);
}

static fn onTextFieldSubmit([[maybe_unused]] TextField field, string text, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "TextField submitted: \"%s\"", text ? text : "");
    tiSyncStatus(p, msg);
}

static fn onPasswordChange(PasswordField pf, string text, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    bytes len = text ? strlen(text) : 0u;
    bool rev = PasswordField_isRevealed(pf);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "PasswordField len=%llu revealed=%s",
             (u64) len, rev ? "true" : "false");
    tiSyncStatus(p, msg);
}

static fn onPasswordSubmit(PasswordField pf, string text, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    bytes len = text ? strlen(text) : 0u;
    bool rev = PasswordField_isRevealed(pf);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "PasswordField submitted (%llu chars, revealed=%s)",
             (u64) len, rev ? "true" : "false");
    tiSyncStatus(p, msg);
}

static fn onSearchChange([[maybe_unused]] SearchField sf, string query, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "SearchField query: \"%s\"",
             (query && query[0] != '\0') ? query : "(empty)");
    tiSyncStatus(p, msg);
}

static fn onSearchSubmit([[maybe_unused]] SearchField sf, string query, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "SearchField executed search for \"%s\"",
             (query && query[0] != '\0') ? query : "(all)");
    tiSyncStatus(p, msg);
}

static fn onOtpChange(InputOTP otp, string code, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "InputOTP value=\"%s\" complete=%s",
             code ? code : "",
             InputOTP_isComplete(otp) ? "YES" : "NO");
    tiSyncStatus(p, msg);
}

static fn onOtpComplete([[maybe_unused]] InputOTP otp, string code, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "InputOTP verified 6-digit code: %s", code ? code : "");
    tiSyncStatus(p, msg);
}

static fn onNumberChange([[maybe_unused]] NumberInput ni, f32 value, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "NumberInput value = %.1f", (d64) value);
    tiSyncStatus(p, msg);
}

static fn onTextAreaChange(TextArea area, string text, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    bytes len = text ? strlen(text) : 0u;
    u32 lines = TextArea_lineCount(area);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "TextArea lines=%u bytes=%llu", lines, (u64) len);
    tiSyncStatus(p, msg);
}

static fn onCodeChange(CodeField cf, string code, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    bytes len = code ? strlen(code) : 0u;
    u32 lines = CodeField_lineCount(cf);
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "CodeField (%s) lines=%u bytes=%llu",
             CodeField_language(cf), lines, (u64) len);
    tiSyncStatus(p, msg);
}

static fn onToggleErrors([[maybe_unused]] Button b, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    bool next = !tiGetErrorMode(p);
    tiSetErrorMode(p, next);

    TextField tf = tiGetTextField(p);
    if (tf.pointer)
        TextField_setError(tf, next);

    PasswordField pf = tiGetPassField(p);
    if (pf.pointer)
        PasswordField_setError(pf, next);

    TextArea ta = tiGetTextArea(p);
    if (ta.pointer)
        TextArea_setError(ta, next);

    tiSyncStatus(p, next ? "Validation error rings ON" : "Validation error rings OFF");
}

static fn onClearOtp([[maybe_unused]] Button b, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    InputOTP otp = tiGetInputOTP(p);
    if (otp.pointer)
        InputOTP_clear(otp);

    tiSyncStatus(p, "InputOTP cleared");
}

static fn onClearSearch([[maybe_unused]] Button b, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    SearchField sf = tiGetSearchField(p);
    if (sf.pointer)
        SearchField_clear(sf);

    tiSyncStatus(p, "SearchField query cleared");
}

static fn onResetCode([[maybe_unused]] Button b, any ud)
{
    TextInputsPage *p = (TextInputsPage*) ud;
    CodeField cf = tiGetCodeField(p);
    if (cf.pointer)
        CodeField_setText(cf, kCodeSample);

    tiSyncStatus(p, "CodeField reset to C23 sample snippet");
}

;;CONSTRUCTOR
TextInputsPage *TextInputsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    TextInputsPage *page = (TextInputsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TextInputsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TextInputsPage));

    f32 pageH = height > 960.0f ? height : 960.0f;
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
    Panel_setTag(root, "page_text_inputs");
    tiSetRoot(page, root);
    tiSetFlow(page, flow);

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
        Label t = Label("Text Inputs & Code Editor",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Unified TextInput (TextField & TextArea), PasswordField, SearchField, InputOTP, NumberInput, and CodeField",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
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
        Label ro = Label("Click any input control to type, step, toggle password visibility, or edit C23 code",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 13.0f);
            Panel_addLabel(roBar, ro);
            tiSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Panel formCard = Panel(innerW, 278.0f);
    if (formCard.pointer) {
        Panel_setRadius(formCard, 6.0f);
        Panel_setBackground(formCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(formCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        f32 colW = (innerW - 56.0f) * 0.5f;
        GridPanel formGrid = GridPanel(2u, innerW - 36.0f, 250.0f);
        if (formGrid.pointer) {
            Panel_setStickiness(formGrid, true, true, false, false);
            Panel_setPaddingEdges(formGrid, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(formGrid, 0.0f, 14.0f);
            Panel_setBackground(formGrid, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(formGrid, 20.0f, 0.0f);

            Panel leftCol = Panel(colW, 250.0f);
            if (leftCol.pointer) {
                Panel_setBackground(leftCol, ColorRGBA_pack(0u, 0u, 0u, 0u));

                addFieldCaption(leftCol, "TextField (Single-Line TextInput)", 0.0f, 0.0f);
                TextField tf = TextField(colW, 38.0f);
                if (tf.pointer) {
                    Panel_setStickiness(TextField_panel(tf), true, true, false, false);
                    Panel_setLocation(TextField_panel(tf), 0.0f, 24.0f);
                    TextField_setPlaceholder(tf, "Enter module identifier...");
                    TextField_setText(tf, "darling_widget");
                    TextField_onChange(tf, onTextFieldChange, page);
                    TextField_onSubmit(tf, onTextFieldSubmit, page);
                    Panel_add(leftCol, tf);
                    tiSetTextField(page, tf);
                }

                addFieldCaption(leftCol, "PasswordField (Show / Hide Reveal Toggle)", 0.0f, 78.0f);
                PasswordField pf = PasswordField(colW, 38.0f);
                if (pf.pointer) {
                    Panel_setStickiness(PasswordField_panel(pf), true, true, false, false);
                    Panel_setLocation(PasswordField_panel(pf), 0.0f, 102.0f);
                    PasswordField_setPlaceholder(pf, "Enter API token...");
                    PasswordField_setText(pf, "vex-c23-token");
                    PasswordField_onChange(pf, onPasswordChange, page);
                    PasswordField_onSubmit(pf, onPasswordSubmit, page);
                    Panel_add(leftCol, pf);
                    tiSetPassField(page, pf);
                }

                addFieldCaption(leftCol, "SearchField (Live Filter & Clear Action)", 0.0f, 156.0f);
                SearchField sf = SearchField(colW, 38.0f);
                if (sf.pointer) {
                    Panel_setStickiness(SearchField_panel(sf), true, true, false, false);
                    Panel_setLocation(SearchField_panel(sf), 0.0f, 180.0f);
                    SearchField_setPlaceholder(sf, "Search widgets, colors, glyphs...");
                    SearchField_onChange(sf, onSearchChange, page);
                    SearchField_onSearch(sf, onSearchSubmit, page);
                    Panel_add(leftCol, sf);
                    tiSetSearchField(page, sf);
                }

                GridPanel_add(formGrid, leftCol);
            }

            Panel rightCol = Panel(colW, 250.0f);
            if (rightCol.pointer) {
                Panel_setBackground(rightCol, ColorRGBA_pack(0u, 0u, 0u, 0u));

                addFieldCaption(rightCol, "InputOTP (6-Digit Verification Slots)", 0.0f, 0.0f);
                InputOTP otp = InputOTP(6u, colW, 46.0f);
                if (otp.pointer) {
                    Panel_setStickiness(InputOTP_panel(otp), true, true, false, false);
                    Panel_setLocation(InputOTP_panel(otp), 0.0f, 24.0f);
                    InputOTP_setValue(otp, "420918");
                    InputOTP_onChange(otp, onOtpChange, page);
                    InputOTP_onComplete(otp, onOtpComplete, page);
                    Panel_add(rightCol, otp);
                    tiSetInputOTP(page, otp);
                }

                addFieldCaption(rightCol, "NumberInput (Clamped Numeric Stepper)", 0.0f, 88.0f);
                NumberInput ni = NumberInput(220.0f, 38.0f);
                if (ni.pointer) {
                    Panel_setLocation(NumberInput_panel(ni), 0.0f, 112.0f);
                    NumberInput_setRange(ni, 0.0f, 128.0f);
                    NumberInput_setStep(ni, 4.0f);
                    NumberInput_setPrecision(ni, 1u);
                    NumberInput_setValue(ni, 24.0f);
                    NumberInput_onChange(ni, onNumberChange, page);
                    Panel_add(rightCol, ni);
                    tiSetNumberInput(page, ni);
                }

                FlexPanel actRow = FlexPanel(FLEX_ROW, colW, 36.0f);
                if (actRow.pointer) {
                    Panel_setStickiness(actRow, true, true, false, false);
                    Panel_setLocation(actRow, 0.0f, 180.0f);
                    Panel_setBackground(actRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
                    FlexPanel_setGap(actRow, 10.0f);
                    Button bErr = makeInputActionBtn("Toggle Error", onToggleErrors, page);
                    Button bClr = makeInputActionBtn("Clear OTP", onClearOtp, page);
                    Button bSrch = makeInputActionBtn("Clear Search", onClearSearch, page);
                    if (bErr.pointer)
                        FlexPanel_add(actRow, bErr);
                    if (bClr.pointer)
                        FlexPanel_add(actRow, bClr);
                    if (bSrch.pointer)
                        FlexPanel_add(actRow, bSrch);
                    Panel_add(rightCol, actRow);
                }

                GridPanel_add(formGrid, rightCol);
            }

            Panel_add(formCard, formGrid);
        }

        FlexPanel_add(flow, formCard);
    }

    Panel multiCard = Panel(innerW, 194.0f);
    if (multiCard.pointer) {
        Panel_setRadius(multiCard, 6.0f);
        Panel_setBackground(multiCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(multiCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addFieldCaption(multiCard, "TextArea (Multiline TextInput with Undo/Redo & Scroll)", 18.0f, 14.0f);
        TextArea ta = TextArea(innerW - 36.0f, 134.0f);
        if (ta.pointer) {
            Panel_setStickiness(TextArea_panel(ta), true, true, false, false);
            Panel_setPaddingEdges(TextArea_panel(ta), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(TextArea_panel(ta), 0.0f, 40.0f);
            TextArea_setPlaceholder(ta, "Write multi-line documentation or notes...");
            TextArea_setText(ta,
                             "Darling TextInput backs both TextField and TextArea.\n"
                             "Supports caret blink, selection, clipboard copy/paste, and History undo/redo.\n"
                             "Press Enter inside TextArea to insert newlines.");
            TextArea_onChange(ta, onTextAreaChange, page);
            Panel_add(multiCard, ta);
            tiSetTextArea(page, ta);
        }

        FlexPanel_add(flow, multiCard);
    }

    Panel codeCard = Panel(innerW, 286.0f);
    if (codeCard.pointer) {
        Panel_setRadius(codeCard, 6.0f);
        Panel_setBackground(codeCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(codeCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addFieldCaption(codeCard, "CodeField (Line-Number Gutter, Monospace Editor & Token Status Footer)", 18.0f, 14.0f);
        Button resetBtn = makeInputActionBtn("Reset C23 Snippet", onResetCode, page);
        if (resetBtn.pointer) {
            Panel_setAnchor(resetBtn, PART_TOP_RIGHT);
            Panel_setPivot(resetBtn, PART_TOP_RIGHT);
            Panel_setLocation(resetBtn, -18.0f, 8.0f);
            Panel_add(codeCard, resetBtn);
        }

        CodeField cf = CodeField(innerW - 36.0f, 222.0f);
        if (cf.pointer) {
            Panel_setStickiness(CodeField_panel(cf), true, true, false, false);
            Panel_setPaddingEdges(CodeField_panel(cf), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(CodeField_panel(cf), 0.0f, 46.0f);
            CodeField_setLanguage(cf, "C23");
            CodeField_setText(cf, kCodeSample);
            CodeField_onChange(cf, onCodeChange, page);
            Panel_add(codeCard, cf);
            tiSetCodeField(page, cf);
        }

        FlexPanel_add(flow, codeCard);
    }

    return page;
}

;;DECONSTRUCT
fn TextInputsPage_destroy(TextInputsPage *page)
{
    if (!page)
        return;

    Panel root = tiGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel TextInputsPage_panel(const TextInputsPage *page)
{
    return tiGetRoot(page);
}

TextField TextInputsPage_textField(const TextInputsPage *page)
{
    return tiGetTextField(page);
}

PasswordField TextInputsPage_passwordField(const TextInputsPage *page)
{
    return tiGetPassField(page);
}

InputOTP TextInputsPage_inputOTP(const TextInputsPage *page)
{
    return tiGetInputOTP(page);
}

NumberInput TextInputsPage_numberInput(const TextInputsPage *page)
{
    return tiGetNumberInput(page);
}
