#include "vex.h"
#include "app/demo_shell_internal.h"
#include "re/primitive/vex-string.h"
#include "bridge/clipboard.h"
#include "panel/layered_panel.h"
#include "panel/grid_panel.h"
#include "label/label.h"
#include "event/hit.h"
#include "nio/darling_memory.h"
#include "vexspoke/time/nanotime.h"

#include <stdio.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DemoShell
 * ============================================================================
 * Unified DarlingDemo showcase shell hosting the root SplitPanel("0[1|2]"),
 * native macOS OsMenuBar, shared DemoTheme font atlases and disk-loaded
 * _resources photography, responsive scrollable sidebar navigation, and all
 * 33 atomic single-focus showcase exhibits plus comprehensive headless
 * contract verification.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: DemoShell (test/app/demo_shell.c)
 * ============================================================================
 * Orchestrates 33 atomic single-focus Darling exhibits (Location, Anchors,
 * Rotation, Scale & UI Scale, Panels, Corner Radius, Borders, Transparency,
 * Images & GIF, Clipping, Shadows, Gradients & SVG, Compositor, Filters &
 * Blur, ScrollPanel, SplitPanel, ListPanel, CollapseListPanel, TablePanel,
 * Slider & Progress, ComboBox, Text Inputs & Code, Toggles & Pickers, Overlays
 * & Feedback, UI Kit & Charts, Dialogs, Menu Bar & App, Markdown Flavors, Text
 * & Clipboard, Events, Controls / Tabs, Video / Datamosh, 3D / Meld) plus
 * native OsMenuBar.
 *
 * --CONSTRUCTORS-------------------------
 * public   DemoShell_1(...)              builds shell and mounts onto Frame 
 * --FUNCTIONS----------------------------
 * public   DemoShell_destroy(...)        tears down shell, OsMenuBar, and pages
 * public   DemoShell_selectPage(...)     mounts selected exhibit in pageScroll
 * public   DemoShell_verifyAllPages(...) runs full headless engine & UI suite
 *
 * --GETTERS------------------------------
 * public   DemoShell_activePage(...)     active page index
 * public   DemoShell_pageCount(...)      total page count (33)
 * public   DemoShell_theme(...)          borrowed DemoTheme pointer
 * public   DemoTheme_foxPortrait(...)    real fox close-up GraphicsImage
 * public   DemoTheme_foxForest(...)      real forest fox GraphicsImage
 * public   DemoTheme_sunflower(...)      sunflower GraphicsImage
 * ============================================================================
 */

;;GETTER
static DemoTheme *shellThemeMut(DemoShell *s)
{
    return s ? &(*s).theme : nullptr;
}
;;GETTER
static const DemoTheme *shellThemeConst(const DemoShell *s)
{
    return s ? &(*s).theme : nullptr;
}
;;SETTER
static fn DemoTheme_setFields(DemoTheme *t, Graphics g, ImageArena arena,
                              TextAtlas title, TextAtlas body,
                              TextAtlas small, TextAtlas mono,
                              GraphicsImage foxPortrait, GraphicsImage foxForest,
                              GraphicsImage sunflower)
{
    if (!t)
        return;
    (*t).graphics = g;
    (*t).assetArena = arena;
    (*t).titleAtlas = title;
    (*t).bodyAtlas = body;
    (*t).smallAtlas = small;
    (*t).monoAtlas = mono;
    (*t).foxPortrait = foxPortrait;
    (*t).foxForest = foxForest;
    (*t).sunflower = sunflower;
}
;;GETTER
GraphicsImage DemoTheme_foxPortrait(const DemoTheme *theme)
{
    GraphicsImage empty;
    memset(&empty, 0, sizeof(GraphicsImage));
    return theme ? (*theme).foxPortrait : empty;
}
;;GETTER
GraphicsImage DemoTheme_foxForest(const DemoTheme *theme)
{
    GraphicsImage empty;
    memset(&empty, 0, sizeof(GraphicsImage));
    return theme ? (*theme).foxForest : empty;
}
;;GETTER
GraphicsImage DemoTheme_sunflower(const DemoTheme *theme)
{
    GraphicsImage empty;
    memset(&empty, 0, sizeof(GraphicsImage));
    return theme ? (*theme).sunflower : empty;
}
;;GETTER
static SplitPanel shellGetLayout(const DemoShell *s)
{
    return s ? (*s).layout : SplitPanel_zero();
}
;;SETTER
static fn DemoShell_setLayout(DemoShell *s, SplitPanel layout)
{
    if (s)
        (*s).layout = layout;
}
;;GETTER
static ScrollPanel shellGetSidebarScroll(const DemoShell *s)
{
    return s ? (*s).sidebarScroll : ScrollPanel_zero();
}
;;SETTER
static fn DemoShell_setSidebarScroll(DemoShell *s, ScrollPanel sp)
{
    if (s)
        (*s).sidebarScroll = sp;
}
;;GETTER
static ScrollPanel shellGetPageScroll(const DemoShell *s)
{
    return s ? (*s).pageScroll : ScrollPanel_zero();
}
;;SETTER
static fn DemoShell_setPageScroll(DemoShell *s, ScrollPanel sp)
{
    if (s)
        (*s).pageScroll = sp;
}
;;GETTER
static Panel shellGetSidebar(const DemoShell *s)
{
    if (!s)
        return Panel_zero();

    return (*s).sidebar;
}
;;SETTER
static fn DemoShell_setSidebar(DemoShell *s, Panel sidebar)
{
    if (s)
        (*s).sidebar = sidebar;
}
;;SETTER
static fn DemoShell_setNavList(DemoShell *s, FlexPanel nav)
{
    if (s)
        (*s).navList = nav;
}
;;GETTER
static Button shellGetNavBtn(const DemoShell *s, u32 idx)
{
    return (s && idx < DEMO_PAGE_COUNT) ? (*s).navButtons[idx] : Button_zero();
}
;;SETTER
static fn DemoShell_setNavBtn(DemoShell *s, u32 idx, Button btn)
{
    if (s && idx < DEMO_PAGE_COUNT)
        (*s).navButtons[idx] = btn;
}
;;GETTER
static SidebarBinding *shellGetBinding(DemoShell *s, u32 idx)
{
    return (s && idx < DEMO_PAGE_COUNT) ? &(*s).bindings[idx] : nullptr;
}
;;SETTER
static fn SidebarBinding_setFields(SidebarBinding *b, DemoShell *owner, u32 pageIdx)
{
    if (!b)
        return;
    (*b).shell = owner;
    (*b).pageIndex = pageIdx;
}
;;GETTER
static DemoShell *bindingGetShell(const SidebarBinding *b)
{
    return b ? (*b).shell : nullptr;
}
;;GETTER
static u32 bindingGetIndex(const SidebarBinding *b)
{
    return b ? (*b).pageIndex : 0u;
}
;;GETTER
static Panel shellGetPagePanel(const DemoShell *s, u32 idx)
{
    return (s && idx < DEMO_PAGE_COUNT) ? (*s).pagePanels[idx] : Panel_zero();
}
;;SETTER
static fn DemoShell_setPagePanel(DemoShell *s, u32 idx, Panel p)
{
    if (s && idx < DEMO_PAGE_COUNT)
        (*s).pagePanels[idx] = p;
}
;;GETTER
static u32 shellGetActive(const DemoShell *s)
{
    return s ? (*s).activePage : 0u;
}
;;SETTER
static fn DemoShell_setActive(DemoShell *s, u32 idx)
{
    if (s)
        (*s).activePage = idx;
}
;;GETTER
static Frame shellGetHostFrame(const DemoShell *s)
{
    if (!s)
        return Frame_zero();

    return (*s).hostFrame;
}
;;SETTER
static fn DemoShell_setHostFrame(DemoShell *s, Frame f)
{
    if (s)
        (*s).hostFrame = f;
}
;;GETTER
static OsMenuBar shellGetOsMenuBar(const DemoShell *s)
{
    if (s)
    {
        return (*s).osMenuBar;
    }
    OsMenuBar _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}
