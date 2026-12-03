/** darling/panel/markdown_panel.c -- flavored Markdown block/inline parser Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/markdown_panel_internal.h"
#include "label/rich_label.h"
#include "theme/theme.h"
#include "window/window.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(offsetof(MarkdownPanelData, base) == 0, "MarkdownPanel must inherit Panel at offset 0");

#define MD_DEFAULT_WIDTH  560.0f
#define MD_DEFAULT_HEIGHT 400.0f
#define MD_MAX_TABLE_COLS 16u
#define MD_TEXT_BUF_CAP   4096u
#define MD_CELL_BUF_CAP   256u
#define MD_INIT_TEXT_CAP  32u
#define MD_INIT_TASK_CAP  8u

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkdownPanel (graphvex/darling/panel/markdown_panel.c)
 * ============================================================================
 * Retained Markdown display Panel inheriting Panel at offset 0 with dialect
 * flavor support (MARKDOWN_FLAVOR_DEFAULT, MARKDOWN_FLAVOR_GITHUB, and
 * MARKDOWN_FLAVOR_DISCORD). Parses headings, inline RichLabel runs (bold,
 * italic, code, strikethrough, underline, links, interactive spoilers,
 * mentions, formatted Discord timestamps), fenced code, blockquotes, GFM
 * callout alerts, interactive task lists, rules, and pipe tables into
 * retained child Panels and RichLabels with arena-owned string lifetimes.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MarkdownPanel (panel/markdown_panel.c)
 * ============================================================================
 * Flavored Markdown parser and retained child-Panel layout container.
 *
 * --CONSTANTS----------------------------
 * private  MD_DEFAULT_WIDTH        default width (560.0)
 * private  MD_DEFAULT_HEIGHT       default height (400.0)
 * private  MD_MAX_TABLE_COLS       maximum parsed table columns (16)
 * private  MD_TEXT_BUF_CAP         line/inline scratch capacity (4096)
 * private  MD_CELL_BUF_CAP         table cell scratch capacity (256)
 *
 * --FIELDS-------------------------------
 * private  Panel base              embedded base Panel at offset 0
 * private  utf8 *source            arena-owned copy of markdown input
 * private  utf8 **ownedTexts       arena-owned label text pool
 * private  u32 ownedTextCount      active owned text count
 * private  u32 ownedTextCap        allocated owned text capacity
 * private  MdTaskSlot *tasks       arena-owned task checkbox state array
 * private  u32 taskCount           active task count
 * private  u32 taskCap             allocated task capacity
 * private  utf8 fontFamily[]       proportional font family
 * private  utf8 monoFamily[]       monospace font family
 * private  f32 baseFontSize        base body font size in pixels
 * private  f32 contentHeight       total laid-out content height
 * private  f32 lastLayoutW         last layout width
 * private  MarkdownFlavor flavor   active MarkdownFlavor dialect
 * private  bool dirty              rebuild needed flag
 *
 * --CONSTRUCTORS-------------------------
 * public   MarkdownPanel_0         default-sized MarkdownPanel public   MarkdownPanel_2         sized MarkdownPanel(width, height)
 * public   MarkdownPanel_destroy   destroys detached MarkdownPanel * --FUNCTIONS----------------------------
 * public   MarkdownPanel_onResolveLayout rebuilds blocks on layout/width change
 * public   MarkdownPanel_onCleanup       frees owned markdown and text buffers
 * private  mdInternText            copies dynamic string into arena pool
 * private  mdRebuildBlocks         parses markdown into flavored child widgets
 * private  mdEmitRichInline        parses inline spans into RichLabel private  mdEmitAlertCard         renders GFM [!NOTE/TIP/IMPORTANT/WARNING/CAUTION]
 * private  mdEmitTaskRow           renders interactive GFM - [ ] / - [x] checkbox row
 * private  mdFormatUnixTimestamp   formats Discord <t:UNIX:R> badge string
 *
 * --GETTERS------------------------------
 * public   MarkdownPanel_panel         returns base Panel pointer
 * public   MarkdownPanel_flavor        returns active MarkdownFlavor
 * public   MarkdownPanel_contentHeight returns computed content height
 *
 * --SETTERS------------------------------
 * public   MarkdownPanel_setMarkdown     sets markdown text and rebuilds
 * public   MarkdownPanel_setFlavor       sets dialect flavor and rebuilds
 * public   MarkdownPanel_setFontFamily   sets proportional font family
 * public   MarkdownPanel_setMonoFamily   sets monospace font family
 * public   MarkdownPanel_setBaseFontSize sets base font size in pixels
 * ============================================================================
 */

;;GETTER
static Panel MarkdownPanel_baseMut(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = mp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel MarkdownPanel_baseConst(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = mp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static utf8 *MarkdownPanel_sourceField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).source;
}

;;SETTER
static fn MarkdownPanel_setSourceField(MarkdownPanel mp, utf8 *v)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).source = v;
}

;;GETTER
static utf8 **MarkdownPanel_ownedTextsField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).ownedTexts;
}

;;GETTER
static u32 MarkdownPanel_ownedCountField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).ownedTextCount;
}

;;SETTER
static fn MarkdownPanel_setOwnedCountField(MarkdownPanel mp, u32 n)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).ownedTextCount = n;
}

;;GETTER
static u32 MarkdownPanel_ownedCapField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).ownedTextCap;
}

;;SETTER
static fn MarkdownPanel_setOwnedStorage(MarkdownPanel mp, utf8 **arr, u32 cap)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).ownedTexts = arr;
    (*d).ownedTextCap = cap;
}

;;GETTER
static MdTaskSlot *MarkdownPanel_tasksField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).tasks;
}

;;GETTER
static u32 MarkdownPanel_taskCountField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).taskCount;
}

;;SETTER
static fn MarkdownPanel_setTaskCountField(MarkdownPanel mp, u32 n)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).taskCount = n;
}

;;GETTER
static u32 MarkdownPanel_taskCapField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).taskCap;
}

;;SETTER
static fn MarkdownPanel_setTaskStorage(MarkdownPanel mp, MdTaskSlot *tasks, u32 cap)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).tasks = tasks;
    (*d).taskCap = cap;
}

;;GETTER
static string MarkdownPanel_fontFamilyField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return "Helvetica";

    return (*d).fontFamily;
}

;;GETTER
static utf8 *MarkdownPanel_fontFamilyBuf(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).fontFamily;
}

;;SETTER
static fn MarkdownPanel_setFontFamilyField(MarkdownPanel mp, string family)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED || !family)
        return;

    bytes n = strlen(family);
    if (n >= MD_FAMILY_CAP)
        n = MD_FAMILY_CAP - 1u;

    utf8 *dst = MarkdownPanel_fontFamilyBuf(mp);
    memcpy(dst, family, n);
    dst[n] = '\0';
}

;;GETTER
static string MarkdownPanel_monoFamilyField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return "Menlo";

    return (*d).monoFamily;
}

;;GETTER
static utf8 *MarkdownPanel_monoFamilyBuf(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).monoFamily;
}

;;SETTER
static fn MarkdownPanel_setMonoFamilyField(MarkdownPanel mp, string family)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED || !family)
        return;

    bytes n = strlen(family);
    if (n >= MD_FAMILY_CAP)
        n = MD_FAMILY_CAP - 1u;

    utf8 *dst = MarkdownPanel_monoFamilyBuf(mp);
    memcpy(dst, family, n);
    dst[n] = '\0';
}

