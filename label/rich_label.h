#ifndef DARLING_LABEL_RICH_LABEL_H
#define DARLING_LABEL_RICH_LABEL_H

/**
 * darling/label/rich_label.h -- multi-span inline RichLabel widget inheriting
 * Panel at offset 0 with auto-wrapping lines, strikethrough, underline,
 * inline code, clickable links, mention pills, and interactive spoilers.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("RichSpanKind")

/**
 * Styling and interaction category for one inline span in a RichLabel.
 *
 * RICH_SPAN_TEXT      - standard proportional body text
 * RICH_SPAN_BOLD      - bold proportional text
 * RICH_SPAN_CODE      - monospace inline code pill
 * RICH_SPAN_STRIKE    - struck-through muted text
 * RICH_SPAN_UNDERLINE - underlined text
 * RICH_SPAN_LINK      - underlined clickable hyperlink
 * RICH_SPAN_SPOILER   - dark redacted pill toggled on click
 * RICH_SPAN_MENTION   - accent-tinted @mention / #channel badge pill
 * RICH_SPAN_ITALIC    - emphasized body text
 */
typedef enum RichSpanKind {
    RICH_SPAN_TEXT      = 0,
    RICH_SPAN_BOLD      = 1,
    RICH_SPAN_CODE      = 2,
    RICH_SPAN_STRIKE    = 3,
    RICH_SPAN_UNDERLINE = 4,
    RICH_SPAN_LINK      = 5,
    RICH_SPAN_SPOILER   = 6,
    RICH_SPAN_MENTION   = 7,
    RICH_SPAN_ITALIC    = 8
} RichSpanKind;

;;CLASSNAME("RichLabel")

typedef struct RichLabel RichLabel;
typedef fn (*RichLinkClickFn)(RichLabel *rl, u32 spanIndex, string text, string url, any userdata);
typedef fn (*RichSpoilerToggleFn)(RichLabel *rl, u32 spanIndex, bool revealed, any userdata);

RichLabel *RichLabel_0();
RichLabel *RichLabel_2(f32 width, f32 height);
#define RichLabel(...) CONSTRUCTOR_DISPATCH(RichLabel, __VA_ARGS__)
fn RichLabel_destroy(RichLabel *rl);

Panel *RichLabel_panel(const RichLabel *rl);
fn RichLabel_clear(RichLabel *rl);
i32 RichLabel_addSpan(RichLabel *rl, RichSpanKind kind, string text, string url, u32 colorRGBA);
u32 RichLabel_spanCount(const RichLabel *rl);

fn RichLabel_setSpoilerRevealed(RichLabel *rl, u32 spanIndex, bool revealed);
bool RichLabel_isSpoilerRevealed(const RichLabel *rl, u32 spanIndex);

fn RichLabel_setFontFamily(RichLabel *rl, string family);
fn RichLabel_setMonoFamily(RichLabel *rl, string family);
fn RichLabel_setFontSize(RichLabel *rl, f32 px);
f32 RichLabel_contentHeight(const RichLabel *rl);
fn RichLabel_relayout(RichLabel *rl);

i32 RichLabel_hitSpanAt(const RichLabel *rl, f32 localX, f32 localY);
bool RichLabel_clickAt(RichLabel *rl, f32 localX, f32 localY);

fn RichLabel_onLinkClick(RichLabel *rl, RichLinkClickFn cb, any userdata);
fn RichLabel_onSpoilerToggle(RichLabel *rl, RichSpoilerToggleFn cb, any userdata);

#endif
