#ifndef DARLING_PANEL_MARKDOWN_PANEL_H
#define DARLING_PANEL_MARKDOWN_PANEL_H

/**
 * darling/panel/markdown_panel.h -- Markdown block/inline parser and layout
 * Panel inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("MarkdownPanel")

typedef struct MarkdownPanel MarkdownPanel;

MarkdownPanel *MarkdownPanel_0();
MarkdownPanel *MarkdownPanel_2(f32 width, f32 height);
#define MarkdownPanel(...) CONSTRUCTOR_DISPATCH(MarkdownPanel, __VA_ARGS__)
fn MarkdownPanel_destroy(MarkdownPanel *mp);

Panel *MarkdownPanel_panel(const MarkdownPanel *mp);

fn MarkdownPanel_setMarkdown(MarkdownPanel *mp, string md);
fn MarkdownPanel_setFontFamily(MarkdownPanel *mp, string family);
fn MarkdownPanel_setMonoFamily(MarkdownPanel *mp, string family);
fn MarkdownPanel_setBaseFontSize(MarkdownPanel *mp, f32 px);
f32 MarkdownPanel_contentHeight(const MarkdownPanel *mp);

#endif
