#include "vex.h"
#include "pages/slider_progress/slider_progress_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SliderProgressPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing vertical Control-Center style
 * thumbless Sliders with clipped gradient and image fills, horizontal Sliders
 * with modular handles (hidden, square, circle, custom Panel), and determinate
 * plus indeterminate ProgressBars.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SliderProgressPage (test/pages/slider_progress/slider_progress_page.c)
 * ============================================================================
 * Scrollable column hosting vertical Control-Center sliders, modular-handle
 * horizontal sliders, and ProgressBar controls.
 *
 * --CONSTRUCTORS-------------------------
 * public   SliderProgressPage_3(...)       builds the Slider & ProgressBar exhibit
 *
 * --FUNCTIONS----------------------------
 * public   SliderProgressPage_destroy(...) frees page wrapper and unmounted root
 * public   SliderProgressPage_panel(...)   returns root Panel  private  spSyncReadout(...)              updates readout text
 * private  onSliderMoved(...)              updates readout on slider drag
 * private  onStepDown(...)                 decrements determinate progress
 * private  onStepUp(...)                   increments determinate progress
 * private  onToggleIndet(...)              toggles indeterminate animation
 *
 * --GETTERS------------------------------
 * private  spGetRoot(...)                  borrows root Panel  private  spGetDetBar(...)                borrows determinate ProgressBar  private  spGetIndetBar(...)              borrows indeterminate ProgressBar  private  spGetReadout(...)               borrows readout Label  private  spGetDetValue(...)              returns determinate value
 * private  spGetIndetActive(...)           returns indeterminate flag
 * private  spGetBuf(...)                   borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  spSetRoot(...)                  stores root Panel  private  spSetFlow(...)                  stores flow FlexPanel  private  spSetVolSlider(...)             stores volume Slider  private  spSetBrightSlider(...)          stores brightness Slider  private  spSetDetBar(...)                stores determinate ProgressBar  private  spSetIndetBar(...)              stores indeterminate ProgressBar  private  spSetReadout(...)               stores readout Label  private  spSetDetValue(...)              stores determinate value
 * private  spSetIndetActive(...)           stores indeterminate flag
 * ============================================================================
 */

