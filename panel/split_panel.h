#ifndef DARLING_PANEL_SPLIT_PANEL_H
#define DARLING_PANEL_SPLIT_PANEL_H

/**
 * darling/panel/split_panel.h -- composable N-pane split container inheriting
 * ContentPanel (and Panel at offset 0).
 *
 * Replaces LayoutPanel string grammars with direct nested SplitPanel trees:
 *   - SPLIT_ROW    : panes arranged left-to-right [0 | 1 | 2 ...]
 *   - SPLIT_COLUMN : panes arranged top-to-bottom [0 / 1 / 2 ...]
 *
 * Per-pane controls:
 *   - SplitPanel_setAnchor(sp, idx, true)    : pane keeps fixed top-left pixel
 *                                              size on window resize (clips if
 *                                              window shrinks smaller).
 *   - SplitPanel_setResizable(sp, idx, flag) : non-resizable panes slide rigidly
 *                                              between nearest resizable panes
 *                                              with slack; dividers lock at
 *                                              limits with zero gaps.
 *   - SplitPanel_setDividerRatio(sp, i, r)   : positions divider i in (0, 1)
 *                                              across the flexible span.
 */

#include "vex.h"
#include "panel/panel.h"

#define SPLIT_PANEL_MAX_PANES 16u

;;CLASSNAME("SplitOrientation")

/**
 * Primary pane flow orientation for a SplitPanel.
 *
 * SPLIT_ROW    - panes placed left-to-right with vertical divider bars
 * SPLIT_COLUMN - panes placed top-to-bottom with horizontal divider bars
 */
typedef enum SplitOrientation {
    SPLIT_ROW    = 0,
    SPLIT_COLUMN = 1
} SplitOrientation;

;;CLASSNAME("SplitPanel")

typedef struct SplitPanel SplitPanel;

/**
 * Interactive draggable divider handle state for one split seam in SplitPanel.
 *
 * SplitPanel *owner - owning SplitPanel container
 * Panel *handle     - draggable divider Panel child
 * u32 dividerIndex  - seam index between pane[dividerIndex] and pane[dividerIndex + 1]
 * bool active       - true when this divider is placed in the current layout
 */
typedef struct SplitDivider {
    SplitPanel *owner;
    Panel *handle;
    u32 dividerIndex;
    bool active;
} SplitDivider;

SplitPanel *SplitPanel_0();
SplitPanel *SplitPanel_1(SplitOrientation orientation);
SplitPanel *SplitPanel_3(SplitOrientation orientation, f32 width, f32 height);
#define SplitPanel(...) CONSTRUCTOR_DISPATCH(SplitPanel, __VA_ARGS__)
fn SplitPanel_destroy(SplitPanel *split);

Panel *SplitPanel_panel(const SplitPanel *split);
ContentPanel *SplitPanel_contentPanel(const SplitPanel *split);

fn SplitPanel_setOrientation(SplitPanel *split, SplitOrientation orientation);
SplitOrientation SplitPanel_orientation(const SplitPanel *split);

bool SplitPanel_addPanel(SplitPanel *split, Panel *child);
bool SplitPanel_setPanePanel(SplitPanel *split, u32 index, Panel *child);
bool SplitPanel_removePanel(SplitPanel *split, Panel *child);
bool SplitPanel_removeAt(SplitPanel *split, u32 index);
#define SplitPanel_add(split, panelLike) \
    SplitPanel_addPanel((split), Panel_as(panelLike))
#define SplitPanel_setPane(split, index, panelLike) \
    SplitPanel_setPanePanel((split), (index), Panel_as(panelLike))
#define SplitPanel_remove(split, panelLike) \
    SplitPanel_removePanel((split), Panel_as(panelLike))
u32 SplitPanel_paneCount(const SplitPanel *split);
Panel *SplitPanel_pane(const SplitPanel *split, u32 index);

bool SplitPanel_setAnchor(SplitPanel *split, u32 index, bool anchored);
bool SplitPanel_isAnchored(const SplitPanel *split, u32 index);
bool SplitPanel_setFixedSize(SplitPanel *split, u32 index, f32 sizePx);
f32 SplitPanel_fixedSize(const SplitPanel *split, u32 index);

bool SplitPanel_setResizable(SplitPanel *split, u32 index, bool resizable);
bool SplitPanel_isResizable(const SplitPanel *split, u32 index);

bool SplitPanel_setDividerRatio(SplitPanel *split, u32 dividerIndex, f32 ratio);
bool SplitPanel_setDividerRatios(SplitPanel *split, const f32 *ratios, u32 count);
f32 SplitPanel_dividerRatio(const SplitPanel *split, u32 dividerIndex);

fn SplitPanel_setGap(SplitPanel *split, f32 gap);
fn SplitPanel_setPadding(SplitPanel *split, f32 padX, f32 padY);
fn SplitPanel_setMinPaneSize(SplitPanel *split, f32 minSize);
f32 SplitPanel_minPaneSize(const SplitPanel *split);
fn SplitPanel_setDividersEnabled(SplitPanel *split, bool enabled);
bool SplitPanel_dividersEnabled(const SplitPanel *split);
fn SplitPanel_setDividerThickness(SplitPanel *split, f32 thickness);
f32 SplitPanel_dividerThickness(const SplitPanel *split);
fn SplitPanel_setDividerColor(SplitPanel *split, u32 normalRGBA, u32 hoverRGBA);
u32 SplitPanel_dividerCount(const SplitPanel *split);
Panel *SplitPanel_divider(const SplitPanel *split, u32 index);
fn SplitPanel_layout(SplitPanel *split);

#endif
