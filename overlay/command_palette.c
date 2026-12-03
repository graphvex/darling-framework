#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/command_palette_internal.h"
#include "overlay/overlay_root.h"
#include "input/key.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define PALETTE_SEARCH_H       48.0f
#define PALETTE_ROW_H          34.0f
#define PALETTE_ROW_GAP        2.0f
#define PALETTE_PAD            10.0f
#define PALETTE_BG_RGBA        0x161B26FFu
#define PALETTE_SEARCH_RGBA    0x1E2534FFu
#define PALETTE_BORDER_RGBA    0x3B4252FFu
#define PALETTE_ROW_NORMAL     0x161B26FFu
#define PALETTE_ROW_HOVER      0x273043FFu
#define PALETTE_ROW_PRESS      0x334155FFu
#define PALETTE_ROW_ACTIVE     0x2563EB44u
#define PALETTE_SCRIM_RGBA     0x00000088u
#define PALETTE_SHADOW_RGBA    0x000000AAu

_Static_assert(offsetof(CommandPaletteData, base) == 0, "CommandPalette must embed Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CommandPalette ============================================================================
 * Centered modal Cmd+K command runner embedding Panel at offset 0. Mounts
 * into Frame_overlay(frame) with dimmed scrim, captures keyboard input via
 * Panel_setOnChar and Panel_setOnKey (Backspace, Up/Down, Enter, Esc), filters
 * up to 64 commands case-insensitively without hot-path allocations, and
 * supports clicking any visible filtered command row.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: CommandPalette (overlay/command_palette.c)
 * ============================================================================
 * Modal command runner with search query filtering, keyboard selection, and
 * clickable command rows.
 *
 * --CONSTANTS----------------------------
 * public   COMMAND_PALETTE_MAX_COMMANDS maximum commands (64)
 * public   COMMAND_PALETTE_DEFAULT_WIDTH default width (520.0f)
 * public   COMMAND_PALETTE_DEFAULT_HEIGHT default height (360.0f)
 *
 * --FIELDS-------------------------------
 * public   Panel base                  embedded palette Panel at offset 0
 * private  Panel searchBox            owns search header Panel, 1:1
 * private  Label promptLabel          owns '>' prompt Label, 1:1
 * private  Label queryLabel           owns query/placeholder Label, 1:1
 * private  Label hintLabel            owns 'Esc' badge Label, 1:1
 * private  Panel resultsBox           owns clipped results Panel, 1:1
 * private  Label emptyLabel           owns empty-state Label, 1:1
 * private  CommandPaletteSlot commands[] registered command entries
 * private  u32 commandCount            registered command count
 * private  u32 filteredIndices[]       matching command indices
 * private  u32 filteredCount           active filtered match count
 * private  i32 selectedIndex           selected index in filteredIndices
 * private  f32 scrollOffsetY           vertical scroll offset
 * private  f32 width                   configured width
 * private  f32 height                  configured height
 * private  utf8 query[]                active search query string
 * private  Frame hostFrame            borrows Frame while open
 * private  Panel previousFocus        borrows prior focused Panel private  bool open                   true while mounted in OverlayRoot private  bool closing                re-entrancy guard during close
 *
 * --CONSTRUCTORS-------------------------
 * public   CommandPalette_0()          default 520x360 CommandPalette public   CommandPalette_2(w, h)      explicit-sized CommandPalette * --FUNCTIONS----------------------------
 * public   CommandPalette_destroy      closes and destroys palette tree
 * public   CommandPalette_addCommand   registers a command entry
 * public   CommandPalette_clearCommands clears registered commands
 * public   CommandPalette_open         mounts centered modal palette
 * public   CommandPalette_close        unmounts and restores focus
 * private  paletteContainsCI           case-insensitive substring match
 * private  paletteSyncRows             positions/highlights filtered rows
 * private  paletteApplyFilter          recomputes filteredIndices from query
 * private  paletteExecuteSlot          closes and invokes command callback
 * private  paletteOnRowClick           ButtonClickFn executing clicked row
 * private  paletteOnChar               PanelCharFn appending query runes
 * private  paletteOnKey                PanelKeyFn handling navigation/Enter
 * private  paletteOverlayOnDismiss     OverlayDismissFn syncing close state
 * private  paletteLayoutHook           PanelLayoutFn syncing child bounds
 * private  paletteCleanupHook          PanelCleanupFn unmounting if open
 *
 * --GETTERS------------------------------
 * public   CommandPalette_panel        returns base Panel pointer
 * public   CommandPalette_commandCount returns registered command count
 * public   CommandPalette_query        returns active query string
 * public   CommandPalette_filteredCount returns active match count
 * public   CommandPalette_selectedIndex returns selected filtered index
 * public   CommandPalette_isOpen       returns true while open
 *
 * --SETTERS------------------------------
 * public   CommandPalette_setQuery     updates query and refreshes filter
 * public   CommandPalette_setSelectedIndex updates active selection index
 * ============================================================================
 */

;;GETTER
Panel CommandPalette_panel(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = cp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel CommandPalette_searchBoxField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).searchBox;
}

