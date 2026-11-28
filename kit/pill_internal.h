#ifndef DARLING_KIT_PILL_INTERNAL_H
#define DARLING_KIT_PILL_INTERNAL_H

/**
 * darling/kit/pill_internal.h -- internal storage layout for Pill inheriting
 * Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/pill.h"

#define PILL_TEXT_CAP 128u

/**
 * Pill storage inheriting Panel at offset 0.
 *
 * Panel base   - embedded capsule Panel
 * Label *label - owned centered caption Label
 * utf8 text[]  - NUL-terminated owned copy of pill text
 * u32 fillRGBA - packed RGBA8 capsule fill color
 * u32 textRGBA - packed RGBA8 caption text color
 */
struct Pill {
    ContentPanel base;
    Label *label;
    utf8 text[PILL_TEXT_CAP];
    u32 fillRGBA;
    u32 textRGBA;
};

#endif
