#ifndef DARLING_TEST_PAGES_EVENTS_PAGE_H
#define DARLING_TEST_PAGES_EVENTS_PAGE_H

/**
 * darling/test/pages/events/events_page.h -- interactive pointer, hover, click,
 * and drag-and-drop verification page over darling Panel + Button.
 */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("EventsPage")

typedef struct EventsPage EventsPage;

EventsPage *EventsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define EventsPage(theme, width, height) EventsPage_3((theme), (width), (height))
fn EventsPage_destroy(EventsPage *page);
Panel *EventsPage_panel(const EventsPage *page);
Panel *EventsPage_dragCard(const EventsPage *page);
Panel *EventsPage_clickButtonPanel(const EventsPage *page);
Panel *EventsPage_resetButtonPanel(const EventsPage *page);
u32 EventsPage_clickCount(const EventsPage *page);

#endif