;;SETTER
static fn CommandPalette_setSearchBoxField(CommandPalette cp, Panel box)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).searchBox = box;
}

;;SETTER
static fn CommandPalette_setPromptLabelField(CommandPalette cp, Label lbl)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).promptLabel = lbl;
}

;;GETTER
static Label CommandPalette_queryLabelField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).queryLabel;
}

;;SETTER
static fn CommandPalette_setQueryLabelField(CommandPalette cp, Label lbl)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).queryLabel = lbl;
}

;;GETTER
static Label CommandPalette_hintLabelField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).hintLabel;
}

;;SETTER
static fn CommandPalette_setHintLabelField(CommandPalette cp, Label lbl)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).hintLabel = lbl;
}

;;GETTER
static Panel CommandPalette_resultsBoxField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).resultsBox;
}

;;SETTER
static fn CommandPalette_setResultsBoxField(CommandPalette cp, Panel box)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).resultsBox = box;
}

;;GETTER
static Label CommandPalette_emptyLabelField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).emptyLabel;
}

;;SETTER
static fn CommandPalette_setEmptyLabelField(CommandPalette cp, Label lbl)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).emptyLabel = lbl;
}

;;GETTER
u32 CommandPalette_commandCount(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).commandCount;
}

;;SETTER
static fn CommandPalette_setCommandCountField(CommandPalette cp, u32 count)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).commandCount = count;
}

;;GETTER
u32 CommandPalette_filteredCount(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).filteredCount;
}

;;SETTER
static fn CommandPalette_setFilteredCountField(CommandPalette cp, u32 count)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).filteredCount = count;
}

;;GETTER
i32 CommandPalette_selectedIndex(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return -1;

    return (*d).selectedIndex;
}

;;SETTER
static fn CommandPalette_setSelectedField(CommandPalette cp, i32 index)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).selectedIndex = index;
}

;;GETTER
static f32 CommandPalette_scrollYField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).scrollOffsetY;
}

;;SETTER
static fn CommandPalette_setScrollYField(CommandPalette cp, f32 y)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).scrollOffsetY = y;
}

;;GETTER
static f32 CommandPalette_widthField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return COMMAND_PALETTE_DEFAULT_WIDTH;

    return (*d).width;
}

;;GETTER
static f32 CommandPalette_heightField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return COMMAND_PALETTE_DEFAULT_HEIGHT;

    return (*d).height;
}

;;SETTER
static fn CommandPalette_setSizeFields(CommandPalette cp, f32 width, f32 height)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return;

    (*d).width = width;
    (*d).height = height;
}

;;GETTER
string CommandPalette_query(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).query;
}

;;GETTER
static utf8 *CommandPalette_queryMut(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).query;
}

;;GETTER
static Frame CommandPalette_hostFrameField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Frame_zero();

    return (*d).hostFrame;
}

;;SETTER
static fn CommandPalette_setHostFrameField(CommandPalette cp, Frame frame)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).hostFrame = frame;
}

;;GETTER
static Panel CommandPalette_prevFocusField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).previousFocus;
}

;;SETTER
static fn CommandPalette_setPrevFocusField(CommandPalette cp, Panel prev)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).previousFocus = prev;
}

;;GETTER
bool CommandPalette_isOpen(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).open;
}

;;SETTER
static fn CommandPalette_setOpenField(CommandPalette cp, bool open)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).open = open;
}

;;GETTER
static bool CommandPalette_isClosingField(CommandPalette cp)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).closing;
}

;;SETTER
static fn CommandPalette_setClosingField(CommandPalette cp, bool closing)
{
    CommandPaletteData *d = cp.pointer;
    if (d && d != FREED)
        (*d).closing = closing;
}

