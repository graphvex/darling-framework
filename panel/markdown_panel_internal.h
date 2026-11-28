#ifndef DARLING_PANEL_MARKDOWN_PANEL_INTERNAL_H
#define DARLING_PANEL_MARKDOWN_PANEL_INTERNAL_H

/**
 * darling/panel/markdown_panel_internal.h -- internal MarkdownPanel layout
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/markdown_panel.h"
#include "panel/table_panel.h"

#define MD_FAMILY_CAP 64u

/**
 * Interactive GFM task checkbox slot tracked across MarkdownPanel rebuilds.
 *
 * MarkdownPanel *owner - borrowed owning MarkdownPanel
 * u32 index            - 0-based task item ordinal in current document
 * Panel *checkBox      - clickable checkbox pill Panel
 * Label *checkLabel    - 'x' / ' ' checkmark Label inside checkBox
 * bool checked         - persisted toggle state
 */
typedef struct MdTaskSlot {
    MarkdownPanel *owner;
    u32 index;
    Panel *checkBox;
    Label *checkLabel;
    bool checked;
} MdTaskSlot;

/**
 * MarkdownPanel storage inheriting Panel at offset 0.
 *
 * Panel base             - embedded host Panel
 * utf8 *source           - arena-owned copy of raw markdown text
 * utf8 **ownedTexts      - arena-owned dynamic Label string pool
 * u32 ownedTextCount     - active owned text count
 * u32 ownedTextCap       - allocated owned text array capacity
 * MdTaskSlot *tasks      - arena-owned task checkbox state array
 * u32 taskCount          - active task checkbox count
 * u32 taskCap            - allocated task array capacity
 * utf8 fontFamily[]      - proportional font family name
 * utf8 monoFamily[]      - monospace font family name
 * f32 baseFontSize       - base body font size in logical pixels
 * f32 contentHeight      - computed total content height
 * f32 lastLayoutW        - width used for last block layout pass
 * MarkdownFlavor flavor  - active dialect flavor (DEFAULT / GITHUB / DISCORD)
 * bool dirty             - true when blocks need rebuild
 */
struct MarkdownPanel {
    ContentPanel base;
    utf8 *source;
    utf8 **ownedTexts;
    u32 ownedTextCount;
    u32 ownedTextCap;
    MdTaskSlot *tasks;
    u32 taskCount;
    u32 taskCap;
    utf8 fontFamily[MD_FAMILY_CAP];
    utf8 monoFamily[MD_FAMILY_CAP];
    f32 baseFontSize;
    f32 contentHeight;
    f32 lastLayoutW;
    MarkdownFlavor flavor;
    bool dirty;
};

fn MarkdownPanel_onResolveLayout(MarkdownPanel *mp, Rect resolvedRect);
fn MarkdownPanel_onCleanup(MarkdownPanel *mp);

#endif
