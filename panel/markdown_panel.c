/** darling/panel/markdown_panel.c -- Markdown block/inline parser Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/markdown_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

_Static_assert(offsetof(MarkdownPanel, base) == 0, "MarkdownPanel must inherit Panel at offset 0");

#define MD_DEFAULT_WIDTH    560.0f
#define MD_DEFAULT_HEIGHT   400.0f
#define MD_MAX_TABLE_COLS   16u
#define MD_TEXT_BUF_CAP     4096u
#define MD_CELL_BUF_CAP     256u

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkdownPanel (graphvex/darling/panel/markdown_panel.c)
 * ============================================================================
 * Retained Markdown display Panel inheriting Panel at offset 0. Parses
 * headings (#..######), paragraphs with inline formatting (**bold**, *italic*,
 * `code`, [link](url), ~~strike~~), fenced code blocks, blockquotes, ordered
 * and unordered lists, horizontal rules, and pipe tables (via TablePanel)
 * into retained child Panels and Labels.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MarkdownPanel (panel/markdown_panel.c)
 * ============================================================================
 * Markdown parser and retained child-Panel layout container.
 *
 * --FIELDS-------------------------------
 * private  Panel base            embedded base Panel at offset 0
 * private  utf8 *source          arena-owned copy of markdown input
 * private  utf8 fontFamily[]     proportional font family
 * private  utf8 monoFamily[]     monospace font family
 * private  f32 baseFontSize      base body font size in pixels
 * private  f32 contentHeight     total laid-out content height
 * private  f32 lastLayoutW       last layout width
 * private  bool dirty            rebuild needed flag
 *
 * --CONSTRUCTORS-------------------------
 * public   MarkdownPanel_0       default-sized MarkdownPanel
 * public   MarkdownPanel_2       sized MarkdownPanel(width, height)
 * public   MarkdownPanel_destroy destroys detached MarkdownPanel
 *
 * --FUNCTIONS----------------------------
 * public   MarkdownPanel_onResolveLayout rebuilds blocks on layout/width change
 * public   MarkdownPanel_onCleanup       frees owned markdown source buffer
 *
 * --GETTERS------------------------------
 * public   MarkdownPanel_panel         returns base Panel pointer
 * public   MarkdownPanel_contentHeight returns computed content height
 *
 * --SETTERS------------------------------
 * public   MarkdownPanel_setMarkdown     sets markdown text and marks dirty
 * public   MarkdownPanel_setFontFamily   sets proportional font family
 * public   MarkdownPanel_setMonoFamily   sets monospace font family
 * public   MarkdownPanel_setBaseFontSize sets base font size in pixels
 * ============================================================================
 */

;;GETTER
static Panel *MarkdownPanel_baseMut(MarkdownPanel *mp)
{
    if (!mp)
        return nullptr;

    return &(*mp).base;
}

;;GETTER
static const Panel *MarkdownPanel_baseConst(const MarkdownPanel *mp)
{
    if (!mp)
        return nullptr;

    return &(*mp).base;
}

;;GETTER
static utf8 *MarkdownPanel_sourceField(const MarkdownPanel *mp)
{
    if (!mp)
        return nullptr;

    return (*mp).source;
}

;;SETTER
static fn MarkdownPanel_setSourceField(MarkdownPanel *mp, utf8 *v)
{
    if (!mp)
        return;

    (*mp).source = v;
}

;;GETTER
static string MarkdownPanel_fontFamilyField(const MarkdownPanel *mp)
{
    if (!mp)
        return "Helvetica";

    return (*mp).fontFamily;
}

;;GETTER
static utf8 *MarkdownPanel_fontFamilyBuf(MarkdownPanel *mp)
{
    if (!mp)
        return nullptr;

    return (*mp).fontFamily;
}

;;SETTER
static fn MarkdownPanel_setFontFamilyField(MarkdownPanel *mp, string family)
{
    if (!mp || !family)
        return;

    bytes n = strlen(family);
    if (n >= MD_FAMILY_CAP)
        n = MD_FAMILY_CAP - 1u;

    utf8 *dst = MarkdownPanel_fontFamilyBuf(mp);
    memcpy(dst, family, n);
    dst[n] = '\0';
}