;;GETTER
static f32 MarkdownPanel_baseFontSizeField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 14.0f;

    return (*d).baseFontSize;
}

;;SETTER
static fn MarkdownPanel_setBaseFontSizeField(MarkdownPanel mp, f32 px)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).baseFontSize = px;
}

;;GETTER
static f32 MarkdownPanel_contentHeightField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).contentHeight;
}

;;SETTER
static fn MarkdownPanel_setContentHeightField(MarkdownPanel mp, f32 h)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).contentHeight = h;
}

;;GETTER
static f32 MarkdownPanel_lastLayoutWField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lastLayoutW;
}

;;SETTER
static fn MarkdownPanel_setLastLayoutWField(MarkdownPanel mp, f32 w)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).lastLayoutW = w;
}

;;GETTER
static MarkdownFlavor MarkdownPanel_flavorField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return MARKDOWN_FLAVOR_DEFAULT;

    return (*d).flavor;
}

;;SETTER
static fn MarkdownPanel_setFlavorField(MarkdownPanel mp, MarkdownFlavor fl)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).flavor = fl;
}

;;GETTER
static bool MarkdownPanel_dirtyField(MarkdownPanel mp)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dirty;
}

;;SETTER
static fn MarkdownPanel_setDirtyField(MarkdownPanel mp, bool v)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    (*d).dirty = v;
}

;;GETTER
static Panel MdTask_boxField(const MdTaskSlot *t)
{
    if (!t)
        return Panel_zero();

    return (*t).checkBox;
}

;;GETTER
static Label MdTask_labelField(const MdTaskSlot *t)
{
    if (!t)
        return Label_zero();

    return (*t).checkLabel;
}

;;GETTER
static bool MdTask_checkedField(const MdTaskSlot *t)
{
    if (!t)
        return false;

    return (*t).checked;
}

;;SETTER
static fn MdTask_setCheckedField(MdTaskSlot *t, bool v)
{
    if (!t)
        return;

    (*t).checked = v;
}

;;SETTER
static fn MdTask_setHandles(MdTaskSlot *t, MarkdownPanel owner, u32 index,
                            Panel box, Label lbl, bool checked)
{
    if (!t)
        return;

    (*t).owner = owner;
    (*t).index = index;
    (*t).checkBox = box;
    (*t).checkLabel = lbl;
    (*t).checked = checked;
}

static fn mdFreeOwnedTexts(MarkdownPanel mp)
{
    if (!mp.pointer)
        return;

    utf8 **arr = MarkdownPanel_ownedTextsField(mp);
    u32 count = MarkdownPanel_ownedCountField(mp);
    for (u32 i = 0u; i < count; i++) {
        if (arr && arr[i]) {
            MemoryArena_free(Darling_arena(), arr[i]);
            arr[i] = nullptr;
        }
    }
    MarkdownPanel_setOwnedCountField(mp, 0u);
}

static string mdInternText(MarkdownPanel mp, string s, bytes len)
{
    if (!mp.pointer)
        return "";

    u32 count = MarkdownPanel_ownedCountField(mp);
    u32 cap = MarkdownPanel_ownedCapField(mp);
    utf8 **arr = MarkdownPanel_ownedTextsField(mp);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : MD_INIT_TEXT_CAP;
        utf8 **next = (utf8**) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(utf8*));
        if (!next)
            return "";

        if (arr && count > 0u)
            memcpy(next, arr, (bytes) count * sizeof(utf8*));

        if (arr)
            MemoryArena_free(Darling_arena(), arr);

        MarkdownPanel_setOwnedStorage(mp, next, nextCap);
        arr = next;
    }

    utf8 *copy = (utf8*) MemoryArena_alloc(Darling_arena(), 0, len + 1u);
    if (!copy)
        return "";

    if (len > 0u && s)
        memcpy(copy, s, len);

    copy[len] = '\0';
    arr[count] = copy;
    MarkdownPanel_setOwnedCountField(mp, count + 1u);
    return copy;
}

static bool mdIsSpace(utf8 c)
{
    return c == ' ' || c == '\t';
}

static bool mdIsDigit(utf8 c)
{
    return c >= '0' && c <= '9';
}

static bool mdIsIdentChar(utf8 c)
{
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           c == '_' || c == '-';
}

static bytes mdLineEnd(string s, bytes len, bytes pos)
{
    while (pos < len && s[pos] != '\n' && s[pos] != '\r')
        pos++;

    return pos;
}

static bytes mdNextLine(string s, bytes len, bytes pos)
{
    bytes end = mdLineEnd(s, len, pos);
    if (end < len && s[end] == '\r')
        end++;

    if (end < len && s[end] == '\n')
        end++;

    return end;
}

static bool mdStartsWith(string s, bytes len, string prefix)
{
    bytes i = 0u;
    while (prefix[i] != '\0') {
        if (i >= len || s[i] != prefix[i])
            return false;

        i++;
    }
    return true;
}

static bool mdStartsWithCI(string s, bytes len, string prefix)
{
    bytes i = 0u;
    while (prefix[i] != '\0') {
        if (i >= len)
            return false;

        utf8 a = s[i];
        utf8 b = prefix[i];
        if (a >= 'a' && a <= 'z')
            a = (utf8) (a - ('a' - 'A'));

        if (b >= 'a' && b <= 'z')
            b = (utf8) (b - ('a' - 'A'));

        if (a != b)
            return false;

        i++;
    }
    return true;
}

static bool mdIsHrLine(string line, bytes len)
{
    bytes i = 0u;
    while (i < len && mdIsSpace(line[i]))
        i++;

    if (i >= len)
        return false;

    utf8 ch = line[i];
    if (ch != '-' && ch != '*' && ch != '_')
        return false;

    u32 count = 0u;
    while (i < len) {
        if (line[i] == ch)
            count++;
        else if (!mdIsSpace(line[i]))
            return false;

        i++;
    }
    return count >= 3u;
}

static bool mdIsTableRow(string line, bytes len)
{
    bytes i = 0u;
    while (i < len && mdIsSpace(line[i]))
        i++;

    return i < len && line[i] == '|';
}

static bool mdIsTableSepRow(string line, bytes len)
{
    if (!mdIsTableRow(line, len))
        return false;

    bool hasDash = false;
    for (bytes i = 0u; i < len; i++) {
        utf8 c = line[i];
        if (c == '-')
            hasDash = true;
        else if (c != '|' && c != ':' && !mdIsSpace(c))
            return false;
    }
    return hasDash;
}

static u32 mdSplitTableCells(string line, bytes len, utf8 cells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP],
                             TableAlign aligns[MD_MAX_TABLE_COLS])
{
    bytes p = 0u;
    while (p < len && mdIsSpace(line[p]))
        p++;

    if (p < len && line[p] == '|')
        p++;

    u32 col = 0u;
    while (p < len && col < MD_MAX_TABLE_COLS) {
        bytes cellStart = p;
        while (p < len && line[p] != '|')
            p++;

        bytes cellEnd = p;
        if (p < len && line[p] == '|')
            p++;

        while (cellStart < cellEnd && mdIsSpace(line[cellStart]))
            cellStart++;

        while (cellEnd > cellStart && mdIsSpace(line[cellEnd - 1u]))
            cellEnd--;

        if (p >= len && cellStart == cellEnd)
            break;

        bytes copyLen = cellEnd - cellStart;
        if (copyLen >= MD_CELL_BUF_CAP)
            copyLen = MD_CELL_BUF_CAP - 1u;

        memcpy(cells[col], line + cellStart, copyLen);
        cells[col][copyLen] = '\0';

        if (aligns) {
            bool leftColon = copyLen > 0u && cells[col][0] == ':';
            bool rightColon = copyLen > 0u && cells[col][copyLen - 1u] == ':';
            if (leftColon && rightColon)
                aligns[col] = TABLE_ALIGN_CENTER;
            else if (rightColon)
                aligns[col] = TABLE_ALIGN_RIGHT;
            else
                aligns[col] = TABLE_ALIGN_LEFT;
        }
        col++;
    }
    return col;
}

