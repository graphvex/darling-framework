/**
 * darling/test/app/demo_shell.c -- unified [Left Sidebar] | [Active Test Page]
 * showcase shell for darling over collage -> graphvex.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/flex_panel.h"
#include "panel/layout_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include "pages/anchoring/anchoring_page.h"
#include "pages/events/events_page.h"
#include "pages/widgets/widgets_page.h"
#include "pages/text/text_page.h"
#include "pages/images/images_page.h"
#include "pages/highlighting/highlighting_page.h"
#include "pages/markdown/markdown_page.h"
#include "pages/scene3d/scene3d_page.h"

#include <stdio.h>
#include <string.h>

struct DemoShell {
    DemoTheme theme;
    LayoutPanel *layout;
    Panel *sidebar;
    FlexPanel *navList;
    Button *navButtons[DEMO_PAGE_COUNT];
    SidebarBinding bindings[DEMO_PAGE_COUNT];
    Panel *pagePanels[DEMO_PAGE_COUNT];
    AnchoringPage *anchoringPage;
    EventsPage *eventsPage;
    WidgetsPage *widgetsPage;
    TextPage *textPage;
    ImagesPage *imagesPage;
    HighlightingPage *highlightingPage;
    MarkdownPage *markdownPage;
    Scene3dPage *scene3dPage;
    u32 activePage;
};

;;DEFINITION
/**
 * Unified showcase shell hosting the shared DemoTheme glyph atlases, left
 * sidebar navigation list, and eight switchable verification pages.
 */

;;OVERVIEW
/**
 * CLASS: DemoShell (test/app/demo_shell.c)
 * Constructs LayoutPanel, sidebar navigation Buttons, and all eight demo
 * pages; exposes DemoShell_selectPage and headless DemoShell_verifyAllPages.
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
                        TextAtlas *small, TextAtlas *mono) {
    if (!t)
        return;
    (*t).graphics = g;
    (*t).assetArena = arena;
    (*t).titleAtlas = title;
    (*t).bodyAtlas = body;
    (*t).smallAtlas = small;
    (*t).monoAtlas = mono;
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
static Panel *shellGetSidebar(const DemoShell *s)
{
    return s ? (*s).sidebar : nullptr;
}
;;SETTER
static fn DemoShell_setSidebar(DemoShell *s, Panel *sidebar)
{
    if (s)
        (*s).sidebar = sidebar;
}
;;GETTER
static FlexPanel *shellGetNavList(const DemoShell *s)
{
    return s ? (*s).navList : nullptr;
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
    return s ? (*s).navButtons[idx] : nullptr;
}
;;SETTER
static fn DemoShell_setNavBtn(DemoShell *s, u32 idx, Button *btn)
{
    if (s)
        (*s).navButtons[idx] = btn;
}
;;GETTER
static SidebarBinding *shellGetBinding(DemoShell *s, u32 idx)
{
    return s ? &(*s).bindings[idx] : nullptr;
}
;;SETTER
static fn SidebarBinding_setFields(SidebarBinding *b, DemoShell *owner, u32 pageIdx) {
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
    return s ? (*s).pagePanels[idx] : nullptr;
}
;;SETTER
static fn DemoShell_setPagePanel(DemoShell *s, u32 idx, Panel *p)
{
    if (s)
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
static HighlightingPage *shellGetHighlighting(const DemoShell *s)
{
    return s ? (*s).highlightingPage : nullptr;
}
;;SETTER
static fn DemoShell_setHighlighting(DemoShell *s, HighlightingPage *p)
{
    if (s)
        (*s).highlightingPage = p;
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

/** Switches the active page when a left-sidebar button is clicked. */
static fn onSidebarClick([[maybe_unused]] Button *btn, any ud) {
    const SidebarBinding *b = (const SidebarBinding*) ud;
    if (!b)
        return;
    DemoShell_selectPage(bindingGetShell(b), bindingGetIndex(b));
}

/** Helper to click the center of a resolved Panel in headless verification. */
static fn clickPanelCenter(Frame *frame, const Panel *p) {
    Rect r = Panel_resolvedRect(p);
    f32 cx = rectGetX(&r) + rectGetW(&r) * 0.5f;
    f32 cy = rectGetY(&r) + rectGetH(&r) * 0.5f;
    Frame_handlePointer(frame, cx, cy, false);
    Frame_handlePointer(frame, cx, cy, true);
    Frame_handlePointer(frame, cx, cy, false);
}

