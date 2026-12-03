#include "vex.h"
#include "pages/window_chrome/window_chrome_page.h"
#include "app/demo_shell.h"
#include "panel/grid_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: WindowChromePage
 * ============================================================================
 * Interactive DarlingDemo exhibit for live NSWindow chrome transformation
 * (Default, Naked, Blurry, Borderless, Blurry Borderless, Transparent) over
 * the 4-layer presentation stack (NSWindow, NSVisualEffectView, CALayer with
 * double-buffered 2x IOSurface, Darling UI) and pure default Darling elements
 * rendered with zero corner radius and zero borders.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: WindowChromePage (test/pages/window_chrome/window_chrome_page.c)
 * ============================================================================
 * Hosts live window chrome transform controls, 4-layer stack diagnostics,
 * and flat zero-radius zero-border default Darling elements.
 *
 * --CONSTRUCTORS-------------------------
 * public   WindowChromePage_3(...)       builds the window chrome exhibit
 *
 * --FUNCTIONS----------------------------
 * public   WindowChromePage_destroy(...) frees page wrapper and unmounted root
 * public   WindowChromePage_bindFrame    binds host Frame and DemoShell
 * public   WindowChromePage_applyMode    transforms live window chrome mode
 * public   WindowChromePage_panel(...)   returns root Panel  private  wcMakeFlatBtn(...)            builds a zero-radius zero-border button
 *
 * --GETTERS------------------------------
 * private  wcGetRoot(...)                returns root Panel  private  wcGetFrame(...)               returns borrowed host Frame  private  wcGetShell(...)               returns borrowed DemoShell pointer
 * private  wcGetStatusLabel(...)         returns status readout Label  private  wcGetModeCard(...)            returns mode control card Panel  private  wcGetStackCard(...)           returns layer stack card Panel  private  wcGetDefaultStage(...)        returns default elements stage Panel  private  wcGetModeBtn(...)             returns mode button at index
 * private  wcGetStatusBuf(...)           returns status text buffer
 *
 * --SETTERS------------------------------
 * private  wcSetRoot(...)                stores root Panel  private  wcSetFlow(...)                stores vertical FlexPanel  private  wcSetHost(...)                stores borrowed Frame and DemoShell
 * private  wcSetStatusLabel(...)         stores status readout Label  private  wcSetCards(...)               stores mode, stack, and default cards
 * private  wcSetModeBtn(...)             stores mode button at index
 * private  wcSetActiveMode(...)          stores active mode index
 * ============================================================================
 */

enum {
    WC_MODE_DEFAULT           = 0u,
    WC_MODE_NAKED             = 1u,
    WC_MODE_BLURRY            = 2u,
    WC_MODE_BORDERLESS        = 3u,
    WC_MODE_BLURRY_BORDERLESS = 4u,
    WC_MODE_TRANSPARENT       = 5u,
    WC_MODE_LIQUID_GLASS      = 6u,
    WC_MODE_COUNT             = 7u
};

;;GETTER
static Panel wcGetRoot(const WindowChromePage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn wcSetRoot(WindowChromePage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn wcSetFlow(WindowChromePage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Frame wcGetFrame(const WindowChromePage *p)
{
    if (!p)
        return Frame_zero();

    return (*p).hostFrame;
}

;;GETTER
static any wcGetShell(const WindowChromePage *p)
{
    if (!p)
        return nullptr;

    return (*p).shellOwner;
}

;;SETTER
static fn wcSetHost(WindowChromePage *p, Frame frame, any shellOwner)
{
    if (!p)
        return;

    (*p).hostFrame = frame;
    (*p).shellOwner = shellOwner;
}

;;GETTER
static Label wcGetStatusLabel(const WindowChromePage *p)
{
    if (!p)
        return Label_zero();

    return (*p).statusLabel;
}

;;SETTER
static fn wcSetStatusLabel(WindowChromePage *p, Label lbl)
{
    if (!p)
        return;

    (*p).statusLabel = lbl;
}

;;GETTER
static Panel wcGetModeCard(const WindowChromePage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).modeCard;
}

;;GETTER
static Panel wcGetStackCard(const WindowChromePage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).stackCard;
}

;;GETTER
static Panel wcGetDefaultStage(const WindowChromePage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).defaultStage;
}