static bool mdIsValidGfmSepCell(string cell)
{
    if (!cell || cell[0] == '\0')
        return false;

    bytes len = strlen(cell);
    bytes i = 0u;
    if (cell[i] == ':')
        i++;

    bytes end = len;
    if (end > i && cell[end - 1u] == ':')
        end--;

    u32 dashes = 0u;
    while (i < end) {
        if (cell[i] != '-')
            return false;

        dashes++;
        i++;
    }
    return dashes >= 1u;
}

static bool mdIsValidGfmTable(string hdrLine, bytes hdrLen, string sepLine, bytes sepLen,
                              utf8 hdrCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP],
                              TableAlign aligns[MD_MAX_TABLE_COLS], u32 *outColCount)
{
    if (!mdIsTableRow(hdrLine, hdrLen) || !mdIsTableSepRow(sepLine, sepLen))
        return false;

    utf8 sepCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
    u32 hdrCols = mdSplitTableCells(hdrLine, hdrLen, hdrCells, nullptr);
    u32 sepCols = mdSplitTableCells(sepLine, sepLen, sepCells, aligns);
    if (hdrCols == 0u || sepCols == 0u || hdrCols != sepCols)
        return false;

    bool hasNonEmptyHdr = false;
    for (u32 ci = 0u; ci < hdrCols; ci++) {
        if (hdrCells[ci][0] != '\0')
            hasNonEmptyHdr = true;

        if (!mdIsValidGfmSepCell(sepCells[ci]))
            return false;
    }
    if (!hasNonEmptyHdr)
        return false;

    *outColCount = hdrCols;
    return true;
}

static fn mdFormatUnixTimestamp(i64 unixSec, utf8 style, utf8 *outBuf, bytes outCap)
{
    if (!outBuf || outCap == 0u)
        return;

    i64 days = unixSec >= 0 ? (unixSec / 86400) : ((unixSec - 86399) / 86400);
    i64 rem = unixSec - days * 86400;
    if (rem < 0) {
        rem += 86400;
        days -= 1;
    }
    i64 hour = rem / 3600;
    i64 minute = (rem % 3600) / 60;

    i64 z = days + 719468;
    i64 era = (z >= 0 ? z : z - 146096) / 146097;
    i64 doe = z - era * 146097;
    i64 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    i64 y = yoe + era * 400;
    i64 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    i64 mp = (5 * doy + 2) / 153;
    i64 d = doy - (153 * mp + 2) / 5 + 1;
    i64 m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2);

    if (style == 'R') {
        i64 nowSec = (i64) time(nullptr);
        i64 diff = unixSec - nowSec;
        bool future = diff >= 0;
        i64 ad = future ? diff : -diff;
        utf8 relBuf[48];
        if (ad < 60) {
            snprintf(relBuf, sizeof(relBuf), "just now");
        } else if (ad < 3600) {
            snprintf(relBuf, sizeof(relBuf), future ? "in %lldm" : "%lldm ago", (long long) (ad / 60));
        } else if (ad < 86400) {
            snprintf(relBuf, sizeof(relBuf), future ? "in %lldh" : "%lldh ago", (long long) (ad / 3600));
        } else {
            snprintf(relBuf, sizeof(relBuf), future ? "in %lldd" : "%lldd ago", (long long) (ad / 86400));
        }
        snprintf(outBuf, outCap, "%04lld-%02lld-%02lld %02lld:%02lld UTC (%s)",
                 (long long) y, (long long) m, (long long) d,
                 (long long) hour, (long long) minute, relBuf);
        return;
    }

    snprintf(outBuf, outCap, "%04lld-%02lld-%02lld %02lld:%02lld UTC",
             (long long) y, (long long) m, (long long) d,
             (long long) hour, (long long) minute);
}

static bool mdParseDiscordTimestamp(string s, bytes len, bytes pos,
                                    bytes *outEndPos, utf8 *outBuf, bytes outCap)
{
    if (pos + 4u >= len || s[pos] != '<' || s[pos + 1u] != 't' || s[pos + 2u] != ':')
        return false;

    bytes p = pos + 3u;
    bool neg = false;
    if (p < len && s[p] == '-') {
        neg = true;
        p++;
    }
    if (p >= len || !mdIsDigit(s[p]))
        return false;

    i64 val = 0;
    while (p < len && mdIsDigit(s[p])) {
        if (val < 1000000000000LL)
            val = val * 10 + (i64) (s[p] - '0');

        p++;
    }
    if (neg)
        val = -val;

    utf8 style = 'f';
    if (p < len && s[p] == ':') {
        p++;
        if (p < len && s[p] != '>') {
            style = s[p];
            p++;
        }
    }
    if (p >= len || s[p] != '>')
        return false;

    mdFormatUnixTimestamp(val, style, outBuf, outCap);
    *outEndPos = p + 1u;
    return true;
}

static f32 mdAddStyledTextBlock(MarkdownPanel mp, f32 x, f32 y, f32 maxW,
                                string text, bytes textLen, f32 fontSize,
                                u32 colorRGBA, bool bold, bool useMono,
                                bool underline, u32 bgRGBA, f32 padX, f32 padY)
{
    Panel base = MarkdownPanel_baseMut(mp);
    string owned = mdInternText(mp, text, textLen);
    Label lbl = Label(owned, colorRGBA);
    if (!lbl.pointer)
        return 0.0f;

    string family = useMono ? MarkdownPanel_monoFamilyField(mp) : MarkdownPanel_fontFamilyField(mp);
    Label_setFont(lbl, family, fontSize, bold);
    if (underline)
        Label_setUnderline(lbl, true);

    Label_setWrap(lbl, LABEL_WRAP_WORD);
    Label_setMaxWidth(lbl, maxW - padX * 2.0f);
    Label_setHighlightable(lbl, true);
    Label_setOffset(lbl, padX, padY);

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    Label_measure(lbl, &lw, &lh);
    if (lh < fontSize * 1.35f)
        lh = fontSize * 1.35f;

    f32 boxH = lh + padY * 2.0f;
    Panel row = Panel(maxW, boxH);
    if (!row.pointer) {
        Label_destroy(&lbl);
        return 0.0f;
    }

    Panel_setLocation(row, x, y);
    Panel_setBackground(row, bgRGBA);
    if (bgRGBA != 0u)
        Panel_setRadius(row, 6.0f);

    if (!Panel_addLabel(row, lbl) || !Panel_add(base, row)) {
        if (!Panel_parent(row).pointer)
            Panel_destroy(&row);

        return 0.0f;
    }
    return boxH;
}

