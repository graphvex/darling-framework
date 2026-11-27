#ifndef DARLING_HISTORY_HISTORY_H
#define DARLING_HISTORY_HISTORY_H

/**
 * darling/history/history.h -- bounded undo/redo text snapshot history stack.
 */

#include "vex.h"

;;CLASSNAME("History")

typedef struct History History;

History *History_0();
History *History_1(u32 capacity);
#define History(...) CONSTRUCTOR_DISPATCH(History, __VA_ARGS__)
fn History_destroy(History *history);

bool History_push(History *history, string text, u32 caretStart, u32 caretEnd);
bool History_canUndo(const History *history);
bool History_canRedo(const History *history);
string History_undo(History *history, u32 *outCaretStart, u32 *outCaretEnd);
string History_redo(History *history, u32 *outCaretStart, u32 *outCaretEnd);
fn History_clear(History *history);
u32 History_count(const History *history);

#endif
