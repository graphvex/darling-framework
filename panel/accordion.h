#ifndef DARLING_PANEL_ACCORDION_H
#define DARLING_PANEL_ACCORDION_H

/**
 * darling/panel/accordion.h -- multi-section disclosure Accordion widget
 * inheriting Panel at offset 0 with single/multiple expansion policies and
 * clickable 'v'/'>' section headers.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Accordion")

typedef struct Accordion Accordion;
typedef fn (*AccordionChangeFn)(Accordion *acc, u32 index, bool expanded, any userdata);

Accordion *Accordion_0();
Accordion *Accordion_2(f32 width, f32 height);
#define Accordion(...) CONSTRUCTOR_DISPATCH(Accordion, __VA_ARGS__)
fn Accordion_destroy(Accordion *acc);

Panel *Accordion_panel(const Accordion *acc);
i32 Accordion_addSection(Accordion *acc, string title, Panel *content, bool expanded);
#ifndef DARLING_PANEL_IMPL
#define Accordion_addSection(acc, title, content, expanded) \
    (Accordion_addSection)((acc), (title), Panel_as(content), (expanded))
#endif

fn Accordion_setAllowMultiple(Accordion *acc, bool allowMulti);
bool Accordion_allowMultiple(const Accordion *acc);
fn Accordion_setExpanded(Accordion *acc, u32 index, bool expanded);
bool Accordion_isExpanded(const Accordion *acc, u32 index);
u32 Accordion_sectionCount(const Accordion *acc);
f32 Accordion_contentHeight(const Accordion *acc);
fn Accordion_clear(Accordion *acc);
fn Accordion_onChange(Accordion *acc, AccordionChangeFn cb, any userdata);

#endif
