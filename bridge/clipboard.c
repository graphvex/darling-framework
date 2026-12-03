/**
 * darling/bridge/clipboard.c -- Darling clipboard bridge over re/clipboard/clipboard.h.
 */

#include "vex.h"
#include "re/type/re_type.h"
#include "bridge/clipboard.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DarlingClipboard
 * ============================================================================
 * Bridges darling UI text selection and paste actions to the native
 * re/clipboard/clipboard.h subsystem without duplicating platform drivers.
 * Owns no persistent heap state; temporary copy buffers come from
 * Darling_arena() and are freed before returning.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DarlingClipboard (bridge/clipboard.c)
 * ============================================================================
 *
 * --FUNCTIONS----------------------------
 * public   DarlingClipboard_hasText()              queries OS clipboard text state
 * public   DarlingClipboard_getText(...)           reads OS clipboard UTF-8 text
 * public   DarlingClipboard_setText(...)           writes UTF-8 text to OS clipboard
 * public   DarlingClipboard_clear()                clears OS clipboard
 * public   DarlingClipboard_copyPanelSelection()   copies selected Label text in subtree
 * public   DarlingClipboard_selectAllInPanel()     selects all highlightable Labels in subtree
 * private  clipboardCollectPanel(...)              recursive selection collector
 * private  clipboardSelectAllRecursive(...)        recursive select-all walker
 * ============================================================================
 */

static fn clipboardCollectPanel(Panel panel, utf8 *buf, bytes cap, bytes *used)
{
    if (!panel.pointer || !Panel_isVisible(panel) || !buf || !used)
        return;

    u32 lcount = Panel_labelCount(panel);
    for (u32 i = 0u; i < lcount; i++) {
        Label lbl = Panel_label(panel, i);
        if (!lbl.pointer || !Label_isVisible(lbl) || !Label_isHighlightable(lbl))
            continue;

        i32 s0 = Label_selectionStart(lbl);
        i32 s1 = Label_selectionEnd(lbl);
        if (s0 == s1)
            continue;

        string txt = Label_text(lbl);
        if (!txt)
            continue;

        bytes len = (bytes) strlen(txt);
        i32 lo = s0 < s1 ? s0 : s1;
        i32 hi = s0 < s1 ? s1 : s0;
        if (lo < 0)
            lo = 0;

        if ((bytes) hi > len)
            hi = (i32) len;

        if (hi <= lo)
            continue;

        if (*used > 0u && (*used + 1u) < cap) {
            buf[*used] = '\n';
            *used = *used + 1u;
        }
        bytes segLen = (bytes) (hi - lo);
        bytes avail = cap > (*used + 1u) ? (cap - 1u - *used) : 0u;
        if (segLen > avail)
            segLen = avail;

        if (segLen > 0u) {
            memcpy(buf + *used, txt + lo, segLen);
            *used = *used + segLen;
        }
    }

    i32 ccount = Panel_childCount(panel);
    for (i32 i = 0; i < ccount; i++)
        clipboardCollectPanel(Panel_child(panel, i), buf, cap, used);
}

static bool clipboardSelectAllRecursive(Panel panel)
{
    if (!panel.pointer || !Panel_isVisible(panel))
        return false;

    bool any = false;
    u32 lcount = Panel_labelCount(panel);
    for (u32 i = 0u; i < lcount; i++) {
        Label lbl = Panel_label(panel, i);
        if (!lbl.pointer || !Label_isVisible(lbl) || !Label_isHighlightable(lbl))
            continue;

        string txt = Label_text(lbl);
        if (!txt)
            continue;

        bytes len = (bytes) strlen(txt);
        Label_setSelection(lbl, 0, (i32) len);
        any = true;
    }

    i32 ccount = Panel_childCount(panel);
    for (i32 i = 0; i < ccount; i++) {
        if (clipboardSelectAllRecursive(Panel_child(panel, i)))
            any = true;
    }
    return any;
}

bool DarlingClipboard_hasText()
{
    return Clipboard_hasText();
}

bytes DarlingClipboard_getText(utf8 *dest, bytes maxBytes)
{
    if (!dest || maxBytes == 0u)
        return 0u;

    return Clipboard_getText(dest, maxBytes);
}

bool DarlingClipboard_setText(string text)
{
    if (!text)
        return false;

    return Clipboard_setText(text);
}

fn DarlingClipboard_clear()
{
    Clipboard_clear();
}

static utf8 *ClipboardBuf_init(bytes cap)
{
    return (utf8*) MemoryArena_alloc(Darling_arena(), 0, cap);
}

bool DarlingClipboard_copyPanelSelection(Panel scope)
{
    if (!scope.pointer)
        return false;

    bytes cap = 16384u;
    utf8 *buf = ClipboardBuf_init(cap);
    if (!buf)
        return false;

    bytes used = 0u;
    clipboardCollectPanel(scope, buf, cap, &used);
    if (used == 0u) {
        MemoryArena_free(Darling_arena(), buf);
        return false;
    }
    buf[used] = '\0';
    bool ok = Clipboard_setText((string) buf);
    MemoryArena_free(Darling_arena(), buf);
    return ok;
}

bool DarlingClipboard_selectAllInPanel(Panel scope)
{
    if (!scope.pointer)
        return false;

    return clipboardSelectAllRecursive(scope);
}