static fn mdAddRichRun(RichLabel rl, RichSpanKind kind, string s, bytes len,
                       string url, bytes urlLen, u32 colorRGBA)
{
    if (!rl.pointer || len == 0u)
        return;

    utf8 buf[MD_TEXT_BUF_CAP];
    bytes copyLen = len < (MD_TEXT_BUF_CAP - 1u) ? len : (MD_TEXT_BUF_CAP - 1u);
    if (copyLen > 0u && s)
        memcpy(buf, s, copyLen);

    buf[copyLen] = '\0';

    utf8 urlBuf[MD_CELL_BUF_CAP];
    string urlPtr = nullptr;
    if (url && urlLen > 0u) {
        bytes uLen = urlLen < (MD_CELL_BUF_CAP - 1u) ? urlLen : (MD_CELL_BUF_CAP - 1u);
        memcpy(urlBuf, url, uLen);
        urlBuf[uLen] = '\0';
        urlPtr = urlBuf;
    }
    (discard) RichLabel_addSpan(rl, kind, buf, urlPtr, colorRGBA);
}

static fn mdPopulateRichInline(MarkdownPanel mp, RichLabel rl, string text, bytes textLen, u32 defaultColor)
{
    if (!mp.pointer || !rl.pointer || !text)
        return;

    MarkdownFlavor flavor = MarkdownPanel_flavorField(mp);
    bool isDiscord = (flavor == MARKDOWN_FLAVOR_DISCORD);
    bytes i = 0u;
    bytes plainStart = 0u;

    while (i < textLen) {
        bool matched = false;
        RichSpanKind kind = RICH_SPAN_TEXT;
        bytes runStart = i;
        bytes runEnd = i;
        string urlPtr = nullptr;
        bytes urlLen = 0u;
        bytes nextI = i;
        u32 runColor = defaultColor;

        if (i + 1u < textLen && text[i] == '*' && text[i + 1u] == '*') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '*' && text[close + 1u] == '*'))
                close++;

            if (close + 1u < textLen) {
                matched = true;
                kind = RICH_SPAN_BOLD;
                runStart = i + 2u;
                runEnd = close;
                nextI = close + 2u;
            }
        } else if (text[i] == '`') {
            bytes close = i + 1u;
            while (close < textLen && text[close] != '`')
                close++;

            if (close < textLen) {
                matched = true;
                kind = RICH_SPAN_CODE;
                runStart = i + 1u;
                runEnd = close;
                nextI = close + 1u;
                runColor = 0xFBBF24FFu;
            }
        } else if (i + 1u < textLen && text[i] == '~' && text[i + 1u] == '~') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '~' && text[close + 1u] == '~'))
                close++;

            if (close + 1u < textLen) {
                matched = true;
                kind = RICH_SPAN_STRIKE;
                runStart = i + 2u;
                runEnd = close;
                nextI = close + 2u;
                runColor = Theme_color(THEME_COLOR_TEXT_MUTED);
            }
        } else if (isDiscord && i + 1u < textLen && text[i] == '|' && text[i + 1u] == '|') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '|' && text[close + 1u] == '|'))
                close++;

            if (close + 1u < textLen) {
                matched = true;
                kind = RICH_SPAN_SPOILER;
                runStart = i + 2u;
                runEnd = close;
                nextI = close + 2u;
                runColor = Theme_color(THEME_COLOR_TEXT);
            }
        } else if (isDiscord && i + 1u < textLen && text[i] == '_' && text[i + 1u] == '_') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '_' && text[close + 1u] == '_'))
                close++;

            if (close + 1u < textLen) {
                matched = true;
                kind = RICH_SPAN_UNDERLINE;
                runStart = i + 2u;
                runEnd = close;
                nextI = close + 2u;
            }
        } else if (isDiscord && text[i] == '<' && i + 3u < textLen && text[i + 1u] == 't' && text[i + 2u] == ':') {
            utf8 tsBuf[96];
            bytes tsEnd = i;
            if (mdParseDiscordTimestamp(text, textLen, i, &tsEnd, tsBuf, sizeof(tsBuf))) {
                if (i > plainStart)
                    mdAddRichRun(rl, RICH_SPAN_TEXT, text + plainStart, i - plainStart, nullptr, 0u, defaultColor);

                mdAddRichRun(rl, RICH_SPAN_CODE, tsBuf, strlen(tsBuf), nullptr, 0u, Theme_color(THEME_COLOR_TEXT));
                i = tsEnd;
                plainStart = i;
                continue;
            }
        } else if (isDiscord && text[i] == '<' && i + 3u < textLen &&
                   (text[i + 1u] == '@' || text[i + 1u] == '#')) {
            bytes close = i + 2u;
            while (close < textLen && text[close] != '>' && !mdIsSpace(text[close]))
                close++;

            if (close < textLen && text[close] == '>' && close > i + 2u) {
                matched = true;
                kind = RICH_SPAN_MENTION;
                runStart = i + 1u;
                runEnd = close;
                nextI = close + 1u;
                runColor = Theme_color(THEME_COLOR_ACCENT);
            }
        } else if (isDiscord && (text[i] == '@' || text[i] == '#')) {
            bool boundary = (i == 0u || mdIsSpace(text[i - 1u]) || text[i - 1u] == '(');
            if (boundary && i + 1u < textLen && mdIsIdentChar(text[i + 1u])) {
                bytes end = i + 1u;
                while (end < textLen && (mdIsIdentChar(text[end]) || text[end] == '.'))
                    end++;

                matched = true;
                kind = RICH_SPAN_MENTION;
                runStart = i;
                runEnd = end;
                nextI = end;
                runColor = Theme_color(THEME_COLOR_ACCENT);
            }
        } else if (text[i] == '*') {
            bytes close = i + 1u;
            while (close < textLen && text[close] != '*')
                close++;

            if (close < textLen) {
                matched = true;
                kind = RICH_SPAN_ITALIC;
                runStart = i + 1u;
                runEnd = close;
                nextI = close + 1u;
                runColor = 0xCBD5E1FFu;
            }
        } else if (text[i] == '[') {
            bytes labelEnd = i + 1u;
            while (labelEnd < textLen && text[labelEnd] != ']')
                labelEnd++;

            if (labelEnd + 1u < textLen && text[labelEnd + 1u] == '(') {
                bytes urlEnd = labelEnd + 2u;
                while (urlEnd < textLen && text[urlEnd] != ')')
                    urlEnd++;

                if (urlEnd < textLen) {
                    matched = true;
                    kind = RICH_SPAN_LINK;
                    runStart = i + 1u;
                    runEnd = labelEnd;
                    urlPtr = text + labelEnd + 2u;
                    urlLen = urlEnd - (labelEnd + 2u);
                    nextI = urlEnd + 1u;
                    runColor = 0x60A5FAFFu;
                }
            }
        }

        if (matched) {
            if (i > plainStart)
                mdAddRichRun(rl, RICH_SPAN_TEXT, text + plainStart, i - plainStart, nullptr, 0u, defaultColor);

            mdAddRichRun(rl, kind, text + runStart, runEnd - runStart, urlPtr, urlLen, runColor);
            i = nextI;
            plainStart = i;
        } else {
            i++;
        }
    }

    if (textLen > plainStart)
        mdAddRichRun(rl, RICH_SPAN_TEXT, text + plainStart, textLen - plainStart, nullptr, 0u, defaultColor);
}

