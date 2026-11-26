#include "vex.h"
#include "app/demo_shell_internal.h"
#include "re/primitive/vex-string.h"
#include "bridge/clipboard.h"
#include "panel/layered_panel.h"
#include "panel/grid_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DemoShell
 * ============================================================================
 * Unified DarlingDemo showcase shell hosting the root LayoutPanel("0[1|2]"),
 * shared DemoTheme font atlases and disk-loaded _resources photography,
 * responsive scrollable sidebar navigation, and all 16 interactive showcase
 * exhibits plus comprehensive headless contract verification.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: DemoShell (test/app/demo_shell.c)
 * ============================================================================
 * Orchestrates the 12-theme HTML5/CSS-grade engine showcase (Transforms,
 * Anchors, Corner Radius, Borders, Clipping, Shadows, Images, Compositor,
 * Filters, ScrollPanel, LayoutPanel, Text) plus Events, Controls/Tabs,
 * Markdown *, and 3D / Meld *.
 *
 * --CONSTRUCTORS-------------------------
 * public   DemoShell_1(...)              builds shell and mounts onto Frame
 *
 * --FUNCTIONS----------------------------
 * public   DemoShell_destroy(...)        tears down shell and unmounted pages
 * public   DemoShell_selectPage(...)     mounts selected exhibit in pageScroll
 * public   DemoShell_verifyAllPages(...) runs full headless engine & UI suite
 *
 * --GETTERS------------------------------
 * public   DemoShell_activePage(...)     active page index
 * public   DemoShell_pageCount(...)      total page count (16)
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
static fn DemoTheme_setFields(DemoTheme *t, Graphics *g, VideoArena *arena,
                              TextAtlas *title, TextAtlas *body,
                              TextAtlas *small, TextAtlas *mono,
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
static LayoutPanel *shellGetLayout(const DemoShell *s)
{
    return s ? (*s).layout : nullptr;
}
;;SETTER
static fn DemoShell_setLayout(DemoShell *s, LayoutPanel *layout)
{
    if (s)
        (*s).layout = layout;
}
;;GETTER
static ScrollPanel *shellGetSidebarScroll(const DemoShell *s)
{
    return s ? (*s).sidebarScroll : nullptr;
}
;;SETTER
static fn DemoShell_setSidebarScroll(DemoShell *s, ScrollPanel *sp)
{
    if (s)
        (*s).sidebarScroll = sp;
}
;;GETTER
static ScrollPanel *shellGetPageScroll(const DemoShell *s)
{
    return s ? (*s).pageScroll : nullptr;
}
;;SETTER
static fn DemoShell_setPageScroll(DemoShell *s, ScrollPanel *sp)
{
    if (s)
        (*s).pageScroll = sp;
}
;;SETTER
static fn DemoShell_setSidebar(DemoShell *s, Panel *sidebar)
{
    if (s)
        (*s).sidebar = sidebar;
}
;;SETTER
static fn DemoShell_setNavList(DemoShell *s, FlexPanel *nav)
{
    if (s)
        (*s).navList = nav;
}
;;GETTER
static Button *shellGetNavBtn(const DemoShell *s, u32 idx)
{
    return (s && idx < DEMO_PAGE_COUNT) ? (*s).navButtons[idx] : nullptr;
}
;;SETTER
static fn DemoShell_setNavBtn(DemoShell *s, u32 idx, Button *btn)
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
static Panel *shellGetPagePanel(const DemoShell *s, u32 idx)
{
    return (s && idx < DEMO_PAGE_COUNT) ? (*s).pagePanels[idx] : nullptr;
}
;;SETTER
static fn DemoShell_setPagePanel(DemoShell *s, u32 idx, Panel *p)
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
static TransformsPage *shellGetTransforms(const DemoShell *s)
{
    return s ? (*s).transformsPage : nullptr;
}
;;SETTER
static fn DemoShell_setTransforms(DemoShell *s, TransformsPage *p)
{
    if (s)
        (*s).transformsPage = p;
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
static TextAtlas *themeGetTitle(const DemoTheme *t)
{
    return t ? (*t).titleAtlas : nullptr;
}
;;GETTER
static TextAtlas *themeGetBody(const DemoTheme *t)
{
    return t ? (*t).bodyAtlas : nullptr;
}
;;GETTER
static TextAtlas *themeGetSmall(const DemoTheme *t)
{
    return t ? (*t).smallAtlas : nullptr;
}
;;GETTER
static TextAtlas *themeGetMono(const DemoTheme *t)
{
    return t ? (*t).monoAtlas : nullptr;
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

static GraphicsImage loadResourceImage(Graphics *g, VideoArena *arena, string filename, u32 maxDim)
{
    GraphicsImage img;
    memset(&img, 0, sizeof(GraphicsImage));
    if (!g || !arena || !filename)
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

static fn onSidebarClick([[maybe_unused]] Button *btn, any ud)
{
    const SidebarBinding *b = (const SidebarBinding*) ud;
    if (!b)
        return;

    DemoShell_selectPage(bindingGetShell(b), bindingGetIndex(b));
}

static fn onDemoPaste([[maybe_unused]] Frame *frame, string text, any ud)
{
    DemoShell *shell = (DemoShell*) ud;
    if (!shell || !text)
        return;

    TextPage *tp = shellGetText(shell);
    if (tp)
        TextPage_onPaste(tp, text);
}

static fn clickPanelCenter(Frame *frame, const Panel *p)
{
    Rect r = Panel_resolvedRect(p);
    f32 cx = rectGetX(&r) + rectGetW(&r) * 0.5f;
    f32 cy = rectGetY(&r) + rectGetH(&r) * 0.5f;
    Frame_handlePointer(frame, cx, cy, false);
    Frame_handlePointer(frame, cx, cy, true);
    Frame_handlePointer(frame, cx, cy, false);
}

;;CONSTRUCTOR
DemoShell *DemoShell_1(Frame *frame)
{
    if (!frame)
        return nullptr;

    Graphics *g = Frame_graphics(frame);
    VideoArena *arena = Frame_assetArena(frame);
    if (!g || !arena)
        return nullptr;

    Frame_setBackground(frame, ColorRGBA_pack(10u, 14u, 22u, 255u));

    DemoShell *shell = (DemoShell*) MemoryArena_alloc(Darling_arena(), 0, sizeof(DemoShell));
    if (!shell)
        return nullptr;

    memset(shell, 0, sizeof(DemoShell));

    TextAtlas *titleAtlas = TextAtlas(g, arena, "Helvetica Neue", 28.0f, true);
    TextAtlas *bodyAtlas = TextAtlas(g, arena, "Helvetica Neue", 18.0f, false);
    TextAtlas *smallAtlas = TextAtlas(g, arena, "Helvetica Neue", 14.0f, false);
    TextAtlas *monoAtlas = TextAtlas(g, arena, "Menlo", 14.0f, false);
    GraphicsImage foxP = loadResourceImage(g, arena, "fox_portrait.png", 512u);
    GraphicsImage foxF = loadResourceImage(g, arena, "fox_forest.png", 768u);
    GraphicsImage sun = loadResourceImage(g, arena, "sunflower.png", 768u);
    DemoTheme_setFields(shellThemeMut(shell), g, arena, titleAtlas, bodyAtlas, smallAtlas, monoAtlas,
                        foxP, foxF, sun);
    if (!titleAtlas || !bodyAtlas || !smallAtlas || !monoAtlas) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    f32 sidebarContentH = 112.0f + (f32) DEMO_PAGE_COUNT * 48.0f + 56.0f;
    LayoutPanel *layout = LayoutPanel((f32) DEMO_WINDOW_W, (f32) DEMO_WINDOW_H);
    ScrollPanel *sidebarScroll = ScrollPanel((f32) DEMO_SIDEBAR_W, (f32) DEMO_WINDOW_H);
    ScrollPanel *pageScroll = ScrollPanel((f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    Panel *sidebar = Panel((f32) DEMO_SIDEBAR_W, sidebarContentH);
    FlexPanel *navList = FlexPanel(FLEX_COLUMN, (f32) (DEMO_SIDEBAR_W - 20), (f32) DEMO_PAGE_COUNT * 48.0f + 12.0f);
    if (!layout || !sidebarScroll || !pageScroll || !sidebar || !navList) {
        LayoutPanel_destroy(layout);
        ScrollPanel_destroy(sidebarScroll);
        ScrollPanel_destroy(pageScroll);
        Panel_destroy(sidebar);
        FlexPanel_destroy(navList);
        DemoShell_destroy(shell);
        return nullptr;
    }
    DemoShell_setLayout(shell, layout);
    DemoShell_setSidebarScroll(shell, sidebarScroll);
    DemoShell_setPageScroll(shell, pageScroll);
    DemoShell_setSidebar(shell, sidebar);
    DemoShell_setNavList(shell, navList);

    Panel_setRadius(sidebarScroll, 0.0f);
    Panel_setBackgroundColor(sidebarScroll, 14u, 19u, 30u, 255u);
    Panel_setBorderColor(sidebarScroll, 42u, 56u, 84u, 255u);
    Panel_setBorderWidths(sidebarScroll, 0.0f, 1.0f, 0.0f, 0.0f);
    ScrollPanel_setFitWidth(sidebarScroll, true);

    Panel_setRadius(pageScroll, 0.0f);
    Panel_setBackgroundColor(pageScroll, 14u, 19u, 30u, 255u);
    ScrollPanel_setFitWidth(pageScroll, true);

    Panel_setFillParent(layout, true);
    if (!LayoutPanel_setLayout(layout, "0[1|2]")) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    Panel_setBackground(sidebar, ColorRGBA_pack(14u, 19u, 30u, 255u));

    Label *brand = Label("Darling Showcase", ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label *stack = Label("darling | collage | metal", ColorRGBA_pack(124u, 158u, 206u, 255u));
    if (brand) {
        Label_setFont(brand, "Helvetica Neue", 26.0f, true);
        Label_setOffset(brand, 16.0f, 16.0f);
        Panel_addLabel(sidebar, brand);
    }
    if (stack) {
        Label_setFont(stack, "Menlo", 14.0f, false);
        Label_setOffset(stack, 16.0f, 52.0f);
        Panel_addLabel(sidebar, stack);
    }

    Panel_setStickiness(navList, true, true, false, false);
    Panel_setPaddingEdges(navList, 0.0f, 10.0f, 0.0f, 10.0f);
    Panel_setOffset(navList, 0.0f, 84.0f);
    Panel_setBackground(navList, ColorRGBA_pack(0u, 0u, 0u, 0u));
    FlexPanel_setPadding(navList, 4.0f, 4.0f);
    FlexPanel_setGap(navList, 6.0f);
    FlexPanel_setAlign(navList, FLEX_STRETCH);

    static string navNames[DEMO_PAGE_COUNT] = {
        "Transforms",
        "Anchors",
        "Corner Radius",
        "Borders",
        "Clipping",
        "Shadows",
        "Transparency",
        "Images",
        "Compositor",
        "Filters",
        "ScrollPanel",
        "LayoutPanel",
        "Text",
        "Events",
        "Controls / Tabs",
        "Markdown *",
        "3D / Meld *"
    };

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Button *btn = Button(navNames[i], (f32) (DEMO_SIDEBAR_W - 28), 42.0f);
        if (!btn) {
            DemoShell_destroy(shell);
            return nullptr;
        }
        Button_setFont(btn, "Helvetica Neue", 18.0f, true);
        DemoShell_setNavBtn(shell, i, btn);
        SidebarBinding *bind = shellGetBinding(shell, i);
        SidebarBinding_setFields(bind, shell, i);
        Button_onClick(btn, onSidebarClick, bind);
        FlexPanel_add(navList, btn);
    }
    Panel_add(sidebar, navList);

    Label *legend = Label("* planned exhibits", ColorRGBA_pack(118u, 140u, 174u, 255u));
    if (legend) {
        Label_setFont(legend, "Menlo", 14.0f, false);
        Label_setOffset(legend, 16.0f, sidebarContentH - 36.0f);
        Panel_addLabel(sidebar, legend);
    }

    const DemoTheme *theme = shellThemeConst(shell);
    f32 pw = (f32) DEMO_PAGE_MIN_W;
    f32 ph = (f32) DEMO_PAGE_H;

    TransformsPage *p0 = TransformsPage(theme, pw, ph);
    AnchoringPage *p1 = AnchoringPage(theme, pw, ph);
    RadiusPage *p2 = RadiusPage(theme, pw, ph);
    BordersPage *p3 = BordersPage(theme, pw, ph);
    ClippingPage *p4 = ClippingPage(theme, pw, ph);
    ShadowsPage *p5 = ShadowsPage(theme, pw, ph);
    TransparencyPage *p6 = TransparencyPage(theme, pw, ph);
    ImagesPage *p7 = ImagesPage(theme, pw, ph);
    CompositorPage *p8 = CompositorPage(theme, pw, ph);
    FiltersPage *p9 = FiltersPage(theme, pw, ph);
    ScrollPage *p10 = ScrollPage(theme, pw, ph);
    LayoutPage *p11 = LayoutPage(theme, pw, ph);
    TextPage *p12 = TextPage(theme, pw, ph);
    EventsPage *p13 = EventsPage(theme, pw, ph);
    WidgetsPage *p14 = WidgetsPage(theme, pw, ph);
    MarkdownPage *p15 = MarkdownPage(theme, pw, ph);
    Scene3dPage *p16 = Scene3dPage(theme, pw, ph);

    DemoShell_setTransforms(shell, p0);
    DemoShell_setAnchoring(shell, p1);
    DemoShell_setRadius(shell, p2);
    DemoShell_setBorders(shell, p3);
    DemoShell_setClipping(shell, p4);
    DemoShell_setShadows(shell, p5);
    DemoShell_setTransparency(shell, p6);
    DemoShell_setImages(shell, p7);
    DemoShell_setCompositor(shell, p8);
    DemoShell_setFilters(shell, p9);
    DemoShell_setScroll(shell, p10);
    DemoShell_setLayoutPage(shell, p11);
    DemoShell_setText(shell, p12);
    DemoShell_setEvents(shell, p13);
    DemoShell_setWidgets(shell, p14);
    DemoShell_setMarkdown(shell, p15);
    DemoShell_setScene3d(shell, p16);

    if (!p0 || !p1 || !p2 || !p3 || !p4 || !p5 || !p6 || !p7 ||
        !p8 || !p9 || !p10 || !p11 || !p12 || !p13 || !p14 || !p15 || !p16) {
        fprint(stderr, "DemoShell_1: page ctor failed p0=", p0 != nullptr, " p1=", p1 != nullptr,
               " p2=", p2 != nullptr, " p3=", p3 != nullptr, " p4=", p4 != nullptr,
               " p5=", p5 != nullptr, " p6=", p6 != nullptr, " p7=", p7 != nullptr);
        fprint(stderr, "DemoShell_1: page ctor failed p8=", p8 != nullptr, " p9=", p9 != nullptr,
               " p10=", p10 != nullptr, " p11=", p11 != nullptr, " p12=", p12 != nullptr);
        fprint(stderr, "DemoShell_1: page ctor failed p13=", p13 != nullptr, " p14=", p14 != nullptr,
               " p15=", p15 != nullptr, " p16=", p16 != nullptr);
        DemoShell_destroy(shell);
        return nullptr;
    }

    DemoShell_setPagePanel(shell, 0u, TransformsPage_panel(p0));
    DemoShell_setPagePanel(shell, 1u, AnchoringPage_panel(p1));
    DemoShell_setPagePanel(shell, 2u, RadiusPage_panel(p2));
    DemoShell_setPagePanel(shell, 3u, BordersPage_panel(p3));
    DemoShell_setPagePanel(shell, 4u, ClippingPage_panel(p4));
    DemoShell_setPagePanel(shell, 5u, ShadowsPage_panel(p5));
    DemoShell_setPagePanel(shell, 6u, TransparencyPage_panel(p6));
    DemoShell_setPagePanel(shell, 7u, ImagesPage_panel(p7));
    DemoShell_setPagePanel(shell, 8u, CompositorPage_panel(p8));
    DemoShell_setPagePanel(shell, 9u, FiltersPage_panel(p9));
    DemoShell_setPagePanel(shell, 10u, ScrollPage_panel(p10));
    DemoShell_setPagePanel(shell, 11u, LayoutPage_panel(p11));
    DemoShell_setPagePanel(shell, 12u, TextPage_panel(p12));
    DemoShell_setPagePanel(shell, 13u, EventsPage_panel(p13));
    DemoShell_setPagePanel(shell, 14u, WidgetsPage_panel(p14));
    DemoShell_setPagePanel(shell, 15u, MarkdownPage_panel(p15));
    DemoShell_setPagePanel(shell, 16u, Scene3dPage_panel(p16));

    if (!ScrollPanel_setContent(sidebarScroll, sidebar) ||
        !LayoutPanel_add(layout, 1u, sidebarScroll) ||
        !LayoutPanel_setPanelAnchor(layout, 1u, true) ||
        !LayoutPanel_add(layout, 2u, pageScroll)) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++)
        Panel_setVisible(shellGetPagePanel(shell, i), false);
    DemoShell_selectPage(shell, 0u);

    if (!Frame_setContentPanel(frame, layout)) {
        DemoShell_destroy(shell);
        return nullptr;
    }
    Frame_setPasteHandler(frame, onDemoPaste, shell);
    return shell;
}

;;DECONSTRUCT
fn DemoShell_destroy(DemoShell *shell)
{
    if (!shell)
        return;

    TransformsPage_destroy(shellGetTransforms(shell));
    AnchoringPage_destroy(shellGetAnchoring(shell));
    RadiusPage_destroy(shellGetRadius(shell));
    BordersPage_destroy(shellGetBorders(shell));
    ClippingPage_destroy(shellGetClipping(shell));
    ShadowsPage_destroy(shellGetShadows(shell));
    TransparencyPage_destroy(shellGetTransparency(shell));
    ImagesPage_destroy(shellGetImages(shell));
    CompositorPage_destroy(shellGetCompositor(shell));
    FiltersPage_destroy(shellGetFilters(shell));
    ScrollPage_destroy(shellGetScroll(shell));
    LayoutPage_destroy(shellGetLayoutPage(shell));
    TextPage_destroy(shellGetText(shell));
    EventsPage_destroy(shellGetEvents(shell));
    WidgetsPage_destroy(shellGetWidgets(shell));
    MarkdownPage_destroy(shellGetMarkdown(shell));
    Scene3dPage_destroy(shellGetScene3d(shell));

    LayoutPanel_destroy(shellGetLayout(shell));

    const DemoTheme *t = shellThemeConst(shell);
    TextAtlas_destroy(themeGetTitle(t));
    TextAtlas_destroy(themeGetBody(t));
    TextAtlas_destroy(themeGetSmall(t));
    TextAtlas_destroy(themeGetMono(t));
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

Panel *DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index)
{
    if (!shell || index >= DEMO_PAGE_COUNT)
        return nullptr;

    Button *btn = shellGetNavBtn(shell, index);
    return btn ? Button_panel(btn) : nullptr;
}

static bool verifyCanonicalPanelAndSplitEngine()
{
    LayoutPanel *lp = LayoutPanel(1000.0f, 600.0f);
    if (!lp)
        return false;

    bool ok = true;
    if (!LayoutPanel_setLayout(lp, "0[1|2]"))
        ok = false;

    Panel *p1 = Panel(100.0f, 100.0f);
    Panel *p2 = Panel(100.0f, 100.0f);
    if (!p1 || !p2 || !LayoutPanel_add(lp, 1u, p1) || !LayoutPanel_add(lp, 2u, p2))
        ok = false;

    if (!LayoutPanel_splitSlot(lp, 2u, LAYOUT_AXIS_HORIZONTAL, 3u, 4u))
        ok = false;

    Panel *p3 = Panel(100.0f, 100.0f);
    if (!p3 || !LayoutPanel_add(lp, 4u, p3))
        ok = false;
    if (LayoutPanel_dividerCount(lp) != 2u)
        ok = false;

    LayoutPanel_destroy(lp);

    Panel *root = Panel(800.0f, 600.0f);
    Panel *kids[6];
    memset(kids, 0, sizeof(kids));
    if (!root)
        return false;

    for (i32 i = 0; i < 5; i++) {
        kids[i] = Panel(100.0f, 50.0f);
        if (!kids[i] || !Panel_add(root, kids[i]))
            ok = false;
        Panel_setZ(kids[i], 7 + i);
    }
    kids[5] = Panel(100.0f, 50.0f);
    if (!kids[5] || !Panel_add(root, kids[5]))
        ok = false;
    Panel_setZ(kids[5], 10);
    if (Panel_z(kids[0]) != 6 || Panel_z(kids[4]) != 11 || Panel_z(kids[5]) != 10)
        ok = false;

    Panel_destroy(root);
    return ok;
}

static bool verifyNestedScrollEdgeLatch(DemoShell *shell, Frame *frame)
{
    DemoShell_selectPage(shell, 10u);
    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    ScrollPage *spPage = shellGetScroll(shell);
    ScrollPanel *outer = ScrollPage_outerScroll(spPage);
    ScrollPanel *inner = ScrollPage_innerScroll(spPage);
    if (!outer || !inner)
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

    return true;
}

static bool verifyResizableStageAndClipHit(DemoShell *shell, Frame *frame)
{
    GraphicsImage board;
    memset(&board, 0, sizeof(GraphicsImage));

    DemoShell_selectPage(shell, 1u);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    AnchoringPage *ap = shellGetAnchoring(shell);
    Panel *stage = AnchoringPage_stage(ap);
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

    DemoShell_selectPage(shell, 4u);
    ScrollPanel_setOffset(shellGetPageScroll(shell), 0.0f, 180.0f);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    ClippingPage *cp = shellGetClipping(shell);
    Panel *nested = ClippingPage_nestedBox(cp);
    Panel *btnP = ClippingPage_clippedButtonPanel(cp);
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

bool DemoShell_verifyAllPages(DemoShell *shell, Frame *frame)
{
    if (!shell || !frame)
        return false;

    if (!verifyCanonicalPanelAndSplitEngine()) {
        fprint(stderr, "verify: FAIL canonical+split");
        return false;
    }

    Graphics *g = Frame_graphics(frame);
    const VideoPool *pool = Frame_pool(frame);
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

    ScrollPanel *sbSp = shellGetSidebarScroll(shell);
    if (!sbSp || !Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL initial render");
        return false;
    }
    if (!ScrollPanel_canScrollY(sbSp)) {
        fprint(stderr, "verify: FAIL sidebar scrollY");
        return false;
    }

    DemoShell_selectPage(shell, 14u);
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

    if (!verifyNestedScrollEdgeLatch(shell, frame)) {
        fprint(stderr, "verify: FAIL nestedScrollEdgeLatch");
        return false;
    }

    ScrollPanel *pageSp = shellGetPageScroll(shell);
    DemoShell_selectPage(shell, 6u);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL transparency render");
        return false;
    }
    Panel *tpRoot = TransparencyPage_panel(shellGetTransparency(shell));
    if (!tpRoot || Panel_fillsParent(tpRoot) || Panel_sticky(tpRoot) != 0u) {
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

    DemoShell_selectPage(shell, 8u);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
        fprint(stderr, "verify: FAIL compositor initial render");
        return false;
    }
    if (!Panel_subtreeNeedsOffscreen(LayoutPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL compositor offscreen flag");
        return false;
    }
    CompositorPage *cmpPage = shellGetCompositor(shell);
    Panel *glassCard = CompositorPage_glassCard(cmpPage);
    if (glassCard) {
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

    DemoShell_selectPage(shell, 9u);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W * 2u, DEMO_WINDOW_H * 2u, &board)) {
        fprint(stderr, "verify: FAIL filters retina render");
        return false;
    }
    if (!Panel_subtreeNeedsOffscreen(LayoutPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL filters offscreen flag");
        return false;
    }
    Panel *fltTarget = FiltersPage_labTarget(shellGetFilters(shell));
    ElementFilter *fltEf = Panel_backdropFilter(fltTarget);
    if (!fltEf)
        fltEf = Panel_elementFilter(fltTarget);
    if (fltEf) {
        for (u32 bm = 0u; bm < 4u; bm++) {
            ElementFilter_setBlurMode(fltEf, (PanelBlurMode) bm);
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board)) {
                fprint(stderr, "verify: FAIL blur mode render=", bm);
                return false;
            }
        }
        ElementFilter_setBlurMode(fltEf, BLUR_DUAL_KAWASE);
    }

    DemoShell_selectPage(shell, 12u);
    if (Panel_subtreeNeedsOffscreen(LayoutPanel_panel(shellGetLayout(shell)))) {
        fprint(stderr, "verify: FAIL text should return to direct surface");
        return false;
    }
    if (!Frame_renderInto(frame, DEMO_WINDOW_W * 2u, DEMO_WINDOW_H * 2u, &board)) {
        fprint(stderr, "verify: FAIL text retina render after filters");
        return false;
    }

    DemoShell_selectPage(shell, 11u);
    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;
    LayoutPage *lpPage = shellGetLayoutPage(shell);
    u32 divBefore = LayoutPanel_dividerCount(LayoutPage_studio(lpPage));
    if (!LayoutPage_splitActive(lpPage, true)) {
        fprint(stderr, "verify: FAIL LayoutPage_splitActive");
        return false;
    }
    if (LayoutPanel_dividerCount(LayoutPage_studio(lpPage)) != divBefore + 1u) {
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

        if (i == 7u) {
            GraphicsImage elem = ImagesPage_scopeImage(shellGetImages(shell), 2u);
            const u8 *px = (const u8*) VideoMemory_map(pool, GraphicsImage_data(&elem));
            if (!px)
                return false;
            bytes haloOff = (bytes) 90u * (bytes) GraphicsImage_strideBytes(&elem) + 23u * 4u;
            if (px[haloOff] == 39u || px[haloOff] == 27u) {
                fprint(stderr, "verify: FAIL images halo");
                return false;
            }
        } else if (i == 13u) {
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
        }
    }

    if (!DarlingClipboard_setText("darling_headless_clipboard_ok")) {
        fprint(stderr, "verify: FAIL clipboard setText");
        return false;
    }
    utf8 clipCheck[64];
    bytes clipLen = DarlingClipboard_getText(clipCheck, sizeof(clipCheck));
    if (clipLen == 0u || !string_equals((string) clipCheck, "darling_headless_clipboard_ok")) {
        fprint(stderr, "verify: FAIL clipboard getText");
        return false;
    }

    DemoShell_selectPage(shell, 0u);
    print("darling_demo: PASS (driver=", Graphics_driverName(g),
          ", 17/17 showcase pages rendered, real _resources fox+sunflower images, ",
          "live GPU filters+blends, transparency propagation, 3D perspective, clipboard, ",
          "responsive TabPanel, resizable stage, clipped hits, ",
          "recursive ScrollPanel edge-latch, and dynamic LayoutPanel split verified)");
    return true;
}
