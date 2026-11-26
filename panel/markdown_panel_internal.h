#ifndef DARLING_PANEL_MARKDOWN_PANEL_INTERNAL_H
#define DARLING_PANEL_MARKDOWN_PANEL_INTERNAL_H

/**
 * darling/panel/markdown_panel_internal.h -- internal MarkdownPanel layout
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_internal.h"
#include "panel/markdown_panel.h"
#include "panel/table_panel.h"

#define MD_FAMILY_CAP 64u

/**
 * MarkdownPanel storage inheriting Panel at offset 0.
 *
 * Panel base        - embedded host Panel
 * utf8 *source      - arena-owned copy of raw markdown text
 * utf8 fontFamily[] - proportional font family name
 * utf8 monoFamily[] - monospace font family name
 * f32 baseFontSize  - base body font size in logical pixels
 * f32 contentHeight - computed total content height
 * f32 lastLayoutW   - width used for last block layout pass
 * bool dirty        - true when blocks need rebuild
 */
struct MarkdownPanel {
    Panel base;
    utf8 *source;
    utf8 fontFamily[MD_FAMILY_CAP];
    utf8 monoFamily[MD_FAMILY_CAP];
    f32 baseFontSize;
    f32 contentHeight;
    f32 lastLayoutW;
    bool dirty;
};

fn MarkdownPanel_onResolveLayout(MarkdownPanel *mp, Rect resolvedRect);
fn MarkdownPanel_onCleanup(MarkdownPanel *mp);

#endif