;;GETTER
static string MarkdownPanel_monoFamilyField(const MarkdownPanel *mp)
{
    if (!mp)
        return "Menlo";

    return (*mp).monoFamily;
}

;;GETTER
static utf8 *MarkdownPanel_monoFamilyBuf(MarkdownPanel *mp)
{
    if (!mp)
        return nullptr;

    return (*mp).monoFamily;
}

;;SETTER
static fn MarkdownPanel_setMonoFamilyField(MarkdownPanel *mp, string family)
{
    if (!mp || !family)
        return;

    bytes n = strlen(family);
    if (n >= MD_FAMILY_CAP)
        n = MD_FAMILY_CAP - 1u;

    utf8 *dst = MarkdownPanel_monoFamilyBuf(mp);
    memcpy(dst, family, n);
    dst[n] = '\0';
}

;;GETTER
static f32 MarkdownPanel_baseFontSizeField(const MarkdownPanel *mp)
{
    if (!mp)
        return 14.0f;

    return (*mp).baseFontSize;
}

;;SETTER
static fn MarkdownPanel_setBaseFontSizeField(MarkdownPanel *mp, f32 px)
{
    if (!mp)
        return;

    (*mp).baseFontSize = px;
}

;;GETTER
static f32 MarkdownPanel_contentHeightField(const MarkdownPanel *mp)
{
    if (!mp)
        return 0.0f;

    return (*mp).contentHeight;
}

;;SETTER
static fn MarkdownPanel_setContentHeightField(MarkdownPanel *mp, f32 h)
{
    if (!mp)
        return;

    (*mp).contentHeight = h;
}

;;GETTER
static f32 MarkdownPanel_lastLayoutWField(const MarkdownPanel *mp)
{
    if (!mp)
        return 0.0f;

    return (*mp).lastLayoutW;
}

;;SETTER
static fn MarkdownPanel_setLastLayoutWField(MarkdownPanel *mp, f32 w)
{
    if (!mp)
        return;

    (*mp).lastLayoutW = w;
}

;;GETTER
static bool MarkdownPanel_dirtyField(const MarkdownPanel *mp)
{
    if (!mp)
        return false;

    return (*mp).dirty;
}

;;SETTER
static fn MarkdownPanel_setDirtyField(MarkdownPanel *mp, bool v)
{
    if (!mp)
        return;

    (*mp).dirty = v;
}

static bool mdIsSpace(utf8 c)
{
    return c == ' ' || c == '\t';
}

