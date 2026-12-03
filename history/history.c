/** darling/history/history.c -- arena-backed undo/redo text snapshot stack. */

#include "vex.h"
#include "re/type/re_type.h"
#include "history/history_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

#define HISTORY_DEFAULT_CAP 64u
#define HISTORY_MAX_CAP     512u

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: History ============================================================================
 * Bounded snapshot undo/redo stack for unified TextInput, CodeField, and form
 * editors. Allocates snapshot buffers in Darling_arena(), drops oldest entries
 * on overflow, and clears future redo branches when a new edit is committed.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: History (history/history.c)
 * ============================================================================
 * --CONSTRUCTORS-------------------------
 * public   History_0(...)        constructs History with default capacity
 * public   History_1(...)        constructs History with explicit capacity
 *
 * --FUNCTIONS----------------------------
 * public   History_destroy(...)  releases all owned snapshots and handle
 * public   History_push(...)     pushes text + caret snapshot at cursor
 * public   History_undo(...)     steps backward and returns snapshot text
 * public   History_redo(...)     steps forward and returns snapshot text
 * public   History_clear(...)    frees all stored entries and resets cursor
 *
 * --GETTERS------------------------------
 * public   History_canUndo(...)  returns true if undo step exists
 * public   History_canRedo(...)  returns true if redo step exists
 * public   History_count(...)    returns active entry count
 * ============================================================================
 */

;;GETTER
static HistoryEntry *historyEntries(History h)
{
    HistoryData *d = h.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).entries;
}
;;SETTER
static fn historySetEntries(History h, HistoryEntry *e)
{
    HistoryData *d = h.pointer;
    if (d && d != FREED)
        (*d).entries = e;
}
;;GETTER
static u32 historyCountField(History h)
{
    HistoryData *d = h.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}
;;SETTER
static fn historySetCountField(History h, u32 v)
{
    HistoryData *d = h.pointer;
    if (d && d != FREED)
        (*d).count = v;
}
;;GETTER
static u32 historyCursorField(History h)
{
    HistoryData *d = h.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).cursor;
}
;;SETTER
static fn historySetCursorField(History h, u32 v)
{
    HistoryData *d = h.pointer;
    if (d && d != FREED)
        (*d).cursor = v;
}
;;GETTER
static u32 historyCapField(History h)
{
    HistoryData *d = h.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).capacity;
}
;;SETTER
static fn historySetCapField(History h, u32 v)
{
    HistoryData *d = h.pointer;
    if (d && d != FREED)
        (*d).capacity = v;
}

;;GETTER
static utf8 *historyEntryText(const HistoryEntry *e)
{
    return e ? (*e).text : nullptr;
}
;;SETTER
static fn historyEntrySetText(HistoryEntry *e, utf8 *t)
{
    if (e)
        (*e).text = t;
}

static fn freeEntry(HistoryEntry *e)
{
    utf8 *t = historyEntryText(e);
    if (t) {
        MemoryArena_free(Darling_arena(), t);
        historyEntrySetText(e, nullptr);
    }
}

;;CONSTRUCTOR
History History_0()
{
    return History_1(HISTORY_DEFAULT_CAP);
}

;;CONSTRUCTOR
History History_1(u32 capacity)
{
    u32 cap = capacity > 0u ? capacity : HISTORY_DEFAULT_CAP;
    if (cap > HISTORY_MAX_CAP)
        cap = HISTORY_MAX_CAP;

    HistoryData *d = (HistoryData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(HistoryData));
    if (!d)
        return History_zero();

    memset(d, 0, sizeof(HistoryData));
    History h = History_zero();
    h.id = TYPE_BYTE_ARRAY;
    h.pointer = d;
    HistoryEntry *arr = (HistoryEntry*) MemoryArena_alloc(
        Darling_arena(), 0, (bytes) cap * sizeof(HistoryEntry));
    if (!arr) {
        MemoryArena_free(Darling_arena(), h.pointer);
        return History_zero();
    }

    memset(arr, 0, (bytes) cap * sizeof(HistoryEntry));
    historySetEntries(h, arr);
    historySetCapField(h, cap);
    return h;
}

