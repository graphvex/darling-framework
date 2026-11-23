#ifndef DARLING_TEST_PAGES_SCENE3D_PAGE_H
#define DARLING_TEST_PAGES_SCENE3D_PAGE_H

/**
 * darling/test/pages/scene3d/scene3d_page.h -- placeholder page for the upcoming
 * meld world engine  to  ScenePanel  to  collage SceneSource bridge.
 */

#include "vex.h"
#include "panel/panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("Scene3dPage")

typedef struct Scene3dPage Scene3dPage;

Scene3dPage *Scene3dPage_3(const DemoTheme *theme, f32 width, f32 height);
#define Scene3dPage(theme, width, height) Scene3dPage_3((theme), (width), (height))
fn Scene3dPage_destroy(Scene3dPage *page);
Panel *Scene3dPage_panel(const Scene3dPage *page);

#endif
