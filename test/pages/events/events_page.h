#ifndef DARLING_TEST_PAGES_EVENTS_PAGE_H
#define DARLING_TEST_PAGES_EVENTS_PAGE_H

/**
 * darling/test/pages/events/events_page.h -- interactive pointer, hover, click,
 * hold/release timer, and drag-and-drop verification page over darling Panel + Button.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/card_panel.h"
#include "pages/events/key_overlay_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "app/demo_shell.h"
#include "vexspoke/input/key.h"

;;CLASSNAME("EventsPage")

/**
 * State container for the Events & Hit-Testing exhibit.
 *
 * Panel *root          - root page panel
 * Panel *hoverPad      - hover sensor card
 * Label *hoverStatus   - hover state & count label
 * Label *clickStatus   - click counter label
 * Button *clickBtn     - increment click button
 * Button *resetBtn     - reset counters button
 * Panel *holdPad       - press/hold/release sensor card
 * Label *holdStatus    - live hold duration & release coords label
 * Panel *dragArena     - wide clipped drag arena container
 * CardPanel *dragCard  - draggable card inside dragArena
 * Label *dragStatus    - live drag offset/position readout
 * u32 clicks           - total click count
 * u32 hoverCount       - total hover enter count
 * u32 releaseCount     - total release count
 * bool holding         - true while holdPad is pressed
 * f32 holdSeconds      - accumulated press hold duration
 * f32 lastReleaseX / Y - last release local coordinates
 * utf8 hoverText[]     - formatted hover status string
 * utf8 clickText[]     - formatted click counter string
 * utf8 holdText[]      - formatted hold/release string
 * utf8 dragText[]      - formatted drag coordinates string
 */
typedef struct EventsPage {
    Panel *root;
    Panel *hoverPad;
    Label *hoverStatus;
    Label *clickStatus;
    Button *clickBtn;
    Button *resetBtn;
    Panel *holdPad;
    Label *holdStatus;
    Panel *dragArena;
    CardPanel *dragCard;
    Label *dragStatus;
    Label *keyEventBadge;
    Label *keyEventStats;
    KeyOverlayPanel *keyOverlay;
    u32 clicks;
    u32 hoverCount;
    u32 releaseCount;
    u32 keyPressCount;
    u32 keyDoubleCount;
    u32 keyTripleCount;
    u32 keyHoldCount;
    u32 keyReleaseCount;
    bool holding;
    bool keyEventBound;
    f32 holdSeconds;
    f32 lastReleaseX;
    f32 lastReleaseY;
    utf8 hoverText[64];
    utf8 clickText[32];
    utf8 holdText[96];
    utf8 dragText[96];
    utf8 keyBadgeText[128];
    utf8 keyStatsText[160];
} EventsPage;

EventsPage *EventsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define EventsPage(theme, width, height) EventsPage_3((theme), (width), (height))
fn EventsPage_destroy(EventsPage *page);
Panel *EventsPage_panel(const EventsPage *page);
Panel *EventsPage_dragCard(const EventsPage *page);
Panel *EventsPage_clickButtonPanel(const EventsPage *page);
Panel *EventsPage_resetButtonPanel(const EventsPage *page);
KeyOverlayPanel *EventsPage_keyOverlay(const EventsPage *page);
u32 EventsPage_clickCount(const EventsPage *page);

#endif
