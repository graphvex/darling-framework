#ifndef DARLING_TEST_PAGES_ROTATION_PAGE_H
#define DARLING_TEST_PAGES_ROTATION_PAGE_H

/**
 * darling/test/pages/rotation/rotation_page.h -- showcase for 2D Z rotation,
 * 3D perspective warp (rotX, rotY, rotZ + perspective), and nested-child
 * 3D transform inheritance.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("RotationPage")

/**
 * State container for the 2D & 3D Rotation exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Panel *heroCard      - interactive 3D-tilted parent card with nested children
 * Label *readout       - live rotX / rotY / rotZ / perspective readout
 * f32 rotX             - pitch angle in degrees
 * f32 rotY             - yaw angle in degrees
 * f32 rotZ             - roll angle in degrees
 * f32 perspective      - perspective distance in pixels
 * utf8 readoutBuf[160] - formatted rotation readout buffer
 */
typedef struct RotationPage {
    Panel *root;
    FlexPanel *flow;
    Panel *heroCard;
    Label *readout;
    f32 rotX;
    f32 rotY;
    f32 rotZ;
    f32 perspective;
    utf8 readoutBuf[160];
} RotationPage;

RotationPage *RotationPage_3(const DemoTheme *theme, f32 width, f32 height);
#define RotationPage(theme, w, h) RotationPage_3((theme), (w), (h))
fn RotationPage_destroy(RotationPage *page);
Panel *RotationPage_panel(const RotationPage *page);

#endif