/** Creates the unified DemoShell and mounts it onto frame. */
;;CONSTRUCTOR
DemoShell *DemoShell_1(Frame *frame) {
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

    TextAtlas *titleAtlas = TextAtlas(g, arena, "Comic Sans MS", 24.0f, true);
    TextAtlas *bodyAtlas  = TextAtlas(g, arena, "Comic Sans MS", 18.0f, false);
    TextAtlas *smallAtlas = TextAtlas(g, arena, "Comic Sans MS", 14.0f, false);
    TextAtlas *monoAtlas  = TextAtlas(g, arena, "Menlo", 15.0f, false);
    DemoTheme_setFields(shellThemeMut(shell), g, arena, titleAtlas, bodyAtlas, smallAtlas, monoAtlas);
    if (!titleAtlas || !bodyAtlas || !smallAtlas || !monoAtlas) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    LayoutPanel *layout = LayoutPanel((f32) DEMO_WINDOW_W, (f32) DEMO_WINDOW_H);
    Panel *sidebar = Panel((f32) DEMO_SIDEBAR_W, (f32) DEMO_WINDOW_H);
    FlexPanel *navList = FlexPanel(FLEX_COLUMN, (f32) (DEMO_SIDEBAR_W - 20), 460.0f);
    if (!layout || !sidebar || !navList) {
        LayoutPanel_destroy(layout);
        FlexPanel_destroy(navList);
        DemoShell_destroy(shell);
        return nullptr;
    }
    DemoShell_setLayout(shell, layout);
    DemoShell_setSidebar(shell, sidebar);
    DemoShell_setNavList(shell, navList);

    Panel_setFillParent(LayoutPanel_panel(layout), true);
    if (!LayoutPanel_setLayout(layout, "0[1|2]")) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    Panel_setBackground(sidebar, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(sidebar, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);

    Label *brand = Label("Darling Demo", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *stack = Label("darling -> collage -> gpu",
                         ColorRGBA_pack(130u, 162u, 206u, 255u));
    if (brand) {
        Label_setFont(brand, "Comic Sans MS", 24.0f, true);
        Label_setOffset(brand, 18.0f, 16.0f);
        Panel_addLabel(sidebar, brand);
    }
    if (stack) {
        Label_setFont(stack, "Comic Sans MS", 14.0f, false);
        Label_setOffset(stack, 18.0f, 48.0f);
        Panel_addLabel(sidebar, stack);
    }

    Panel_setOffset(FlexPanel_panel(navList), 10.0f, 84.0f);
    FlexPanel_setPadding(navList, 4.0f, 4.0f);
    FlexPanel_setGap(navList, 8.0f);

    static const utf8 *navNames[DEMO_PAGE_COUNT] = {
        "Anchoring",
        "Events",
        "Widgets",
        "Text",
        "Images",
        "Highlighting *",
        "Markdown *",
        "3D / Meld *"
    };

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Button *btn = Button(navNames[i], (f32) (DEMO_SIDEBAR_W - 28), 42.0f);
        if (!btn) {
            DemoShell_destroy(shell);
            return nullptr;
        }
        Button_setFont(btn, "Comic Sans MS", 14.0f, false);
        DemoShell_setNavBtn(shell, i, btn);
        SidebarBinding *bind = shellGetBinding(shell, i);
        SidebarBinding_setFields(bind, shell, i);
        Button_onClick(btn, onSidebarClick, bind);
        FlexPanel_add(navList, Button_panel(btn));
    }
    Panel_add(sidebar, FlexPanel_panel(navList));

    Label *legend = Label("* planned subsystem",
                          ColorRGBA_pack(118u, 140u, 174u, 255u));
    if (legend) {
        Label_setFont(legend, "Comic Sans MS", 14.0f, false);
        Label_setOffset(legend, 18.0f, (f32) (DEMO_PAGE_H - 34));
        Panel_addLabel(sidebar, legend);
    }

    const DemoTheme *theme = shellThemeConst(shell);
    AnchoringPage *p0 = AnchoringPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    EventsPage *p1 = EventsPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    WidgetsPage *p2 = WidgetsPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    TextPage *p3 = TextPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    ImagesPage *p4 = ImagesPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    HighlightingPage *p5 = HighlightingPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    MarkdownPage *p6 = MarkdownPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);
    Scene3dPage *p7 = Scene3dPage(theme, (f32) DEMO_PAGE_W, (f32) DEMO_PAGE_H);

    DemoShell_setAnchoring(shell, p0);
    DemoShell_setEvents(shell, p1);
    DemoShell_setWidgets(shell, p2);
    DemoShell_setText(shell, p3);
    DemoShell_setImages(shell, p4);
    DemoShell_setHighlighting(shell, p5);
    DemoShell_setMarkdown(shell, p6);
    DemoShell_setScene3d(shell, p7);

    if (!p0 || !p1 || !p2 || !p3 || !p4 || !p5 || !p6 || !p7) {
        DemoShell_destroy(shell);
        return nullptr;
    }

    DemoShell_setPagePanel(shell, 0u, AnchoringPage_panel(p0));
    DemoShell_setPagePanel(shell, 1u, EventsPage_panel(p1));
    DemoShell_setPagePanel(shell, 2u, WidgetsPage_panel(p2));
    DemoShell_setPagePanel(shell, 3u, TextPage_panel(p3));
    DemoShell_setPagePanel(shell, 4u, ImagesPage_panel(p4));
    DemoShell_setPagePanel(shell, 5u, HighlightingPage_panel(p5));
    DemoShell_setPagePanel(shell, 6u, MarkdownPage_panel(p6));
    DemoShell_setPagePanel(shell, 7u, Scene3dPage_panel(p7));

    if (!LayoutPanel_add(layout, 1u, sidebar) ||
        !LayoutPanel_setPanelAnchor(layout, 1u, true)) {
        DemoShell_destroy(shell);
        return nullptr;
    }
    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Panel *pagePanel = shellGetPagePanel(shell, i);
        Panel_setVisible(pagePanel, false);
        Panel_add(LayoutPanel_panel(layout), pagePanel);
    }
    DemoShell_selectPage(shell, 0u);

    if (!Frame_add(frame, LayoutPanel_panel(layout))) {
        DemoShell_destroy(shell);
        return nullptr;
    }
    return shell;
}

