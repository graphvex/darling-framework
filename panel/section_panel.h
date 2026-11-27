#ifndef DARLING_PANEL_SECTION_PANEL_H
#define DARLING_PANEL_SECTION_PANEL_H

/**
 * darling/panel/section_panel.h -- collapsible titled SectionPanel card
 * widget inheriting Panel at offset 0 with clickable header toggle and
 * content slot.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("SectionPanel")

typedef struct SectionPanel SectionPanel;
typedef fn (*SectionToggleFn)(SectionPanel *sec, bool expanded, any userdata);

SectionPanel *SectionPanel_1(string title);
SectionPanel *SectionPanel_3(string title, f32 width, f32 height);
#define SectionPanel(...) CONSTRUCTOR_DISPATCH(SectionPanel, __VA_ARGS__)
fn SectionPanel_destroy(SectionPanel *sec);

Panel *SectionPanel_panel(const SectionPanel *sec);
Panel *SectionPanel_contentSlot(const SectionPanel *sec);
fn SectionPanel_setContent(SectionPanel *sec, Panel *content);
#ifndef DARLING_PANEL_IMPL
#define SectionPanel_setContent(sec, content) \
    (SectionPanel_setContent)((sec), Panel_as(content))
#endif

fn SectionPanel_setTitle(SectionPanel *sec, string title);
string SectionPanel_title(const SectionPanel *sec);
fn SectionPanel_setExpanded(SectionPanel *sec, bool expanded);
bool SectionPanel_isExpanded(const SectionPanel *sec);
fn SectionPanel_onToggle(SectionPanel *sec, SectionToggleFn cb, any userdata);

#endif
