#ifndef DARLING_BRIDGE_CLIPBOARD_H
#define DARLING_BRIDGE_CLIPBOARD_H

/**
 * bridge/clipboard.h -- Darling clipboard bridge over re/clipboard/clipboard.h.
 *
 * Translates UI text selection, copy, select-all, and paste intent into
 * native OS clipboard calls via re/clipboard/clipboard.h.
 */

#include "vex.h"
#include "panel/panel.h"
#include "re/clipboard/clipboard.h"

/** Returns true when the system clipboard currently holds UTF-8 text. */
bool DarlingClipboard_hasText();

/** Copies system clipboard text into dest (NUL-terminated) and returns byte length. */
bytes DarlingClipboard_getText(utf8 *dest, bytes maxBytes);

/** Writes UTF-8 text to the system clipboard. */
bool DarlingClipboard_setText(string text);

/** Clears the system clipboard contents. */
fn DarlingClipboard_clear();

/**
 * Collects selected text across highlightable Labels in scope (and its
 * descendants) and copies it to the system clipboard.
 */
bool DarlingClipboard_copyPanelSelection(const Panel *scope);

/**
 * Selects all text in every highlightable Label inside scope (and its
 * descendants).
 */
bool DarlingClipboard_selectAllInPanel(Panel *scope);

#endif /** DARLING_BRIDGE_CLIPBOARD_H */
