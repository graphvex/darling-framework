#ifndef DARLING_LABEL_RICH_LABEL_INTERNAL_H
#define DARLING_LABEL_RICH_LABEL_INTERNAL_H

/**
 * darling/label/rich_label_internal.h -- internal storage layout for RichLabel
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "label/rich_label.h"

#define RICH_FAMILY_CAP 64u

/**
 * Stored inline span descriptor owned by RichLabel.
 *
 * RichSpanKind kind - semantic/visual span style
 * utf8 *text        - arena-owned NUL-terminated span text
 * utf8 *url         - optional arena-owned hyperlink URL or mention payload
 * u32 colorRGBA     - explicit color override (0 uses Theme/kind default)
 * bool revealed     - spoiler reveal state (used for RICH_SPAN_SPOILER)
 */
typedef struct RichSpan {
    RichSpanKind kind;
    utf8 *text;
    utf8 *url;
    u32 colorRGBA;
    bool revealed;
} RichSpan;

/**
 * Single laid-out visual fragment (one word, pill, or line chunk) for a span.
 *
 * RichLabel *owner - borrowed owning RichLabel
 * u32 spanIndex    - index into RichLabel.spans
 * Panel *panel     - child fragment Panel mounted on RichLabel.base
 * Label *label     - owned Label inside panel
 * utf8 *text       - arena-owned NUL-terminated fragment string
 * Rect bounds      - laid-out bounds in RichLabel local coordinates
 */
typedef struct RichFrag {
    RichLabel *owner;
    u32 spanIndex;
    Panel *panel;
    Label *label;
    utf8 *text;
    Rect bounds;
} RichFrag;

/**
 * RichLabel storage inheriting Panel at offset 0.
 *
 * Panel base                 - embedded container Panel
 * RichSpan *spans            - arena-owned ordered span array
 * u32 spanCount              - active span count
 * u32 spanCap                - allocated span capacity
 * RichFrag *frags            - arena-owned laid-out visual fragments
 * u32 fragCount              - active fragment count
 * u32 fragCap                - allocated fragment capacity
 * utf8 fontFamily[]          - proportional font family
 * utf8 monoFamily[]          - monospace font family
 * f32 fontSize               - base font size in logical pixels
 * f32 contentHeight          - computed wrapped content height
 * f32 lastLayoutW            - width used for last layout pass
 * RichLinkClickFn onLinkCb   - optional link click callback
 * any onLinkUd               - link callback userdata
 * RichSpoilerToggleFn onSpoilerCb - optional spoiler toggle callback
 * any onSpoilerUd            - spoiler callback userdata
 */
struct RichLabel {
    ContentPanel base;
    RichSpan *spans;
    u32 spanCount;
    u32 spanCap;
    RichFrag *frags;
    u32 fragCount;
    u32 fragCap;
    utf8 fontFamily[RICH_FAMILY_CAP];
    utf8 monoFamily[RICH_FAMILY_CAP];
    f32 fontSize;
    f32 contentHeight;
    f32 lastLayoutW;
    RichLinkClickFn onLinkCb;
    any onLinkUd;
    RichSpoilerToggleFn onSpoilerCb;
    any onSpoilerUd;
};

#endif