;;GETTER
static CommandPaletteSlot CommandPalette_slotAt(CommandPalette cp, u32 index)
{
    CommandPaletteData *d = cp.pointer;
    CommandPaletteSlot empty;
    memset(&empty, 0, sizeof(CommandPaletteSlot));
    if (!d || d == FREED || index >= COMMAND_PALETTE_MAX_COMMANDS)
        return empty;

    return (*d).commands[index];
}

;;GETTER
static CommandPaletteSlot *CommandPalette_slotPtrMut(CommandPalette cp, u32 index)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED || index >= COMMAND_PALETTE_MAX_COMMANDS)
        return nullptr;

    return &(*d).commands[index];
}

;;SETTER
static fn CommandPalette_setSlotAt(CommandPalette cp, u32 index, CommandPaletteSlot slot)
{
    CommandPaletteData *d = cp.pointer;
    if (cp.pointer && index < COMMAND_PALETTE_MAX_COMMANDS)
        (*d).commands[index] = slot;
}

;;GETTER
static u32 CommandPalette_filteredIndexAt(CommandPalette cp, u32 filteredPos)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED || filteredPos >= COMMAND_PALETTE_MAX_COMMANDS)
        return 0u;

    return (*d).filteredIndices[filteredPos];
}

;;SETTER
static fn CommandPalette_setFilteredIndexAt(CommandPalette cp, u32 filteredPos, u32 cmdIndex)
{
    CommandPaletteData *d = cp.pointer;
    if (cp.pointer && filteredPos < COMMAND_PALETTE_MAX_COMMANDS)
        (*d).filteredIndices[filteredPos] = cmdIndex;
}

static utf8 paletteLowerAscii(utf8 ch)
{
    if (ch >= 'A' && ch <= 'Z')
        return (utf8) (ch + ('a' - 'A'));

    return ch;
}

static bool paletteContainsCI(string haystack, string needle)
{
    if (!needle || needle[0] == '\0')
        return true;

    if (!haystack)
        return false;

    bytes nLen = strlen(needle);
    bytes hLen = strlen(haystack);
    if (nLen > hLen)
        return false;

    for (bytes i = 0u; i + nLen <= hLen; i++) {
        bool match = true;
        for (bytes j = 0u; j < nLen; j++) {
            if (paletteLowerAscii(haystack[i + j]) != paletteLowerAscii(needle[j])) {
                match = false;
                break;
            }
        }
        if (match)
            return true;
    }

    return false;
}

static fn paletteCopyBounded(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0;
}

static fn paletteFormatRowLabel(string title, string shortcut, utf8 *outBuf, bytes cap)
{
    if (!outBuf || cap == 0u)
        return;

    memset(outBuf, 0, cap);
    bytes pos = 0u;
    if (title) {
        bytes tLen = strlen(title);
        if (tLen >= cap)
            tLen = cap - 1u;
        memcpy(outBuf, title, tLen);
        pos = tLen;
    }

    if (shortcut && shortcut[0] != '\0') {
        bytes sLen = strlen(shortcut);
        if (pos + 4u + sLen < cap) {
            memcpy(outBuf + pos, "   [", 4u);
            pos += 4u;
            memcpy(outBuf + pos, shortcut, sLen);
            pos += sLen;
            outBuf[pos] = ']';
            pos += 1u;
        }
    }

    outBuf[pos] = 0;
}

static fn paletteSyncQueryLabel(CommandPalette cp)
{
    Label ql = CommandPalette_queryLabelField(cp);
    if (!ql.pointer)
        return;

    string q = CommandPalette_query(cp);
    if (q[0] == '\0') {
        Label_setText(ql, "Type a command...");
        Label_setColor(ql, 0x64748BFFu);
    } else {
        Label_setText(ql, q);
        Label_setColor(ql, 0xF8FAFCFFu);
    }
}

static fn paletteSyncInnerLayout(CommandPalette cp, f32 w, f32 h)
{
    if (!cp.pointer)
        return;

    Panel searchBox = CommandPalette_searchBoxField(cp);
    if (searchBox.pointer) {
        (Panel_setLocation)(searchBox, 0.0f, 0.0f);
        (Panel_setSize)(searchBox, w, PALETTE_SEARCH_H);
    }

    Label hint = CommandPalette_hintLabelField(cp);
    if (hint.pointer)
        Label_setOffset(hint, w > 48.0f ? (w - 42.0f) : 8.0f, 15.0f);

    Panel resultsBox = CommandPalette_resultsBoxField(cp);
    if (resultsBox.pointer) {
        f32 rbH = h > (PALETTE_SEARCH_H + PALETTE_PAD) ? (h - PALETTE_SEARCH_H - PALETTE_PAD) : 0.0f;
        f32 rbW = w > PALETTE_PAD * 2.0f ? (w - PALETTE_PAD * 2.0f) : 1.0f;
        (Panel_setLocation)(resultsBox, PALETTE_PAD, PALETTE_SEARCH_H + 4.0f);
        (Panel_setSize)(resultsBox, rbW, rbH);
    }
}