;;DECONSTRUCT
fn History_destroy(History *history)
{
    if (!history)
        return;
    History _h = *history;
    if (!_h.pointer)
        return;

    History_clear(*history);
    HistoryEntry *arr = historyEntries(*history);
    if (arr)
        MemoryArena_free(Darling_arena(), arr);

    (discard) Object_free(*history);
}

fn History_clear(History history)
{
    if (!history.pointer)
        return;

    HistoryEntry *arr = historyEntries(history);
    u32 n = historyCountField(history);
    for (u32 i = 0u; i < n; i++)
        freeEntry(&arr[i]);

    historySetCountField(history, 0u);
    historySetCursorField(history, 0u);
}

bool History_push(History history, string text, u32 caretStart, u32 caretEnd)
{
    if (!history.pointer || !text)
        return false;

    HistoryEntry *arr = historyEntries(history);
    u32 n = historyCountField(history);
    u32 cur = historyCursorField(history);
    u32 cap = historyCapField(history);
    if (!arr || cap == 0u)
        return false;

    bytes len = strlen(text);
    if (n > 0u && cur < n) {
        HistoryEntry prev = arr[cur];
        if (prev.text && prev.length == len && memcmp(prev.text, text, len) == 0) {
            arr[cur].caretStart = caretStart;
            arr[cur].caretEnd = caretEnd;
            return true;
        }
    }

    u32 writeIdx = n > 0u ? cur + 1u : 0u;
    for (u32 i = writeIdx; i < n; i++)
        freeEntry(&arr[i]);

    n = writeIdx;
    if (n >= cap) {
        freeEntry(&arr[0]);
        for (u32 i = 1u; i < cap; i++)
            arr[i - 1u] = arr[i];
        arr[cap - 1u].text = nullptr;
        n = cap - 1u;
    }

    utf8 *copy = (utf8*) MemoryArena_alloc(Darling_arena(), 0, len + 1u);
    if (!copy) {
        historySetCountField(history, n);
        historySetCursorField(history, n > 0u ? n - 1u : 0u);
        return false;
    }
    memcpy(copy, text, len);
    copy[len] = '\0';

    arr[n].text = copy;
    arr[n].length = len;
    arr[n].caretStart = caretStart;
    arr[n].caretEnd = caretEnd;
    historySetCountField(history, n + 1u);
    historySetCursorField(history, n);
    return true;
}

bool History_canUndo(History history)
{
    return history.pointer && historyCountField(history) > 1u && historyCursorField(history) > 0u;
}

bool History_canRedo(History history)
{
    if (!history.pointer)
        return false;

    u32 n = historyCountField(history);
    u32 cur = historyCursorField(history);
    return n > 0u && cur + 1u < n;
}

string History_undo(History history, u32 *outCaretStart, u32 *outCaretEnd)
{
    if (!History_canUndo(history))
        return nullptr;

    u32 nextCur = historyCursorField(history) - 1u;
    historySetCursorField(history, nextCur);
    HistoryEntry entry = historyEntries(history)[nextCur];
    if (outCaretStart)
        *outCaretStart = entry.caretStart;
    if (outCaretEnd)
        *outCaretEnd = entry.caretEnd;
    return (string) entry.text;
}

string History_redo(History history, u32 *outCaretStart, u32 *outCaretEnd)
{
    if (!History_canRedo(history))
        return nullptr;

    u32 nextCur = historyCursorField(history) + 1u;
    historySetCursorField(history, nextCur);
    HistoryEntry entry = historyEntries(history)[nextCur];
    if (outCaretStart)
        *outCaretStart = entry.caretStart;
    if (outCaretEnd)
        *outCaretEnd = entry.caretEnd;
    return (string) entry.text;
}

u32 History_count(History history)
{
    return historyCountField(history);
}
