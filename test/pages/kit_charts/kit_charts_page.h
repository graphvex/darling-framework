#ifndef DARLING_TEST_PAGES_KIT_CHARTS_PAGE_H
#define DARLING_TEST_PAGES_KIT_CHARTS_PAGE_H

/**
 * darling/test/pages/kit_charts/kit_charts_page.h -- showcase for UI Kit
 * primitives (Badge, Pill, Chip, Avatar, Kbd, StatCard, Separator,
 * Breadcrumb, Pagination), collapsible containers (Accordion, SectionPanel),
 * RichLabel, vector Canvas, multi-mode Plot, and Theme token strips.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/accordion.h"
#include "panel/section_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "label/kbd.h"
#include "label/rich_label.h"
#include "kit/badge.h"
#include "kit/pill.h"
#include "kit/chip.h"
#include "kit/avatar.h"
#include "kit/stat_card.h"
#include "kit/separator.h"
#include "kit/breadcrumb.h"
#include "kit/pagination.h"
#include "canvas/canvas.h"
#include "graph/plot.h"
#include "theme/theme.h"

;;CLASSNAME("KitChartsPage")

/**
 * State container for the UI Kit, Rich Text & Charts exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Chip *chips[]        - interactive removable filter chips
 * Breadcrumb *bc       - hierarchical navigation breadcrumb bar
 * Pagination *pg       - page navigation bar
 * Accordion *accordion - multi-section disclosure accordion
 * SectionPanel *sec    - collapsible diagnostic section card
 * RichLabel *richLabel - multi-span inline rich text widget
 * Canvas *canvas       - retained 2D vector drawing canvas
 * Plot *plot           - multi-mode line/bar/area/sparkline chart
 * Label *readout       - live interaction readout label
 * utf8 readoutBuf[]    - formatted readout string buffer
 */
typedef struct KitChartsPage {
    Panel *root;
    FlexPanel *flow;
    Chip *chips[4];
    Breadcrumb *bc;
    Pagination *pg;
    Accordion *accordion;
    SectionPanel *sec;
    RichLabel *richLabel;
    Canvas *canvas;
    Plot *plot;
    Label *readout;
    utf8 readoutBuf[256];
} KitChartsPage;

/**
 * Constructs the UI Kit, Rich Text & Charts showcase exhibit.
 * @param theme  shared DemoTheme assets and atlases
 * @param width  initial page width in logical pixels
 * @param height initial page height in logical pixels
 * @return newly allocated KitChartsPage, or nullptr on failure
 */
KitChartsPage *KitChartsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define KitChartsPage(theme, w, h) KitChartsPage_3((theme), (w), (h))

/**
 * Destroys the KitChartsPage wrapper and unmounted root panel tree.
 * @param page page instance to destroy
 */
fn KitChartsPage_destroy(KitChartsPage *page);

/**
 * Returns the root Panel of the exhibit.
 * @param page page instance
 * @return root Panel pointer, or nullptr if page is nullptr
 */
Panel *KitChartsPage_panel(const KitChartsPage *page);

/**
 * Returns the interactive multi-mode Plot widget.
 * @param page page instance
 * @return Plot pointer, or nullptr if page is nullptr
 */
Plot *KitChartsPage_plot(const KitChartsPage *page);

/**
 * Returns the interactive multi-span RichLabel widget.
 * @param page page instance
 * @return RichLabel pointer, or nullptr if page is nullptr
 */
RichLabel *KitChartsPage_richLabel(const KitChartsPage *page);

#endif
