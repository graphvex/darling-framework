#ifndef DARLING_PANEL_SECTION_PANEL_INTERNAL_H
#define DARLING_PANEL_SECTION_PANEL_INTERNAL_H

/**
 * darling/panel/section_panel_internal.h -- internal storage layout for
 * SectionPanel inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/section_panel.h"

#define SECTION_TITLE_CAP 128u

/**
 * SectionPanel storage inheriting Panel at offset 0.
 *
 * Panel base               - embedded card Panel
 * Panel *header            - clickable header bar child Panel
 * Label *chevronLabel      - 'v' / '>' disclosure chevron Label inside header
 * Label *titleLabel        - section title Label inside header
 * Panel *body              - collapsible content host Panel
 * Panel *content           - optional caller content Panel mounted inside body
 * utf8 title[]             - NUL-terminated owned title text
 * f32 headerHeight         - header height in Frame units (default 36.0)
 * f32 expandedHeight       - full expanded card height in Frame units
 * bool expanded            - disclosure state (true = expanded)
 * SectionToggleFn onToggleCb - optional toggle callback
 * any onToggleUd           - toggle callback userdata
 */
struct SectionPanel {
    ContentPanel base;
    Panel *header;
    Label *chevronLabel;
    Label *titleLabel;
    Panel *body;
    Panel *content;
    utf8 title[SECTION_TITLE_CAP];
    f32 headerHeight;
    f32 expandedHeight;
    bool expanded;
    SectionToggleFn onToggleCb;
    any onToggleUd;
};

#endif