static bool mdIsDigit(utf8 c)
{
    return c >= '0' && c <= '9';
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

static f32 mdAddStyledTextBlock(MarkdownPanel *mp, f32 x, f32 y, f32 maxW,
                                string text, bytes textLen, f32 fontSize,
                                u32 colorRGBA, bool bold, bool useMono,
                                bool underline, u32 bgRGBA, f32 padX, f32 padY)
{
    Panel *base = MarkdownPanel_baseMut(mp);
    utf8 buf[MD_TEXT_BUF_CAP];
    bytes copyLen = textLen < (MD_TEXT_BUF_CAP - 1u) ? textLen : (MD_TEXT_BUF_CAP - 1u);
    if (copyLen > 0u && text)
        memcpy(buf, text, copyLen);

    buf[copyLen] = '\0';

    Label *lbl = Label(buf, colorRGBA);
    if (!lbl)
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
    Panel *row = Panel(maxW, boxH);
    if (!row) {
        Label_destroy(lbl);
        return 0.0f;
    }

    Panel_setLocation(row, x, y);
    Panel_setBackground(row, bgRGBA);
    if (bgRGBA != 0u)
        Panel_setRadius(row, 6.0f);

    Panel_addLabel(row, lbl);
    Panel_add(base, row);
    return boxH;
}

static f32 mdEmitParagraphWithInline(MarkdownPanel *mp, f32 x, f32 y, f32 maxW,
                                     string text, bytes textLen)
{
    f32 fontSize = MarkdownPanel_baseFontSizeField(mp);
    utf8 plain[MD_TEXT_BUF_CAP];
    bytes outLen = 0u;
    bytes i = 0u;
    bool hasSpecial = false;

    while (i < textLen && outLen + 1u < MD_TEXT_BUF_CAP) {
        if (text[i] == '*' && i + 1u < textLen && text[i + 1u] == '*') {
            hasSpecial = true;
            break;
        }
        if (text[i] == '*' || text[i] == '`') {
            hasSpecial = true;
            break;
        }
        if (text[i] == '~' && i + 1u < textLen && text[i + 1u] == '~') {
            hasSpecial = true;
            break;
        }
        if (text[i] == '[') {
            hasSpecial = true;
            break;
        }
        plain[outLen++] = text[i++];
    }

    if (!hasSpecial) {
        return mdAddStyledTextBlock(mp, x, y, maxW, text, textLen, fontSize,
                                    0xE5E7EBFFu, false, false, false, 0u, 0.0f, 2.0f);
    }

    Panel *base = MarkdownPanel_baseMut(mp);
    Panel *para = Panel(maxW, fontSize * 1.6f);
    if (!para)
        return 0.0f;

    Panel_setLocation(para, x, y);
    Panel_setBackground(para, 0u);

    f32 curX = 0.0f;
    f32 curY = 0.0f;
    f32 lineH = fontSize * 1.45f;

    i = 0u;
    while (i < textLen) {
        bool isBold = false;
        bool isItalic = false;
        bool isCode = false;
        bool isStrike = false;
        bool isLink = false;
        bytes runStart = i;
        bytes runEnd = i;

        if (i + 1u < textLen && text[i] == '*' && text[i + 1u] == '*') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '*' && text[close + 1u] == '*'))
                close++;

            if (close + 1u < textLen) {
                isBold = true;
                runStart = i + 2u;
                runEnd = close;
                i = close + 2u;
            }
        } else if (text[i] == '`') {
            bytes close = i + 1u;
            while (close < textLen && text[close] != '`')
                close++;

            if (close < textLen) {
                isCode = true;
                runStart = i + 1u;
                runEnd = close;
                i = close + 1u;
            }
        } else if (i + 1u < textLen && text[i] == '~' && text[i + 1u] == '~') {
            bytes close = i + 2u;
            while (close + 1u < textLen && !(text[close] == '~' && text[close + 1u] == '~'))
                close++;

            if (close + 1u < textLen) {
                isStrike = true;
                runStart = i + 2u;
                runEnd = close;
                i = close + 2u;
            }
        } else if (text[i] == '*') {
            bytes close = i + 1u;
            while (close < textLen && text[close] != '*')
                close++;

            if (close < textLen) {
                isItalic = true;
                runStart = i + 1u;
                runEnd = close;
                i = close + 1u;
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
                    isLink = true;
                    runStart = i + 1u;
                    runEnd = labelEnd;
                    i = urlEnd + 1u;
                }
            }
        }

        if (runEnd == runStart && i == runStart) {
            runStart = i;
            i++;
            while (i < textLen && text[i] != '*' && text[i] != '`' &&
                   text[i] != '~' && text[i] != '[') {
                i++;
            }
            runEnd = i;
        }

        bytes copyLen = runEnd - runStart;
        if (copyLen == 0u)
            continue;

        if (copyLen >= MD_TEXT_BUF_CAP)
            copyLen = MD_TEXT_BUF_CAP - 1u;

        memcpy(plain, text + runStart, copyLen);
        plain[copyLen] = '\0';

        u32 color = 0xE5E7EBFFu;
        if (isLink)
            color = 0x60A5FAFFu;
        else if (isCode)
            color = 0xFBBF24FFu;
        else if (isItalic)
            color = 0xCBD5E1FFu;
        else if (isStrike)
            color = 0x64748BFFu;

        Label *lbl = Label(plain, color);
        if (!lbl)
            continue;

        string fam = isCode ? MarkdownPanel_monoFamilyField(mp) : MarkdownPanel_fontFamilyField(mp);
        Label_setFont(lbl, fam, fontSize, isBold);
        if (isLink)
            Label_setUnderline(lbl, true);

        Label_setWrap(lbl, LABEL_WRAP_WORD);
        Label_setMaxWidth(lbl, maxW);
        Label_setHighlightable(lbl, true);

        f32 rw = 0.0f;
        f32 rh = 0.0f;
        Label_measure(lbl, &rw, &rh);
        if (curX > 0.0f && curX + rw > maxW) {
            curX = 0.0f;
            curY += lineH;
        }
        Label_setOffset(lbl, curX, curY);
        Panel_addLabel(para, lbl);
        curX += rw;
        if (rh > lineH)
            lineH = rh;
    }

    f32 totalH = curY + lineH + 4.0f;
    Panel_setHeight(para, totalH);
    Panel_add(base, para);
    return totalH;
}