;;DECONSTRUCT
fn DemoShell_destroy(DemoShell *shell) {
    if (!shell)
        return;
    AnchoringPage_destroy(shellGetAnchoring(shell));
    EventsPage_destroy(shellGetEvents(shell));
    WidgetsPage_destroy(shellGetWidgets(shell));
    TextPage_destroy(shellGetText(shell));
    ImagesPage_destroy(shellGetImages(shell));
    HighlightingPage_destroy(shellGetHighlighting(shell));
    MarkdownPage_destroy(shellGetMarkdown(shell));
    Scene3dPage_destroy(shellGetScene3d(shell));

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Button_destroy(shellGetNavBtn(shell, i));
    }
    FlexPanel_destroy(shellGetNavList(shell));
    LayoutPanel_destroy(shellGetLayout(shell));

    const DemoTheme *t = shellThemeConst(shell);
    TextAtlas_destroy(themeGetTitle(t));
    TextAtlas_destroy(themeGetBody(t));
    TextAtlas_destroy(themeGetSmall(t));
    TextAtlas_destroy(themeGetMono(t));
    MemoryArena_free(Darling_arena(), shell);
}

fn DemoShell_selectPage(DemoShell *shell, u32 index) {
    if (!shell || index >= DEMO_PAGE_COUNT)
        return;
    DemoShell_setActive(shell, index);
    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        Button_setActive(shellGetNavBtn(shell, i), i == index);
    }
    (discard) LayoutPanel_setContentPanel(shellGetLayout(shell), 2u, shellGetPagePanel(shell, index));
}

u32 DemoShell_activePage(const DemoShell *shell) {
    return shell ? shellGetActive(shell) : 0u;
}

u32 DemoShell_pageCount([[maybe_unused]] const DemoShell *shell) {
    return DEMO_PAGE_COUNT;
}

const DemoTheme *DemoShell_theme(const DemoShell *shell) {
    return shell ? shellThemeConst(shell) : nullptr;
}