;;GETTER
static Panel spGetRoot(const SliderProgressPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn spSetRoot(SliderProgressPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn spSetFlow(SliderProgressPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static Slider spGetVolSlider(const SliderProgressPage *p)
{
    if (!p)
        return Slider_zero();

    return (*p).volSlider;
}

;;SETTER
static fn spSetVolSlider(SliderProgressPage *p, Slider s)
{
    if (p)
        (*p).volSlider = s;
}

;;SETTER
static fn spSetBrightSlider(SliderProgressPage *p, Slider s)
{
    if (p)
        (*p).brightSlider = s;
}

;;GETTER
static ProgressBar spGetDetBar(const SliderProgressPage *p)
{
    if (!p)
        return ProgressBar_zero();

    return (*p).detBar;
}

;;SETTER
static fn spSetDetBar(SliderProgressPage *p, ProgressBar bar)
{
    if (p)
        (*p).detBar = bar;
}

;;GETTER
static ProgressBar spGetIndetBar(const SliderProgressPage *p)
{
    if (!p)
        return ProgressBar_zero();

    return (*p).indetBar;
}

;;SETTER
static fn spSetIndetBar(SliderProgressPage *p, ProgressBar bar)
{
    if (p)
        (*p).indetBar = bar;
}

;;GETTER
static Label spGetReadout(const SliderProgressPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn spSetReadout(SliderProgressPage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static f32 spGetDetValue(const SliderProgressPage *p)
{
    if (!p)
        return 0.0f;

    return (*p).detValue;
}

;;SETTER
static fn spSetDetValue(SliderProgressPage *p, f32 val)
{
    if (p)
        (*p).detValue = val;
}

;;GETTER
static bool spGetIndetActive(const SliderProgressPage *p)
{
    if (!p)
        return false;

    return (*p).indetActive;
}

;;SETTER
static fn spSetIndetActive(SliderProgressPage *p, bool active)
{
    if (p)
        (*p).indetActive = active;
}

;;GETTER
static utf8 *spGetBuf(SliderProgressPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn spSyncReadout(SliderProgressPage *p, string tag, f32 val)
{
    if (!p)
        return;

    Label ro = spGetReadout(p);
    utf8 *buf = spGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "%s = %.0f%% | Determinate = %.0f%% | Indeterminate = %s",
                 tag ? tag : "Slider", (d64) (val * 100.0f),
                 (d64) (spGetDetValue(p) * 100.0f),
                 spGetIndetActive(p) ? "ON" : "OFF");
        Label_setText(ro, buf);
    }
}

static fn onSliderMoved([[maybe_unused]] Slider s, f32 value, any ud)
{
    spSyncReadout((SliderProgressPage*) ud, "Slider", value);
}

static fn onStepDown([[maybe_unused]] Button b, any ud)
{
    SliderProgressPage *p = (SliderProgressPage*) ud;
    ProgressBar bar = spGetDetBar(p);
    f32 cur = bar.pointer ? ProgressBar_value(bar) : spGetDetValue(p);
    f32 v = cur - 0.10f;
    if (v < 0.0f)
        v = 0.0f;

    spSetDetValue(p, v);
    if (bar.pointer)
        ProgressBar_setValue(bar, v);
}

static fn onStepUp([[maybe_unused]] Button b, any ud)
{
    SliderProgressPage *p = (SliderProgressPage*) ud;
    ProgressBar bar = spGetDetBar(p);
    f32 cur = bar.pointer ? ProgressBar_value(bar) : spGetDetValue(p);
    f32 v = cur + 0.10f;
    if (v > 1.0f)
        v = 1.0f;

    spSetDetValue(p, v);
    if (bar.pointer)
        ProgressBar_setValue(bar, v);
}

static fn onToggleIndet([[maybe_unused]] Button b, any ud)
{
    SliderProgressPage *p = (SliderProgressPage*) ud;
    bool next = !spGetIndetActive(p);
    spSetIndetActive(p, next);
    ProgressBar bar = spGetIndetBar(p);
    if (bar.pointer)
        ProgressBar_setIndeterminate(bar, next);
    spSyncReadout(p, "Indeterminate", spGetDetValue(p));
}

static Button makeSpBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 14.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
SliderProgressPage *SliderProgressPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    SliderProgressPage *page = (SliderProgressPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(SliderProgressPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(SliderProgressPage));
    spSetDetValue(page, 0.65f);
    spSetIndetActive(page, true);

    f32 pageH = height > 980.0f ? height : 980.0f;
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
    Panel_setTag(root, "page_slider_progress");
    spSetRoot(page, root);
    spSetFlow(page, flow);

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
        Label t = Label("Slider & ProgressBar -- Control Center & Handles",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Vertical thumbless gradient/image sliders, modular horizontal handles, and determinate/indeterminate bars",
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

    Panel roBar = Panel(innerW, 44.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 12.0f);
            Panel_addLabel(roBar, ro);
            spSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Panel ccCard = Panel(innerW, 290.0f);
    if (ccCard.pointer) {
        Panel_setRadius(ccCard, 6.0f);
        Panel_setBackground(ccCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(ccCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label ct = Label("Control Center -- Vertical Thumbless Sliders (Gradient & Clipped Image Fill)",
                          ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (ct.pointer) {
            Label_setFont(ct, "Helvetica Neue", 16.0f, true);
            Label_setOffset(ct, 18.0f, 14.0f);
            Panel_addLabel(ccCard, ct);
        }

        Slider vol = Slider(76.0f, 200.0f);
        if (vol.pointer) {
            Panel_setLocation(vol, 110.0f, 54.0f);
            Panel_setRadius(vol, 10.0f);
            Panel_setClipsChildren(vol, true);
            Panel_setBackground(vol, ColorRGBA_pack(26u, 36u, 58u, 255u));
            Panel_setBorder(vol, ColorRGBA_pack(68u, 96u, 142u, 255u), 1.5f);
            Slider_setOrientation(vol, PROGRESS_VERTICAL);
            Slider_setShowHandle(vol, false);
            Slider_setValue(vol, 0.72f);
            Gradient grad = Gradient_linear(90.0f, 0x38BDF8FFu, 0x818CF8FFu);
            ProgressBar_setFillGradient(Slider_progressBar(vol), grad);
            Slider_onChange(vol, onSliderMoved, page);
            Panel_add(ccCard, vol);
            spSetVolSlider(page, vol);
        }
        Label vl = Label("Volume (Gradient)", ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (vl.pointer) {
            Label_setFont(vl, "Menlo", 13.0f, false);
            Label_setOffset(vl, 82.0f, 262.0f);
            Panel_addLabel(ccCard, vl);
        }

        Slider bright = Slider(76.0f, 200.0f);
        if (bright.pointer) {
            Panel_setLocation(bright, 290.0f, 54.0f);
            Panel_setRadius(bright, 10.0f);
            Panel_setClipsChildren(bright, true);
            Panel_setBackground(bright, ColorRGBA_pack(26u, 36u, 58u, 255u));
            Panel_setBorder(bright, ColorRGBA_pack(68u, 96u, 142u, 255u), 1.5f);
            Slider_setOrientation(bright, PROGRESS_VERTICAL);
            Slider_setShowHandle(bright, false);
            Slider_setValue(bright, 0.60f);
            ProgressBar_setFillImage(Slider_progressBar(bright), DemoTheme_foxPortrait(theme), IMAGE_FIT_COVER);
            Slider_onChange(bright, onSliderMoved, page);
            Panel_add(ccCard, bright);
            spSetBrightSlider(page, bright);
        }
        Label bl = Label("Brightness (Image)", ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (bl.pointer) {
            Label_setFont(bl, "Menlo", 13.0f, false);
            Label_setOffset(bl, 258.0f, 262.0f);
            Panel_addLabel(ccCard, bl);
        }

        FlexPanel_add(flow, ccCard);
    }

    Panel horizCard = Panel(innerW, 280.0f);
    if (horizCard.pointer) {
        Panel_setRadius(horizCard, 6.0f);
        Panel_setBackground(horizCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(horizCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label ht = Label("Horizontal Sliders -- Modular Handle Styles",
                          ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (ht.pointer) {
            Label_setFont(ht, "Helvetica Neue", 16.0f, true);
            Label_setOffset(ht, 18.0f, 14.0f);
            Panel_addLabel(horizCard, ht);
        }

        static string hNames[4] = {
            "Hidden Handle",
            "Square Handle",
            "Circle Handle (radius 12)",
            "Custom Panel Handle"
        };
        for (u32 i = 0u; i < 4u; i++) {
            f32 rowY = 52.0f + (f32) i * 54.0f;
            Label hl = Label(hNames[i], ColorRGBA_pack(200u, 220u, 245u, 255u));
            if (hl.pointer) {
                Label_setFont(hl, "Menlo", 14.0f, false);
                Label_setOffset(hl, 18.0f, rowY + 6.0f);
                Panel_addLabel(horizCard, hl);
            }

            Slider hs = Slider(innerW - 280.0f, 16.0f);
            if (hs.pointer) {
                Panel_setStickiness(hs, true, true, false, false);
                Panel_setPaddingEdges(hs, 0.0f, 24.0f, 0.0f, 250.0f);
                Panel_setLocation(hs, 0.0f, rowY + 6.0f);
                Panel_setRadius(hs, 4.0f);
                Slider_setValue(hs, 0.25f + (f32) i * 0.20f);
                if (i == 0u) {
                    Slider_setShowHandle(hs, false);
                } else if (i == 1u) {
                    Slider_setShowHandle(hs, true);
                    Panel h = Slider_handle(hs);
                    if (h.pointer)
                        Panel_setRadius(h, 2.0f);
                } else if (i == 2u) {
                    Slider_setShowHandle(hs, true);
                    Panel h = Slider_handle(hs);
                    if (h.pointer)
                        Panel_setRadius(h, 9.0f);
                } else {
                    Slider_setShowHandle(hs, true);
                    Panel custom = Panel(24.0f, 24.0f);
                    if (custom.pointer) {
                        Panel_setRadius(custom, 5.0f);
                        Panel_setBackground(custom, ColorRGBA_pack(244u, 114u, 182u, 255u));
                        Panel_setBorder(custom, ColorRGBA_pack(255u, 255u, 255u, 220u), 2.0f);
                        Slider_setHandle(hs, custom);
                    }
                }
                Slider_onChange(hs, onSliderMoved, page);
                Panel_add(horizCard, hs);
            }
        }
        FlexPanel_add(flow, horizCard);
    }

    Panel progCard = Panel(innerW, 186.0f);
    if (progCard.pointer) {
        Panel_setRadius(progCard, 6.0f);
        Panel_setBackground(progCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(progCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        Label pt = Label("ProgressBar -- Determinate & Indeterminate",
                          ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (pt.pointer) {
            Label_setFont(pt, "Helvetica Neue", 16.0f, true);
            Label_setOffset(pt, 18.0f, 14.0f);
            Panel_addLabel(progCard, pt);
        }

        ProgressBar det = ProgressBar(innerW - 36.0f, 18.0f);
        if (det.pointer) {
            Panel_setStickiness(det, true, true, false, false);
            Panel_setPaddingEdges(det, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(det, 0.0f, 48.0f);
            Panel_setRadius(det, 4.0f);
            ProgressBar_setValue(det, 0.65f);
            ProgressBar_setFillColor(det, 0x34D399FFu);
            Panel_add(progCard, det);
            spSetDetBar(page, det);
        }

        ProgressBar indet = ProgressBar(innerW - 36.0f, 18.0f);
        if (indet.pointer) {
            Panel_setStickiness(indet, true, true, false, false);
            Panel_setPaddingEdges(indet, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(indet, 0.0f, 84.0f);
            Panel_setRadius(indet, 4.0f);
            ProgressBar_setIndeterminate(indet, true);
            ProgressBar_setFillColor(indet, 0x60A5FAFFu);
            Panel_add(progCard, indet);
            spSetIndetBar(page, indet);
        }

        FlexPanel btnRow = FlexPanel(FLEX_ROW, innerW - 36.0f, 40.0f);
        if (btnRow.pointer) {
            Panel_setLocation(btnRow, 18.0f, 124.0f);
            Panel_setBackground(btnRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(btnRow, 10.0f);
            Button b0 = makeSpBtn("-10%", onStepDown, page);
            Button b1 = makeSpBtn("+10%", onStepUp, page);
            Button b2 = makeSpBtn("Toggle Indeterminate", onToggleIndet, page);
            if (b0.pointer)
                FlexPanel_add(btnRow, b0);
            if (b1.pointer)
                FlexPanel_add(btnRow, b1);
            if (b2.pointer)
                FlexPanel_add(btnRow, b2);
            Panel_add(progCard, btnRow);
        }
        FlexPanel_add(flow, progCard);
    }

    Slider vol = spGetVolSlider(page);
    ProgressBar det = spGetDetBar(page);
    Label ro = spGetReadout(page);
    if (vol.pointer && det.pointer) {
        rf32 *shared = Slider_reactive(vol);
        ProgressBar_bind(det, shared);
        if (ro.pointer)
            Label_setText(ro, "Two-Way Reactive (Volume <-> Determinate): ", shared);
    } else {
        spSyncReadout(page, "Init", 0.72f);
    }
    return page;
}

;;DECONSTRUCT
fn SliderProgressPage_destroy(SliderProgressPage *page)
{
    if (!page)
        return;

    Panel root = spGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel SliderProgressPage_panel(const SliderProgressPage *page)
{
    return spGetRoot(page);
}
