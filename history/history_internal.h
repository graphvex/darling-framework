#ifndef DARLING_HISTORY_INTERNAL_H
#define DARLING_HISTORY_INTERNAL_H

/**
 * darling/history/history_internal.h -- private History snapshot storage.
 */

#include "vex.h"
#include "history/history.h"

/**
 * One immutable snapshot entry recorded inside History.
 *
 * utf8 *text     - owned NUL-terminated text snapshot
 * bytes length   - byte length excluding NUL
 * u32 caretStart - caret anchor index at snapshot time
 * u32 caretEnd   - caret focus index at snapshot time
 */
typedef struct HistoryEntry {
    utf8 *text;
    bytes length;
    u32 caretStart;
    u32 caretEnd;
} HistoryEntry;

/**
 * Undo/redo snapshot stack allocated inside Darling_arena().
 *
 * HistoryEntry *entries - owned ring/array of recorded entries
 * u32 count             - populated entry count
 * u32 cursor            - active snapshot index
 * u32 capacity          - maximum retained history entries
 */
struct HistoryData {
    HistoryEntry *entries;
    u32 count;
    u32 cursor;
    u32 capacity;
};

#endif
