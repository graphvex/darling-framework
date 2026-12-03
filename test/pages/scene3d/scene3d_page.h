#ifndef DARLING_TEST_PAGES_SCENE3D_PAGE_H
#define DARLING_TEST_PAGES_SCENE3D_PAGE_H

/**
 * darling/test/pages/scene3d/scene3d_page.h -- showcase for the live meld 3D
 * ScenePanel widget backed by MeldView, 3-slot SceneImageRing, Camera, and
 * interactive orbit/spin/wireframe toolbar controls.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/scene_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("Scene3dPage")

/**
 * State container for the live 3D / Meld exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * ScenePanel *scene    - live interactive 3D ScenePanel viewport
 * Button *spinBtn      - Auto-Spin toggle toolbar button
 * Button *wireBtn      - Wireframe toggle toolbar button
 * Label *readout       - live SceneImage ring version and MeldView readout
 * utf8 readoutBuf[]    - formatted readout string buffer
 */
typedef struct Scene3dPage {
    Panel *root;
    FlexPanel *flow;
    ScenePanel *scene;
    Button *spinBtn;
    Button *wireBtn;
    Button *fwdBtn;
    Button *defBtn;
    Button *fps60Btn;
    Button *fps120Btn;
    Button *fpsUncappedBtn;
    Label *readout;
    utf8 readoutBuf[192];
} Scene3dPage;

Scene3dPage *Scene3dPage_3(const DemoTheme *theme, f32 width, f32 height);
#define Scene3dPage(theme, width, height) Scene3dPage_3((theme), (width), (height))
fn Scene3dPage_destroy(Scene3dPage *page);
Panel *Scene3dPage_panel(const Scene3dPage *page);
ScenePanel *Scene3dPage_scenePanel(const Scene3dPage *page);

#endif