;;SETTER
static fn DemoShell_setOsMenuBar(DemoShell *s, OsMenuBar mb)
{
    if (s)
        (*s).osMenuBar = mb;
}
;;GETTER
static LocationPage *shellGetLocation(const DemoShell *s)
{
    return s ? (*s).locationPage : nullptr;
}
;;SETTER
static fn DemoShell_setLocation(DemoShell *s, LocationPage *p)
{
    if (s)
        (*s).locationPage = p;
}
;;GETTER
static RotationPage *shellGetRotation(const DemoShell *s)
{
    return s ? (*s).rotationPage : nullptr;
}
;;SETTER
static fn DemoShell_setRotation(DemoShell *s, RotationPage *p)
{
    if (s)
        (*s).rotationPage = p;
}
;;GETTER
static ScalePage *shellGetScale(const DemoShell *s)
{
    return s ? (*s).scalePage : nullptr;
}
;;SETTER
static fn DemoShell_setScale(DemoShell *s, ScalePage *p)
{
    if (s)
        (*s).scalePage = p;
}
;;GETTER
static PanelsPage *shellGetPanels(const DemoShell *s)
{
    return s ? (*s).panelsPage : nullptr;
}
;;SETTER
static fn DemoShell_setPanels(DemoShell *s, PanelsPage *p)
{
    if (s)
        (*s).panelsPage = p;
}
;;GETTER
static GradientsSvgPage *shellGetGradientsSvg(const DemoShell *s)
{
    return s ? (*s).gradientsSvgPage : nullptr;
}
;;SETTER
static fn DemoShell_setGradientsSvg(DemoShell *s, GradientsSvgPage *p)
{
    if (s)
        (*s).gradientsSvgPage = p;
}
;;GETTER
static ListPage *shellGetList(const DemoShell *s)
{
    return s ? (*s).listPage : nullptr;
}
;;SETTER
static fn DemoShell_setList(DemoShell *s, ListPage *p)
{
    if (s)
        (*s).listPage = p;
}
;;GETTER
static CollapseListPage *shellGetCollapseList(const DemoShell *s)
{
    return s ? (*s).collapseListPage : nullptr;
}
;;SETTER
static fn DemoShell_setCollapseList(DemoShell *s, CollapseListPage *p)
{
    if (s)
        (*s).collapseListPage = p;
}
;;GETTER
static TablePage *shellGetTable(const DemoShell *s)
{
    return s ? (*s).tablePage : nullptr;
}
;;SETTER
static fn DemoShell_setTable(DemoShell *s, TablePage *p)
{
    if (s)
        (*s).tablePage = p;
}
;;GETTER
static SliderProgressPage *shellGetSliderProgress(const DemoShell *s)
{
    return s ? (*s).sliderProgressPage : nullptr;
}
;;SETTER
static fn DemoShell_setSliderProgress(DemoShell *s, SliderProgressPage *p)
{
    if (s)
        (*s).sliderProgressPage = p;
}
;;GETTER
static ComboBoxPage *shellGetComboBox(const DemoShell *s)
{
    return s ? (*s).comboBoxPage : nullptr;
}
;;SETTER
static fn DemoShell_setComboBox(DemoShell *s, ComboBoxPage *p)
{
    if (s)
        (*s).comboBoxPage = p;
}
;;GETTER
static DialogsPage *shellGetDialogs(const DemoShell *s)
{
    return s ? (*s).dialogsPage : nullptr;
}
;;SETTER
static fn DemoShell_setDialogs(DemoShell *s, DialogsPage *p)
{
    if (s)
        (*s).dialogsPage = p;
}
;;GETTER
static MenuBarPage *shellGetMenuBar(const DemoShell *s)
{
    return s ? (*s).menuBarPage : nullptr;
}
;;SETTER
static fn DemoShell_setMenuBar(DemoShell *s, MenuBarPage *p)
{
    if (s)
        (*s).menuBarPage = p;
}
;;GETTER
static AnchoringPage *shellGetAnchoring(const DemoShell *s)
{
    return s ? (*s).anchoringPage : nullptr;
}
;;SETTER
static fn DemoShell_setAnchoring(DemoShell *s, AnchoringPage *p)
{
    if (s)
        (*s).anchoringPage = p;
}
;;GETTER
static RadiusPage *shellGetRadius(const DemoShell *s)
{
    return s ? (*s).radiusPage : nullptr;
}
;;SETTER
static fn DemoShell_setRadius(DemoShell *s, RadiusPage *p)
{
    if (s)
        (*s).radiusPage = p;
}
;;GETTER
static BordersPage *shellGetBorders(const DemoShell *s)
{
    return s ? (*s).bordersPage : nullptr;
}
;;SETTER
static fn DemoShell_setBorders(DemoShell *s, BordersPage *p)
{
    if (s)
        (*s).bordersPage = p;
}
;;GETTER
static ClippingPage *shellGetClipping(const DemoShell *s)
{
    return s ? (*s).clippingPage : nullptr;
}
;;SETTER
static fn DemoShell_setClipping(DemoShell *s, ClippingPage *p)
{
    if (s)
        (*s).clippingPage = p;
}
;;GETTER
static ShadowsPage *shellGetShadows(const DemoShell *s)
{
    return s ? (*s).shadowsPage : nullptr;
}
;;SETTER
static fn DemoShell_setShadows(DemoShell *s, ShadowsPage *p)
{
    if (s)
        (*s).shadowsPage = p;
}
;;GETTER
static ImagesPage *shellGetImages(const DemoShell *s)
{
    return s ? (*s).imagesPage : nullptr;
}
;;SETTER
static fn DemoShell_setImages(DemoShell *s, ImagesPage *p)
{
    if (s)
        (*s).imagesPage = p;
}
;;GETTER
static CompositorPage *shellGetCompositor(const DemoShell *s)
{
    return s ? (*s).compositorPage : nullptr;
}
;;SETTER
static fn DemoShell_setCompositor(DemoShell *s, CompositorPage *p)
{
    if (s)
        (*s).compositorPage = p;
}
;;GETTER
static FiltersPage *shellGetFilters(const DemoShell *s)
{
    return s ? (*s).filtersPage : nullptr;
}
;;SETTER
static fn DemoShell_setFilters(DemoShell *s, FiltersPage *p)
{
    if (s)
        (*s).filtersPage = p;
}
;;GETTER
static ScrollPage *shellGetScroll(const DemoShell *s)
{
    return s ? (*s).scrollPage : nullptr;
}
;;SETTER
static fn DemoShell_setScroll(DemoShell *s, ScrollPage *p)
{
    if (s)
        (*s).scrollPage = p;
}
;;GETTER
static TransparencyPage *shellGetTransparency(const DemoShell *s)
{
    return s ? (*s).transparencyPage : nullptr;
}
;;SETTER
static fn DemoShell_setTransparency(DemoShell *s, TransparencyPage *p)
{
    if (s)
        (*s).transparencyPage = p;
}
;;GETTER
static LayoutPage *shellGetLayoutPage(const DemoShell *s)
{
    return s ? (*s).layoutPage : nullptr;
}
;;SETTER
static fn DemoShell_setLayoutPage(DemoShell *s, LayoutPage *p)
{
    if (s)
        (*s).layoutPage = p;
}
;;GETTER
static TextPage *shellGetText(const DemoShell *s)
{
    return s ? (*s).textPage : nullptr;
}
;;SETTER
static fn DemoShell_setText(DemoShell *s, TextPage *p)
{
    if (s)
        (*s).textPage = p;
}
;;GETTER
static EventsPage *shellGetEvents(const DemoShell *s)
{
    return s ? (*s).eventsPage : nullptr;
}
;;SETTER
static fn DemoShell_setEvents(DemoShell *s, EventsPage *p)
{
    if (s)
        (*s).eventsPage = p;
}
;;GETTER
static WidgetsPage *shellGetWidgets(const DemoShell *s)
{
    return s ? (*s).widgetsPage : nullptr;
}
;;SETTER
static fn DemoShell_setWidgets(DemoShell *s, WidgetsPage *p)
{
    if (s)
        (*s).widgetsPage = p;
}
;;GETTER
static MarkdownPage *shellGetMarkdown(const DemoShell *s)
{
    return s ? (*s).markdownPage : nullptr;
}
;;SETTER
static fn DemoShell_setMarkdown(DemoShell *s, MarkdownPage *p)
{
    if (s)
        (*s).markdownPage = p;
}
;;GETTER
static Scene3dPage *shellGetScene3d(const DemoShell *s)
{
    return s ? (*s).scene3dPage : nullptr;
}
;;SETTER
static fn DemoShell_setScene3d(DemoShell *s, Scene3dPage *p)
{
    if (s)
        (*s).scene3dPage = p;
}
;;GETTER
static TextInputsPage *shellGetTextInputs(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).textInputsPage;
}
;;SETTER
static fn DemoShell_setTextInputs(DemoShell *s, TextInputsPage *p)
{
    if (!s)
        return;

    (*s).textInputsPage = p;
}
;;GETTER
static TogglesPickersPage *shellGetTogglesPickers(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).togglesPickersPage;
}
;;SETTER
static fn DemoShell_setTogglesPickers(DemoShell *s, TogglesPickersPage *p)
{
    if (!s)
        return;

    (*s).togglesPickersPage = p;
}
;;GETTER
static OverlaysFeedbackPage *shellGetOverlaysFeedback(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).overlaysFeedbackPage;
}
;;SETTER
static fn DemoShell_setOverlaysFeedback(DemoShell *s, OverlaysFeedbackPage *p)
{
    if (!s)
        return;

    (*s).overlaysFeedbackPage = p;
}
;;GETTER
static KitChartsPage *shellGetKitCharts(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).kitChartsPage;
}
;;SETTER
static fn DemoShell_setKitCharts(DemoShell *s, KitChartsPage *p)
{
    if (!s)
        return;

    (*s).kitChartsPage = p;
}
;;GETTER
static VideoPage *shellGetVideo(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).videoPage;
}
;;SETTER
static fn DemoShell_setVideo(DemoShell *s, VideoPage *p)
{
    if (!s)
        return;

    (*s).videoPage = p;
}
;;GETTER
static AnimationsPage *shellGetAnimations(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).animationsPage;
}
;;SETTER
static fn DemoShell_setAnimations(DemoShell *s, AnimationsPage *p)
{
    if (!s)
        return;

    (*s).animationsPage = p;
}
;;GETTER
static WindowChromePage *shellGetWindowChrome(const DemoShell *s)
{
    if (!s)
        return nullptr;

    return (*s).windowChromePage;
}
;;SETTER
static fn DemoShell_setWindowChrome(DemoShell *s, WindowChromePage *p)
{
    if (!s)
        return;

    (*s).windowChromePage = p;
}
;;GETTER
static TextAtlas themeGetTitle(const DemoTheme *t)
{
    if (t)
    {
        return (*t).titleAtlas;
    }
    TextAtlas _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}
;;GETTER
static TextAtlas themeGetBody(const DemoTheme *t)
{
    if (t)
    {
        return (*t).bodyAtlas;
    }
    TextAtlas _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}
;;GETTER
static TextAtlas themeGetSmall(const DemoTheme *t)
{
    if (t)
    {
        return (*t).smallAtlas;
    }
    TextAtlas _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}
;;GETTER
static TextAtlas themeGetMono(const DemoTheme *t)
{
    if (t)
    {
        return (*t).monoAtlas;
    }
    TextAtlas _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}
;;GETTER
static f32 rectGetX(const Rect *r)
{
    return r ? (*r).x : 0.0f;
}
;;GETTER
static f32 rectGetY(const Rect *r)
{
    return r ? (*r).y : 0.0f;
}
;;GETTER
static f32 rectGetW(const Rect *r)
{
    return r ? (*r).width : 0.0f;
}
;;GETTER
static f32 rectGetH(const Rect *r)
{
    return r ? (*r).height : 0.0f;
}

static GraphicsImage loadResourceImage(Graphics g, ImageArena arena, string filename, u32 maxDim)
{
    GraphicsImage img;
    memset(&img, 0, sizeof(GraphicsImage));
    if (!g.pointer || !arena.pointer || !filename)
        return img;

    static string prefixes[4] = {
        "worktree/vex/_resources/",
        "vex/_resources/",
        "../vex/_resources/",
        "/Users/vexgraph/~v/worktree/vex/_resources/"
    };
    utf8 pathBuf[256];
    for (u32 i = 0u; i < 4u; i++) {
        snprintf(pathBuf, sizeof(pathBuf), "%s%s", prefixes[i], filename);
        if (Compositor_loadImageFile(g, arena, pathBuf, maxDim, &img))
            return img;
    }
    return img;
}

static fn onSidebarClick([[maybe_unused]] Button btn, any ud)
{
    const SidebarBinding *b = (const SidebarBinding*) ud;
    if (!b)
        return;

    DemoShell_selectPage(bindingGetShell(b), bindingGetIndex(b));
}

static fn onDemoPaste([[maybe_unused]] Frame frame, string text, any ud)
{
    DemoShell *shell = (DemoShell*) ud;
    if (!shell || !text)
        return;

    TextPage *tp = shellGetText(shell);
    if (tp)
        TextPage_onPaste(tp, text);
}

static fn onOsMenuAction(u32 itemId, any ud)
{
    DemoShell *shell = ud;
    if (!shell)
        return;

    if (itemId == 1001u)
        DemoShell_selectPage(shell, DemoShell_activePage(shell));
    else if (itemId == 1002u)
        DemoShell_selectPage(shell, DEMO_PAGE_DIALOGS);
    else if (itemId == 2001u)
        (discard) DarlingClipboard_setText("DarlingDemo 33-Tab Showcase");
    else if (itemId == 2002u)
        DemoShell_selectPage(shell, DEMO_PAGE_TEXT);
    else if (itemId == 3001u)
        DemoShell_selectPage(shell, DEMO_PAGE_GRADIENTS_SVG);
    else if (itemId == 3002u)
        DemoShell_selectPage(shell, DEMO_PAGE_TABLE);
    else if (itemId == 3003u)
        DemoShell_selectPage(shell, DEMO_PAGE_SLIDER_PROGRESS);
    else if (itemId == 3004u)
        DemoShell_selectPage(shell, DEMO_PAGE_MARKDOWN);
    else if (itemId == 3005u)
        DemoShell_selectPage(shell, (DemoShell_activePage(shell) + 1u) % DEMO_PAGE_COUNT);
    else if (itemId == 3006u)
        DemoShell_selectPage(shell, (DemoShell_activePage(shell) + DEMO_PAGE_COUNT - 1u) % DEMO_PAGE_COUNT);
    else if (itemId == 3007u)
        DemoShell_selectPage(shell, DEMO_PAGE_TEXT_INPUTS);
    else if (itemId == 3008u)
        DemoShell_selectPage(shell, DEMO_PAGE_VIDEO);
    else if (itemId == 3009u)
        DemoShell_selectPage(shell, DEMO_PAGE_SCENE3D);
    else if (itemId == 3010u) {
        Frame f = shellGetHostFrame(shell);
        if (f.pointer)
            Frame_setWireframe(f, !Frame_isWireframe(f));
    }
    else if (itemId == 4001u)
        DemoShell_selectPage(shell, DEMO_PAGE_MENU_BAR);
    else if (itemId == 4002u)
        DemoShell_selectPage(shell, DEMO_PAGE_DIALOGS);
    else if (itemId == 5001u)
        DemoShell_selectPage(shell, DEMO_PAGE_LOCATION);
}

