#ifndef DARLING_TEST_PAGES_LOCATION_PAGE_H
#define DARLING_TEST_PAGES_LOCATION_PAGE_H

/**
 * darling/test/pages/location/location_page.h -- showcase for Panel (x, y)
 * positioning, Panel_setLocation vs Panel_setLocation, and Min/Max location
 * clamping with interactive coordinate controls.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("LocationPage")

/**
 * State container for the Location & Coordinate Clamping exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *targetCard    - interactive movable target card
 * Panel *clampZone     - visual dashed/bordered clamp bounds indicator
 * Label *readout       - live location and resolvedRect readout
 * f32 targetX          - requested X coordinate
 * f32 targetY          - requested Y coordinate
 * bool clamped         - whether Min/Max location clamp is active
 * utf8 readoutBuf[160] - formatted coordinate readout buffer
 */
typedef struct LocationPage {
    Panel *root;
    FlexPanel *flow;
    Panel *targetCard;
    Panel *clampZone;
    Label *readout;
    f32 targetX;
    f32 targetY;
    bool clamped;
    utf8 readoutBuf[160];
} LocationPage;

LocationPage *LocationPage_3(const DemoTheme *theme, f32 width, f32 height);
#define LocationPage(theme, w, h) LocationPage_3((theme), (w), (h))
fn LocationPage_destroy(LocationPage *page);
Panel *LocationPage_panel(const LocationPage *page);

#endif
