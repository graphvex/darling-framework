#include "vex.h"
#include "pages/combobox/combobox_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ComboBoxPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing ComboBox dropdowns nested inside
 * a clipped ScrollPanel to prove floating OverlayRoot popups escape clip
 * bounds cleanly, with live selection readout.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ComboBoxPage (test/pages/combobox/combobox_page.c)
 * ============================================================================
 * Scrollable column hosting a selection readout and a clipped ScrollPanel  containing multiple ComboBox dropdowns.
 *
 * --CONSTRUCTORS-------------------------
 * public   ComboBoxPage_3(...)       builds the ComboBox exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ComboBoxPage_destroy(...) frees page wrapper and unmounted root
 * public   ComboBoxPage_panel(...)   returns root Panel  public   ComboBoxPage_bindFrame(...) binds host Frame to all ComboBoxes
 * private  onComboSelect(...)        updates readout when an item is picked
 *
 * --GETTERS------------------------------
 * private  cbGetRoot(...)            borrows root Panel  private  cbGetBoxA(...)            borrows boxA ComboBox  private  cbGetBoxB(...)            borrows boxB ComboBox  private  cbGetBoxC(...)            borrows boxC ComboBox  private  cbGetReadout(...)         borrows readout Label  private  cbGetBuf(...)             borrows readout buffer
 *
 * --SETTERS------------------------------
 * private  cbSetRoot(...)            stores root Panel  private  cbSetFlow(...)            stores flow FlexPanel  private  cbSetFrame(...)           stores borrowed Frame  private  cbSetBoxA(...)            stores boxA ComboBox  private  cbSetBoxB(...)            stores boxB ComboBox  private  cbSetBoxC(...)            stores boxC ComboBox  private  cbSetReadout(...)         stores readout Label  ============================================================================
 */

