#ifndef DARLING_TEST_APP_DEMO_SHELL_INTERNAL_H
#define DARLING_TEST_APP_DEMO_SHELL_INTERNAL_H

/**
 * darling/test/app/demo_shell_internal.h -- private DemoShell struct hosting
 * all 33 atomic showcase pages, shared DemoTheme, OsMenuBar, and SplitPanel.
 */

#include "app/demo_shell.h"
#include "panel/flex_panel.h"
#include "panel/split_panel.h"
#include "panel/scroll_panel.h"
#include "button/button.h"
#include "lifetime/dialog/menu_bar.h"

#include "pages/location/location_page.h"
#include "pages/anchoring/anchoring_page.h"
#include "pages/rotation/rotation_page.h"
#include "pages/scale/scale_page.h"
#include "pages/panels/panels_page.h"
#include "pages/radius/radius_page.h"
#include "pages/borders/borders_page.h"
#include "pages/transparency/transparency_page.h"
#include "pages/images/images_page.h"
#include "pages/clipping/clipping_page.h"
#include "pages/shadows/shadows_page.h"
#include "pages/gradients_svg/gradients_svg_page.h"
#include "pages/compositor/compositor_page.h"
#include "pages/filters/filters_page.h"
#include "pages/scroll/scroll_page.h"
#include "pages/layout/layout_page.h"
#include "pages/list/list_page.h"
#include "pages/collapse_list/collapse_list_page.h"
#include "pages/table/table_page.h"
#include "pages/slider_progress/slider_progress_page.h"
#include "pages/combobox/combobox_page.h"
#include "pages/text_inputs/text_inputs_page.h"
#include "pages/toggles_pickers/toggles_pickers_page.h"
#include "pages/overlays_feedback/overlays_feedback_page.h"
#include "pages/kit_charts/kit_charts_page.h"
#include "pages/dialogs/dialogs_page.h"
#include "pages/menu_bar/menu_bar_page.h"
#include "pages/markdown/markdown_page.h"
#include "pages/text/text_page.h"
#include "pages/events/events_page.h"
#include "pages/widgets/widgets_page.h"
#include "pages/video/video_page.h"
#include "pages/scene3d/scene3d_page.h"
#include "pages/animations/animations_page.h"
#include "pages/window_chrome/window_chrome_page.h"