static f32 mdEmitRichInline(MarkdownPanel mp, Panel parent, f32 x, f32 y, f32 maxW,
                            string text, bytes textLen, f32 fontSize, u32 defaultColor)
{
    RichLabel rl = RichLabel(maxW, fontSize * 1.6f);
    if (!rl.pointer)
        return 0.0f;

    RichLabel_setFontFamily(rl, MarkdownPanel_fontFamilyField(mp));
    RichLabel_setMonoFamily(rl, MarkdownPanel_monoFamilyField(mp));
    RichLabel_setFontSize(rl, fontSize);
    mdPopulateRichInline(mp, rl, text, textLen, defaultColor);

    f32 ch = RichLabel_contentHeight(rl);
    if (ch < fontSize * 1.4f)
        ch = fontSize * 1.4f;

    Panel rp = RichLabel_panel(rl);
    Panel_setLocation(rp, x, y);
    Panel_setSize(rp, maxW, ch);
    if (!Panel_add(parent, rp)) {
        RichLabel_destroy(&rl);
        return 0.0f;
    }
    return ch;
}

static fn mdOnTaskClick(Panel panel, f32 lx, f32 ly, any ud)
{
    MdTaskSlot *slot = (MdTaskSlot*) ud;
    if (!slot || !panel.pointer)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    if (lx < 0.0f || ly < 0.0f || lx > w || ly > h)
        return;

    bool next = !MdTask_checkedField(slot);
    MdTask_setCheckedField(slot, next);

    Panel_setBackground(panel, next ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_SURFACE_ALT));
    Panel_setBorder(panel,
                    next ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER),
                    1.0f);
    Label lbl = MdTask_labelField(slot);
    if (lbl.pointer) {
        Label_setText(lbl, next ? "x" : " ");
        Label_setColor(lbl, next ? Theme_color(THEME_COLOR_ACCENT_FG) : Theme_color(THEME_COLOR_TEXT_MUTED));
    }
}

static MdTaskSlot *mdAcquireTaskSlot(MarkdownPanel mp, u32 idx, bool defaultChecked)
{
    u32 count = MarkdownPanel_taskCountField(mp);
    u32 cap = MarkdownPanel_taskCapField(mp);
    MdTaskSlot *tasks = MarkdownPanel_tasksField(mp);

    if (idx < count && tasks)
        return &tasks[idx];

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : MD_INIT_TASK_CAP;
        MdTaskSlot *next = (MdTaskSlot*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(MdTaskSlot));
        if (!next)
            return nullptr;

        if (tasks && count > 0u)
            memcpy(next, tasks, (bytes) count * sizeof(MdTaskSlot));

        if (tasks)
            MemoryArena_free(Darling_arena(), tasks);

        MarkdownPanel_setTaskStorage(mp, next, nextCap);
        tasks = next;
    }

    MdTask_setHandles(&tasks[count], mp, idx, Panel_zero(), Label_zero(), defaultChecked);
    MarkdownPanel_setTaskCountField(mp, count + 1u);
    return &tasks[count];
}

static fn mdRebindTaskCallbacks(MarkdownPanel mp)
{
    MdTaskSlot *tasks = MarkdownPanel_tasksField(mp);
    u32 count = MarkdownPanel_taskCountField(mp);
    for (u32 i = 0u; i < count; i++) {
        Panel box = MdTask_boxField(&tasks[i]);
        if (box.pointer)
            Panel_onRelease(box, mdOnTaskClick, &tasks[i]);
    }
}

static f32 mdEmitTaskRow(MarkdownPanel mp, f32 x, f32 y, f32 maxW,
                         u32 taskOrdinal, bool defaultChecked, string text, bytes textLen)
{
    Panel base = MarkdownPanel_baseMut(mp);
    f32 baseFs = MarkdownPanel_baseFontSizeField(mp);
    f32 boxSz = 18.0f;
    f32 rowW = maxW > 40.0f ? maxW : 80.0f;
    f32 textW = rowW - boxSz - 10.0f;
    if (textW < 40.0f)
        textW = 40.0f;

    MdTaskSlot *slot = mdAcquireTaskSlot(mp, taskOrdinal, defaultChecked);
    bool checked = slot ? MdTask_checkedField(slot) : defaultChecked;

    Panel row = Panel(rowW, 28.0f);
    Panel box = Panel(boxSz, boxSz);
    Label chk = Label(checked ? "x" : " ",
                       checked ? Theme_color(THEME_COLOR_ACCENT_FG) : Theme_color(THEME_COLOR_TEXT_MUTED));
    if (!row.pointer || !box.pointer || !chk.pointer || !Panel_addLabel(box, chk) || !Panel_add(row, box)) {
        Label_destroy(&chk);
        Panel_destroy(&box);
        Panel_destroy(&row);
        return 0.0f;
    }

    Label_setFont(chk, "Menlo", 11.5f, true);
    Label_setOffset(chk, 5.0f, 1.0f);
    Panel_setLocation(box, 0.0f, 2.0f);
    Panel_setRadius(box, 4.0f);
    Panel_setBackground(box, checked ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_SURFACE_ALT));
    Panel_setBorder(box, checked ? Theme_color(THEME_COLOR_ACCENT) : Theme_color(THEME_COLOR_BORDER), 1.0f);
    Panel_setCursor(box, WINDOW_CURSOR_POINTING_HAND);

    if (slot)
        MdTask_setHandles(slot, mp, taskOrdinal, box, chk, checked);

    u32 txtCol = checked ? Theme_color(THEME_COLOR_TEXT_MUTED) : 0xE5E7EBFFu;
    f32 rh = mdEmitRichInline(mp, row, boxSz + 10.0f, 0.0f, textW, text, textLen, baseFs, txtCol);
    f32 rowH = rh > boxSz + 4.0f ? rh : (boxSz + 4.0f);
    Panel_setBackground(row, 0u);
    Panel_setLocation(row, x, y);
    Panel_setSize(row, rowW, rowH);
    if (!Panel_add(base, row)) {
        Panel_destroy(&row);
        return 0.0f;
    }
    return rowH;
}

static bool mdMatchGfmAlert(string text, bytes len, string *outTitle, u32 *outColor)
{
    if (!text || len < 7u)
        return false;

    if (mdStartsWithCI(text, len, "[!NOTE]")) {
        *outTitle = "NOTE";
        *outColor = 0x3B82F6FFu;
        return true;
    }
    if (mdStartsWithCI(text, len, "[!TIP]")) {
        *outTitle = "TIP";
        *outColor = 0x22C55EFFu;
        return true;
    }
    if (mdStartsWithCI(text, len, "[!IMPORTANT]")) {
        *outTitle = "IMPORTANT";
        *outColor = 0xA855F7FFu;
        return true;
    }
    if (mdStartsWithCI(text, len, "[!WARNING]")) {
        *outTitle = "WARNING";
        *outColor = 0xF59E0BFFu;
        return true;
    }
    if (mdStartsWithCI(text, len, "[!CAUTION]")) {
        *outTitle = "CAUTION";
        *outColor = 0xEF4444FFu;
        return true;
    }
    return false;
}