static fn mdRebuildBlocks(MarkdownPanel *mp, f32 availW)
{
    if (!mp)
        return;

    Panel *base = MarkdownPanel_baseMut(mp);
    Panel_clearChildren(base);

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

    f32 baseFs = MarkdownPanel_baseFontSizeField(mp);
    f32 curY = padY;
    bytes len = strlen(src);
    bytes pos = 0u;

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
            Panel *hr = Panel(innerW, 2.0f);
            if (hr) {
                Panel_setLocation(hr, padX, curY + 4.0f);
                Panel_setBackground(hr, 0x334155FFu);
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

            f32 bh = mdAddStyledTextBlock(mp, padX, curY, innerW,
                                          line + qPos, lineLen - qPos,
                                          baseFs, 0xCBD5E1FFu,
                                          false, false, false,
                                          0x1E293BFFu, 12.0f, 8.0f);
            curY += bh + 6.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (mdIsTableRow(line, lineLen)) {
            bytes nextPos = mdNextLine(src, len, pos);
            bytes nextEnd = mdLineEnd(src, len, nextPos);
            if (nextPos < len && mdIsTableSepRow(src + nextPos, nextEnd - nextPos)) {
                utf8 hdrCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
                utf8 sepCells[MD_MAX_TABLE_COLS][MD_CELL_BUF_CAP];
                TableAlign aligns[MD_MAX_TABLE_COLS];
                u32 colCount = mdSplitTableCells(line, lineLen, hdrCells, nullptr);
                mdSplitTableCells(src + nextPos, nextEnd - nextPos, sepCells, aligns);
                pos = mdNextLine(src, len, nextPos);

                if (colCount > 0u) {
                    f32 rowH = baseFs * 2.0f;
                    f32 colW = innerW / (f32) colCount;
                    TablePanel *tbl = TablePanel_2(innerW, rowH * 2.0f);
                    if (tbl) {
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
                        Panel *tblPanel = TablePanel_panel(tbl);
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
            utf8 itemBuf[MD_TEXT_BUF_CAP];
            bytes textStart = trim + 2u;
            bytes textLen = lineLen - textStart;
            if (textLen + 4u >= MD_TEXT_BUF_CAP)
                textLen = MD_TEXT_BUF_CAP - 5u;

            itemBuf[0] = '-';
            itemBuf[1] = ' ';
            memcpy(itemBuf + 2u, line + textStart, textLen);
            f32 bh = mdAddStyledTextBlock(mp, padX + 8.0f, curY, innerW - 8.0f,
                                          itemBuf, textLen + 2u,
                                          baseFs, 0xE5E7EBFFu,
                                          false, false, false,
                                          0u, 0.0f, 2.0f);
            curY += bh + 4.0f;
            pos = mdNextLine(src, len, pos);
            continue;
        }

        if (mdIsDigit(line[trim])) {
            bytes dPos = trim;
            while (dPos < lineLen && mdIsDigit(line[dPos]))
                dPos++;

            if (dPos + 1u < lineLen && line[dPos] == '.' && mdIsSpace(line[dPos + 1u])) {
                f32 bh = mdAddStyledTextBlock(mp, padX + 8.0f, curY, innerW - 8.0f,
                                              line + trim, lineLen - trim,
                                              baseFs, 0xE5E7EBFFu,
                                              false, false, false,
                                              0u, 0.0f, 2.0f);
                curY += bh + 4.0f;
                pos = mdNextLine(src, len, pos);
                continue;
            }
        }

        f32 bh = mdEmitParagraphWithInline(mp, padX, curY, innerW, line + trim, lineLen - trim);
        curY += bh + 6.0f;
        pos = mdNextLine(src, len, pos);
    }

    MarkdownPanel_setContentHeightField(mp, curY + padY);
    MarkdownPanel_setLastLayoutWField(mp, availW);
    MarkdownPanel_setDirtyField(mp, false);
}

static fn mdLayoutHook(Panel *panel, Rect resolvedRect, any ud)
{
    (discard) ud;
    if (!panel || Panel_kind(panel) != PANEL_KIND_MARKDOWN)
        return;

    MarkdownPanel_onResolveLayout((MarkdownPanel*) panel, resolvedRect);
}

;;CONSTRUCTOR
MarkdownPanel *MarkdownPanel_2(f32 width, f32 height)
{
    MarkdownPanel *mp = (MarkdownPanel*) MemoryArena_alloc(
        Darling_arena(), 0, sizeof(MarkdownPanel));
    if (!mp)
        return nullptr;

    memset(mp, 0, sizeof(MarkdownPanel));
    Panel *base = MarkdownPanel_baseMut(mp);
    PanelHandler h;
    h.panel = base;
    h.instance = mp;
    h.kind = PANEL_KIND_MARKDOWN;
    if (!Panel_initBase(base, width, height, h)) {
        MemoryArena_free(Darling_arena(), mp);
        return nullptr;
    }

    MarkdownPanel_setFontFamilyField(mp, "Helvetica");
    MarkdownPanel_setMonoFamilyField(mp, "Menlo");
    MarkdownPanel_setBaseFontSizeField(mp, 14.0f);
    MarkdownPanel_setDirtyField(mp, true);
    Panel_setOnLayout(base, mdLayoutHook, nullptr);
    return mp;
}

;;CONSTRUCTOR
MarkdownPanel *MarkdownPanel_0()
{
    return MarkdownPanel_2(MD_DEFAULT_WIDTH, MD_DEFAULT_HEIGHT);
}

fn MarkdownPanel_onCleanup(MarkdownPanel *mp)
{
    if (!mp)
        return;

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

    Panel *base = MarkdownPanel_baseMut(mp);
    if (Panel_parent(base) || Panel_isOwnedByFrame(base)) {
        THROW("MarkdownPanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    MarkdownPanel_onCleanup(mp);
    Panel_destroy(base);
}

;;GETTER
Panel *MarkdownPanel_panel(const MarkdownPanel *mp)
{
    return (Panel*) MarkdownPanel_baseConst(mp);
}

fn MarkdownPanel_setMarkdown(MarkdownPanel *mp, string md)
{
    if (!mp)
        return;

    utf8 *prev = MarkdownPanel_sourceField(mp);
    if (prev) {
        MemoryArena_free(Darling_arena(), prev);
        MarkdownPanel_setSourceField(mp, nullptr);
    }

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
fn MarkdownPanel_setFontFamily(MarkdownPanel *mp, string family)
{
    if (!mp || !family)
        return;

    MarkdownPanel_setFontFamilyField(mp, family);
    MarkdownPanel_setDirtyField(mp, true);
}

;;SETTER
fn MarkdownPanel_setMonoFamily(MarkdownPanel *mp, string family)
{
    if (!mp || !family)
        return;

    MarkdownPanel_setMonoFamilyField(mp, family);
    MarkdownPanel_setDirtyField(mp, true);
}

;;SETTER
fn MarkdownPanel_setBaseFontSize(MarkdownPanel *mp, f32 px)
{
    if (!mp || !isfinite(px) || px <= 1.0f)
        return;

    MarkdownPanel_setBaseFontSizeField(mp, px);
    MarkdownPanel_setDirtyField(mp, true);
}

;;GETTER
f32 MarkdownPanel_contentHeight(const MarkdownPanel *mp)
{
    return MarkdownPanel_contentHeightField(mp);
}

fn MarkdownPanel_onResolveLayout(MarkdownPanel *mp, Rect resolvedRect)
{
    if (!mp || resolvedRect.width < 1.0f)
        return;

    if (MarkdownPanel_dirtyField(mp) ||
        fabsf(resolvedRect.width - MarkdownPanel_lastLayoutWField(mp)) > 0.5f) {
        mdRebuildBlocks(mp, resolvedRect.width);
    }
}
