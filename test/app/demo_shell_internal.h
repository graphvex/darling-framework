#ifndef DARLING_TEST_APP_DEMO_SHELL_INTERNAL_H
#define DARLING_TEST_APP_DEMO_SHELL_INTERNAL_H

/**
 * darling/test/app/demo_shell_internal.h -- private DemoShell struct hosting
 * all 16 responsive showcase pages, shared DemoTheme, and LayoutPanel root.
 */

#include "app/demo_shell.h"
#include "panel/flex_panel.h"
#include "panel/layout_panel.h"
#include "panel/scroll_panel.h"
#include "button/button.h"

#include "pages/transforms/transforms_page.h"
#include "pages/anchoring/anchoring_page.h"
#include "pages/radius/radius_page.h"
#include "pages/borders/borders_page.h"
#include "pages/clipping/clipping_page.h"
#include "pages/shadows/shadows_page.h"
#include "pages/transparency/transparency_page.h"
#include "pages/images/images_page.h"
#include "pages/compositor/compositor_page.h"
#include "pages/filters/filters_page.h"
#include "pages/scroll/scroll_page.h"
#include "pages/layout/layout_page.h"
#include "pages/text/text_page.h"
#include "pages/events/events_page.h"
#include "pages/widgets/widgets_page.h"
#include "pages/highlighting/highlighting_page.h"
#include "pages/markdown/markdown_page.h"
#include "pages/scene3d/scene3d_page.h"

/**
 * Root showcase shell state owning the outer LayoutPanel("0[1|2]"), scrollable
 * sidebar navigation, scrollable active page viewport, and all 16 exhibits.
 *
 * DemoTheme theme                 - shared atlases & real disk photo textures
 * LayoutPanel *layout             - root 2-pane split ("0[1|2]")
 * ScrollPanel *sidebarScroll      - left scrollable navigation container
 * ScrollPanel *pageScroll         - right scrollable active exhibit stage
 * Panel *sidebar                  - sidebar document mounted in sidebarScroll
 * FlexPanel *navList              - FLEX_STRETCH column of navigation buttons
 * Button *navButtons[]            - 16 sidebar navigation buttons
 * SidebarBinding bindings[]       - click payload per sidebar button
 * Panel *pagePanels[]             - root Panel for each of the 16 pages
 * TransformsPage *transformsPage  - page 0: Transforms
 * AnchoringPage *anchoringPage    - page 1: Anchors (resizable stage)
 * RadiusPage *radiusPage          - page 2: Corner Radius
 * BordersPage *bordersPage        - page 3: Borders
 * ClippingPage *clippingPage      - page 4: Clipping
 * ShadowsPage *shadowsPage        - page 5: Shadows
 * ImagesPage *imagesPage          - page 6: Images (real _resources photos)
 * CompositorPage *compositorPage  - page 7: Compositor (glass + Z + 17 blends)
 * FiltersPage *filtersPage        - page 8: Filters (8 GPU ElementFilter ops)
 * ScrollPage *scrollPage          - page 9: ScrollPanel (recursive + 5 modes)
 * LayoutPage *layoutPage          - page 10: LayoutPanel Grammar Studio
 * TextPage *textPage              - page 11: Text (9..72px + wrap + highlight + warp)
 * EventsPage *eventsPage          - page 12: Events
 * WidgetsPage *widgetsPage        - page 13: Controls / Tabs (responsive)
 * MarkdownPage *markdownPage      - page 14: Markdown *
 * Scene3dPage *scene3dPage        - page 15: 3D / Meld *
 * u32 activePage                  - currently active sidebar page index
 */
struct DemoShell {
    DemoTheme theme;
    LayoutPanel *layout;
    ScrollPanel *sidebarScroll;
    ScrollPanel *pageScroll;
    Panel *sidebar;
    FlexPanel *navList;
    Button *navButtons[DEMO_PAGE_COUNT];
    SidebarBinding bindings[DEMO_PAGE_COUNT];
    Panel *pagePanels[DEMO_PAGE_COUNT];
    TransformsPage *transformsPage;
    AnchoringPage *anchoringPage;
    RadiusPage *radiusPage;
    BordersPage *bordersPage;
    ClippingPage *clippingPage;
    ShadowsPage *shadowsPage;
    TransparencyPage *transparencyPage;
    ImagesPage *imagesPage;
    CompositorPage *compositorPage;
    FiltersPage *filtersPage;
    ScrollPage *scrollPage;
    LayoutPage *layoutPage;
    TextPage *textPage;
    EventsPage *eventsPage;
    WidgetsPage *widgetsPage;
    MarkdownPage *markdownPage;
    Scene3dPage *scene3dPage;
    u32 activePage;
};

#endif