Panel *DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index) {
    if (!shell || index >= DEMO_PAGE_COUNT)
        return nullptr;
    Button *btn = shellGetNavBtn(shell, index);
    return btn ? Button_panel(btn) : nullptr;
}

static bool verifySwingLabelApi() {
    Label *lbl = Label("Swing Label");
    if (!lbl)
        return false;
    bool ok = (Label_rawWidth(lbl) == SIZE_AUTO && Label_rawHeight(lbl) == SIZE_AUTO);
    f32 w14 = Label_width(lbl);
    f32 h14 = Label_height(lbl);
    if (w14 <= 0.0f || h14 <= 0.0f)
        ok = false;
    Label_setFontSize(lbl, 28.0f);
    f32 w28 = Label_width(lbl);
    f32 h28 = Label_height(lbl);
    if (w28 <= w14 || h28 <= h14)
        ok = false;
    Label_setPadding(lbl, 10.0f, 6.0f);
    if (Label_width(lbl) != w28 + 20.0f || Label_height(lbl) != h28 + 12.0f)
        ok = false;
    Label_setSize(lbl, 240.0f, 50.0f);
    if (Label_width(lbl) != 240.0f || Label_height(lbl) != 50.0f)
        ok = false;
    Label_setSize(lbl, SIZE_AUTO, SIZE_AUTO);
    if (Label_width(lbl) != w28 + 20.0f)
        ok = false;
    Label_destroy(lbl);
    return ok;
}

static bool verifyLayoutPanelEngine() {
    LayoutPanel *lp = LayoutPanel(1000.0f, 600.0f);
    if (!lp)
        return false;

    bool ok = true;
    if (LayoutPanel_setLayout(lp, "0[1-2] 3[4|5]"))
        ok = false;
    if (LayoutPanel_setLayout(lp, "0[1|2-3]"))
        ok = false;
    if (LayoutPanel_setLayout(lp, "0[1|1]"))
        ok = false;
    if (!LayoutPanel_setLayout(lp, "0[1-2]|3[4|5]"))
        ok = false;

    Panel *p1 = Panel(100.0f, 100.0f);
    Panel *p2 = Panel(100.0f, 100.0f);
    Panel *p4 = Panel(100.0f, 100.0f);
    Panel *p5 = Panel(100.0f, 100.0f);
    Panel_setRadius(p1, 14.0f);
    if (!p1 || !p2 || !p4 || !p5)
        ok = false;

    if (LayoutPanel_add(lp, 0u, p1))
        ok = false;
    if (LayoutPanel_add(lp, 3u, p4))
        ok = false;
    if (!LayoutPanel_setContentPanel(lp, 1u, p1))
        ok = false;
    if (Panel_radius(p1) != 0.0f)
        ok = false;
    if (!LayoutPanel_add(lp, 2u, p2))
        ok = false;
    if (!LayoutPanel_add(lp, 4u, p4))
        ok = false;
    if (!LayoutPanel_add(lp, 5u, p5))
        ok = false;

    if (Panel_width(p1) != 500.0f || Panel_height(p1) != 300.0f)
        ok = false;
    if (Panel_offsetY(p2) != 300.0f || Panel_height(p2) != 300.0f)
        ok = false;
    if (Panel_offsetX(p4) != 500.0f || Panel_width(p4) != 250.0f)
        ok = false;
    if (Panel_offsetX(p5) != 750.0f || Panel_width(p5) != 250.0f)
        ok = false;

    if (!LayoutPanel_setRatio(lp, 3u, 1.0f))
        ok = false;
    if (Panel_width(p4) != 500.0f || Panel_width(p5) != 0.0f)
        ok = false;
    if (!LayoutPanel_setRatio(lp, 3u, 0.0f))
        ok = false;
    if (Panel_width(p4) != 0.0f || Panel_width(p5) != 500.0f)
        ok = false;
    if (LayoutPanel_setRatio(lp, 1u, 0.5f))
        ok = false;

    LayoutPanel_destroy(lp);
    return ok;
}