static OsMenuBar buildDemoOsMenuBar(DemoShell *shell)
{
    OsMenuBar mb = OsMenuBar();
    if (!mb.pointer)
    {
        OsMenuBar _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    i32 mFile = OsMenuBar_addMenu(mb, "File");
    i32 mEdit = OsMenuBar_addMenu(mb, "Edit");
    i32 mView = OsMenuBar_addMenu(mb, "View");
    i32 mWin = OsMenuBar_addMenu(mb, "Window");
    i32 mHelp = OsMenuBar_addMenu(mb, "Help");

    if (mFile >= 0) {
        (discard) OsMenuBar_addItem(mb, mFile, 1001u, "Reload Active Exhibit", "r", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addSeparator(mb, mFile);
        (discard) OsMenuBar_addItem(mb, mFile, 1002u, "Open Dialogs Showcase", "d", OS_MENU_MOD_CMD, onOsMenuAction, shell);
    }
    if (mEdit >= 0) {
        (discard) OsMenuBar_addItem(mb, mEdit, 2001u, "Copy Showcase Banner", "c", OS_MENU_MOD_CMD | OS_MENU_MOD_SHIFT, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mEdit, 2002u, "Jump to Text & Clipboard", "t", OS_MENU_MOD_CMD, onOsMenuAction, shell);
    }
    if (mView >= 0) {
        (discard) OsMenuBar_addItem(mb, mView, 3001u, "Gradients & SVG", "1", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3002u, "TablePanel", "2", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3003u, "Slider & ProgressBar", "3", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3004u, "MarkdownPanel", "4", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3007u, "Text Inputs & Code", "5", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3008u, "Video / Datamosh", "6", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3009u, "3D / Meld", "7", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addSeparator(mb, mView);
        (discard) OsMenuBar_addItem(mb, mView, 3010u, "Toggle Wireframe Overlay", "w", OS_MENU_MOD_CMD | OS_MENU_MOD_SHIFT, onOsMenuAction, shell);
        (discard) OsMenuBar_addSeparator(mb, mView);
        (discard) OsMenuBar_addItem(mb, mView, 3005u, "Next Exhibit", "]", OS_MENU_MOD_CMD, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mView, 3006u, "Previous Exhibit", "[", OS_MENU_MOD_CMD, onOsMenuAction, shell);
    }
    if (mWin >= 0) {
        (discard) OsMenuBar_addItem(mb, mWin, 4001u, "Menu Bar & Status Item", "m", OS_MENU_MOD_CMD | OS_MENU_MOD_OPT, onOsMenuAction, shell);
        (discard) OsMenuBar_addItem(mb, mWin, 4002u, "External Window Dialogs", "e", OS_MENU_MOD_CMD | OS_MENU_MOD_SHIFT, onOsMenuAction, shell);
    }
    if (mHelp >= 0)
        (discard) OsMenuBar_addItem(mb, mHelp, 5001u, "Reset to Location Exhibit", "0", OS_MENU_MOD_CMD, onOsMenuAction, shell);

    (discard) OsMenuBar_install(mb);
    return mb;
}

static fn clickPanelCenter(Frame frame, Panel p)
{
    Rect r = Panel_resolvedRect(p);
    f32 cx = rectGetX(&r) + rectGetW(&r) * 0.5f;
    f32 cy = rectGetY(&r) + rectGetH(&r) * 0.5f;
    Frame_handlePointer(frame, cx, cy, false);
    Frame_handlePointer(frame, cx, cy, true);
    Frame_handlePointer(frame, cx, cy, false);
}

;;CONSTRUCTOR
DemoShell *DemoShell_1(Frame frame)
{
    if (!frame.pointer)
        return nullptr;

    Graphics g = Frame_graphics(frame);
    ImageArena arena = Frame_assetArena(frame);
    if (!g.pointer || !arena.pointer)
        return nullptr;

    Frame_setBackground(frame, ColorRGBA_pack(10u, 14u, 22u, 255u));

    DemoShell *shell = (DemoShell*) MemoryArena_alloc(Darling_arena(), 0, sizeof(DemoShell));
    if (!shell)
        return nullptr;

    memset(shell, 0, sizeof(DemoShell));
    DemoShell_setHostFrame(shell, frame);

    TextAtlas titleAtlas = TextAtlas(g, arena, "Helvetica Neue", 28.0f, true);
    TextAtlas bodyAtlas = TextAtlas(g, arena, "Helvetica Neue", 18.0f, false);
    TextAtlas smallAtlas = TextAtlas(g, arena, "Helvetica Neue", 14.0f, false);
    TextAtlas monoAtlas = TextAtlas(g, arena, "Menlo", 14.0f, false);
    GraphicsImage foxP = loadResourceImage(g, arena, "fox_portrait.png", 512u);
    GraphicsImage foxF = loadResourceImage(g, arena, "fox_forest.png", 768u);
    GraphicsImage sun = loadResourceImage(g, arena, "sunflower.png", 768u);
    DemoTheme_setFields(shellThemeMut(shell), g, arena, titleAtlas, bodyAtlas, smallAtlas, monoAtlas,
                        foxP, foxF, sun);
    if (!titleAtlas.pointer || !bodyAtlas.pointer || !smallAtlas.pointer || !monoAtlas.pointer) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    f32 sidebarContentH = 112.0f + (f32) DEMO_PAGE_COUNT * 48.0f + 56.0f;
    SplitPanel layout = SplitPanel(SPLIT_ROW, (f32) DEMO_WINDOW_W, (f32) DEMO_WINDOW_H);
    ScrollPanel sidebarScroll = ScrollPanel((f32) DEMO_SIDEBAR_W, (f32) DEMO_WINDOW_H);
    ScrollPanel pageScroll = ScrollPanel((f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    Panel sidebar = Panel((f32) DEMO_SIDEBAR_W, sidebarContentH);
    FlexPanel navList = FlexPanel(FLEX_COLUMN, (f32) (DEMO_SIDEBAR_W - 20), (f32) DEMO_PAGE_COUNT * 48.0f + 12.0f);
    if (!layout.pointer || !sidebarScroll.pointer || !pageScroll.pointer || !sidebar.pointer || !navList.pointer) {
        SplitPanel_destroy(&layout);
        ScrollPanel_destroy(&sidebarScroll);
        ScrollPanel_destroy(&pageScroll);
        Panel_destroy(&sidebar);
        FlexPanel_destroy(&navList);
        DemoShell_destroy(shell);
        return nullptr;
    }
    DemoShell_setLayout(shell, layout);
    DemoShell_setSidebarScroll(shell, sidebarScroll);
    DemoShell_setPageScroll(shell, pageScroll);
    DemoShell_setSidebar(shell, sidebar);
    DemoShell_setNavList(shell, navList);

    Panel_setRadius(sidebarScroll, 0.0f);
    Panel_setBorderWidth(sidebarScroll, 0.0f);
    Panel_setBackgroundColor(sidebarScroll, 14u, 19u, 30u, 255u);
    ScrollPanel_setFitWidth(sidebarScroll, true);

    Panel_setRadius(pageScroll, 0.0f);
    Panel_setBorderWidth(pageScroll, 0.0f);
    Panel_setBackgroundColor(pageScroll, 11u, 15u, 24u, 255u);
    ScrollPanel_setFitWidth(pageScroll, true);

    Panel_setFillParent(layout, true);
    Panel_setRadius(layout, 0.0f);
    Panel_setBorderWidth(layout, 0.0f);

    Panel_setRadius(sidebar, 0.0f);
    Panel_setBorderWidth(sidebar, 0.0f);
    Panel_setBackground(sidebar, ColorRGBA_pack(14u, 19u, 30u, 255u));

    Label brand = Label("Darling Showcase", ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label stack = Label("darling | collage | metal", ColorRGBA_pack(124u, 158u, 206u, 255u));
    if (brand.pointer) {
        Label_setFont(brand, "Helvetica Neue", 26.0f, true);
        Label_setOffset(brand, 16.0f, 16.0f);
        Panel_addLabel(sidebar, brand);
    }
    if (stack.pointer) {
        Label_setFont(stack, "Menlo", 14.0f, false);
        Label_setOffset(stack, 16.0f, 52.0f);
        Panel_addLabel(sidebar, stack);
    }

    Panel_setStickiness(navList, true, true, false, false);
    Panel_setPaddingEdges(navList, 0.0f, 0.0f, 0.0f, 0.0f);
    Panel_setLocation(navList, 0.0f, 84.0f);
    Panel_setRadius(navList, 0.0f);
    Panel_setBorderWidth(navList, 0.0f);
    Panel_setBackground(navList, ColorRGBA_pack(0u, 0u, 0u, 0u));
    FlexPanel_setPadding(navList, 0.0f, 0.0f);
    FlexPanel_setGap(navList, 2.0f);
    FlexPanel_setAlign(navList, FLEX_STRETCH);

    static string navNames[DEMO_PAGE_COUNT] = {
        "Location",
        "Anchors",
        "Rotation",
        "Scale & UI Scale",
        "Panels",
        "Corner Radius",
        "Borders",
        "Transparency",
        "Images & GIF",
        "Clipping",
        "Shadows",
        "Gradients & SVG",
        "Compositor",
        "Filters & Blur",
        "ScrollPanel",
        "SplitPanel",
        "ListPanel",
        "CollapseListPanel",
        "TablePanel",
        "Slider & Progress",
        "ComboBox",
        "Text Inputs & Code",
        "Toggles & Pickers",
        "Overlays & Feedback",
        "UI Kit & Charts",
        "Dialogs",
        "Menu Bar & App",
        "Markdown Flavors",
        "Text & Clipboard",
        "Events",
        "Controls / Tabs",
        "Video / Datamosh",
        "3D / Meld",
        "Animations",
        "Window & Default"
    };

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Button btn = Button(navNames[i], (f32) DEMO_SIDEBAR_W, 42.0f);
        if (!btn.pointer) {
            DemoShell_destroy(shell);
            return nullptr;
        }
        Panel_setRadius(Button_panel(btn), 0.0f);
        Panel_setPressLift(Button_panel(btn), 0.0f);
        Button_setBorderColors(btn, 0u, 0u, 0.0f);
        Button_setColors(btn,
                         0u,
                         ColorRGBA_pack(255u, 255u, 255u, 18u),
                         ColorRGBA_pack(255u, 255u, 255u, 30u));
        Button_setFont(btn, "Helvetica Neue", 18.0f, true);
        DemoShell_setNavBtn(shell, i, btn);
        SidebarBinding *bind = shellGetBinding(shell, i);
        SidebarBinding_setFields(bind, shell, i);
        Button_onClick(btn, onSidebarClick, bind);
        FlexPanel_add(navList, btn);
    }
    Panel_add(sidebar, navList);

    const DemoTheme *theme = shellThemeConst(shell);
    f32 pw = (f32) DEMO_PAGE_MIN_W;
    f32 ph = (f32) DEMO_PAGE_H;

    LocationPage *p0 = LocationPage(theme, pw, ph);
    AnchoringPage *p1 = AnchoringPage(theme, pw, ph);
    RotationPage *p2 = RotationPage(theme, pw, ph);
    ScalePage *p3 = ScalePage(theme, pw, ph);
    ScalePage_bindFrame(p3, frame);
    PanelsPage *p4 = PanelsPage(theme, pw, ph);
    RadiusPage *p5 = RadiusPage(theme, pw, ph);
    BordersPage *p6 = BordersPage(theme, pw, ph);
    TransparencyPage *p7 = TransparencyPage(theme, pw, ph);
    ImagesPage *p8 = ImagesPage(theme, pw, ph);
    ClippingPage *p9 = ClippingPage(theme, pw, ph);
    ShadowsPage *p10 = ShadowsPage(theme, pw, ph);
    GradientsSvgPage *p11 = GradientsSvgPage(theme, pw, ph);
    CompositorPage *p12 = CompositorPage(theme, pw, ph);
    FiltersPage *p13 = FiltersPage(theme, pw, ph);
    ScrollPage *p14 = ScrollPage(theme, pw, ph);
    LayoutPage *p15 = LayoutPage(theme, pw, ph);
    ListPage *p16 = ListPage(theme, pw, ph);
    CollapseListPage *p17 = CollapseListPage(theme, pw, ph);
    TablePage *p18 = TablePage(theme, pw, ph);
    SliderProgressPage *p19 = SliderProgressPage(theme, pw, ph);
    ComboBoxPage *p20 = ComboBoxPage(theme, pw, ph);
    TextInputsPage *p21 = TextInputsPage(theme, pw, ph);
    TogglesPickersPage *p22 = TogglesPickersPage(theme, pw, ph);
    OverlaysFeedbackPage *p23 = OverlaysFeedbackPage(theme, pw, ph);
    KitChartsPage *p24 = KitChartsPage(theme, pw, ph);
    DialogsPage *p25 = DialogsPage(theme, pw, ph);
    MenuBarPage *p26 = MenuBarPage(theme, pw, ph);
    MarkdownPage *p27 = MarkdownPage(theme, pw, ph);
    TextPage *p28 = TextPage(theme, pw, ph);
    EventsPage *p29 = EventsPage(theme, pw, ph);
    WidgetsPage *p30 = WidgetsPage(theme, pw, ph);
    VideoPage *p31 = VideoPage(theme, pw, ph);
    Scene3dPage *p32 = Scene3dPage(theme, pw, ph);
    AnimationsPage *p33 = AnimationsPage(theme, pw, ph);
    WindowChromePage *p34 = WindowChromePage(theme, pw, ph);

    DemoShell_setLocation(shell, p0);
    DemoShell_setAnchoring(shell, p1);
    DemoShell_setRotation(shell, p2);
    DemoShell_setScale(shell, p3);
    DemoShell_setPanels(shell, p4);
    DemoShell_setRadius(shell, p5);
    DemoShell_setBorders(shell, p6);
    DemoShell_setTransparency(shell, p7);
    DemoShell_setImages(shell, p8);
    DemoShell_setClipping(shell, p9);
    DemoShell_setShadows(shell, p10);
    DemoShell_setGradientsSvg(shell, p11);
    DemoShell_setCompositor(shell, p12);
    DemoShell_setFilters(shell, p13);
    DemoShell_setScroll(shell, p14);
    DemoShell_setLayoutPage(shell, p15);
    DemoShell_setList(shell, p16);
    DemoShell_setCollapseList(shell, p17);
    DemoShell_setTable(shell, p18);
    DemoShell_setSliderProgress(shell, p19);
    DemoShell_setComboBox(shell, p20);
    DemoShell_setTextInputs(shell, p21);
    DemoShell_setTogglesPickers(shell, p22);
    DemoShell_setOverlaysFeedback(shell, p23);
    DemoShell_setKitCharts(shell, p24);
    DemoShell_setDialogs(shell, p25);
    DemoShell_setMenuBar(shell, p26);
    DemoShell_setMarkdown(shell, p27);
    DemoShell_setText(shell, p28);
    DemoShell_setEvents(shell, p29);
    DemoShell_setWidgets(shell, p30);
    DemoShell_setVideo(shell, p31);
    DemoShell_setScene3d(shell, p32);
    DemoShell_setAnimations(shell, p33);
    DemoShell_setWindowChrome(shell, p34);

    if (!p0 || !p1 || !p2 || !p3 || !p4 || !p5 || !p6 || !p7 ||
        !p8 || !p9 || !p10 || !p11 || !p12 || !p13 || !p14 || !p15 ||
        !p16 || !p17 || !p18 || !p19 || !p20 || !p21 || !p22 || !p23 ||
        !p24 || !p25 || !p26 || !p27 || !p28 || !p29 || !p30 || !p31 || !p32 || !p33 || !p34) {
        fprint(stderr, "DemoShell_1: page ctor failed (35-tab showcase)");
        DemoShell_destroy(shell);
        return nullptr;
    }

    ComboBoxPage_bindFrame(p20, frame);
    TogglesPickersPage_bindFrame(p22, frame);
    OverlaysFeedbackPage_bindFrame(p23, frame);
    DialogsPage_bindFrame(p25, frame);
    MenuBarPage_bindFrame(p26, frame);
    WindowChromePage_bindFrame(p34, frame, shell);

    DemoShell_setPagePanel(shell, DEMO_PAGE_LOCATION, LocationPage_panel(p0));
    DemoShell_setPagePanel(shell, DEMO_PAGE_ANCHORS, AnchoringPage_panel(p1));
    DemoShell_setPagePanel(shell, DEMO_PAGE_ROTATION, RotationPage_panel(p2));
    DemoShell_setPagePanel(shell, DEMO_PAGE_SCALE, ScalePage_panel(p3));
    DemoShell_setPagePanel(shell, DEMO_PAGE_PANELS, PanelsPage_panel(p4));
    DemoShell_setPagePanel(shell, DEMO_PAGE_RADIUS, RadiusPage_panel(p5));
    DemoShell_setPagePanel(shell, DEMO_PAGE_BORDERS, BordersPage_panel(p6));
    DemoShell_setPagePanel(shell, DEMO_PAGE_TRANSPARENCY, TransparencyPage_panel(p7));
    DemoShell_setPagePanel(shell, DEMO_PAGE_IMAGES, ImagesPage_panel(p8));
    DemoShell_setPagePanel(shell, DEMO_PAGE_CLIPPING, ClippingPage_panel(p9));
    DemoShell_setPagePanel(shell, DEMO_PAGE_SHADOWS, ShadowsPage_panel(p10));
    DemoShell_setPagePanel(shell, DEMO_PAGE_GRADIENTS_SVG, GradientsSvgPage_panel(p11));
    DemoShell_setPagePanel(shell, DEMO_PAGE_COMPOSITOR, CompositorPage_panel(p12));
    DemoShell_setPagePanel(shell, DEMO_PAGE_FILTERS, FiltersPage_panel(p13));
    DemoShell_setPagePanel(shell, DEMO_PAGE_SCROLL, ScrollPage_panel(p14));
    DemoShell_setPagePanel(shell, DEMO_PAGE_LAYOUT, LayoutPage_panel(p15));
    DemoShell_setPagePanel(shell, DEMO_PAGE_LIST, ListPage_panel(p16));
    DemoShell_setPagePanel(shell, DEMO_PAGE_COLLAPSE_LIST, CollapseListPage_panel(p17));
    DemoShell_setPagePanel(shell, DEMO_PAGE_TABLE, TablePage_panel(p18));
    DemoShell_setPagePanel(shell, DEMO_PAGE_SLIDER_PROGRESS, SliderProgressPage_panel(p19));
    DemoShell_setPagePanel(shell, DEMO_PAGE_COMBOBOX, ComboBoxPage_panel(p20));
    DemoShell_setPagePanel(shell, DEMO_PAGE_TEXT_INPUTS, TextInputsPage_panel(p21));
    DemoShell_setPagePanel(shell, DEMO_PAGE_TOGGLES_PICKERS, TogglesPickersPage_panel(p22));
    DemoShell_setPagePanel(shell, DEMO_PAGE_OVERLAYS_FEEDBACK, OverlaysFeedbackPage_panel(p23));
    DemoShell_setPagePanel(shell, DEMO_PAGE_KIT_CHARTS, KitChartsPage_panel(p24));
    DemoShell_setPagePanel(shell, DEMO_PAGE_DIALOGS, DialogsPage_panel(p25));
    DemoShell_setPagePanel(shell, DEMO_PAGE_MENU_BAR, MenuBarPage_panel(p26));
    DemoShell_setPagePanel(shell, DEMO_PAGE_MARKDOWN, MarkdownPage_panel(p27));
    DemoShell_setPagePanel(shell, DEMO_PAGE_TEXT, TextPage_panel(p28));
    DemoShell_setPagePanel(shell, DEMO_PAGE_EVENTS, EventsPage_panel(p29));
    DemoShell_setPagePanel(shell, DEMO_PAGE_WIDGETS, WidgetsPage_panel(p30));
    DemoShell_setPagePanel(shell, DEMO_PAGE_VIDEO, VideoPage_panel(p31));
    DemoShell_setPagePanel(shell, DEMO_PAGE_SCENE3D, Scene3dPage_panel(p32));
    DemoShell_setPagePanel(shell, DEMO_PAGE_ANIMATIONS, AnimationsPage_panel(p33));
    DemoShell_setPagePanel(shell, DEMO_PAGE_WINDOW_CHROME, WindowChromePage_panel(p34));

    if (!ScrollPanel_setContent(sidebarScroll, sidebar) ||
        !SplitPanel_add(layout, sidebarScroll) ||
        !SplitPanel_setAnchor(layout, 0u, true) ||
        !SplitPanel_add(layout, pageScroll)) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    WindowDisplayMetrics dm = Frame_displayMetrics(frame);
    Scene3dPage *s3dInit = shellGetScene3d(shell);
    if (s3dInit && WindowDisplayMetrics_validate(&dm)) {
        u32 glassW = WindowDisplayMetrics_glassWidth(&dm);
        u32 glassH = WindowDisplayMetrics_glassHeight(&dm);
        if (glassW >= 640u && glassH >= 480u)
            ScenePanel_setRenderResolution(Scene3dPage_scenePanel(s3dInit), glassW, glassH);
    }

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++)
        Panel_setVisible(shellGetPagePanel(shell, i), false);
    DemoShell_selectPage(shell, DEMO_PAGE_WINDOW_CHROME);

    if (!Frame_setContentPanel(frame, layout)) {
        DemoShell_destroy(shell);
        return nullptr;
    }
    Frame_setPasteHandler(frame, onDemoPaste, shell);
    DemoShell_setOsMenuBar(shell, buildDemoOsMenuBar(shell));
    return shell;
}

;;DECONSTRUCT
fn DemoShell_destroy(DemoShell *shell)
{
    if (!shell)
        return;

    LocationPage_destroy(shellGetLocation(shell));
    AnchoringPage_destroy(shellGetAnchoring(shell));
    RotationPage_destroy(shellGetRotation(shell));
    ScalePage_destroy(shellGetScale(shell));
    PanelsPage_destroy(shellGetPanels(shell));
    RadiusPage_destroy(shellGetRadius(shell));
    BordersPage_destroy(shellGetBorders(shell));
    ClippingPage_destroy(shellGetClipping(shell));
    ShadowsPage_destroy(shellGetShadows(shell));
    TransparencyPage_destroy(shellGetTransparency(shell));
    ImagesPage_destroy(shellGetImages(shell));
    GradientsSvgPage_destroy(shellGetGradientsSvg(shell));
    CompositorPage_destroy(shellGetCompositor(shell));
    FiltersPage_destroy(shellGetFilters(shell));
    ScrollPage_destroy(shellGetScroll(shell));
    LayoutPage_destroy(shellGetLayoutPage(shell));
    ListPage_destroy(shellGetList(shell));
    CollapseListPage_destroy(shellGetCollapseList(shell));
    TablePage_destroy(shellGetTable(shell));
    SliderProgressPage_destroy(shellGetSliderProgress(shell));
    ComboBoxPage_destroy(shellGetComboBox(shell));
    TextInputsPage_destroy(shellGetTextInputs(shell));
    TogglesPickersPage_destroy(shellGetTogglesPickers(shell));
    OverlaysFeedbackPage_destroy(shellGetOverlaysFeedback(shell));
    KitChartsPage_destroy(shellGetKitCharts(shell));
    DialogsPage_destroy(shellGetDialogs(shell));
    MenuBarPage_destroy(shellGetMenuBar(shell));
    MarkdownPage_destroy(shellGetMarkdown(shell));
    TextPage_destroy(shellGetText(shell));
    EventsPage_destroy(shellGetEvents(shell));
    WidgetsPage_destroy(shellGetWidgets(shell));
    VideoPage_destroy(shellGetVideo(shell));
    Scene3dPage_destroy(shellGetScene3d(shell));
    AnimationsPage_destroy(shellGetAnimations(shell));
    WindowChromePage_destroy(shellGetWindowChrome(shell));

    OsMenuBar _omb = shellGetOsMenuBar(shell);
    OsMenuBar_destroy(&_omb);
    SplitPanel layout = shellGetLayout(shell);
    if (layout.pointer && !Panel_isOwnedByFrame(SplitPanel_panel(layout)))
        SplitPanel_destroy(&layout);

    const DemoTheme *t = shellThemeConst(shell);
    TextAtlas _ta0 = themeGetTitle(t);
    TextAtlas_destroy(&_ta0);
    TextAtlas _ta1 = themeGetBody(t);
    TextAtlas_destroy(&_ta1);
    TextAtlas _ta2 = themeGetSmall(t);
    TextAtlas_destroy(&_ta2);
    TextAtlas _ta3 = themeGetMono(t);
    TextAtlas_destroy(&_ta3);
    MemoryArena_free(Darling_arena(), shell);
}

fn DemoShell_selectPage(DemoShell *shell, u32 index)
{
    if (!shell || index >= DEMO_PAGE_COUNT)
        return;

    DemoShell_setActive(shell, index);
    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++)
        Button_setActive(shellGetNavBtn(shell, i), i == index);

    (discard) ScrollPanel_setContent(shellGetPageScroll(shell), shellGetPagePanel(shell, index));

    Scene3dPage *s3d = shellGetScene3d(shell);
    if (s3d)
        ScenePanel_setDemand(Scene3dPage_scenePanel(s3d), index == DEMO_PAGE_SCENE3D);

    VideoPage *vp = shellGetVideo(shell);
    if (vp)
        VideoPanel_setDemand(VideoPage_videoPanel(vp), index == DEMO_PAGE_VIDEO);
}

fn DemoShell_setChromeBackdrop(DemoShell *shell, bool translucent)
{
    if (!shell)
        return;

    ScrollPanel sbScroll = shellGetSidebarScroll(shell);
    ScrollPanel pgScroll = shellGetPageScroll(shell);
    Panel sb = shellGetSidebar(shell);
    if (translucent) {
        if (sbScroll.pointer)
            Panel_setBackgroundColor(sbScroll, 12u, 16u, 24u, 48u);
        if (sb.pointer)
            Panel_setBackground(sb, ColorRGBA_pack(12u, 16u, 24u, 32u));
        if (pgScroll.pointer)
            Panel_setBackgroundColor(pgScroll, 11u, 15u, 24u, 28u);
    } else {
        if (sbScroll.pointer)
            Panel_setBackgroundColor(sbScroll, 14u, 19u, 30u, 255u);
        if (sb.pointer)
            Panel_setBackground(sb, ColorRGBA_pack(14u, 19u, 30u, 255u));
        if (pgScroll.pointer)
            Panel_setBackgroundColor(pgScroll, 11u, 15u, 24u, 255u);
    }
}

u32 DemoShell_activePage(const DemoShell *shell)
{
    return shellGetActive(shell);
}

u32 DemoShell_pageCount([[maybe_unused]] const DemoShell *shell)
{
    return DEMO_PAGE_COUNT;
}

const DemoTheme *DemoShell_theme(const DemoShell *shell)
{
    return shellThemeConst(shell);
}

Panel DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index)
{
    if (!shell || index >= DEMO_PAGE_COUNT)
        return Panel_zero();

    Button btn = shellGetNavBtn(shell, index);
    return btn.pointer ? Button_panel(btn) : Panel_zero();
}

static i32 demoFakeHotPoll(any hot, u32 *loaded)
{
    u32 *counter = hot;
    if (!counter || !loaded)
        return -1;

    *counter = *counter + 1u;
    *loaded = (*counter == 1u) ? 2u : 0u;
    return 0;
}

static fn demoOnScaleChanged([[maybe_unused]] Frame frame,
                             const WindowDisplayMetrics *metrics,
                             f32 effectiveScale, any userdata)
{
    if(!userdata || !metrics || !WindowDisplayMetrics_validate(metrics))
        return;

    if(!(effectiveScale > 0.0f))
        return;

    u32 *count = (u32*) userdata;
    *count = *count + 1u;
}

static fn demoOnHotReload([[maybe_unused]] Frame frame, u32 loaded, any ud)
{
    u32 *seen = ud;
    if (seen)
        *seen = *seen + loaded;
}

static bool verifyCanonicalPanelAndSplitEngine()
{
    bool ok = true;

    LeafPanel leaf = LeafPanel(80.0f, 40.0f);
    ContentPanel cp = ContentPanel(200.0f, 120.0f);
    Panel kid = Panel(40.0f, 40.0f);
    if (!leaf.pointer || !cp.pointer || !kid.pointer) {
        LeafPanel_destroy(&leaf);
        ContentPanel_destroy(&cp);
        Panel_destroy(&kid);
        return false;
    }
    if (!Panel_isLeaf(LeafPanel_panel(leaf)) || Panel_isContent(LeafPanel_panel(leaf)))
        ok = false;
    if (!Panel_isContent(ContentPanel_panel(cp)) || Panel_isLeaf(ContentPanel_panel(cp)))
        ok = false;
    if (Panel_add(LeafPanel_panel(leaf), kid) || Panel_childCount(LeafPanel_panel(leaf)) != 0)
        ok = false;
    if (!ContentPanel_add(cp, kid) || ContentPanel_childCount(cp) != 1)
        ok = false;
    LeafPanel_destroy(&leaf);
    ContentPanel_destroy(&cp);

    SplitPanel sp = SplitPanel(SPLIT_ROW, 1000.0f, 600.0f);
    if (!sp.pointer)
        return false;

    Panel p0 = Panel(200.0f, 600.0f);
    Panel p1 = Panel(200.0f, 600.0f);
    SplitPanel nested = SplitPanel(SPLIT_COLUMN, 400.0f, 600.0f);
    Panel n0 = Panel(400.0f, 300.0f);
    Panel n1 = Panel(400.0f, 300.0f);
    if (!p0.pointer || !p1.pointer || !nested.pointer || !n0.pointer || !n1.pointer ||
        !SplitPanel_add(nested, n0) || !SplitPanel_add(nested, n1) ||
        !SplitPanel_add(sp, p0) || !SplitPanel_add(sp, p1) || !SplitPanel_add(sp, nested)) {
        ok = false;
    }
    if (SplitPanel_dividerCount(sp) != 2u || SplitPanel_dividerCount(nested) != 1u)
        ok = false;

    f32 ratios[2] = { 0.25f, 0.75f };
    if (!SplitPanel_setDividerRatios(sp, ratios, 2u))
        ok = false;
    Panel_resolveLayout(SplitPanel_panel(sp), Rect(0.0f, 0.0f, 1000.0f, 600.0f));
    Rect r0 = Panel_resolvedRect(p0);
    Rect r1 = Panel_resolvedRect(p1);
    Rect r2 = Panel_resolvedRect(SplitPanel_panel(nested));
    if (rectGetW(&r0) < 245.0f || rectGetW(&r0) > 255.0f ||
        rectGetW(&r1) < 495.0f || rectGetW(&r1) > 505.0f ||
        rectGetW(&r2) < 245.0f || rectGetW(&r2) > 255.0f) {
        ok = false;
    }

    (discard) SplitPanel_setAnchor(sp, 0u, true);
    (discard) SplitPanel_setFixedSize(sp, 0u, 300.0f);
    (discard) SplitPanel_setAnchor(sp, 1u, true);
    (discard) SplitPanel_setFixedSize(sp, 1u, 300.0f);
    (discard) SplitPanel_setAnchor(sp, 2u, true);
    (discard) SplitPanel_setFixedSize(sp, 2u, 300.0f);
    Panel_resolveLayout(SplitPanel_panel(sp), Rect(0.0f, 0.0f, 400.0f, 600.0f));
    Rect r0s = Panel_resolvedRect(p0);
    if (rectGetW(&r0s) != 300.0f)
        ok = false;

    SplitPanel_destroy(&sp);

    Panel root = Panel(800.0f, 600.0f);
    Panel kids[6];
    memset(kids, 0, sizeof(kids));
    if (!root.pointer)
        return false;

    for (i32 i = 0; i < 5; i++) {
        kids[i] = Panel(100.0f, 50.0f);
        if (!kids[i].pointer || !Panel_add(root, kids[i]))
            ok = false;
        Panel_setZ(kids[i], 7 + i);
    }
    kids[5] = Panel(100.0f, 50.0f);
    if (!kids[5].pointer || !Panel_add(root, kids[5]))
        ok = false;
    Panel_setZ(kids[5], 10);
    if (Panel_z(kids[0]) != 6 || Panel_z(kids[4]) != 11 || Panel_z(kids[5]) != 10)
        ok = false;

    Panel_destroy(&root);

    Panel box = Panel(100.0f, 60.0f);
    ElementFilter ef = ElementFilter();
    if (!box.pointer || !ef.pointer) {
        Panel_destroy(&box);
        ElementFilter_destroy(&ef);
        return false;
    }
    Panel_setLocation(box, 50.0f, 40.0f);
    Panel_setShadow(box, 0.0f, 8.0f, 20.0f, ColorRGBA_pack(0u, 0u, 0u, 180u));
    ElementFilter_setBlur(ef, 12.0f);
    Panel_setElementFilter(box, ef);
    Panel_setHitSlop(box, 0.0f, 4.0f, 0.0f, 4.0f);
    Panel_resolveLayout(box, Rect(0.0f, 0.0f, 400.0f, 300.0f));
    Rect hr = Panel_hitRect(box);
    Rect rb = Panel_renderBounds(box);
    if (rectGetX(&hr) != 46.0f || rectGetY(&hr) != 40.0f ||
        rectGetW(&hr) != 108.0f || rectGetH(&hr) != 60.0f) {
        ok = false;
    }
    if (rectGetX(&rb) >= 50.0f || rectGetY(&rb) >= 40.0f ||
        rectGetW(&rb) <= 100.0f || rectGetH(&rb) <= 60.0f) {
        ok = false;
    }
    Panel_destroy(&box);
    ElementFilter_destroy(&ef);

    HitNode nodes[2] = {
        HitNode(1, -1, Rect(0.0f, 0.0f, 100.0f, 100.0f)),
        HitNode(2, 0, Rect(0.0f, 0.0f, 100.0f, 100.0f))
    };
    HitNode_setClip(&nodes[0], true);
    HitNode_setVisible(&nodes[0], true);
    HitNode_setClipRadius(&nodes[0], CornerRadius(24.0f));
    HitNode_setVisible(&nodes[1], true);
    Hit hCorner = Hit();
    Hit hCenter = Hit();
    if (Hit_resolve(nodes, 2, 2.0f, 2.0f, &hCorner) && Hit_id(&hCorner) == 2)
        ok = false;
    if (!Hit_resolve(nodes, 2, 50.0f, 50.0f, &hCenter) || Hit_id(&hCenter) != 2)
        ok = false;

    Panel farRot = Panel(120.0f, 68.0f);
    if (!farRot.pointer)
        return false;
    Panel_setLocation(farRot, 840.0f, 460.0f);
    Panel_setPivot(farRot, PART_CENTER);
    Panel_setRotation(farRot, 30.0f, -18.0f, 45.0f);
    Panel_setPerspective(farRot, 820.0f);
    Panel_setScale(farRot, 1.44f, 0.72f);
    Panel_resolveLayout(farRot, Rect(0.0f, 0.0f, 1400.0f, 900.0f));
    if (!Panel_homographyInvertible(farRot))
        ok = false;
    Panel_destroy(&farRot);

    return ok;
}

static bool verifyNestedScrollEdgeLatch(DemoShell *shell, Frame frame)
{
    DemoShell_selectPage(shell, DEMO_PAGE_SCROLL);
    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    ScrollPage *spPage = shellGetScroll(shell);
    ScrollPanel outer = ScrollPage_outerScroll(spPage);
    ScrollPanel inner = ScrollPage_innerScroll(spPage);
    if (!outer.pointer || !inner.pointer)
        return false;

    ScrollPanel_setOffset(outer, 0.0f, 0.0f);
    ScrollPanel_setOffset(inner, 0.0f, 0.0f);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    Rect ir = Panel_resolvedRect(inner);
    f32 ix = rectGetX(&ir) + rectGetW(&ir) * 0.5f;
    f32 iy = rectGetY(&ir) + rectGetH(&ir) * 0.5f;

    if (!Frame_handleScrollAt(frame, ix, iy, 0.0f, -120.0f, 1000u))
        return false;
    if (ScrollPanel_getOffsetY(inner) <= 0.0f || ScrollPanel_getOffsetY(outer) != 0.0f)
        return false;

    for (u64 step = 1u; step <= 16u; step++)
        (discard) Frame_handleScrollAt(frame, ix, iy, 0.0f, -140.0f, 1000u + step * 16u);
    if (ScrollPanel_getOffsetY(outer) != 0.0f)
        return false;

    if (!Frame_handleScrollAt(frame, ix, iy, 0.0f, -100.0f, 1600u))
        return false;
    if (ScrollPanel_getOffsetY(outer) <= 0.0f)
        return false;

    ScrollPanel_setOffset(inner, 0.0f, 0.0f);
    f32 outerBeforeUp = ScrollPanel_getOffsetY(outer);
    if (!Frame_handleScrollAt(frame, ix, iy, 0.0f, 60.0f, 2000u))
        return false;
    if (ScrollPanel_getOffsetY(outer) >= outerBeforeUp)
        return false;

    ScrollPanel stickySp = ScrollPage_stickyScroll(spPage);
    Panel pinHdr = ScrollPage_pinnedHeader(spPage);
    Panel pinFab = ScrollPage_pinnedFab(spPage);
    Panel row0 = ScrollPage_firstStickyRow(spPage);
    if (!stickySp.pointer || !pinHdr.pointer || !pinFab.pointer || !row0.pointer)
        return false;

    ScrollPanel_setOffset(stickySp, 0.0f, 0.0f);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    Rect hdrR0 = Panel_resolvedRect(pinHdr);
    Rect fabR0 = Panel_resolvedRect(pinFab);
    Rect rowR0 = Panel_resolvedRect(row0);
    f32 hdrY0 = rectGetY(&hdrR0);
    f32 fabY0 = rectGetY(&fabR0);
    f32 rowY0 = rectGetY(&rowR0);

    ScrollPanel_setOffset(stickySp, 0.0f, 220.0f);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    Rect hdrR1 = Panel_resolvedRect(pinHdr);
    Rect fabR1 = Panel_resolvedRect(pinFab);
    Rect rowR1 = Panel_resolvedRect(row0);
    f32 dHdr = rectGetY(&hdrR1) - hdrY0;
    f32 dFab = rectGetY(&fabR1) - fabY0;
    f32 dRow = rectGetY(&rowR1) - rowY0;
    if ((dHdr < 0.0f ? -dHdr : dHdr) > 0.5f ||
        (dFab < 0.0f ? -dFab : dFab) > 0.5f ||
        dRow > -180.0f) {
        fprint(stderr, "verify: FAIL scroll overridePlacement dHdr=", dHdr,
               " dFab=", dFab, " dRow=", dRow);
        return false;
    }

    ScrollPanel_setOffset(stickySp, 0.0f, 0.0f);
    for (u32 ti = 0u; ti < 12u; ti++)
        (discard) ScrollPanel_applyWheelAt(stickySp, 0.0f, 0.6f, 3000u + ti * 8u);

    f32 tinyOver = ScrollPanel_overshootY(stickySp);
    Panel vpBase = ScrollPanel_panel(stickySp);
    Panel host = Panel_child(vpBase, 0);
    if (tinyOver >= -1.0f || !host.pointer || Panel_scaleY(host) != 1.0f ||
        !Panel_clipsChildren(vpBase) || Panel_clipsChildren(host)) {
        fprint(stderr, "verify: FAIL scroll overscroll/clip contract over=", tinyOver,
               " scaleY=", host.pointer ? Panel_scaleY(host) : 0.0f);
        return false;
    }

    (discard) ScrollPanel_applyWheelAt(stickySp, 0.0f, 60.0f, 3200u);
    f32 pulledOut = ScrollPanel_overshootY(stickySp);
    (discard) ScrollPanel_applyWheelAt(stickySp, 0.0f, -10.0f, 3216u);
    f32 pulledBack = ScrollPanel_overshootY(stickySp);
    f32 recovered = pulledBack - pulledOut;
    if (recovered < 19.5f) {
        fprint(stderr, "verify: FAIL stretch 2x backward return recovered=", recovered);
        return false;
    }
    (discard) ScrollPanel_step(stickySp, 0.016f);
    if (ScrollPanel_overshootY(stickySp) <= pulledBack) {
        fprint(stderr, "verify: FAIL stretch immediate retract after backward pull");
        return false;
    }
    for (u32 step = 0u; step < 80u; step++)
        (discard) ScrollPanel_step(stickySp, 0.016f);

    if (ScrollPanel_overshootY(stickySp) != 0.0f) {
        fprint(stderr, "verify: FAIL stretch retract reset");
        return false;
    }

    ScrollPanel_setHorizontalScroll(stickySp, SCROLL_AXIS_OFF);
    ScrollPanel_setVerticalScroll(stickySp, SCROLL_AXIS_OFF);
    if (ScrollPanel_canScrollX(stickySp) || ScrollPanel_canScrollY(stickySp) ||
        ScrollPanel_horizontalScroll(stickySp) != SCROLL_AXIS_OFF ||
        ScrollPanel_verticalScroll(stickySp) != SCROLL_AXIS_OFF) {
        fprint(stderr, "verify: FAIL scroll axis OFF policy");
        return false;
    }
    ScrollPanel_setHorizontalScroll(stickySp, SCROLL_AXIS_ON);
    if (!ScrollPanel_canScrollX(stickySp) ||
        ScrollPanel_horizontalScroll(stickySp) != SCROLL_AXIS_ON) {
        fprint(stderr, "verify: FAIL scroll axis ON policy");
        return false;
    }
    ScrollPanel_setHorizontalScroll(stickySp, SCROLL_AXIS_AUTO);
    ScrollPanel_setVerticalScroll(stickySp, SCROLL_AXIS_AUTO);
    if (!ScrollPanel_canScrollY(stickySp) || !ScrollPanel_physics(stickySp).pointer) {
        fprint(stderr, "verify: FAIL scroll axis AUTO / ramon physics restore");
        return false;
    }

    ScrollPanel_setOffset(stickySp, 0.0f, 40.0f);
    (discard) ScrollPanel_applyWheelAt(stickySp, 0.0f, 20.0f, 4000u);
    for (u32 step = 0u; step < 12u; step++) {
        (discard) ScrollPanel_step(stickySp, 0.016f);
        if (ScrollPanel_overshootY(stickySp) < -0.5f)
            break;
    }
    if (ScrollPanel_overshootY(stickySp) >= -0.5f) {
        fprint(stderr, "verify: FAIL inertia-into-edge stretch bounce");
        return false;
    }
    for (u32 step = 0u; step < 80u; step++)
        (discard) ScrollPanel_step(stickySp, 0.016f);

    ScrollPanel_setOffset(stickySp, 0.0f, 0.0f);
    return true;
}

static bool verifyResizableStageAndClipHit(DemoShell *shell, Frame frame)
{
    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));

    DemoShell_selectPage(shell, DEMO_PAGE_ANCHORS);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    AnchoringPage *ap = shellGetAnchoring(shell);
    Panel stage = AnchoringPage_stage(ap);
    Rect sr = Panel_resolvedRect(stage);
    f32 w0 = Panel_width(stage);
    f32 h0 = Panel_height(stage);
    f32 gx = rectGetX(&sr) + rectGetW(&sr) - 6.0f;
    f32 gy = rectGetY(&sr) + rectGetH(&sr) - 6.0f;
    Frame_handlePointer(frame, gx, gy, false);
    Frame_handlePointer(frame, gx, gy, true);
    Frame_handlePointer(frame, gx + 70.0f, gy + 30.0f, true);
    Frame_handlePointer(frame, gx + 70.0f, gy + 30.0f, false);
    if (Panel_width(stage) != w0 + 70.0f || Panel_height(stage) != h0 + 30.0f)
        return false;

    Rect tl = Panel_resolvedRect(AnchoringPage_anchorBox(ap, 0u));
    Rect br = Panel_resolvedRect(AnchoringPage_anchorBox(ap, 8u));
    if (rectGetX(&br) <= rectGetX(&tl) || rectGetY(&br) <= rectGetY(&tl))
        return false;

    DemoShell_selectPage(shell, DEMO_PAGE_CLIPPING);
    ScrollPanel_setOffset(shellGetPageScroll(shell), 0.0f, 180.0f);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    ClippingPage *cp = shellGetClipping(shell);
    Panel nested = ClippingPage_nestedBox(cp);
    Panel btnP = ClippingPage_clippedButtonPanel(cp);
    Rect nr = Panel_resolvedRect(nested);
    Rect brBtn = Panel_resolvedRect(btnP);

    f32 outsideX = rectGetX(&nr) + rectGetW(&nr) + 20.0f;
    f32 btnMidY = rectGetY(&brBtn) + rectGetH(&brBtn) * 0.5f;
    Frame_handlePointer(frame, outsideX, btnMidY, false);
    Frame_handlePointer(frame, outsideX, btnMidY, true);
    Frame_handlePointer(frame, outsideX, btnMidY, false);
    if (ClippingPage_clickCount(cp) != 0u)
        return false;

    f32 insideX = rectGetX(&brBtn) + 24.0f;
    Frame_handlePointer(frame, insideX, btnMidY, false);
    Frame_handlePointer(frame, insideX, btnMidY, true);
    Frame_handlePointer(frame, insideX, btnMidY, false);
    if (ClippingPage_clickCount(cp) != 1u)
        return false;

    ScrollPanel_setOffset(shellGetPageScroll(shell), 0.0f, 0.0f);
    return true;
}