static fn paletteSyncRows(CommandPalette cp)
{
    if (!cp.pointer)
        return;

    u32 total = CommandPalette_commandCount(cp);
    for (u32 i = 0u; i < total; i++) {
        CommandPaletteSlot slot = CommandPalette_slotAt(cp, i);
        if (slot.rowButton.pointer)
            (Panel_setVisible)(Button_panel(slot.rowButton), false);
    }

    Panel resultsBox = CommandPalette_resultsBoxField(cp);
    f32 viewH = resultsBox.pointer ? Panel_height(resultsBox) : 240.0f;
    f32 rowW = resultsBox.pointer ? Panel_width(resultsBox) : (CommandPalette_widthField(cp) - PALETTE_PAD * 2.0f);
    if (rowW < 40.0f)
        rowW = 40.0f;

    u32 fCount = CommandPalette_filteredCount(cp);
    i32 sel = CommandPalette_selectedIndex(cp);
    f32 step = PALETTE_ROW_H + PALETTE_ROW_GAP;
    f32 scrollY = CommandPalette_scrollYField(cp);

    if (sel >= 0 && (u32) sel < fCount) {
        f32 selTop = (f32) sel * step;
        f32 selBottom = selTop + PALETTE_ROW_H;
        if (selTop < scrollY)
            scrollY = selTop;
        else if (viewH > 0.0f && selBottom > scrollY + viewH)
            scrollY = selBottom - viewH;
    } else {
        scrollY = 0.0f;
    }

    if (scrollY < 0.0f)
        scrollY = 0.0f;

    CommandPalette_setScrollYField(cp, scrollY);

    Label emptyLbl = CommandPalette_emptyLabelField(cp);
    if (emptyLbl.pointer)
        Label_setVisible(emptyLbl, fCount == 0u);

    for (u32 fi = 0u; fi < fCount; fi++) {
        u32 cmdIdx = CommandPalette_filteredIndexAt(cp, fi);
        CommandPaletteSlot slot = CommandPalette_slotAt(cp, cmdIdx);
        if (!slot.rowButton.pointer)
            continue;

        Panel bp = Button_panel(slot.rowButton);
        f32 ry = (f32) fi * step - scrollY;
        (Panel_setLocation)(bp, 0.0f, ry);
        (Panel_setSize)(bp, rowW, PALETTE_ROW_H);
        (Panel_setVisible)(bp, true);
        Button_setActive(slot.rowButton, (i32) fi == sel);
    }
}

static fn paletteApplyFilter(CommandPalette cp)
{
    if (!cp.pointer)
        return;

    string q = CommandPalette_query(cp);
    u32 total = CommandPalette_commandCount(cp);
    u32 matches = 0u;

    for (u32 i = 0u; i < total; i++) {
        CommandPaletteSlot slot = CommandPalette_slotAt(cp, i);
        bool hit = paletteContainsCI(slot.title, q) || paletteContainsCI(slot.shortcut, q);
        if (hit) {
            CommandPalette_setFilteredIndexAt(cp, matches, i);
            matches = matches + 1u;
        }
    }

    CommandPalette_setFilteredCountField(cp, matches);
    CommandPalette_setSelectedField(cp, matches > 0u ? 0 : -1);
    CommandPalette_setScrollYField(cp, 0.0f);
    paletteSyncQueryLabel(cp);
    paletteSyncRows(cp);
}

static fn paletteExecuteSlot(CommandPalette cp, u32 cmdIndex)
{
    if (!cp.pointer || cmdIndex >= CommandPalette_commandCount(cp))
        return;

    CommandPaletteSlot slot = CommandPalette_slotAt(cp, cmdIndex);
    CommandPalette_close(cp);
    if (slot.cb)
        slot.cb(cp, slot.id, slot.userdata);
}