bool DemoShell_verifyAllPages(DemoShell *shell, Frame *frame) {
    if (!shell || !frame)
        return false;
    if (!verifySwingLabelApi())
        return false;
    if (!verifyLayoutPanelEngine())
        return false;
    if (!Frame_isScalingAgnostic(frame))
        return false;
    Frame_setScalingAgnostic(frame, false);
    if (Frame_isScalingAgnostic(frame))
        return false;
    Frame_setScalingAgnostic(frame, true);
    if (!Frame_isScalingAgnostic(frame))
        return false;
    Frame_setScale(frame, 2.0f);
    if (Frame_scale(frame) != 2.0f)
        return false;
    Frame_setScale(frame, 0.0f);
    if (Frame_scale(frame) != 1.0f)
        return false;
    Graphics *g = Frame_graphics(frame);
    const VideoPool *pool = Frame_pool(frame);
    GraphicsImage board = { 0 };

    if (!Frame_renderInto(frame, 1440u, 900u, &board))
        return false;
    Rect sbResized = Panel_resolvedRect(shellGetSidebar(shell));
    Rect pageResized = Panel_resolvedRect(shellGetPagePanel(shell, 0u));
    if (rectGetW(&sbResized) != (f32) DEMO_SIDEBAR_W || rectGetH(&sbResized) != 900.0f)
        return false;
    if (rectGetX(&pageResized) != (f32) DEMO_SIDEBAR_W ||
        rectGetW(&pageResized) != (f32) (1440 - DEMO_SIDEBAR_W) ||
        rectGetH(&pageResized) != 900.0f) return false;

    if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
        return false;

    Rect tl = Panel_resolvedRect(AnchoringPage_anchorBox(shellGetAnchoring(shell), 0u));
    Rect br = Panel_resolvedRect(AnchoringPage_anchorBox(shellGetAnchoring(shell), 8u));
    if (rectGetX(&br) <= rectGetX(&tl) || rectGetY(&br) <= rectGetY(&tl))
        return false;

    for (u32 i = 0u; i < DEMO_PAGE_COUNT; i++) {
        clickPanelCenter(frame, DemoShell_sidebarButtonPanel(shell, i));
        if (DemoShell_activePage(shell) != i)
            return false;
        if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
            return false;

        if (i == 1u) {
            EventsPage *ev = shellGetEvents(shell);
            clickPanelCenter(frame, EventsPage_clickButtonPanel(ev));
            if (EventsPage_clickCount(ev) != 1u)
                return false;

            Panel *card = EventsPage_dragCard(ev);
            f32 sx = Panel_offsetX(card);
            f32 sy = Panel_offsetY(card);
            Rect cr = Panel_resolvedRect(card);
            f32 cx = rectGetX(&cr) + 40.0f;
            f32 cy = rectGetY(&cr) + 40.0f;
            Frame_handlePointer(frame, cx, cy, false);
            Frame_handlePointer(frame, cx, cy, true);
            Frame_handlePointer(frame, cx + 35.0f, cy + 20.0f, true);
            Frame_handlePointer(frame, cx + 35.0f, cy + 20.0f, false);
            if (Panel_offsetX(card) != sx + 35.0f || Panel_offsetY(card) != sy + 20.0f)
                return false;

            clickPanelCenter(frame, EventsPage_resetButtonPanel(ev));
            if (EventsPage_clickCount(ev) != 0u || Panel_offsetX(card) != 24.0f)
                return false;
        } else if (i == 2u) {
            WidgetsPage *wp = shellGetWidgets(shell);
            clickPanelCenter(frame, WidgetsPage_scrollDownButtonPanel(wp));
            if (ScrollPanel_getOffsetY(WidgetsPage_scroll(wp)) != 80.0f)
                return false;
            if (!Frame_renderInto(frame, DEMO_WINDOW_W, DEMO_WINDOW_H, &board))
                return false;
        } else if (i == 4u) {
            GraphicsImage elem = ImagesPage_scopeImage(shellGetImages(shell), 2u);
            const u8 *px = (const u8*) VideoMemory_map(pool, GraphicsImage_data(&elem));
            if (!px)
                return false;
            bytes haloOff = (bytes) 90u * (bytes) GraphicsImage_strideBytes(&elem) + 23u * 4u;
            if (px[haloOff] == 39u || px[haloOff] == 27u)
                return false;
        }
    }

    print("darling_demo: PASS (driver=", Graphics_driverName(g),
          ", LayoutPanel + 8/8 sidebar pages rendered, Anchoring/Events/Widgets/Text/Images verified)");
    return true;
}