/**
 * Verifies responsive page and container expansion across a wider viewport.
 * @param shell demo shell owning all pages
 * @param frame headless frame driving layout and render
 * @return true when all resize layout invariants hold
 */
static bool verifyResizeExpansion(DemoShell *shell, Frame frame)
{
    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));

    u32 wideW = 1600u;
    u32 wideH = 960u;

    DemoShell_selectPage(shell, DEMO_PAGE_ANIMATIONS);
    if (!Frame_renderInto(frame, wideW, wideH, &board)) {
        fprint(stderr, "verify: FAIL resize animations render");
        return false;
    }
    Panel animRoot = AnimationsPage_panel(shellGetAnimations(shell));
    Rect animRootR = Panel_resolvedRect(animRoot);
    Panel raceCard = Panel_child(animRoot, 1);
    Rect raceR = Panel_resolvedRect(raceCard);
    if (rectGetW(&animRootR) < 1200.0f ||
        rectGetW(&raceR) < rectGetW(&animRootR) - 64.0f) {
        fprint(stderr, "verify: FAIL resize animations width");
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_EVENTS);
    if (!Frame_renderInto(frame, wideW, wideH, &board)) {
        fprint(stderr, "verify: FAIL resize events render");
        return false;
    }
    Panel evRoot = EventsPage_panel(shellGetEvents(shell));
    Rect evRootR = Panel_resolvedRect(evRoot);
    Panel evTop = Panel_child(evRoot, 0);
    Panel evArena = Panel_child(evRoot, 1);
    Rect evTopR = Panel_resolvedRect(evTop);
    Rect evArenaR = Panel_resolvedRect(evArena);
    if (rectGetW(&evTopR) < rectGetW(&evRootR) - 64.0f ||
        rectGetW(&evArenaR) < rectGetW(&evRootR) - 64.0f ||
        rectGetY(&evArenaR) < rectGetY(&evRootR) + 280.0f ||
        rectGetY(&evArenaR) > rectGetY(&evRootR) + 320.0f ||
        rectGetH(&evArenaR) < 200.0f) {
        fprint(stderr, "verify: FAIL resize events layout");
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_WIDGETS);
    TabPanel tabs = WidgetsPage_tabs(shellGetWidgets(shell));
    TabPanel_select(tabs, 1u);
    if (!Frame_renderInto(frame, wideW, wideH, &board)) {
        fprint(stderr, "verify: FAIL resize widgets card grid render");
        return false;
    }
    Panel cardsTab = Panel_child(TabPanel_panel(tabs), 2);
    if (!cardsTab.pointer) {
        fprint(stderr, "verify: FAIL resize widgets card grid missing");
        return false;
    }
    Panel row0 = Panel_child(cardsTab, 0);
    Panel row1 = Panel_child(cardsTab, 1);
    Panel card0 = row0.pointer ? Panel_child(row0, 0) : Panel_zero();
    Panel card1 = row0.pointer ? Panel_child(row0, 1) : Panel_zero();
    Panel card2 = row1.pointer ? Panel_child(row1, 0) : Panel_zero();
    if (!card0.pointer || !card1.pointer || !card2.pointer) {
        fprint(stderr, "verify: FAIL resize widgets nested SplitPanel cards missing");
        return false;
    }
    Rect c0 = Panel_resolvedRect(card0);
    Rect c1 = Panel_resolvedRect(card1);
    Rect c2 = Panel_resolvedRect(card2);
    if (rectGetW(&c0) < 100.0f || rectGetX(&c1) <= rectGetX(&c0) + 50.0f ||
        rectGetY(&c2) <= rectGetY(&c0) + 50.0f) {
        fprint(stderr, "verify: FAIL resize widgets 2x2 split overlap");
        return false;
    }
    TabPanel_select(tabs, 0u);

    DemoShell_selectPage(shell, DEMO_PAGE_FILTERS);
    if (!Frame_renderInto(frame, wideW, wideH, &board)) {
        fprint(stderr, "verify: FAIL resize filters wide render");
        return false;
    }
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL resize filters restore render");
        return false;
    }

    return true;
}