;;SETTER
static fn wcSetCards(WindowChromePage *p, Panel modeCard, Panel stackCard, Panel defaultStage)
{
    if (!p)
        return;

    (*p).modeCard = modeCard;
    (*p).stackCard = stackCard;
    (*p).defaultStage = defaultStage;
}

;;GETTER
static Button wcGetModeBtn(const WindowChromePage *p, u32 idx)
{
    if (!p || idx >= WC_MODE_COUNT)
        return Button_zero();

    return (*p).modeBtns[idx];
}

;;SETTER
static fn wcSetModeBtn(WindowChromePage *p, u32 idx, Button btn)
{
    if (!p || idx >= WC_MODE_COUNT)
        return;

    (*p).modeBtns[idx] = btn;
}

;;SETTER
static fn wcSetActiveMode(WindowChromePage *p, u32 mode)
{
    if (!p)
        return;

    (*p).activeMode = mode;
}

;;GETTER
static utf8 *wcGetStatusBuf(WindowChromePage *p)
{
    if (!p)
        return nullptr;

    return (*p).statusBuf;
}

static Button wcMakeFlatBtn(string text, ButtonClickFn cb, any ud)
{
    Button b = Button(text, SIZE_AUTO, 36.0f);
    if (!b.pointer)
        return Button_zero();

    Panel bp = Button_panel(b);
    Panel_setRadius(bp, 0.0f);
    Panel_setPressLift(bp, 0.0f);
    Button_setBorderColors(b, 0u, 0u, 0.0f);
    Button_setColors(b,
                     ColorRGBA_pack(30u, 38u, 54u, 220u),
                     ColorRGBA_pack(44u, 58u, 84u, 240u),
                     ColorRGBA_pack(22u, 28u, 42u, 240u));
    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static fn wcApplySurfaceAlpha(WindowChromePage *page, bool translucent)
{
    if (!page)
        return;

    Panel root = wcGetRoot(page);
    Panel modeCard = wcGetModeCard(page);
    Panel stackCard = wcGetStackCard(page);
    Panel defStage = wcGetDefaultStage(page);
    if (translucent) {
        if (root.pointer)
            Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 24u));
        if (modeCard.pointer)
            Panel_setBackground(modeCard, ColorRGBA_pack(18u, 24u, 38u, 76u));
        if (stackCard.pointer)
            Panel_setBackground(stackCard, ColorRGBA_pack(18u, 24u, 38u, 76u));
        if (defStage.pointer)
            Panel_setBackground(defStage, ColorRGBA_pack(18u, 24u, 38u, 76u));
    } else {
        if (root.pointer)
            Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
        if (modeCard.pointer)
            Panel_setBackground(modeCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        if (stackCard.pointer)
            Panel_setBackground(stackCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        if (defStage.pointer)
            Panel_setBackground(defStage, ColorRGBA_pack(19u, 26u, 42u, 255u));
    }
}

fn WindowChromePage_applyMode(WindowChromePage *page, u32 mode)
{
    if (!page || mode >= WC_MODE_COUNT)
        return;

    wcSetActiveMode(page, mode);
    for (u32 i = 0u; i < WC_MODE_COUNT; i++)
        Button_setActive(wcGetModeBtn(page, i), i == mode);

    bool translucent = (mode == WC_MODE_BLURRY ||
                        mode == WC_MODE_BLURRY_BORDERLESS ||
                        mode == WC_MODE_TRANSPARENT ||
                        mode == WC_MODE_LIQUID_GLASS);
    wcApplySurfaceAlpha(page, translucent);

    DemoShell *shell = (DemoShell*) wcGetShell(page);
    if (shell)
        DemoShell_setChromeBackdrop(shell, translucent);

    Frame frame = wcGetFrame(page);
    if (frame.pointer) {
        if (mode == WC_MODE_DEFAULT) {
            Frame_setChrome(frame, FRAME_DECORATED, FRAME_BACKDROP_OPAQUE,
                            0.0f, ColorRGBA_pack(10u, 14u, 22u, 255u));
        } else if (mode == WC_MODE_NAKED) {
            Frame_setChrome(frame, FRAME_DECORATED_NAKED, FRAME_BACKDROP_OPAQUE,
                            0.0f, ColorRGBA_pack(10u, 14u, 22u, 255u));
        } else if (mode == WC_MODE_BLURRY) {
            Frame_setChrome(frame, FRAME_DECORATED_NAKED, FRAME_BACKDROP_BLUR,
                            24.0f, ColorRGBA_pack(12u, 16u, 24u, 32u));
        } else if (mode == WC_MODE_BORDERLESS) {
            Frame_setChrome(frame, FRAME_DECORATED_BORDERLESS, FRAME_BACKDROP_OPAQUE,
                            0.0f, ColorRGBA_pack(10u, 14u, 22u, 255u));
        } else if (mode == WC_MODE_BLURRY_BORDERLESS) {
            Frame_setChrome(frame, FRAME_DECORATED_BORDERLESS, FRAME_BACKDROP_BLUR,
                            24.0f, ColorRGBA_pack(12u, 16u, 24u, 32u));
        } else if (mode == WC_MODE_TRANSPARENT) {
            Frame_setChrome(frame, FRAME_DECORATED_NAKED, FRAME_BACKDROP_TRANSPARENT,
                            0.0f, ColorRGBA_pack(12u, 16u, 24u, 28u));
        } else if (mode == WC_MODE_LIQUID_GLASS) {
            Frame_setChrome(frame, FRAME_DECORATED_NAKED, FRAME_BACKDROP_LIQUID_GLASS,
                            24.0f, ColorRGBA_pack(12u, 16u, 24u, 24u));
        }
    }

    static string modeLabels[WC_MODE_COUNT] = {
        "Default (Decorated, Opaque, Blur Off)",
        "Naked (Full-Size Content, Opaque, Blur Off)",
        "Blurry (Naked + NSVisualEffectView BehindWindow + 2x IOSurface)",
        "Borderless (No Chrome, Opaque, Blur Off)",
        "Blurry Borderless (Borderless + NSVisualEffectView + 2x IOSurface)",
        "Transparent (Naked + Clear NSWindow, No Blur)",
        "Liquid Glass (Naked + NSGlassEffectView / BehindWindow Glass)"
    };
    Label st = wcGetStatusLabel(page);
    utf8 *buf = wcGetStatusBuf(page);
    if (st.pointer && buf) {
        snprintf(buf, 192u, "Active: %s", modeLabels[mode]);
        Label_setText(st, buf);
    }
}

static fn onModeDefault([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_DEFAULT);
}

static fn onModeNaked([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_NAKED);
}

static fn onModeBlurry([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_BLURRY);
}

static fn onModeBorderless([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_BORDERLESS);
}

static fn onModeBlurryBorderless([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_BLURRY_BORDERLESS);
}

static fn onModeTransparent([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_TRANSPARENT);
}

static fn onModeLiquidGlass([[maybe_unused]] Button b, any ud)
{
    WindowChromePage_applyMode((WindowChromePage*) ud, WC_MODE_LIQUID_GLASS);
}

;;CONSTRUCTOR
WindowChromePage *WindowChromePage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    WindowChromePage *page = (WindowChromePage*) MemoryArena_alloc(
        Darling_arena(), 0, sizeof(WindowChromePage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(WindowChromePage));

    f32 pageH = height > 860.0f ? height : 860.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBorderWidth(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_window_chrome");
    wcSetRoot(page, root);
    wcSetFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBorderWidth(flow, 0.0f);
    Panel_setBackground(flow, 0u);
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 16.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setRadius(hdr, 0.0f);
        Panel_setBorderWidth(hdr, 0.0f);
        Panel_setBackground(hdr, 0u);
        Label t = Label("Window Chrome & Default Elements", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Live NSWindow transforms and flat 0px-radius 0px-border Darling defaults",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel modeCard = Panel(innerW, 152.0f);
    if (modeCard.pointer) {
        Panel_setRadius(modeCard, 0.0f);
        Panel_setBorderWidth(modeCard, 0.0f);
        Panel_setBackground(modeCard, ColorRGBA_pack(19u, 26u, 42u, 255u));

        Label mt = Label("Transform Live Window (drag edges in any mode to test resize)",
                          ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (mt.pointer) {
            Label_setFont(mt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(mt, 18.0f, 14.0f);
            Panel_addLabel(modeCard, mt);
        }

        FlexPanel btnRow = FlexPanel(FLEX_ROW, innerW - 36.0f, 42.0f);
        if (btnRow.pointer) {
            Panel_setStickiness(btnRow, true, true, false, false);
            Panel_setPaddingEdges(btnRow, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(btnRow, 0.0f, 52.0f);
            Panel_setRadius(btnRow, 0.0f);
            Panel_setBorderWidth(btnRow, 0.0f);
            Panel_setBackground(btnRow, 0u);
            FlexPanel_setGap(btnRow, 8.0f);
            FlexPanel_setAlign(btnRow, FLEX_CENTER);

            Button b0 = wcMakeFlatBtn("Default", onModeDefault, page);
            Button b1 = wcMakeFlatBtn("Naked", onModeNaked, page);
            Button b2 = wcMakeFlatBtn("Blurry", onModeBlurry, page);
            Button b3 = wcMakeFlatBtn("Borderless", onModeBorderless, page);
            Button b4 = wcMakeFlatBtn("Blurry Borderless", onModeBlurryBorderless, page);
            Button b5 = wcMakeFlatBtn("Transparent", onModeTransparent, page);
            Button b6 = wcMakeFlatBtn("Liquid Glass", onModeLiquidGlass, page);
            Button all[WC_MODE_COUNT] = { b0, b1, b2, b3, b4, b5, b6 };
            for (u32 i = 0u; i < WC_MODE_COUNT; i++) {
                wcSetModeBtn(page, i, all[i]);
                if (all[i].pointer)
                    FlexPanel_add(btnRow, all[i]);
            }
            Panel_add(modeCard, btnRow);
        }

        Label st = Label("Active: Default (Decorated, Opaque, Blur Off)",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (st.pointer) {
            Label_setFont(st, "Menlo", 14.0f, false);
            Label_setOffset(st, 18.0f, 110.0f);
            Panel_addLabel(modeCard, st);
            wcSetStatusLabel(page, st);
        }

        FlexPanel_add(flow, modeCard);
    }

    Panel stackCard = Panel(innerW, 210.0f);
    if (stackCard.pointer) {
        Panel_setRadius(stackCard, 0.0f);
        Panel_setBorderWidth(stackCard, 0.0f);
        Panel_setBackground(stackCard, ColorRGBA_pack(19u, 26u, 42u, 255u));

        Label lt = Label("Composition Layer Stack (Bottom to Top)",
                          ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (lt.pointer) {
            Label_setFont(lt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(lt, 18.0f, 14.0f);
            Panel_addLabel(stackCard, lt);
        }

        static string layers[4] = {
            "1. NSWindow  (AppKit chrome, style mask, cached display scale)",
            "2. NSVisualEffectView  (BehindWindow HUD blur when Blurry is active)",
            "3. CALayer + IOSurface  (Double-buffered 2x IOSurface, zero-copy swap)",
            "4. Darling UI  (Flat Panel / Label / Widget tree composited on top)"
        };
        static const u32 layerBgs[4] = {
            0x1A2438FFu,
            0x1E2F4BFFu,
            0x213B5EFFu,
            0x264873FFu
        };
        for (u32 i = 0u; i < 4u; i++) {
            Panel bar = Panel(innerW - 36.0f, 32.0f);
            if (!bar.pointer)
                continue;

            Panel_setStickiness(bar, true, true, false, false);
            Panel_setPaddingEdges(bar, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(bar, 0.0f, 48.0f + (f32) i * 38.0f);
            Panel_setRadius(bar, 0.0f);
            Panel_setBorderWidth(bar, 0.0f);
            Panel_setBackground(bar, layerBgs[i]);

            Label ll = Label(layers[i], ColorRGBA_pack(232u, 240u, 252u, 255u));
            if (ll.pointer) {
                Label_setFont(ll, "Menlo", 13.0f, false);
                Label_setOffset(ll, 12.0f, 8.0f);
                Panel_addLabel(bar, ll);
            }
            Panel_add(stackCard, bar);
        }

        FlexPanel_add(flow, stackCard);
    }

    Panel defaultStage = Panel(innerW, 250.0f);
    if (defaultStage.pointer) {
        Panel_setRadius(defaultStage, 0.0f);
        Panel_setBorderWidth(defaultStage, 0.0f);
        Panel_setBackground(defaultStage, ColorRGBA_pack(19u, 26u, 42u, 255u));

        Label dt = Label("Default Darling Primitives (radius = 0, border = 0)",
                          ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (dt.pointer) {
            Label_setFont(dt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(dt, 18.0f, 14.0f);
            Panel_addLabel(defaultStage, dt);
        }

        GridPanel row = GridPanel(3u, innerW - 36.0f, 170.0f);
        if (row.pointer) {
            Panel_setStickiness(row, true, true, false, false);
            Panel_setPaddingEdges(row, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(row, 0.0f, 54.0f);
            Panel_setRadius(row, 0.0f);
            Panel_setBorderWidth(row, 0.0f);
            Panel_setBackground(row, 0u);
            GridPanel_setPadding(row, 0.0f, 0.0f);
            GridPanel_setGap(row, 14.0f, 0.0f);
            GridPanel_setRowHeight(row, 170.0f);

            static string tileTitles[3] = {
                "Default Panel",
                "Surface Contrast",
                "Zero Bloat"
            };
            static string tileSubs[3] = {
                "radius: 0px | border: 0px",
                "flat fill, no outline noise",
                "sharp edges, pure layout"
            };
            static const u32 tileBgs[3] = {
                0x141C2EFFu,
                0x1E2A42FFu,
                0x243452FFu
            };
            for (u32 i = 0u; i < 3u; i++) {
                Panel tile = Panel(250.0f, 160.0f);
                if (!tile.pointer)
                    continue;

                Panel_setRadius(tile, 0.0f);
                Panel_setBorderWidth(tile, 0.0f);
                Panel_setBackground(tile, tileBgs[i]);

                Label tt = Label(tileTitles[i], ColorRGBA_pack(240u, 246u, 255u, 255u));
                Label ts = Label(tileSubs[i], ColorRGBA_pack(148u, 174u, 212u, 255u));
                if (tt.pointer) {
                    Label_setFont(tt, "Helvetica Neue", 18.0f, true);
                    Label_setOffset(tt, 16.0f, 18.0f);
                    Panel_addLabel(tile, tt);
                }
                if (ts.pointer) {
                    Label_setFont(ts, "Menlo", 13.0f, false);
                    Label_setOffset(ts, 16.0f, 52.0f);
                    Panel_addLabel(tile, ts);
                }

                Button action = wcMakeFlatBtn("Flat Action", onModeDefault, page);
                if (action.pointer) {
                    Panel_setLocation(Button_panel(action), 16.0f, 102.0f);
                    Panel_add(tile, Button_panel(action));
                }
                GridPanel_add(row, tile);
            }
            Panel_add(defaultStage, row);
        }

        FlexPanel_add(flow, defaultStage);
    }

    wcSetCards(page, modeCard, stackCard, defaultStage);
    Button_setActive(wcGetModeBtn(page, WC_MODE_DEFAULT), true);
    return page;
}

fn WindowChromePage_bindFrame(WindowChromePage *page, Frame frame, any shellOwner)
{
    if (!page)
        return;

    wcSetHost(page, frame, shellOwner);
}

;;DECONSTRUCT
fn WindowChromePage_destroy(WindowChromePage *page)
{
    if (!page)
        return;

    Panel root = wcGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel WindowChromePage_panel(const WindowChromePage *page)
{
    return wcGetRoot(page);
}