static fn paletteOnRowClick(Button button, any userdata)
{
    (discard) button;
    if (!userdata)
        return;

    CommandPaletteSlot copy = *(CommandPaletteSlot*) userdata;
    CommandPalette cp = copy.owner;
    if (!cp.pointer)
        return;

    u32 count = CommandPalette_commandCount(cp);
    for (u32 i = 0u; i < count; i++) {
        CommandPaletteSlot cur = CommandPalette_slotAt(cp, i);
        if (cur.rowButton.pointer == button.pointer) {
            paletteExecuteSlot(cp, i);
            return;
        }
    }
}

static bool paletteOnChar(Panel panel, u32 codepoint, any userdata)
{
    (discard) panel;
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = (CommandPaletteData*) userdata;
    if (!cp.pointer || codepoint < 32u || codepoint == 127u)
        return false;

    utf8 *q = CommandPalette_queryMut(cp);
    if (!q)
        return false;

    bytes len = strlen(q);
    utf8 enc[4];
    bytes encLen = 0u;
    if (codepoint <= 0x7Fu) {
        enc[0] = (utf8) codepoint;
        encLen = 1u;
    } else if (codepoint <= 0x7FFu) {
        enc[0] = (utf8) (0xC0u | (codepoint >> 6u));
        enc[1] = (utf8) (0x80u | (codepoint & 0x3Fu));
        encLen = 2u;
    } else if (codepoint <= 0xFFFFu) {
        enc[0] = (utf8) (0xE0u | (codepoint >> 12u));
        enc[1] = (utf8) (0x80u | ((codepoint >> 6u) & 0x3Fu));
        enc[2] = (utf8) (0x80u | (codepoint & 0x3Fu));
        encLen = 3u;
    } else if (codepoint <= 0x10FFFFu) {
        enc[0] = (utf8) (0xF0u | (codepoint >> 18u));
        enc[1] = (utf8) (0x80u | ((codepoint >> 12u) & 0x3Fu));
        enc[2] = (utf8) (0x80u | ((codepoint >> 6u) & 0x3Fu));
        enc[3] = (utf8) (0x80u | (codepoint & 0x3Fu));
        encLen = 4u;
    }

    if (encLen == 0u || len + encLen >= COMMAND_PALETTE_QUERY_CAP)
        return false;

    memcpy(q + len, enc, encLen);
    q[len + encLen] = 0;
    paletteApplyFilter(cp);
    return true;
}

static bool paletteOnKey(Panel panel, i32 keyCode, u32 modifiers, bool isRepeat, any userdata)
{
    (discard) panel;
    (discard) modifiers;
    (discard) isRepeat;
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = (CommandPaletteData*) userdata;
    if (!cp.pointer)
        return false;

    if (keyCode == KEY_ESCAPE) {
        CommandPalette_close(cp);
        return true;
    }

    if (keyCode == KEY_BACKSPACE) {
        utf8 *q = CommandPalette_queryMut(cp);
        if (q) {
            bytes len = strlen(q);
            while (len > 0u && (((u8) q[len - 1u]) & 0xC0u) == 0x80u)
                len = len - 1u;
            if (len > 0u)
                len = len - 1u;
            q[len] = 0;
            paletteApplyFilter(cp);
        }
        return true;
    }

    u32 fCount = CommandPalette_filteredCount(cp);
    if (keyCode == KEY_DOWN) {
        if (fCount > 0u) {
            i32 cur = CommandPalette_selectedIndex(cp);
            i32 next = cur < 0 ? 0 : ((cur + 1) % (i32) fCount);
            CommandPalette_setSelectedIndex(cp, next);
        }
        return true;
    }

    if (keyCode == KEY_UP) {
        if (fCount > 0u) {
            i32 cur = CommandPalette_selectedIndex(cp);
            i32 next = cur <= 0 ? (i32) (fCount - 1u) : (cur - 1);
            CommandPalette_setSelectedIndex(cp, next);
        }
        return true;
    }

    if (keyCode == KEY_ENTER) {
        i32 sel = CommandPalette_selectedIndex(cp);
        if (sel >= 0 && (u32) sel < fCount) {
            u32 cmdIdx = CommandPalette_filteredIndexAt(cp, (u32) sel);
            paletteExecuteSlot(cp, cmdIdx);
        }
        return true;
    }

    return false;
}

static fn paletteOverlayOnDismiss(OverlayRoot root, Panel content, any userdata)
{
    (discard) root;
    (discard) content;
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = (CommandPaletteData*) userdata;
    if (cp.pointer)
        CommandPalette_close(cp);
}