bool DemoShell_verifyAllPages(DemoShell *shell, Frame frame)
{
    if (!shell || !frame.pointer)
        return false;

    Frame_setScale(frame, 1.0f);
    Frame_setSize(frame, DEMO_WINDOW_W, DEMO_WINDOW_H);

    if (!verifyCanonicalPanelAndSplitEngine()) {
        fprint(stderr, "verify: FAIL canonical+split");
        return false;
    }

    Graphics g = Frame_graphics(frame);
    ImagePool pool = Frame_pool(frame);
    const DemoTheme *theme = shellThemeConst(shell);

    GraphicsImage foxP = DemoTheme_foxPortrait(theme);
    GraphicsImage foxF = DemoTheme_foxForest(theme);
    GraphicsImage sun = DemoTheme_sunflower(theme);
    if (!GraphicsImage_isValid(&foxP) || !GraphicsImage_isValid(&foxF) || !GraphicsImage_isValid(&sun)) {
        fprint(stderr, "verify: FAIL resources images");
        return false;
    }

    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));

    ScrollPanel sbSp = shellGetSidebarScroll(shell);
    if (!sbSp.pointer || !Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL initial render");
        return false;
    }
    if (!ScrollPanel_canScrollY(sbSp)) {
        fprint(stderr, "verify: FAIL sidebar scrollY");
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_WIDGETS);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL widgets render 1");
        return false;
    }
    WidgetsPage *wp = shellGetWidgets(shell);
    Rect tabRectSmall = Panel_resolvedRect(WidgetsPage_tabs(wp));
    f32 tabW1 = rectGetW(&tabRectSmall);
    if (!Frame_renderInto(frame, 1520u, 900u, &board)) {
        fprint(stderr, "verify: FAIL widgets render big");
        return false;
    }
    Rect tabRectBig = Panel_resolvedRect(WidgetsPage_tabs(wp));
    if (rectGetW(&tabRectBig) <= tabW1 + 100.0f) {
        fprint(stderr, "verify: FAIL widgets TabPanel resize tabW1=", tabW1, " big=", rectGetW(&tabRectBig));
        return false;
    }

    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;
    clickPanelCenter(frame, WidgetsPage_scrollDownButtonPanel(wp));
    if (ScrollPanel_getOffsetY(WidgetsPage_scroll(wp)) != 80.0f) {
        fprint(stderr, "verify: FAIL widgets scrollDown offY=", ScrollPanel_getOffsetY(WidgetsPage_scroll(wp)));
        return false;
    }

    if (!verifyResizableStageAndClipHit(shell, frame)) {
        fprint(stderr, "verify: FAIL resizable+clipHit");
        return false;
    }

    if (!verifyResizeExpansion(shell, frame)) {
        fprint(stderr, "verify: FAIL resizeExpansion");
        return false;
    }

    if (!verifyNestedScrollEdgeLatch(shell, frame)) {
        fprint(stderr, "verify: FAIL nestedScrollEdgeLatch");
        return false;
    }

    ScrollPanel pageSp = shellGetPageScroll(shell);
    DemoShell_selectPage(shell, DEMO_PAGE_TRANSPARENCY);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL transparency render");
        return false;
    }
    Panel tpRoot = TransparencyPage_panel(shellGetTransparency(shell));
    if (!tpRoot.pointer || Panel_fillsParent(tpRoot) || Panel_sticky(tpRoot) != 0u) {
        fprint(stderr, "verify: FAIL transparency root fill/sticky");
        return false;
    }
    if (!ScrollPanel_canScrollY(pageSp)) {
        fprint(stderr, "verify: FAIL transparency pageScroll canScrollY");
        return false;
    }
    ScrollPanel_setOffset(pageSp, 0.0f, 120.0f);
    if (ScrollPanel_getOffsetY(pageSp) <= 0.0f) {
        fprint(stderr, "verify: FAIL transparency scroll offset");
        return false;
    }
    ScrollPanel_setOffset(pageSp, 0.0f, 0.0f);
    ScrollPanel_setKeystone(pageSp, SCROLL_KEYSTONE_STRETCH);
    (discard) ScrollPanel_applyWheel(pageSp, 0.0f, 90.0f);
    f32 osStart = ScrollPanel_overshootY(pageSp);
    if (osStart <= 1.0f && osStart >= -1.0f) {
        fprint(stderr, "verify: FAIL stretch initial overshoot=", osStart);
        return false;
    }
    ScrollPanel_step(pageSp, 0.016f);
    f32 osSettle = ScrollPanel_overshootY(pageSp);
    if ((osSettle < 0.0f ? -osSettle : osSettle) <= 1.0f) {
        fprint(stderr, "verify: FAIL stretch settle hold=", osSettle);
        return false;
    }
    for (u32 step = 0u; step < 6u; step++)
        ScrollPanel_step(pageSp, 0.016f);
    f32 osMid = ScrollPanel_overshootY(pageSp);
    f32 osMidAbs = osMid < 0.0f ? -osMid : osMid;
    f32 osStartAbs = osStart < 0.0f ? -osStart : osStart;
    if (osMidAbs <= 0.5f || osMidAbs >= osStartAbs) {
        fprint(stderr, "verify: FAIL stretch mid decay osMid=", osMid, " osStart=", osStart);
        return false;
    }
    for (u32 step = 0u; step < 80u; step++)
        ScrollPanel_step(pageSp, 0.016f);
    if (ScrollPanel_overshootY(pageSp) != 0.0f) {
        fprint(stderr, "verify: FAIL stretch retract to zero=", ScrollPanel_overshootY(pageSp));
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_COMPOSITOR);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL compositor initial render");
        return false;
    }
    if (!Panel_subtreeNeedsOffscreen(SplitPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL compositor offscreen flag");
        return false;
    }
    CompositorPage *cmpPage = shellGetCompositor(shell);
    Panel glassCard = CompositorPage_glassCard(cmpPage);
    if (glassCard.pointer) {
        Rect gr = Panel_resolvedRect(glassCard);
        f32 gx = rectGetX(&gr) + 40.0f;
        f32 gy = rectGetY(&gr) + 40.0f;
        Frame_handlePointer(frame, gx, gy, false);
        Frame_handlePointer(frame, gx, gy, true);
        Frame_handlePointer(frame, gx + 60.0f, gy + 24.0f, true);
        Frame_handlePointer(frame, gx + 60.0f, gy + 24.0f, false);
    }
    if (!Frame_renderInto(frame, DEMO_WINDOW_W * 2u, DEMO_WINDOW_H * 2u, &board)) {
        fprint(stderr, "verify: FAIL compositor retina render");
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_FILTERS);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W * 2u, DEMO_WINDOW_H * 2u, &board)) {
        fprint(stderr, "verify: FAIL filters retina render");
        return false;
    }
    if (!Panel_subtreeNeedsOffscreen(SplitPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL filters offscreen flag");
        return false;
    }
    Panel fltTarget = FiltersPage_labTarget(shellGetFilters(shell));
    ElementFilter fltEf = Panel_backdropFilter(fltTarget);
    if (!fltEf.pointer)
        fltEf = Panel_elementFilter(fltTarget);
    if (fltEf.pointer) {
        for (u32 bm = 0u; bm < 4u; bm++) {
            ElementFilter_setBlurMode(fltEf, (PanelBlurMode) bm);
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                fprint(stderr, "verify: FAIL blur mode render=", bm);
                return false;
            }
        }
        ElementFilter_setBlurMode(fltEf, BLUR_DUAL_KAWASE);
    }

    DemoShell_selectPage(shell, DEMO_PAGE_TEXT);
    if (Panel_subtreeNeedsOffscreen(SplitPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL text should return to direct surface");
        return false;
    }
    if (!Frame_renderInto(frame, DEMO_WINDOW_W * 2u, DEMO_WINDOW_H * 2u, &board)) {
        fprint(stderr, "verify: FAIL text retina render after filters");
        return false;
    }

    DemoShell_selectPage(shell, DEMO_PAGE_LAYOUT);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;
    LayoutPage *lpPage = shellGetLayoutPage(shell);
    u32 divBefore = SplitPanel_dividerCount(LayoutPage_studio(lpPage));
    if (!LayoutPage_splitActive(lpPage, true)) {
        fprint(stderr, "verify: FAIL LayoutPage_splitActive");
        return false;
    }
    if (SplitPanel_dividerCount(LayoutPage_studio(lpPage)) != divBefore + 1u) {
        fprint(stderr, "verify: FAIL LayoutPage divider count");
        return false;
    }

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        DemoShell_selectPage(shell, i);
        if (DemoShell_activePage(shell) != i)
            return false;
        if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
            fprint(stderr, "verify: FAIL page render i=", i);
            return false;
        }

        if (i == DEMO_PAGE_IMAGES) {
            GraphicsImage elem = ImagesPage_scopeImage(shellGetImages(shell), 2u);
            const u8 *px = ImageMemory_map(pool, GraphicsImage_data(&elem));
            if (!px)
                return false;
            bytes haloOff = (bytes) 90u * (bytes) GraphicsImage_strideBytes(&elem) + 23u * 4u;
            if (px[haloOff] == 39u || px[haloOff] == 27u) {
                fprint(stderr, "verify: FAIL images halo");
                return false;
            }
            AnimatedImage gif = ImagesPage_gifAnim(shellGetImages(shell));
            if (!gif.pointer || AnimatedImage_frameCount(gif) != 24u) {
                fprint(stderr, "verify: FAIL images GIF sequence");
                return false;
            }
            if (!Panel_tickTree(ImagesPage_panel(shellGetImages(shell)), 0.008f)) {
                fprint(stderr, "verify: FAIL images GIF continuous tick wakeup");
                return false;
            }
        } else if (i == DEMO_PAGE_TEXT_INPUTS) {
            TextInputsPage *tip = shellGetTextInputs(shell);
            if (!TextInputsPage_textField(tip).pointer || !TextInputsPage_passwordField(tip).pointer ||
                !TextInputsPage_inputOTP(tip).pointer || !TextInputsPage_numberInput(tip).pointer) {
                fprint(stderr, "verify: FAIL text inputs handles");
                return false;
            }
        } else if (i == DEMO_PAGE_OVERLAYS_FEEDBACK) {
            OverlaysFeedbackPage *ovp = shellGetOverlaysFeedback(shell);
            if (!OverlaysFeedbackPage_tooltip(ovp).pointer || !OverlaysFeedbackPage_popover(ovp).pointer ||
                !OverlaysFeedbackPage_contextMenu(ovp).pointer || !OverlaysFeedbackPage_toastStack(ovp).pointer ||
                !OverlaysFeedbackPage_sheet(ovp).pointer || !OverlaysFeedbackPage_commandPalette(ovp).pointer) {
                fprint(stderr, "verify: FAIL overlays feedback handles");
                return false;
            }
        } else if (i == DEMO_PAGE_KIT_CHARTS) {
            KitChartsPage *kcp = shellGetKitCharts(shell);
            Plot pl = KitChartsPage_plot(kcp);
            if (!pl.pointer || Plot_seriesCount(pl) == 0u || !KitChartsPage_richLabel(kcp).pointer) {
                fprint(stderr, "verify: FAIL kit charts plot/richLabel");
                return false;
            }
        } else if (i == DEMO_PAGE_MARKDOWN) {
            MarkdownPanel mp = MarkdownPage_markdownPanel(shellGetMarkdown(shell));
            if (!mp.pointer) {
                fprint(stderr, "verify: FAIL markdown panel missing");
                return false;
            }
            MarkdownFlavor origFlavor = MarkdownPanel_flavor(mp);
            MarkdownFlavor flavors[3] = {
                MARKDOWN_FLAVOR_DEFAULT,
                MARKDOWN_FLAVOR_GITHUB,
                MARKDOWN_FLAVOR_DISCORD
            };
            for (u32 fi = 0u; fi < 3u; fi++) {
                MarkdownPanel_setFlavor(mp, flavors[fi]);
                if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                    fprint(stderr, "verify: FAIL markdown flavor render=", fi);
                    return false;
                }
                if (MarkdownPanel_flavor(mp) != flavors[fi] ||
                    MarkdownPanel_contentHeight(mp) <= 0.0f) {
                    fprint(stderr, "verify: FAIL markdown flavor height=", fi);
                    return false;
                }
            }
            MarkdownPanel_setFlavor(mp, origFlavor);
        } else if (i == DEMO_PAGE_EVENTS) {
            EventsPage *ev = shellGetEvents(shell);
            clickPanelCenter(frame, EventsPage_clickButtonPanel(ev));
            if (EventsPage_clickCount(ev) != 1u) {
                fprint(stderr, "verify: FAIL events click");
                return false;
            }
            clickPanelCenter(frame, EventsPage_resetButtonPanel(ev));
            if (EventsPage_clickCount(ev) != 0u) {
                fprint(stderr, "verify: FAIL events reset");
                return false;
            }
            KeyOverlayPanel *ko = EventsPage_keyOverlay(ev);
            if (!ko || KeyOverlayPanel_keyCount(ko) != 4u) {
                fprint(stderr, "verify: FAIL events key overlay columns");
                return false;
            }
            u64 nowNs = NanoTime_now();
            u64 tPress = nowNs > 50000000ULL ? (nowNs - 50000000ULL) : 1ULL;
            u64 tRel = nowNs > 15000000ULL ? (nowNs - 15000000ULL) : tPress + 1000000ULL;
            Key_pushEventAt(1u, KEY_D, KEY_ACTION_DOWN, 250000000ULL, tPress);
            Key_pushEventAt(1u, KEY_D, KEY_ACTION_UP, 250000000ULL, tRel);
            (discard) Frame_step(frame, 0.016f);
            KeyLiveState stD = Frame_keyLiveState(frame, KEY_D);
            if (KeyOverlayPanel_totalPresses(ko) < 1u || stD.pressCount < 1u || stD.lastHoldDurationNs < 30000000ULL) {
                fprint(stderr, "verify: FAIL events live key timing");
                return false;
            }
            KeyOverlayPanel_reset(ko);
            ScalePage *sc = shellGetScale(shell);
            if (sc && ScalePage_agnosticButtonPanel(sc).pointer) {
                DemoShell_selectPage(shell, DEMO_PAGE_SCALE);
                (discard) Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board);
                bool beforeAg = Frame_isScaleAgnostic(frame);
                clickPanelCenter(frame, ScalePage_agnosticButtonPanel(sc));
                if (Frame_isScaleAgnostic(frame) == beforeAg) {
                    fprint(stderr, "verify: FAIL scale agnostic toggle click");
                    return false;
                }
                clickPanelCenter(frame, ScalePage_agnosticButtonPanel(sc));
                if (Frame_isScaleAgnostic(frame) != beforeAg) {
                    fprint(stderr, "verify: FAIL scale agnostic restore click");
                    return false;
                }
                DemoShell_selectPage(shell, DEMO_PAGE_EVENTS);
            }
        } else if (i == DEMO_PAGE_VIDEO) {
            VideoPanel vp = VideoPage_videoPanel(shellGetVideo(shell));
            if (!vp.pointer) {
                fprint(stderr, "verify: FAIL video panel missing");
                return false;
            }
            VideoStreamInfo vinfo = VideoPanel_streamInfo(vp);
            u64 vdur = VideoPanel_durationUs(vp);
            if (vinfo.width == 0u || vinfo.height == 0u || vdur == 0u ||
                !VideoPanel_seekUs(vp, vdur / 2u) || VideoPanel_progress(vp) <= 0.0f) {
                fprint(stderr, "verify: FAIL video stream/seek");
                return false;
            }
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                fprint(stderr, "verify: FAIL video post-seek render");
                return false;
            }
        } else if (i == DEMO_PAGE_SCENE3D) {
            ScenePanel sp = Scene3dPage_scenePanel(shellGetScene3d(shell));
            if (!sp.pointer || !ScenePanel_meldView(sp)) {
                fprint(stderr, "verify: FAIL scene3d panel/meldView");
                return false;
            }
            u64 v0 = ScenePanel_publishedVersion(sp);
            if (v0 == 0u) {
                fprint(stderr, "verify: FAIL scene3d initial publish");
                return false;
            }
            ScenePanel_setOrbit(sp, 35.0f, 20.0f, 4.5f);
            ScenePanel_setWireframe(sp, true);
            ScenePanel_renderFrameNow(sp);
            if (ScenePanel_publishedVersion(sp) <= v0) {
                fprint(stderr, "verify: FAIL scene3d wireframe publish");
                return false;
            }
            ScenePanel_setWireframe(sp, false);
            if (ScenePanel_fpsCap(sp) != 120.0f) {
                fprint(stderr, "verify: FAIL scene3d default fps cap != 120");
                return false;
            }
            ScenePanel_setFPSCap(sp, 60.0f);
            if (ScenePanel_fpsCap(sp) != 60.0f) {
                fprint(stderr, "verify: FAIL scene3d fps cap 60");
                return false;
            }
            ScenePanel_setFPSCap(sp, 0.0f);
            if (ScenePanel_fpsCap(sp) != 0.0f) {
                fprint(stderr, "verify: FAIL scene3d fps cap uncapped");
                return false;
            }
            ScenePanel_setFPSCap(sp, 120.0f);
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                fprint(stderr, "verify: FAIL scene3d post-orbit render");
                return false;
            }
        } else if (i == DEMO_PAGE_ANIMATIONS) {
            AnimationsPage *ap = shellGetAnimations(shell);
            SimLoop loop = AnimationsPage_simLoop(ap);
            Anim norm = AnimationsPage_laneAnim(ap, (u32) CURVE_NORMAL);
            Anim expo = AnimationsPage_laneAnim(ap, (u32) CURVE_EXPONENTIAL);
            Track tr = AnimationsPage_heroTrack(ap);
            World w = AnimationsPage_world(ap);
            Body b0 = AnimationsPage_body(ap, 0u);
            ElementMove gm = AnimationsPage_glideMove(ap);
            if (!ap || !loop.pointer || !norm.pointer || !expo.pointer || !tr.pointer || !w.pointer || !b0.pointer || !gm.pointer ||
                !AnimationsPage_springScale(ap).pointer) {
                fprint(stderr, "verify: FAIL ramon animations+physics handles");
                return false;
            }
            for (u32 k = 0u; k < (u32) CURVE_KIND_COUNT; k++) {
                f32 e0 = Curve_eval((CurveKind) k, CURVE_IN_OUT, 0.0f);
                f32 e1 = Curve_eval((CurveKind) k, CURVE_IN_OUT, 1.0f);
                if (e0 < -0.05f || e0 > 0.05f || e1 < 0.95f || e1 > 1.05f) {
                    fprint(stderr, "verify: FAIL ramon curve endpoints k=", k);
                    return false;
                }
            }
            SimLoop_setPaused(loop, true);
            AnimationsPage_replayAll(ap);
            SimLoop_setPaused(loop, true);
            ElementMove_move(gm, 360.0f, 240.0f, 0.50f, CURVE_BACK, CURVE_OUT);
            for (u32 step = 0u; step < 30u; step++)
                (discard) SimLoop_stepOnce(loop);
            if (Track_cachedCount(tr) < 20u || World_cachedCount(w) < 20u) {
                fprint(stderr, "verify: FAIL ramon TimeCache record count");
                return false;
            }
            u64 oldTick = Track_oldestCachedTick(tr);
            u64 newTick = Track_newestCachedTick(tr);
            f32 valNow = Track_value(tr);
            if (!Track_backtrack(tr, oldTick) || Track_value(tr) == valNow) {
                fprint(stderr, "verify: FAIL ramon Track TimeCache backtrack");
                return false;
            }
            if (!Track_backtrack(tr, newTick)) {
                fprint(stderr, "verify: FAIL ramon Track TimeCache restore newest");
                return false;
            }
            vec3f b0Now = Body_position(b0);
            if (!World_backtrack(w, World_oldestCachedTick(w)) ||
                vec3f_y(Body_position(b0)) == vec3f_y(b0Now)) {
                fprint(stderr, "verify: FAIL ramon World TimeCache backtrack");
                return false;
            }
            Track_resume(tr);
            bool active = true;
            for (u32 step = 0u; step < 600u; step++) {
                active = SimLoop_stepOnce(loop);
                if (!active)
                    break;
            }
            if (active || Anim_state(norm) != ANIM_STATE_FINISHED ||
                Track_state(tr) != ANIM_STATE_FINISHED ||
                World_awakeCount(w) != 0u) {
                fprint(stderr, "verify: FAIL ramon SimLoop settle to 0% CPU idle");
                return false;
            }
            (discard) Panel_tickTree(AnimationsPage_panel(ap), 0.016f);
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                fprint(stderr, "verify: FAIL animations post-ramon render");
                return false;
            }
        }
    }

    if (!OsMenuBar_triggerForTest(shellGetOsMenuBar(shell), 3001u) ||
        DemoShell_activePage(shell) != DEMO_PAGE_GRADIENTS_SVG) {
        fprint(stderr, "verify: FAIL OsMenuBar_triggerForTest");
        return false;
    }

    bool clipOk = DarlingClipboard_setText("darling_headless_clipboard_ok");
    utf8 clipCheck[64];
    memset(clipCheck, 0, sizeof(clipCheck));
    bytes clipLen = DarlingClipboard_getText(clipCheck, sizeof(clipCheck));
    if (clipOk && (clipLen == 0u || !string_equals((string) clipCheck, "darling_headless_clipboard_ok"))) {
        fprint(stderr, "verify: FAIL clipboard getText");
        return false;
    }

    u32 fakeHotPolls = 0u;
    u32 fakeHotLoaded = 0u;
    Frame_setHot(frame, &fakeHotPolls);
    Frame_setHotPoll(frame, demoFakeHotPoll);
    Frame_onHotReload(frame, demoOnHotReload, &fakeHotLoaded);
    if (Frame_hot(frame) != &fakeHotPolls || Frame_hotPoll(frame) != demoFakeHotPoll ||
        !Frame_pollHot(frame) || fakeHotLoaded != 2u || Frame_pollHot(frame)) {
        fprint(stderr, "verify: FAIL Frame hotcwap hookup");
        Frame_setHot(frame, nullptr);
        Frame_setHotPoll(frame, nullptr);
        Frame_onHotReload(frame, nullptr, nullptr);
        return false;
    }
    Frame_setHot(frame, nullptr);
    Frame_setHotPoll(frame, nullptr);
    Frame_onHotReload(frame, nullptr, nullptr);

    u32 scaleHookCalls = 0u;
    Frame_onScaleChanged(frame, demoOnScaleChanged, &scaleHookCalls);
    Frame_setScale(frame, 1.5f);
    Frame_setScale(frame, 0.0f);
    Frame_onScaleChanged(frame, nullptr, nullptr);
    if (scaleHookCalls < 2u) {
        fprint(stderr, "verify: FAIL Frame_onScaleChanged hook count=", scaleHookCalls);
        return false;
    }

    Frame_setSize(frame, DEMO_WINDOW_W, DEMO_WINDOW_H);
    DemoShell_selectPage(shell, DEMO_PAGE_LOCATION);
    print("darling_demo: PASS (driver=", Graphics_driverName(g),
          ", 34/34 showcase pages rendered, real _resources fox+sunflower images + GIF, ",
          "live GPU filters+blends+gradients, SVG+Shape, OsMenuBar, transparency, ",
          "TextInputs, Toggles+Pickers, Overlays, UI Kit+Plot, Markdown 3 flavors, ",
          "VideoPanel datamosh, ScenePanel meld 3D, Anim easing+spring, clipboard, and SplitPanel split verified)");
    return true;
}