static f32 mdEmitAlertCard(MarkdownPanel mp, f32 x, f32 y, f32 maxW,
                           string title, u32 color, string body, bytes bodyLen)
{
    Panel base = MarkdownPanel_baseMut(mp);
    f32 baseFs = MarkdownPanel_baseFontSizeField(mp);
    f32 padX = 14.0f;
    f32 padY = 10.0f;
    f32 innerW = maxW - padX * 2.0f;
    if (innerW < 40.0f)
        innerW = 40.0f;

    Panel card = Panel(maxW, 48.0f);
    Panel stripe = Panel(4.0f, 48.0f);
    Label titleLbl = Label(title, color);
    if (!card.pointer || !stripe.pointer || !titleLbl.pointer || !Panel_addLabel(card, titleLbl) || !Panel_add(card, stripe)) {
        Label_destroy(&titleLbl);
        Panel_destroy(&stripe);
        Panel_destroy(&card);
        return 0.0f;
    }

    Label_setFont(titleLbl, MarkdownPanel_fontFamilyField(mp), baseFs * 0.95f, true);
    Label_setOffset(titleLbl, padX, padY);
    f32 th = 0.0f;
    Label_measure(titleLbl, nullptr, &th);

    f32 bodyH = 0.0f;
    if (bodyLen > 0u)
        bodyH = mdEmitRichInline(mp, card, padX, padY + th + 4.0f, innerW, body, bodyLen, baseFs, 0xE5E7EBFFu);

    f32 totalH = padY + th + (bodyH > 0.0f ? (4.0f + bodyH) : 0.0f) + padY;
    Panel_setLocation(card, x, y);
    Panel_setSize(card, maxW, totalH);
    Panel_setBackground(card, (color & 0xFFFFFF00u) | 0x1Au);
    Panel_setBorder(card, (color & 0xFFFFFF00u) | 0x55u, 1.0f);
    Panel_setRadius(card, 8.0f);
    Panel_setClipsChildren(card, true);

    Panel_setLocation(stripe, 0.0f, 0.0f);
    Panel_setSize(stripe, 4.0f, totalH);
    Panel_setBackground(stripe, color);

    if (!Panel_add(base, card)) {
        Panel_destroy(&card);
        return 0.0f;
    }
    return totalH;
}

static f32 mdEmitDiscordQuote(MarkdownPanel mp, f32 x, f32 y, f32 maxW,
                              string text, bytes textLen)
{
    Panel base = MarkdownPanel_baseMut(mp);
    f32 baseFs = MarkdownPanel_baseFontSizeField(mp);
    f32 barW = 3.0f;
    f32 textX = barW + 10.0f;
    f32 innerW = maxW - textX;
    if (innerW < 40.0f)
        innerW = 40.0f;

    Panel row = Panel(maxW, 24.0f);
    Panel bar = Panel(barW, 24.0f);
    if (!row.pointer || !bar.pointer || !Panel_add(row, bar)) {
        Panel_destroy(&bar);
        Panel_destroy(&row);
        return 0.0f;
    }

    f32 bh = mdEmitRichInline(mp, row, textX, 2.0f, innerW, text, textLen, baseFs, 0xCBD5E1FFu);
    f32 rowH = bh + 4.0f;
    Panel_setLocation(row, x, y);
    Panel_setSize(row, maxW, rowH);
    Panel_setBackground(row, 0u);
    Panel_setLocation(bar, 0.0f, 2.0f);
    Panel_setSize(bar, barW, rowH - 4.0f);
    Panel_setRadius(bar, 1.5f);
    Panel_setBackground(bar, 0x4E5058FFu);

    if (!Panel_add(base, row)) {
        Panel_destroy(&row);
        return 0.0f;
    }
    return rowH;
}

