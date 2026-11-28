#ifndef DARLING_PANEL_ACCORDION_INTERNAL_H
#define DARLING_PANEL_ACCORDION_INTERNAL_H

/**
 * darling/panel/accordion_internal.h -- internal storage layout for Accordion
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/accordion.h"

#define ACCORDION_TITLE_CAP 128u

/**
 * Single collapsible section record inside an Accordion.
 *
 * Accordion *owner    - borrowed owning Accordion
 * u32 index           - 0-based section index
 * utf8 title[]        - NUL-terminated owned title text
 * Panel *header       - clickable header row Panel
 * Label *chevronLabel - 'v' / '>' disclosure chevron Label
 * Label *titleLabel   - section title Label
 * Panel *contentWrap  - clipped collapsible body wrapper Panel
 * Panel *content      - mounted caller content Panel (owned by contentWrap)
 * f32 contentH        - expanded height of content in Frame units
 * bool expanded       - current disclosure state
 */
typedef struct AccordionSection {
    Accordion *owner;
    u32 index;
    utf8 title[ACCORDION_TITLE_CAP];
    Panel *header;
    Label *chevronLabel;
    Label *titleLabel;
    Panel *contentWrap;
    Panel *content;
    f32 contentH;
    bool expanded;
} AccordionSection;

/**
 * Accordion storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded vertical disclosure container Panel
 * AccordionSection *sections  - arena-owned growable section array
 * u32 count                   - active section count
 * u32 capacity                - allocated section capacity
 * bool allowMultiple          - true to allow multiple expanded sections
 * f32 contentHeight           - total laid-out height across all sections
 * AccordionChangeFn onChangeCb - optional expansion state change callback
 * any onChangeUd              - callback userdata
 */
struct Accordion {
    ContentPanel base;
    AccordionSection *sections;
    u32 count;
    u32 capacity;
    bool allowMultiple;
    f32 contentHeight;
    AccordionChangeFn onChangeCb;
    any onChangeUd;
};

#endif