static fn paletteLayoutHook(Panel panel, Rect resolvedRect, any userdata)
{
    (discard) panel;
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = (CommandPaletteData*) userdata;
    if (!cp.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    paletteSyncInnerLayout(cp, resolvedRect.width, resolvedRect.height);
    paletteSyncRows(cp);
}

static fn paletteCleanupHook(Panel panel, any userdata)
{
    (discard) panel;
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = (CommandPaletteData*) userdata;
    if (cp.pointer)
        CommandPalette_close(cp);
}

;;CONSTRUCTOR
CommandPalette CommandPalette_2(f32 width, f32 height)
{
    f32 w = (isfinite(width) && width > 0.0f) ? width : COMMAND_PALETTE_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : COMMAND_PALETTE_DEFAULT_HEIGHT;
    if (w < 240.0f)
        w = 240.0f;

    if (h < 140.0f)
        h = 140.0f;

    CommandPaletteData *d = (CommandPaletteData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(CommandPaletteData));
    if (!d)
        return CommandPalette_zero();

    memset(d, 0, sizeof(CommandPaletteData));
    CommandPalette cp = CommandPalette_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = d;
    CommandPalette_setSizeFields(cp, w, h);
    CommandPalette_setSelectedField(cp, -1);

    Panel base = CommandPalette_panel(cp);
    PanelHandler handler;
    memset(&handler, 0, sizeof(PanelHandler));
    handler.panel = base;
    handler.instance = cp.pointer;
    handler.kind = PANEL_KIND_PANEL;

    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, handler)) {
        MemoryArena_free(Darling_arena(), cp.pointer);
        return CommandPalette_zero();
    }

    Panel searchBox = Panel(w, PALETTE_SEARCH_H);
    Label promptLbl = Label(">", 0x38BDF8FFu);
    Label queryLbl = Label("Type a command...", 0x64748BFFu);
    Label hintLbl = Label("Esc", 0x64748BFFu);
    Panel resultsBox = Panel(w - PALETTE_PAD * 2.0f, h - PALETTE_SEARCH_H - PALETTE_PAD);
    Label emptyLbl = Label("No matching commands", 0x64748BFFu);

    if (!searchBox.pointer || !promptLbl.pointer || !queryLbl.pointer || !hintLbl.pointer || !resultsBox.pointer || !emptyLbl.pointer) {
        Label_destroy(&emptyLbl);
        Panel_destroy(&resultsBox);
        Label_destroy(&hintLbl);
        Label_destroy(&queryLbl);
        Label_destroy(&promptLbl);
        Panel_destroy(&searchBox);
        Panel_destroy(&base);
        return CommandPalette_zero();
    }

    (Panel_setBackground)(base, PALETTE_BG_RGBA);
    (Panel_setBorder)(base, PALETTE_BORDER_RGBA, 1.5f);
    (Panel_setRadius)(base, 12.0f);
    (Panel_setShadow)(base, 0.0f, 12.0f, 32.0f, PALETTE_SHADOW_RGBA);
    (Panel_setClipsChildren)(base, true);
    (Panel_setFocusable)(base, true);
    (Panel_setVisible)(base, false);

    (Panel_setBackground)(searchBox, PALETTE_SEARCH_RGBA);
    (Panel_setBorderWidths)(searchBox, 0.0f, 0.0f, 1.0f, 0.0f);
    (Panel_setBorderColor)(searchBox, 0x33u, 0x41u, 0x55u, 0xFFu);

    Label_setFont(promptLbl, "Helvetica Neue", 16.0f, true);
    Label_setOffset(promptLbl, 16.0f, 13.0f);
    Label_setFont(queryLbl, "Helvetica Neue", 15.0f, false);
    Label_setOffset(queryLbl, 34.0f, 14.0f);
    Label_setFont(hintLbl, "Helvetica Neue", 12.0f, false);
    Label_setOffset(hintLbl, w - 42.0f, 15.0f);

    (Panel_setBackground)(resultsBox, 0u);
    (Panel_setClipsChildren)(resultsBox, true);
    Label_setFont(emptyLbl, "Helvetica Neue", 13.5f, false);
    Label_setOffset(emptyLbl, 12.0f, 16.0f);

    if (!(Panel_addLabel)(searchBox, promptLbl) || !(Panel_addLabel)(searchBox, queryLbl) ||
        !(Panel_addLabel)(searchBox, hintLbl) || !(Panel_addLabel)(resultsBox, emptyLbl) ||
        !(Panel_add)(base, searchBox) || !(Panel_add)(base, resultsBox)) {
        Label_destroy(&emptyLbl);
        Panel_destroy(&resultsBox);
        Label_destroy(&hintLbl);
        Label_destroy(&queryLbl);
        Label_destroy(&promptLbl);
        Panel_destroy(&searchBox);
        Panel_destroy(&base);
        return CommandPalette_zero();
    }

    CommandPalette_setSearchBoxField(cp, searchBox);
    CommandPalette_setPromptLabelField(cp, promptLbl);
    CommandPalette_setQueryLabelField(cp, queryLbl);
    CommandPalette_setHintLabelField(cp, hintLbl);
    CommandPalette_setResultsBoxField(cp, resultsBox);
    CommandPalette_setEmptyLabelField(cp, emptyLbl);

    Panel_setOnKey(base, paletteOnKey, cp.pointer);
    Panel_setOnChar(base, paletteOnChar, cp.pointer);
    Panel_setOnLayout(base, paletteLayoutHook, cp.pointer);
    Panel_setOnCleanup(base, paletteCleanupHook, cp.pointer);

    paletteSyncInnerLayout(cp, w, h);
    paletteApplyFilter(cp);
    return cp;
}

