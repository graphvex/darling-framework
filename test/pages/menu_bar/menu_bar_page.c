#include "vex.h"
#include "pages/menu_bar/menu_bar_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MenuBarPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing an in-window MenuBar (File, Edit,
 * View, Help), last-action readout, and a toggle button for the macOS
 * StatusBarItem + borderless popover Window.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: MenuBarPage (test/pages/menu_bar/menu_bar_page.c)
 * ============================================================================
 * Scrollable column hosting a live MenuBar, action readout, and a macOS
 * StatusBarItem toggle card.
 *
 * --CONSTRUCTORS-------------------------
 * public   MenuBarPage_3(...)       builds the MenuBar exhibit
 *
 * --FUNCTIONS----------------------------
 * public   MenuBarPage_destroy(...) frees StatusBarItem, Window, page, and root
 * public   MenuBarPage_panel(...)   returns root Panel  public   MenuBarPage_bindFrame(...) binds host Frame to MenuBar  private  onMenuAction(...)        updates readout when a menu item fires
 * private  onToggleStatusBar(...)   toggles StatusBarItem_setVisible
 * private  onStatusClicked(...)     updates readout when StatusBarItem is clicked
 *
 * --GETTERS------------------------------
 * private  mbGetRoot(...)           borrows root Panel  private  mbGetBar(...)            borrows MenuBar  private  mbGetStatusItem(...)     borrows StatusBarItem  private  mbGetPopover(...)        borrows popover Window  private  mbGetToggleBtn(...)      borrows toggle Button  private  mbGetReadout(...)        borrows readout Label  private  mbGetStatusVisible(...)  returns visibility flag
 * private  mbGetBuf(...)            borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  mbSetRoot(...)           stores root Panel  private  mbSetFlow(...)           stores flow FlexPanel  private  mbSetFrame(...)          stores host Frame  private  mbSetBar(...)            stores MenuBar  private  mbSetStatusItem(...)     stores StatusBarItem  private  mbSetPopover(...)        stores popover Window  private  mbSetToggleBtn(...)      stores toggle Button  private  mbSetReadout(...)        stores readout Label  private  mbSetStatusVisible(...)  stores visibility flag
 * ============================================================================
 */

;;GETTER
static Panel mbGetRoot(const MenuBarPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn mbSetRoot(MenuBarPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn mbSetFlow(MenuBarPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;SETTER
static fn mbSetFrame(MenuBarPage *p, Frame frame)
{
    if (p)
        (*p).frame = frame;
}

;;GETTER
static MenuBar mbGetBar(const MenuBarPage *p)
{
    if (!p)
        return MenuBar_zero();

    return (*p).menuBar;
}

;;SETTER
static fn mbSetBar(MenuBarPage *p, MenuBar bar)
{
    if (p)
        (*p).menuBar = bar;
}

;;GETTER
static StatusBarItem mbGetStatusItem(const MenuBarPage *p)
{
    if (!p)
    {
        StatusBarItem _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*p).statusItem;
}

;;SETTER
static fn mbSetStatusItem(MenuBarPage *p, StatusBarItem item)
{
    if (p)
        (*p).statusItem = item;
}

;;GETTER
static Window mbGetPopover(const MenuBarPage *p)
{
    if (!p)
    {
        Window _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*p).popoverWin;
}

;;SETTER
static fn mbSetPopover(MenuBarPage *p, Window win)
{
    if (p)
        (*p).popoverWin = win;
}

;;GETTER
static Button mbGetToggleBtn(const MenuBarPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).statusToggleBtn;
}

;;SETTER
static fn mbSetToggleBtn(MenuBarPage *p, Button btn)
{
    if (p)
        (*p).statusToggleBtn = btn;
}

;;GETTER
static Label mbGetReadout(const MenuBarPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn mbSetReadout(MenuBarPage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static bool mbGetStatusVisible(const MenuBarPage *p)
{
    if (!p)
        return false;

    return (*p).statusVisible;
}

;;SETTER
static fn mbSetStatusVisible(MenuBarPage *p, bool visible)
{
    if (p)
        (*p).statusVisible = visible;
}

;;GETTER
static utf8 *mbGetBuf(MenuBarPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn onMenuAction([[maybe_unused]] Menu menu, u32 itemId, any ud)
{
    MenuBarPage *p = (MenuBarPage*) ud;
    Label ro = mbGetReadout(p);
    utf8 *buf = mbGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Menu action triggered: itemId=%u", itemId);
        Label_setText(ro, buf);
    }
}

static fn onStatusClicked([[maybe_unused]] StatusBarItem item, any ud)
{
    MenuBarPage *p = (MenuBarPage*) ud;
    Label ro = mbGetReadout(p);
    utf8 *buf = mbGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "StatusBarItem clicked (popover toggled)");
        Label_setText(ro, buf);
    }
}

static fn onToggleStatusBar([[maybe_unused]] Button b, any ud)
{
    MenuBarPage *p = (MenuBarPage*) ud;
    bool next = !mbGetStatusVisible(p);
    mbSetStatusVisible(p, next);

    StatusBarItem item = mbGetStatusItem(p);
    if (item.pointer)
        StatusBarItem_setVisible(item, next);

    Button btn = mbGetToggleBtn(p);
    if (btn.pointer)
        Button_setText(btn, next ? "Hide macOS Menu Bar App" : "Show macOS Menu Bar App");

    Label ro = mbGetReadout(p);
    utf8 *buf = mbGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "StatusBarItem visible = %s", next ? "true" : "false");
        Label_setText(ro, buf);
    }
}