/**
 * Root showcase shell state owning the outer SplitPanel("0[1|2]"), native
 * OsMenuBar, scrollable sidebar navigation, scrollable active page viewport,
 * and all 33 atomic exhibits.
 *
 * DemoTheme theme                           - shared atlases & real disk photo textures
 * Frame *hostFrame                          - borrowed host Frame
 * OsMenuBar *osMenuBar                      - owned native OS menu bar
 * SplitPanel *layout                       - root 2-pane split ("0[1|2]")
 * ScrollPanel *sidebarScroll                - left scrollable navigation container
 * ScrollPanel *pageScroll                   - right scrollable active exhibit stage
 * Panel *sidebar                            - sidebar document mounted in sidebarScroll
 * FlexPanel *navList                        - FLEX_STRETCH column of navigation buttons
 * Button *navButtons[]                      - 33 sidebar navigation buttons
 * SidebarBinding bindings[]                 - click payload per sidebar button
 * Panel *pagePanels[]                       - root Panel for each of the 33 pages
 * LocationPage *locationPage                - page 0: Location
 * AnchoringPage *anchoringPage              - page 1: Anchors
 * RotationPage *rotationPage                - page 2: Rotation
 * ScalePage *scalePage                      - page 3: Scale & UI Scale
 * PanelsPage *panelsPage                    - page 4: Panels
 * RadiusPage *radiusPage                    - page 5: Corner Radius
 * BordersPage *bordersPage                  - page 6: Borders
 * TransparencyPage *transparencyPage        - page 7: Transparency
 * ImagesPage *imagesPage                    - page 8: Images & GIF
 * ClippingPage *clippingPage                - page 9: Clipping
 * ShadowsPage *shadowsPage                  - page 10: Shadows
 * GradientsSvgPage *gradientsSvgPage        - page 11: Gradients & SVG
 * CompositorPage *compositorPage            - page 12: Compositor
 * FiltersPage *filtersPage                  - page 13: Filters & Blur
 * ScrollPage *scrollPage                    - page 14: ScrollPanel
 * LayoutPage *layoutPage                    - page 15: SplitPanel
 * ListPage *listPage                        - page 16: ListPanel
 * CollapseListPage *collapseListPage        - page 17: CollapseListPanel
 * TablePage *tablePage                      - page 18: TablePanel
 * SliderProgressPage *sliderProgressPage    - page 19: Slider & Progress
 * ComboBoxPage *comboBoxPage                - page 20: ComboBox
 * TextInputsPage *textInputsPage            - page 21: Text Inputs & Code
 * TogglesPickersPage *togglesPickersPage    - page 22: Toggles & Pickers
 * OverlaysFeedbackPage *overlaysFeedbackPage - page 23: Overlays & Feedback
 * KitChartsPage *kitChartsPage              - page 24: UI Kit & Charts
 * DialogsPage *dialogsPage                  - page 25: Dialogs
 * MenuBarPage *menuBarPage                  - page 26: Menu Bar & App
 * MarkdownPage *markdownPage                - page 27: Markdown Flavors
 * TextPage *textPage                        - page 28: Text & Clipboard
 * EventsPage *eventsPage                    - page 29: Events
 * WidgetsPage *widgetsPage                  - page 30: Controls / Tabs
 * VideoPage *videoPage                      - page 31: Video / Datamosh
 * Scene3dPage *scene3dPage                  - page 32: 3D / Meld
 * AnimationsPage *animationsPage            - page 33: Animations & Springs
 * WindowChromePage *windowChromePage        - page 34: Window Chrome & Default Elements
 * u32 activePage                            - currently active sidebar page index
 */
struct DemoShell {
    DemoTheme theme;
    Frame *hostFrame;
    OsMenuBar *osMenuBar;
    SplitPanel *layout;
    ScrollPanel *sidebarScroll;
    ScrollPanel *pageScroll;
    Panel *sidebar;
    FlexPanel *navList;
    Button *navButtons[DEMO_PAGE_COUNT];
    SidebarBinding bindings[DEMO_PAGE_COUNT];
    Panel *pagePanels[DEMO_PAGE_COUNT];
    LocationPage *locationPage;
    AnchoringPage *anchoringPage;
    RotationPage *rotationPage;
    ScalePage *scalePage;
    PanelsPage *panelsPage;
    RadiusPage *radiusPage;
    BordersPage *bordersPage;
    TransparencyPage *transparencyPage;
    ImagesPage *imagesPage;
    ClippingPage *clippingPage;
    ShadowsPage *shadowsPage;
    GradientsSvgPage *gradientsSvgPage;
    CompositorPage *compositorPage;
    FiltersPage *filtersPage;
    ScrollPage *scrollPage;
    LayoutPage *layoutPage;
    ListPage *listPage;
    CollapseListPage *collapseListPage;
    TablePage *tablePage;
    SliderProgressPage *sliderProgressPage;
    ComboBoxPage *comboBoxPage;
    TextInputsPage *textInputsPage;
    TogglesPickersPage *togglesPickersPage;
    OverlaysFeedbackPage *overlaysFeedbackPage;
    KitChartsPage *kitChartsPage;
    DialogsPage *dialogsPage;
    MenuBarPage *menuBarPage;
    MarkdownPage *markdownPage;
    TextPage *textPage;
    EventsPage *eventsPage;
    WidgetsPage *widgetsPage;
    VideoPage *videoPage;
    Scene3dPage *scene3dPage;
    AnimationsPage *animationsPage;
    WindowChromePage *windowChromePage;
    u32 activePage;
};

#endif