static fn mdRebuildBlocks(MarkdownPanel mp, f32 availW)
{
    if (!mp.pointer)
        return;

    Panel base = MarkdownPanel_baseMut(mp);
    Panel_clearChildren(base);
    mdFreeOwnedTexts(mp);

    utf8 *src = MarkdownPanel_sourceField(mp);
    if (!src || src[0] == '\0') {
        MarkdownPanel_setContentHeightField(mp, 0.0f);
        MarkdownPanel_setLastLayoutWField(mp, availW);
        MarkdownPanel_setDirtyField(mp, false);
        return;
    }

    f32 padX = 12.0f;
    f32 padY = 10.0f;
    f32 innerW = availW - padX * 2.0f;
    if (innerW < 80.0f)
        innerW = 80.0f;

    MarkdownFlavor flavor = MarkdownPanel_flavorField(mp);
    f32 baseFs = MarkdownPanel_baseFontSizeField(mp);
    f32 curY = padY;
    bytes len = strlen(src);
    bytes pos = 0u;
    u32 taskOrdinal = 0u;

    while (pos < len) {
        bytes lineEnd = mdLineEnd(src, len, pos);
        bytes lineLen = lineEnd - pos;
        string line = src + pos;

        bytes trim = 0u;
        while (trim < lineLen && mdIsSpace(line[trim]))
            trim++;

        if (trim >= lineLen) {
            pos = mdNextLine(src, len, pos);
            curY += baseFs * 0.45f;
            continue;
        }

        if (mdStartsWith(line + trim, lineLen - trim, "```")) {
            pos = mdNextLine(src, len, pos);
            bytes codeStart = pos;
            bytes codeEnd = pos;
            while (pos < len) {
                bytes nextEnd = mdLineEnd(src, len, pos);
                bytes nextLen = nextEnd - pos;
                bytes t2 = 0u;
                while (t2 < nextLen && mdIsSpace(src[pos + t2]))
                    t2++;

                if (mdStartsWith(src + pos + t2, nextLen - t2, "```")) {
                    pos = mdNextLine(src, len, pos);
                    break;
                }
                codeEnd = nextEnd;
                pos = mdNextLine(src, len, pos);
            }
            bytes codeLen = codeEnd > codeStart ? codeEnd - codeStart : 0u;
            f32 bh = mdAddStyledTextBlock(mp, padX, curY, innerW,
                                          src + codeStart, codeLen,
                                          baseFs * 0.9f, 0xE2E8F0FFu,
                                          false, true, false,
                                          0x0F172AFFu, 12.0f, 10.0f);
            curY += bh + 8.0f;
            continue;
        }

        if (flavor == MARKDOWN_FLAVOR_DISCORD &&
            mdStartsWith(line + trim, lineLen - trim, "-# ")) {
            bytes subStart = trim + 3u;
            while (subStart < lineLen && mdIsSpace(line[subStart]))
                subStart++;

            f32 bh = mdEmitRichInline(mp, base, padX, curY, innerW,
                                      line + subStart, lineLen - subStart,
                                      baseFs * 0.78f, Theme_color(THEME_COLOR_TEXT_MUTED));
            curY += bh + 4.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (line[trim] == '#') {
            u32 level = 0u;
            bytes hPos = trim;
            while (hPos < lineLen && line[hPos] == '#' && level < 6u) {
                level++;
                hPos++;
            }
            if (hPos < lineLen && mdIsSpace(line[hPos])) {
                while (hPos < lineLen && mdIsSpace(line[hPos]))
                    hPos++;

                f32 scales[6];
                scales[0] = 2.0f;
                scales[1] = 1.6f;
                scales[2] = 1.35f;
                scales[3] = 1.15f;
                scales[4] = 1.0f;
                scales[5] = 0.9f;
                f32 hFs = baseFs * scales[level - 1u];
                f32 bh = mdAddStyledTextBlock(mp, padX, curY, innerW,
                                              line + hPos, lineLen - hPos,
                                              hFs, 0xF8FAFCFFu,
                                              true, false, false,
                                              0u, 0.0f, 2.0f);
                curY += bh + 6.0f;
                pos = mdNextLine(src, len, pos);
                continue;
            }
        }

        if (mdIsHrLine(line, lineLen)) {
            Panel hr = Panel(innerW, 2.0f);
            if (hr.pointer) {
                Panel_setLocation(hr, padX, curY + 4.0f);
                Panel_setBackground(hr, Theme_color(THEME_COLOR_BORDER));
                Panel_add(base, hr);
            }
            curY += 12.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (line[trim] == '>') {
            bytes qPos = trim + 1u;
            if (qPos < lineLen && mdIsSpace(line[qPos]))
                qPos++;

            if (flavor == MARKDOWN_FLAVOR_GITHUB) {
                string alertTitle = nullptr;
                u32 alertColor = 0u;
                if (mdMatchGfmAlert(line + qPos, lineLen - qPos, &alertTitle, &alertColor)) {
                    utf8 alertBody[MD_TEXT_BUF_CAP];
                    bytes bodyLen = 0u;
                    pos = mdNextLine(src, len, pos);
                    while (pos < len) {
                        bytes nEnd = mdLineEnd(src, len, pos);
                        bytes nLen = nEnd - pos;
                        bytes nt = 0u;
                        while (nt < nLen && mdIsSpace(src[pos + nt]))
                            nt++;

                        if (nt >= nLen || src[pos + nt] != '>')
                            break;

                        bytes nq = nt + 1u;
                        if (nq < nLen && mdIsSpace(src[pos + nq]))
                            nq++;

                        if (bodyLen > 0u && bodyLen + 1u < MD_TEXT_BUF_CAP)
                            alertBody[bodyLen++] = '\n';

                        bytes segLen = nLen - nq;
                        if (bodyLen + segLen >= MD_TEXT_BUF_CAP)
                            segLen = MD_TEXT_BUF_CAP - 1u - bodyLen;

                        if (segLen > 0u) {
                            memcpy(alertBody + bodyLen, src + pos + nq, segLen);
                            bodyLen += segLen;
                        }
                        pos = mdNextLine(src, len, pos);
                    }
                    alertBody[bodyLen] = '\0';
                    f32 bh = mdEmitAlertCard(mp, padX, curY, innerW,
                                             alertTitle, alertColor, alertBody, bodyLen);
                    curY += bh + 8.0f;
                    continue;
                }
            }

            if (flavor == MARKDOWN_FLAVOR_DISCORD) {
                f32 bh = mdEmitDiscordQuote(mp, padX, curY, innerW, line + qPos, lineLen - qPos);
                curY += bh + 4.0f;
                pos = mdNextLine(src, len, pos);
                continue;
            }

            f32 bh = mdAddStyledTextBlock(mp, padX, curY, innerW,
                                          line + qPos, lineLen - qPos,
                                          baseFs, 0xCBD5E1FFu,
                                          false, false, false,
                                          0x1E293BFFu, 12.0f, 8.0f);
            curY += bh + 6.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (flavor != MARKDOWN_FLAVOR_DISCORD && mdIsTableRow(line, lineLen)) {
            bytes nextPos = mdNextLine(src, len, pos);
            bytes nextEnd = mdLineEnd(src, len, nextPos);
            if (nextPos < len) {
                utf8 hdrCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
                TableAlign aligns[MD_MAX_TABLE_COLS];
                u32 colCount = 0u;
                bool validTable = false;

                if (flavor == MARKDOWN_FLAVOR_GITHUB) {
                    validTable = mdIsValidGfmTable(line, lineLen, src + nextPos, nextEnd - nextPos,
                                                   hdrCells, aligns, &colCount);
                } else if (mdIsTableSepRow(src + nextPos, nextEnd - nextPos)) {
                    utf8 sepCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
                    colCount = mdSplitTableCells(line, lineLen, hdrCells, nullptr);
                    (discard) mdSplitTableCells(src + nextPos, nextEnd - nextPos, sepCells, aligns);
                    validTable = (colCount > 0u);
                }

                if (validTable) {
                    pos = mdNextLine(src, len, nextPos);
                    f32 rowH = baseFs * 2.0f;
                    f32 colW = innerW / (f32) colCount;
                    TablePanel tbl = TablePanel_2(innerW, rowH * 2.0f);
                    if (tbl.pointer) {
                        for (u32 ci = 0u; ci < colCount; ci++)
                            TablePanel_addColumn(tbl, hdrCells[ci], colW, aligns[ci], false);

                        u32 rowsAdded = 0u;
                        while (pos < len) {
                            bytes rEnd = mdLineEnd(src, len, pos);
                            bytes rLen = rEnd - pos;
                            if (!mdIsTableRow(src + pos, rLen))
                                break;

                            utf8 rowCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
                            string cellPtrs[MD_MAX_TABLE_COLS];
                            u32 gotCols = mdSplitTableCells(src + pos, rLen, rowCells, nullptr);
                            for (u32 ci = 0u; ci < colCount; ci++)
                                cellPtrs[ci] = ci < gotCols ? rowCells[ci] : "";

                            TablePanel_addRow(tbl, cellPtrs, colCount);
                            rowsAdded++;
                            pos = mdNextLine(src, len, pos);
                        }

                        f32 tblH = rowH * (f32) (rowsAdded + 1u) + 8.0f;
                        Panel tblPanel = TablePanel_panel(tbl);
                        Panel_setLocation(tblPanel, padX, curY);
                        Panel_setSize(tblPanel, innerW, tblH);
                        Panel_add(base, tblPanel);
                        curY += tblH + 8.0f;
                        continue;
                    }
                }
            }
        }

        if ((line[trim] == '-' || line[trim] == '*') &&
            trim + 1u < lineLen && mdIsSpace(line[trim + 1u])) {
            bytes textStart = trim + 2u;
            while (textStart < lineLen && mdIsSpace(line[textStart]))
                textStart++;

            if (flavor == MARKDOWN_FLAVOR_GITHUB &&
                textStart + 3u < lineLen &&
                line[textStart] == '[' &&
                (line[textStart + 1u] == ' ' || line[textStart + 1u] == 'x' || line[textStart + 1u] == 'X') &&
                line[textStart + 2u] == ']' &&
                mdIsSpace(line[textStart + 3u])) {
                bool checked = (line[textStart + 1u] == 'x' || line[textStart + 1u] == 'X');
                bytes itemStart = textStart + 4u;
                while (itemStart < lineLen && mdIsSpace(line[itemStart]))
                    itemStart++;

                f32 bh = mdEmitTaskRow(mp, padX + 6.0f, curY, innerW - 6.0f,
                                       taskOrdinal++, checked,
                                       line + itemStart, lineLen - itemStart);
                curY += bh + 5.0f;
                pos = mdNextLine(src, len, pos);
                continue;
            }

            utf8 itemBuf[MD_TEXT_BUF_CAP];
            bytes textLen = lineLen - textStart;
            if (textLen + 4u >= MD_TEXT_BUF_CAP)
                textLen = MD_TEXT_BUF_CAP - 5u;

            itemBuf[0] = '-';
            itemBuf[1] = ' ';
            memcpy(itemBuf + 2u, line + textStart, textLen);
            f32 bh = mdEmitRichInline(mp, base, padX + 8.0f, curY, innerW - 8.0f,
                                      itemBuf, textLen + 2u, baseFs, 0xE5E7EBFFu);
            curY += bh + 4.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (mdIsDigit(line[trim])) {
            bytes dPos = trim;
            while (dPos < lineLen && mdIsDigit(line[dPos]))
                dPos++;

            if (dPos + 1u < lineLen && line[dPos] == '.' && mdIsSpace(line[dPos + 1u])) {
                f32 bh = mdEmitRichInline(mp, base, padX + 8.0f, curY, innerW - 8.0f,
                                          line + trim, lineLen - trim, baseFs, 0xE5E7EBFFu);
                curY += bh + 4.0f;
                pos = mdNextLine(src, len, pos);
                continue;
            }
        }

        f32 bh = mdEmitRichInline(mp, base, padX, curY, innerW,
                                  line + trim, lineLen - trim, baseFs, 0xE5E7EBFFu);
        curY += bh + 6.0f;
        pos = mdNextLine(src, len, pos);
    }

    mdRebindTaskCallbacks(mp);
    MarkdownPanel_setContentHeightField(mp, curY + padY);
    MarkdownPanel_setLastLayoutWField(mp, availW);
    MarkdownPanel_setDirtyField(mp, false);
}

static fn mdLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    (discard) ud;
    if (!panel.pointer || Panel_kind(panel) != PANEL_KIND_MARKDOWN)
        return;

    MarkdownPanel _h = MarkdownPanel_zero();
    _h.id = TYPE_BYTE_ARRAY;
    _h.pointer = (MarkdownPanelData*) panel.pointer;
    MarkdownPanel_onResolveLayout(_h, resolvedRect);
}

;;CONSTRUCTOR
MarkdownPanel MarkdownPanel_2(f32 width, f32 height)
{
    MarkdownPanelData *d = (MarkdownPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(MarkdownPanelData));
    if (!d)
        return MarkdownPanel_zero();

    memset(d, 0, sizeof(MarkdownPanelData));
    MarkdownPanel mp = MarkdownPanel_zero();
    mp.id = TYPE_BYTE_ARRAY;
    mp.pointer = d;
    Panel base = MarkdownPanel_baseMut(mp);
    PanelHandler h;
    h.panel = base;
    h.instance = mp.pointer;
    h.kind = PANEL_KIND_MARKDOWN;
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, h)) {
        MemoryArena_free(Darling_arena(), mp.pointer);
        return MarkdownPanel_zero();
    }

    MarkdownPanel_setFontFamilyField(mp, "Helvetica");
    MarkdownPanel_setMonoFamilyField(mp, "Menlo");
    MarkdownPanel_setBaseFontSizeField(mp, 14.0f);
    MarkdownPanel_setFlavorField(mp, MARKDOWN_FLAVOR_DEFAULT);
    MarkdownPanel_setDirtyField(mp, true);
    Panel_setOnLayout(base, mdLayoutHook, nullptr);
    return mp;
}

;;CONSTRUCTOR
MarkdownPanel MarkdownPanel_0()
{
    return MarkdownPanel_2(MD_DEFAULT_WIDTH, MD_DEFAULT_HEIGHT);
}

fn MarkdownPanel_onCleanup(MarkdownPanel mp)
{
    if (!mp.pointer)
        return;

    mdFreeOwnedTexts(mp);
    utf8 **arr = MarkdownPanel_ownedTextsField(mp);
    if (arr)
        MemoryArena_free(Darling_arena(), arr);

    MarkdownPanel_setOwnedStorage(mp, nullptr, 0u);

    MdTaskSlot *tasks = MarkdownPanel_tasksField(mp);
    if (tasks)
        MemoryArena_free(Darling_arena(), tasks);

    MarkdownPanel_setTaskStorage(mp, nullptr, 0u);
    MarkdownPanel_setTaskCountField(mp, 0u);

    utf8 *src = MarkdownPanel_sourceField(mp);
    if (src) {
        MemoryArena_free(Darling_arena(), src);
        MarkdownPanel_setSourceField(mp, nullptr);
    }
}

;;DECONSTRUCT
fn MarkdownPanel_destroy(MarkdownPanel *mp)
{
    if (!mp)
        return;

    Panel base = MarkdownPanel_baseMut(*mp);
    if (Panel_parent(base).pointer || Panel_isOwnedByFrame(base)) {
        THROW("MarkdownPanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    MarkdownPanel_onCleanup(*mp);
    Panel_destroy(&base);
}

;;GETTER
Panel MarkdownPanel_panel(MarkdownPanel mp)
{
    return (Panel ) MarkdownPanel_baseConst(mp);
}

fn MarkdownPanel_setMarkdown(MarkdownPanel mp, string md)
{
    if (!mp.pointer)
        return;

    utf8 *prev = MarkdownPanel_sourceField(mp);
    if (prev) {
        MemoryArena_free(Darling_arena(), prev);
        MarkdownPanel_setSourceField(mp, nullptr);
    }

    MarkdownPanel_setTaskCountField(mp, 0u);

    if (md && md[0] != '\0') {
        bytes len = strlen(md);
        utf8 *copy = (utf8*) MemoryArena_alloc(Darling_arena(), 0, len + 1u);
        if (copy) {
            memcpy(copy, md, len + 1u);
            MarkdownPanel_setSourceField(mp, copy);
        }
    }

    MarkdownPanel_setDirtyField(mp, true);
    f32 w = Panel_width(MarkdownPanel_baseConst(mp));
    if (w > 1.0f)
        mdRebuildBlocks(mp, w);
}

;;SETTER
fn MarkdownPanel_setFlavor(MarkdownPanel mp, MarkdownFlavor flavor)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED)
        return;

    MarkdownPanel_setFlavorField(mp, flavor);
    MarkdownPanel_setDirtyField(mp, true);
    f32 w = Panel_width(MarkdownPanel_baseConst(mp));
    if (w > 1.0f)
        mdRebuildBlocks(mp, w);
}

;;GETTER
MarkdownFlavor MarkdownPanel_flavor(MarkdownPanel mp)
{
    return MarkdownPanel_flavorField(mp);
}

;;SETTER
fn MarkdownPanel_setFontFamily(MarkdownPanel mp, string family)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED || !family)
        return;

    MarkdownPanel_setFontFamilyField(mp, family);
    MarkdownPanel_setDirtyField(mp, true);
}