;;CONSTRUCTOR
MenuBarPage *MenuBarPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    MenuBarPage *page = (MenuBarPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(MenuBarPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(MenuBarPage));
    mbSetStatusVisible(page, false);

    f32 pageH = height > 720.0f ? height : 720.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_menu_bar");
    mbSetRoot(page, root);
    mbSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("MenuBar & StatusBarItem -- Window & System Menus",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("In-window MenuBar (File, Edit, View, Help) plus macOS StatusBarItem popover toggle",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 16.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    MenuBar bar = MenuBar(innerW, 36.0f);
    if (bar.pointer) {
        Panel_setRadius(bar, 8.0f);
        Panel_setBackground(bar, ColorRGBA_pack(22u, 30u, 48u, 255u));
        Panel_setBorder(bar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.0f);

        i32 mFile = MenuBar_addMenu(bar, "File");
        MenuBar_addItem(bar, mFile, 101u, "New Document", "Cmd+N", onMenuAction, page);
        MenuBar_addItem(bar, mFile, 102u, "Open...", "Cmd+O", onMenuAction, page);
        MenuBar_addSeparator(bar, mFile);
        MenuBar_addItem(bar, mFile, 103u, "Save", "Cmd+S", onMenuAction, page);

        i32 mEdit = MenuBar_addMenu(bar, "Edit");
        MenuBar_addItem(bar, mEdit, 201u, "Undo", "Cmd+Z", onMenuAction, page);
        MenuBar_addItem(bar, mEdit, 202u, "Redo", "Shift+Cmd+Z", onMenuAction, page);
        MenuBar_addSeparator(bar, mEdit);
        MenuBar_addItem(bar, mEdit, 203u, "Copy", "Cmd+C", onMenuAction, page);

        i32 mView = MenuBar_addMenu(bar, "View");
        MenuBar_addItem(bar, mView, 301u, "Toggle Sidebar", "Cmd+B", onMenuAction, page);
        MenuBar_addItem(bar, mView, 302u, "Zoom In", "Cmd++", onMenuAction, page);

        i32 mHelp = MenuBar_addMenu(bar, "Help");
        MenuBar_addItem(bar, mHelp, 401u, "Darling Documentation", nullptr, onMenuAction, page);
        MenuBar_addItem(bar, mHelp, 402u, "About DarlingDemo", nullptr, onMenuAction, page);

        FlexPanel_add(flow, bar);
        mbSetBar(page, bar);
    }

    Panel roBar = Panel(innerW, 48.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Click File / Edit / View / Help above or toggle StatusBarItem below",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 14.0f);
            Panel_addLabel(roBar, ro);
            mbSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    StatusBarItem status = StatusBarItem("Darling");
    Window popover = Window("Darling Popover", 260, 160);
    if (popover.pointer)
        mbSetPopover(page, popover);
    if (status.pointer) {
        StatusBarItem_setTooltip(status, "DarlingDemo Menu Bar App");
        StatusBarItem_onClick(status, onStatusClicked, page);
        if (popover.pointer)
            StatusBarItem_attachPopoverWindow(status, popover);
        StatusBarItem_setVisible(status, false);
        mbSetStatusItem(page, status);
    }

    Panel statusCard = Panel(innerW, 150.0f);
    if (statusCard.pointer) {
        Panel_setRadius(statusCard, 6.0f);
        Panel_setBackground(statusCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(statusCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label st = Label("macOS StatusBarItem + Borderless Popover Window",
                          ColorRGBA_pack(220u, 234u, 252u, 255u));
        if (st.pointer) {
            Label_setFont(st, "Helvetica Neue", 17.0f, true);
            Label_setOffset(st, 20.0f, 20.0f);
            Panel_addLabel(statusCard, st);
        }

        Button toggleBtn = Button("Show macOS Menu Bar App", 280.0f, 42.0f);
        if (toggleBtn.pointer) {
            Panel_setLocation(toggleBtn, 20.0f, 64.0f);
            Button_setFont(toggleBtn, "Helvetica Neue", 15.0f, true);
            Button_onClick(toggleBtn, onToggleStatusBar, page);
            Panel_add(statusCard, toggleBtn);
            mbSetToggleBtn(page, toggleBtn);
        }

        FlexPanel_add(flow, statusCard);
    }

    return page;
}

;;DECONSTRUCT
fn MenuBarPage_destroy(MenuBarPage *page)
{
    if (!page)
        return;

    StatusBarItem item = mbGetStatusItem(page);
    if (item.pointer) {
        StatusBarItem_setVisible(item, false);
        Window _zw;
        _zw.id = 0;
        _zw.pointer = nullptr;
        StatusBarItem_attachPopoverWindow(item, _zw);
        StatusBarItem_destroy(&item);
    }

    Window pop = mbGetPopover(page);
    if (pop.pointer)
        Window_destroy(&pop);

    Panel root = mbGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel MenuBarPage_panel(const MenuBarPage *page)
{
    return mbGetRoot(page);
}

fn MenuBarPage_bindFrame(MenuBarPage *page, Frame frame)
{
    if (!page)
        return;

    mbSetFrame(page, frame);
    if (mbGetBar(page).pointer)
        MenuBar_bindFrame(mbGetBar(page), frame);
}