;;CONSTRUCTOR
CommandPalette CommandPalette_0()
{
    return CommandPalette_2(COMMAND_PALETTE_DEFAULT_WIDTH, COMMAND_PALETTE_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn CommandPalette_destroy(CommandPalette *cp)
{
    if (!cp)
        return;

    CommandPalette_close(*cp);
    Panel base = CommandPalette_panel(*cp);
    if (base.pointer && !(Panel_parent)(base).pointer && !(Panel_isOwnedByFrame)(base))
        Panel_destroy(&base);
}

bool CommandPalette_addCommand(CommandPalette cp, u32 id, string title,
                               string shortcut, CommandPaletteActionFn cb, any userdata)
{
    if (!cp.pointer || !title)
        return false;

    u32 count = CommandPalette_commandCount(cp);
    if (count >= COMMAND_PALETTE_MAX_COMMANDS)
        return false;

    CommandPaletteSlot slot;
    memset(&slot, 0, sizeof(CommandPaletteSlot));
    slot.owner = cp;
    slot.id = id;
    paletteCopyBounded(slot.title, COMMAND_PALETTE_TITLE_CAP, title);
    paletteCopyBounded(slot.shortcut, COMMAND_PALETTE_SHORTCUT_CAP, shortcut);
    slot.cb = cb;
    slot.userdata = userdata;

    utf8 labelBuf[COMMAND_PALETTE_TITLE_CAP + COMMAND_PALETTE_SHORTCUT_CAP + 8u];
    paletteFormatRowLabel(slot.title, slot.shortcut, labelBuf, sizeof(labelBuf));

    f32 rowW = CommandPalette_widthField(cp) - PALETTE_PAD * 2.0f;
    Button btn = Button_3(labelBuf, rowW, PALETTE_ROW_H);
    if (!btn.pointer)
        return false;

    Button_setFontSize(btn, 13.5f);
    Button_setColors(btn, PALETTE_ROW_NORMAL, PALETTE_ROW_HOVER, PALETTE_ROW_PRESS);
    Button_setBorderColors(btn, 0x00000000u, 0x38BDF888u, 1.0f);
    Button_setTextColor(btn, 0xF1F5F9FFu);
    (Panel_setRadius)(Button_panel(btn), 6.0f);

    Panel resultsBox = CommandPalette_resultsBoxField(cp);
    if (!resultsBox.pointer || !(Panel_add)(resultsBox, Button_panel(btn))) {
        Button_destroy(&btn);
        return false;
    }

    slot.rowButton = btn;
    CommandPalette_setSlotAt(cp, count, slot);
    CommandPalette_setCommandCountField(cp, count + 1u);

    CommandPaletteSlot *liveSlot = CommandPalette_slotPtrMut(cp, count);
    Button_onClick(btn, paletteOnRowClick, liveSlot);

    paletteApplyFilter(cp);
    return true;
}

fn CommandPalette_clearCommands(CommandPalette cp)
{
    if (!cp.pointer)
        return;

    Panel resultsBox = CommandPalette_resultsBoxField(cp);
    u32 count = CommandPalette_commandCount(cp);
    for (u32 i = 0u; i < count; i++) {
        CommandPaletteSlot slot = CommandPalette_slotAt(cp, i);
        if (slot.rowButton.pointer) {
            if (resultsBox.pointer)
                (discard) (Panel_remove)(resultsBox, Button_panel(slot.rowButton));
            Button_destroy(&slot.rowButton);
        }
        CommandPaletteSlot empty;
        memset(&empty, 0, sizeof(CommandPaletteSlot));
        CommandPalette_setSlotAt(cp, i, empty);
    }

    CommandPalette_setCommandCountField(cp, 0u);
    paletteApplyFilter(cp);
}

fn CommandPalette_setQuery(CommandPalette cp, string query)
{
    if (!cp.pointer)
        return;

    paletteCopyBounded(CommandPalette_queryMut(cp), COMMAND_PALETTE_QUERY_CAP, query ? query : "");
    paletteApplyFilter(cp);
}

;;SETTER
fn CommandPalette_setSelectedIndex(CommandPalette cp, i32 index)
{
    CommandPaletteData *d = cp.pointer;
    if (!d || d == FREED)
        return;

    u32 fCount = CommandPalette_filteredCount(cp);
    if (fCount == 0u) {
        CommandPalette_setSelectedField(cp, -1);
        paletteSyncRows(cp);
        return;
    }

    if (index < 0)
        index = 0;

    if ((u32) index >= fCount)
        index = (i32) (fCount - 1u);

    CommandPalette_setSelectedField(cp, index);
    paletteSyncRows(cp);
}

fn CommandPalette_open(CommandPalette cp, Frame frame)
{
    if (!cp.pointer || !frame.pointer)
        return;

    OverlayRoot ov = Frame_overlay(frame);
    if (!ov.pointer)
        return;

    Panel base = CommandPalette_panel(cp);
    f32 w = CommandPalette_widthField(cp);
    f32 h = CommandPalette_heightField(cp);
    Rect root = Frame_root(frame);
    f32 x = root.width > w ? (root.width - w) * 0.5f : 0.0f;
    f32 y = root.height > h ? (root.height - h) * 0.35f : 0.0f;

    (Panel_setLocation)(base, x, y);
    (Panel_setSize)(base, w, h);
    (Panel_setVisible)(base, true);

    CommandPalette_setPrevFocusField(cp, Frame_focused(frame));
    CommandPalette_setHostFrameField(cp, frame);
    CommandPalette_setOpenField(cp, true);

    if (!OverlayRoot_pushRaw(ov, base, true, true, PALETTE_SCRIM_RGBA,
                             paletteOverlayOnDismiss, cp.pointer)) {
        CommandPalette_setOpenField(cp, false);
        CommandPalette_setHostFrameField(cp, Frame_zero());
        (Panel_setVisible)(base, false);
        return;
    }

    paletteSyncInnerLayout(cp, w, h);
    paletteApplyFilter(cp);
    Frame_setFocus(frame, base);
    Frame_invalidate(frame);
}

fn CommandPalette_close(CommandPalette cp)
{
    if (!cp.pointer || !CommandPalette_isOpen(cp) || CommandPalette_isClosingField(cp))
        return;

    CommandPalette_setClosingField(cp, true);
    Panel base = CommandPalette_panel(cp);
    Frame frame = CommandPalette_hostFrameField(cp);
    bool wasMounted = base.pointer && (Panel_parent)(base).pointer != nullptr;
    bool frameLive = wasMounted && frame.pointer && !Memory_isFreed(frame.pointer) && Memory_arenaFor(frame.pointer) != nullptr;

    if (frameLive) {
        OverlayRoot ov = Frame_overlay(frame);
        if (ov.pointer)
            (discard) OverlayRoot_removeRaw(ov, base);
    }

    if (base.pointer)
        (Panel_setVisible)(base, false);

    Panel prevFocus = CommandPalette_prevFocusField(cp);
    CommandPalette_setPrevFocusField(cp, Panel_zero());
    CommandPalette_setHostFrameField(cp, Frame_zero());
    CommandPalette_setOpenField(cp, false);

    if (frameLive) {
        if (prevFocus.pointer && prevFocus.pointer != base.pointer &&
            !Memory_isFreed(prevFocus.pointer) && Memory_arenaFor(prevFocus.pointer) != nullptr) {
            Frame_setFocus(frame, prevFocus);
        } else if (Frame_focused(frame).pointer == base.pointer) {
            Frame_setFocus(frame, Panel_zero());
        }
        Frame_invalidate(frame);
    }

    CommandPalette_setClosingField(cp, false);
}