;;SETTER
fn MarkdownPanel_setMonoFamily(MarkdownPanel mp, string family)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED || !family)
        return;

    MarkdownPanel_setMonoFamilyField(mp, family);
    MarkdownPanel_setDirtyField(mp, true);
}

;;SETTER
fn MarkdownPanel_setBaseFontSize(MarkdownPanel mp, f32 px)
{
    MarkdownPanelData *d = mp.pointer;
    if (!d || d == FREED || !isfinite(px) || px <= 1.0f)
        return;

    MarkdownPanel_setBaseFontSizeField(mp, px);
    MarkdownPanel_setDirtyField(mp, true);
}

;;GETTER
f32 MarkdownPanel_contentHeight(MarkdownPanel mp)
{
    return MarkdownPanel_contentHeightField(mp);
}

fn MarkdownPanel_onResolveLayout(MarkdownPanel mp, Rect resolvedRect)
{
    if (!mp.pointer || !Panel_isVisible(MarkdownPanel_baseConst(mp)) || resolvedRect.width < 1.0f)
        return;

    if (MarkdownPanel_dirtyField(mp) ||
        fabsf(resolvedRect.width - MarkdownPanel_lastLayoutWField(mp)) > 0.5f) {
        mdRebuildBlocks(mp, resolvedRect.width);
    }
}
