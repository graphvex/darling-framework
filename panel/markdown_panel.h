#ifndef DARLING_PANEL_MARKDOWN_PANEL_H
#define DARLING_PANEL_MARKDOWN_PANEL_H

/**
 * darling/panel/markdown_panel.h -- Markdown block/inline parser and layout
 * Panel inheriting Panel at offset 0 with CommonMark, GitHub (GFM), and
 * Discord Markdown flavors.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("MarkdownFlavor")

/**
 * Dialect flavor governing block and inline parsing rules in MarkdownPanel.
 *
 * MARKDOWN_FLAVOR_DEFAULT - standard CommonMark with forgiving pipe tables
 * MARKDOWN_FLAVOR_GITHUB  - strict GFM tables, interactive task lists, alerts, strikethrough
 * MARKDOWN_FLAVOR_DISCORD - interactive spoilers, subtext, underline, timestamps, mentions, no tables
 */
typedef enum MarkdownFlavor {
    MARKDOWN_FLAVOR_DEFAULT = 0,
    MARKDOWN_FLAVOR_GITHUB  = 1,
    MARKDOWN_FLAVOR_DISCORD = 2
} MarkdownFlavor;

;;CLASSNAME("MarkdownPanel")

typedef struct MarkdownPanel MarkdownPanel;

MarkdownPanel *MarkdownPanel_0();
MarkdownPanel *MarkdownPanel_2(f32 width, f32 height);
#define MarkdownPanel(...) CONSTRUCTOR_DISPATCH(MarkdownPanel, __VA_ARGS__)
fn MarkdownPanel_destroy(MarkdownPanel *mp);

Panel *MarkdownPanel_panel(const MarkdownPanel *mp);

fn MarkdownPanel_setMarkdown(MarkdownPanel *mp, string md);
fn MarkdownPanel_setFlavor(MarkdownPanel *mp, MarkdownFlavor flavor);
MarkdownFlavor MarkdownPanel_flavor(const MarkdownPanel *mp);
fn MarkdownPanel_setFontFamily(MarkdownPanel *mp, string family);
fn MarkdownPanel_setMonoFamily(MarkdownPanel *mp, string family);
fn MarkdownPanel_setBaseFontSize(MarkdownPanel *mp, f32 px);
f32 MarkdownPanel_contentHeight(const MarkdownPanel *mp);

#endif
