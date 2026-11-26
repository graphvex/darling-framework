#ifndef DARLING_TEST_PAGES_LAYOUT_PAGE_H
#define DARLING_TEST_PAGES_LAYOUT_PAGE_H

/**
 * darling/test/pages/layout/layout_page.h -- interactive LayoutPanel Grammar
 * Studio showcasing grammar presets, live LayoutPanel_splitSlot horizontal and
 * vertical splitting, pane selection, anchor locking, and draggable dividers.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/layout_panel.h"
#include "button/button.h"
#include "label/label.h"

#define LAYOUT_PAGE_MAX_SLOTS 24u

;;CLASSNAME("LayoutPage")

typedef struct LayoutPage LayoutPage;

/**
 * Per-slot click binding selecting a LayoutPanel pane as the active split target.
 *
 * LayoutPage *page - owning LayoutPage
 * u32 slotId       - grammar slot index bound to this pane
 */
typedef struct LayoutSlotBind {
    LayoutPage *page;
    u32 slotId;
} LayoutSlotBind;

/**
 * State container for the LayoutPanel Grammar Studio exhibit.
 *
 * Panel *root                        - scrollable root panel
 * FlexPanel *flow                    - vertical page flow
 * LayoutPanel *studio                - interactive grammar LayoutPanel
 * Label *grammarReadout              - live grammar + active slot readout
 * Button *anchorBtn                  - left-anchor toggle button
 * Panel *slotPanes[]                 - mounted pane Panels indexed by slotId
 * LayoutSlotBind binds[]             - click bindings per slot
 * u32 selectedSlot                   - currently selected leaf slot for splitting
 * bool leftAnchored                  - whether slot 1 is anchored in studio
 * utf8 readoutBuf[]                  - formatted grammar readout buffer
 * utf8 slotTitleBufs[][]             - persistent title strings per slot
 */
struct LayoutPage {
    Panel *root;
    FlexPanel *flow;
    LayoutPanel *studio;
    Label *grammarReadout;
    Button *anchorBtn;
    Panel *slotPanes[LAYOUT_PAGE_MAX_SLOTS];
    LayoutSlotBind binds[LAYOUT_PAGE_MAX_SLOTS];
    u32 selectedSlot;
    u32 nextSlot;
    bool leftAnchored;
    utf8 readoutBuf[200];
    utf8 slotTitleBufs[LAYOUT_PAGE_MAX_SLOTS][40];
};

LayoutPage *LayoutPage_3(const DemoTheme *theme, f32 width, f32 height);
#define LayoutPage(theme, w, h) LayoutPage_3((theme), (w), (h))
fn LayoutPage_destroy(LayoutPage *page);
Panel *LayoutPage_panel(const LayoutPage *page);
LayoutPanel *LayoutPage_studio(const LayoutPage *page);
bool LayoutPage_splitActive(LayoutPage *page, bool vertical);

#endif
