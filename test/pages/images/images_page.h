#ifndef DARLING_TEST_PAGES_IMAGES_PAGE_H
#define DARLING_TEST_PAGES_IMAGES_PAGE_H

/**
 * darling/test/pages/images/images_page.h -- showcase for disk-loaded real
 * _resources photography (fox_portrait.png, fox_forest.png, sunflower.png)
 * with CONTAIN/COVER/STRETCH/NATIVE fit modes, SDF corner clipping, opacity,
 * rotation, live CompositorScope_render GPU cards, and procedural AnimatedImage
 * multi-frame GIF playback.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/card_panel.h"
#include "app/demo_shell.h"

;;CLASSNAME("ImagesPage")

/**
 * State container for the Images exhibit.
 *
 * Panel *root             - scrollable root panel
 * FlexPanel *flow         - vertical page flow
 * CardPanel *cards[3]     - three CompositorScope_render cards
 * GraphicsImage scopes[3] - rendered scope surfaces for verification
 * AnimatedImage *gifAnim  - procedural multi-frame animated GIF sequence
 * utf8 gifInfoBuf[]       - formatted animated sequence metadata buffer
 */
typedef struct ImagesPage {
    Panel *root;
    FlexPanel *flow;
    CardPanel *cards[3];
    GraphicsImage scopes[3];
    AnimatedImage *gifAnim;
    utf8 gifInfoBuf[128];
} ImagesPage;

ImagesPage *ImagesPage_3(const DemoTheme *theme, f32 width, f32 height);
#define ImagesPage(theme, width, height) ImagesPage_3((theme), (width), (height))
fn ImagesPage_destroy(ImagesPage *page);
Panel *ImagesPage_panel(const ImagesPage *page);
GraphicsImage ImagesPage_scopeImage(const ImagesPage *page, u32 index);
AnimatedImage *ImagesPage_gifAnim(const ImagesPage *page);

#endif
