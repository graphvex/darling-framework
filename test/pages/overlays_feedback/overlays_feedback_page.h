#ifndef DARLING_TEST_PAGES_OVERLAYS_FEEDBACK_PAGE_H
#define DARLING_TEST_PAGES_OVERLAYS_FEEDBACK_PAGE_H

/**
 * darling/test/pages/overlays_feedback/overlays_feedback_page.h -- showcase for
 * Tooltip, Popover, ContextMenu, ToastStack, Sheet drawers, CommandPalette,
 * AlertBanner variants, animated Spinners, and shimmering Skeleton cards.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "overlay/tooltip.h"
#include "overlay/popover.h"
#include "overlay/context_menu.h"
#include "overlay/toast.h"
#include "overlay/toast_stack.h"
#include "overlay/sheet.h"
#include "overlay/command_palette.h"
#include "feedback/alert_banner.h"
#include "feedback/spinner.h"
#include "feedback/skeleton.h"

;;CLASSNAME("OverlaysFeedbackPage")

/**
 * State container for the Overlays & Feedback exhibit.
 *
 * Panel *root                  - scrollable root panel
 * FlexPanel *flow              - vertical page flow
 * Frame *frame                 - borrowed host Frame for overlay presentation
 * Button *tooltipTarget        - button with hover Tooltip attached
 * Button *popoverTrigger       - button anchoring Popover popup
 * Panel *contextCard           - right-click ContextMenu target surface
 * Button *contextFallbackBtn   - click fallback button opening ContextMenu
 * Tooltip *tooltip             - owned hover Tooltip overlay (non-child)
 * Popover *popover             - owned click-anchored Popover overlay (non-child)
 * ContextMenu *contextMenu     - owned right-click ContextMenu overlay (non-child)
 * ToastStack *toastStack       - owned ToastStack coordinator (non-child)
 * Sheet *sheet                 - owned slide-in modal Sheet drawer (non-child)
 * CommandPalette *palette      - owned Cmd+K CommandPalette modal (non-child)
 * Spinner *spinners[]          - three animated Spinner children
 * Skeleton *skeletons[]        - animated Skeleton placeholder bars and avatars
 * bool spinnersActive          - whether Spinners are currently spinning
 * bool shimmerActive           - whether Skeleton shimmer is active
 * Label *readout               - live overlay and feedback status readout
 * utf8 readoutBuf[]            - formatted readout string buffer
 */
typedef struct OverlaysFeedbackPage {
    Panel *root;
    FlexPanel *flow;
    Frame *frame;
    Button *tooltipTarget;
    Button *popoverTrigger;
    Panel *contextCard;
    Button *contextFallbackBtn;
    Tooltip *tooltip;
    Popover *popover;
    ContextMenu *contextMenu;
    ToastStack *toastStack;
    Sheet *sheet;
    CommandPalette *palette;
    Spinner *spinners[3];
    Skeleton *skeletons[8];
    bool spinnersActive;
    bool shimmerActive;
    Label *readout;
    utf8 readoutBuf[256];
} OverlaysFeedbackPage;

/**
 * Constructs the Overlays & Feedback showcase exhibit.
 * @param theme  shared DemoTheme assets and atlases
 * @param width  initial page width in logical pixels
 * @param height initial page height in logical pixels
 * @return newly allocated OverlaysFeedbackPage, or nullptr on failure
 */
OverlaysFeedbackPage *OverlaysFeedbackPage_3(const DemoTheme *theme, f32 width, f32 height);
#define OverlaysFeedbackPage(theme, w, h) OverlaysFeedbackPage_3((theme), (w), (h))

/**
 * Destroys owned non-child overlays first, then page wrapper and root Panel.
 * @param page page instance to destroy
 */
fn OverlaysFeedbackPage_destroy(OverlaysFeedbackPage *page);

/**
 * Returns the root Panel of the exhibit.
 * @param page page instance
 * @return root Panel pointer, or nullptr if page is nullptr
 */
Panel *OverlaysFeedbackPage_panel(const OverlaysFeedbackPage *page);

/**
 * Binds the host Frame to Tooltip, ContextMenu, ToastStack, Sheet, and
 * CommandPalette.
 * @param page  page instance
 * @param frame host Frame pointer (or nullptr to detach)
 */
fn OverlaysFeedbackPage_bindFrame(OverlaysFeedbackPage *page, Frame *frame);

/**
 * Returns the owned Tooltip overlay.
 * @param page page instance
 * @return Tooltip pointer, or nullptr if page is nullptr
 */
Tooltip *OverlaysFeedbackPage_tooltip(const OverlaysFeedbackPage *page);

/**
 * Returns the owned Popover overlay.
 * @param page page instance
 * @return Popover pointer, or nullptr if page is nullptr
 */
Popover *OverlaysFeedbackPage_popover(const OverlaysFeedbackPage *page);

/**
 * Returns the owned ContextMenu overlay.
 * @param page page instance
 * @return ContextMenu pointer, or nullptr if page is nullptr
 */
ContextMenu *OverlaysFeedbackPage_contextMenu(const OverlaysFeedbackPage *page);

/**
 * Returns the owned ToastStack coordinator.
 * @param page page instance
 * @return ToastStack pointer, or nullptr if page is nullptr
 */
ToastStack *OverlaysFeedbackPage_toastStack(const OverlaysFeedbackPage *page);

/**
 * Returns the owned modal Sheet drawer.
 * @param page page instance
 * @return Sheet pointer, or nullptr if page is nullptr
 */
Sheet *OverlaysFeedbackPage_sheet(const OverlaysFeedbackPage *page);

/**
 * Returns the owned Cmd+K CommandPalette overlay.
 * @param page page instance
 * @return CommandPalette pointer, or nullptr if page is nullptr
 */
CommandPalette *OverlaysFeedbackPage_commandPalette(const OverlaysFeedbackPage *page);

#endif