;;GETTER
static Panel cbGetRoot(const ComboBoxPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn cbSetRoot(ComboBoxPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn cbSetFlow(ComboBoxPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;SETTER
static fn cbSetFrame(ComboBoxPage *p, Frame frame)
{
    if (p)
        (*p).frame = frame;
}

;;GETTER
static ComboBox cbGetBoxA(const ComboBoxPage *p)
{
    if (!p)
        return ComboBox_zero();

    return (*p).boxA;
}

;;SETTER
static fn cbSetBoxA(ComboBoxPage *p, ComboBox box)
{
    if (p)
        (*p).boxA = box;
}

;;GETTER
static ComboBox cbGetBoxB(const ComboBoxPage *p)
{
    if (!p)
        return ComboBox_zero();

    return (*p).boxB;
}

;;SETTER
static fn cbSetBoxB(ComboBoxPage *p, ComboBox box)
{
    if (p)
        (*p).boxB = box;
}

;;GETTER
static ComboBox cbGetBoxC(const ComboBoxPage *p)
{
    if (!p)
        return ComboBox_zero();

    return (*p).boxC;
}

;;SETTER
static fn cbSetBoxC(ComboBoxPage *p, ComboBox box)
{
    if (p)
        (*p).boxC = box;
}

;;GETTER
static Label cbGetReadout(const ComboBoxPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn cbSetReadout(ComboBoxPage *p, Label label)
{
    if (p)
        (*p).readout = label;
}

;;GETTER
static utf8 *cbGetBuf(ComboBoxPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn onComboSelect(ComboBox box, i32 index, string text, any ud)
{
    ComboBoxPage *p = (ComboBoxPage*) ud;
    string which = "ComboBox";
    if (box.pointer == cbGetBoxA(p).pointer)
        which = "Backend";
    else if (box.pointer == cbGetBoxB(p).pointer)
        which = "Typography";
    else if (box.pointer == cbGetBoxC(p).pointer)
        which = "Scroll Keystone";

    Label ro = cbGetReadout(p);
    utf8 *buf = cbGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 160u, "Selected %s[%d]: %s", which, index, text ? text : "");
        Label_setText(ro, buf);
    }
}

;;CONSTRUCTOR
ComboBoxPage *ComboBoxPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ComboBoxPage *page = (ComboBoxPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ComboBoxPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ComboBoxPage));

    f32 pageH = height > 800.0f ? height : 800.0f;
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
    Panel_setTag(root, "page_combobox");
    cbSetRoot(page, root);
    cbSetFlow(page, flow);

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
        Label t = Label("ComboBox -- OverlayRoot Popup Escaping ScrollPanel Clip",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Dropdowns mounted inside a clipped ScrollPanel open onto Frame_overlay without clipping",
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

    Panel roBar = Panel(innerW, 48.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Open any dropdown inside the clipped ScrollPanel below",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 15.0f, false);
            Label_setOffset(ro, 16.0f, 14.0f);
            Panel_addLabel(roBar, ro);
            cbSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    ScrollPanel scroll = ScrollPanel(innerW, 380.0f);
    if (scroll.pointer) {
        Panel_setRadius(scroll, 6.0f);
        Panel_setBackground(scroll, ColorRGBA_pack(16u, 22u, 36u, 255u));
        Panel_setBorder(scroll, ColorRGBA_pack(56u, 189u, 248u, 180u), 1.5f);
        ScrollPanel_setFitWidth(scroll, true);
        ScrollPanel_setContentSize(scroll, innerW - 20.0f, 520.0f);

        Panel content = ScrollPanel_content(scroll);
        if (content.pointer) {
            Label note = Label("Clipped ScrollPanel Viewport (scroll down for more dropdowns)",
                                ColorRGBA_pack(146u, 174u, 214u, 255u));
            if (note.pointer) {
                Label_setFont(note, "Helvetica Neue", 15.0f, false);
                Label_setOffset(note, 20.0f, 16.0f);
                Panel_addLabel(content, note);
            }

            Label lA = Label("Render Backend", ColorRGBA_pack(220u, 234u, 252u, 255u));
            if (lA.pointer) {
                Label_setFont(lA, "Helvetica Neue", 15.0f, true);
                Label_setOffset(lA, 20.0f, 58.0f);
                Panel_addLabel(content, lA);
            }
            ComboBox boxA = ComboBox(320.0f, 38.0f);
            if (boxA.pointer) {
                Panel_setLocation(boxA, 20.0f, 84.0f);
                ComboBox_setPlaceholder(boxA, "Choose backend...");
                ComboBox_addItem(boxA, "Metal (Apple Silicon)");
                ComboBox_addItem(boxA, "Vulkan 1.3");
                ComboBox_addItem(boxA, "Direct3D 12");
                ComboBox_addItem(boxA, "Software Rasterizer");
                ComboBox_setSelectedIndex(boxA, 0);
                ComboBox_onSelect(boxA, onComboSelect, page);
                Panel_add(content, boxA);
                cbSetBoxA(page, boxA);
            }

            Label lB = Label("Typography Preset", ColorRGBA_pack(220u, 234u, 252u, 255u));
            if (lB.pointer) {
                Label_setFont(lB, "Helvetica Neue", 15.0f, true);
                Label_setOffset(lB, 20.0f, 164.0f);
                Panel_addLabel(content, lB);
            }
            ComboBox boxB = ComboBox(320.0f, 38.0f);
            if (boxB.pointer) {
                Panel_setLocation(boxB, 20.0f, 190.0f);
                ComboBox_setPlaceholder(boxB, "Choose font...");
                ComboBox_addItem(boxB, "Helvetica Neue");
                ComboBox_addItem(boxB, "Menlo Monospace");
                ComboBox_addItem(boxB, "SF Pro Display");
                ComboBox_addItem(boxB, "JetBrains Mono");
                ComboBox_onSelect(boxB, onComboSelect, page);
                Panel_add(content, boxB);
                cbSetBoxB(page, boxB);
            }

            Label lC = Label("Scroll Keystone Policy", ColorRGBA_pack(220u, 234u, 252u, 255u));
            if (lC.pointer) {
                Label_setFont(lC, "Helvetica Neue", 15.0f, true);
                Label_setOffset(lC, 20.0f, 340.0f);
                Panel_addLabel(content, lC);
            }
            ComboBox boxC = ComboBox(320.0f, 38.0f);
            if (boxC.pointer) {
                Panel_setLocation(boxC, 20.0f, 366.0f);
                ComboBox_setPlaceholder(boxC, "Choose keystone...");
                ComboBox_addItem(boxC, "SCROLL_KEYSTONE_INERTIA");
                ComboBox_addItem(boxC, "SCROLL_KEYSTONE_STRETCH");
                ComboBox_addItem(boxC, "SCROLL_KEYSTONE_BLIT");
                ComboBox_addItem(boxC, "SCROLL_KEYSTONE_DEADSTOP");
                ComboBox_setSelectedIndex(boxC, 0);
                ComboBox_onSelect(boxC, onComboSelect, page);
                Panel_add(content, boxC);
                cbSetBoxC(page, boxC);
            }
        }
        FlexPanel_add(flow, scroll);
    }

    return page;
}

;;DECONSTRUCT
fn ComboBoxPage_destroy(ComboBoxPage *page)
{
    if (!page)
        return;

    Panel root = cbGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel ComboBoxPage_panel(const ComboBoxPage *page)
{
    return cbGetRoot(page);
}

fn ComboBoxPage_bindFrame(ComboBoxPage *page, Frame frame)
{
    if (!page)
        return;

    cbSetFrame(page, frame);
    if (cbGetBoxA(page).pointer)
        ComboBox_bindFrame(cbGetBoxA(page), frame);
    if (cbGetBoxB(page).pointer)
        ComboBox_bindFrame(cbGetBoxB(page), frame);
    if (cbGetBoxC(page).pointer)
        ComboBox_bindFrame(cbGetBoxC(page), frame);
}
