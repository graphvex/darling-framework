#ifndef DARLING_LABEL_KBD_INTERNAL_H
#define DARLING_LABEL_KBD_INTERNAL_H

/**
 * darling/label/kbd_internal.h -- internal storage layout for Kbd inheriting
 * Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "label/kbd.h"

#define KBD_TEXT_CAP 64u

/**
 * Kbd storage inheriting Panel at offset 0.
 *
 * Panel base   - embedded keycap surface Panel Label label - owned centered monospace Label ("Menlo")
 * utf8 keys[]  - NUL-terminated owned copy of shortcut key text
 */
struct KbdData {
    ContentPanelData base;
    Label label;
    utf8 keys[KBD_TEXT_CAP];
};

#endif
