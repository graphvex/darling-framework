#include "vex.h"
#include "pages/overlays_feedback/overlays_feedback_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: OverlaysFeedbackPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing hover Tooltip, anchored Popover,
 * right-click and button-triggered ContextMenu, ToastStack notifications,
 * Left/Right/Bottom Sheet drawers, Cmd+K CommandPalette, AlertBanner  semantic variants, orbiting Spinners, and shimmering Skeleton cards.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: OverlaysFeedbackPage (test/pages/overlays_feedback/overlays_feedback_page.c)
 * ============================================================================
 * Scrollable column hosting overlay triggers, AlertBanner variants, animated
 * Spinners, and Skeleton loading cards, while safely owning non-child
 * overlay instances destroyed prior to root Panel teardown.
 *
 * --FIELDS-------------------------------
 * private  Panel root               owns Panel tree, 1:1
 * private  FlexPanel flow               borrows vertical FlexPanel child, 1:1
 * private  Frame frame              borrows host Frame, 1:1
 * private  Button tooltipTarget      borrows hover target Button, 1:1
 * private  Button popoverTrigger     borrows Popover trigger Button, 1:1
 * private  Panel contextCard        borrows right-click target Panel, 1:1
 * private  Button contextFallbackBtn borrows click fallback Button, 1:1
 * private  Tooltip tooltip            owns hover Tooltip (non-child), 1:1
 * private  Popover popover            owns Popover (non-child), 1:1
 * private  ContextMenu contextMenu        owns ContextMenu (non-child), 1:1
 * private  ToastStack toastStack         owns ToastStack (non-child), 1:1
 * private  Sheet sheet              owns Sheet drawer (non-child), 1:1
 * private  CommandPalette palette            owns CommandPalette (non-child), 1:1
 * private  Spinner spinners[]         borrows 3 Spinner children, 1:N
 * private  Skeleton skeletons[]        borrows 8 Skeleton children, 1:N
 * private  bool            spinnersActive     attribute, Spinner animation state
 * private  bool            shimmerActive      attribute, Skeleton shimmer state
 * private  Label readout            borrows readout Label child, 1:1
 * private  utf8            readoutBuf[]       formatted readout buffer
 *
 * --CONSTRUCTORS-------------------------
 * public   OverlaysFeedbackPage_3(...)        builds Overlays & Feedback exhibit
 *
 * --FUNCTIONS----------------------------
 * public   OverlaysFeedbackPage_destroy(...)  destroys non-child overlays then root
 * public   OverlaysFeedbackPage_panel(...)    returns root Panel  public   OverlaysFeedbackPage_bindFrame(...) attaches overlays to host Frame  private  ovSyncStatus(...)                  writes status text to readout
 * private  addOvLabel(...)                    adds styled section Label  private  makeOvBtn(...)                     builds compact action Button  private  onTooltipBtnClick(...)             shows Tooltip immediately on click
 * private  onPopoverTrigger(...)              opens Popover anchored to button
 * private  onPopoverCloseClick(...)           closes Popover from interior button
 * private  onPopoverClosed(...)               updates readout when Popover closes
 * private  onContextAction(...)               handles ContextMenu item selection
 * private  onOpenContextMenuBtn(...)          opens ContextMenu at fallback button
 * private  onPushInfoToast(...)               pushes TOAST_INFO card
 * private  onPushSuccessToast(...)            pushes TOAST_SUCCESS card
 * private  onPushWarningToast(...)            pushes TOAST_WARNING card
 * private  onPushErrorToast(...)              pushes TOAST_ERROR card
 * private  onClearToasts(...)                 clears all active Toasts
 * private  onOpenLeftSheet(...)               opens left modal Sheet drawer
 * private  onOpenRightSheet(...)              opens right modal Sheet drawer
 * private  onOpenBottomSheet(...)             opens bottom modal Sheet drawer
 * private  onSheetDismissBtn(...)             closes Sheet from interior button
 * private  onSheetClosed(...)                 updates readout on Sheet close
 * private  onOpenPalette(...)                 opens centered Cmd+K CommandPalette  private  onPaletteCommand(...)              executes CommandPalette selection
 * private  onBannerAction(...)                handles AlertBanner action button
 * private  onBannerDismiss(...)               handles AlertBanner dismissal
 * private  onToggleSpinners(...)              pauses or resumes Spinner dots
 * private  onToggleShimmer(...)               pauses or resumes Skeleton shimmer
 *
 * --GETTERS------------------------------
 * public   OverlaysFeedbackPage_tooltip(...)        borrows Tooltip  public   OverlaysFeedbackPage_popover(...)        borrows Popover  public   OverlaysFeedbackPage_contextMenu(...)    borrows ContextMenu  public   OverlaysFeedbackPage_toastStack(...)     borrows ToastStack  public   OverlaysFeedbackPage_sheet(...)          borrows Sheet  public   OverlaysFeedbackPage_commandPalette(...) borrows CommandPalette  private  ovGetRoot(...)                           borrows root Panel  private  ovGetFrame(...)                          borrows host Frame  private  ovGetTooltipTarget(...)                  borrows tooltipTarget Button  private  ovGetPopoverTrigger(...)                 borrows popoverTrigger Button  private  ovGetContextCard(...)                    borrows contextCard Panel  private  ovGetContextBtn(...)                     borrows contextFallbackBtn Button  private  ovGetTooltip(...)                        borrows Tooltip  private  ovGetPopover(...)                        borrows Popover  private  ovGetContextMenu(...)                    borrows ContextMenu  private  ovGetToastStack(...)                     borrows ToastStack  private  ovGetSheet(...)                          borrows Sheet  private  ovGetPalette(...)                        borrows CommandPalette  private  ovGetSpinner(...)                        borrows Spinner at index
 * private  ovGetSkeleton(...)                       borrows Skeleton at index
 * private  ovGetSpinnersActive(...)                 returns spinnersActive flag
 * private  ovGetShimmerActive(...)                  returns shimmerActive flag
 * private  ovGetReadout(...)                        borrows readout Label  private  ovGetBuf(...)                            borrows readoutBuf
 * private  ovRectX / ovRectY / ovRectH(...)         reads Rect components
 *
 * --SETTERS------------------------------
 * private  ovSetRoot(...)                           stores root Panel  private  ovSetFlow(...)                           stores flow FlexPanel  private  ovSetFrame(...)                          stores host Frame  private  ovSetTooltipTarget(...)                  stores tooltipTarget Button  private  ovSetPopoverTrigger(...)                 stores popoverTrigger Button  private  ovSetContextCard(...)                    stores contextCard Panel  private  ovSetContextBtn(...)                     stores contextFallbackBtn Button  private  ovSetTooltip(...)                        stores Tooltip  private  ovSetPopover(...)                        stores Popover  private  ovSetContextMenu(...)                    stores ContextMenu  private  ovSetToastStack(...)                     stores ToastStack  private  ovSetSheet(...)                          stores Sheet  private  ovSetPalette(...)                        stores CommandPalette  private  ovSetSpinner(...)                        stores Spinner at index
 * private  ovSetSkeleton(...)                       stores Skeleton at index
 * private  ovSetSpinnersActive(...)                 stores spinnersActive flag
 * private  ovSetShimmerActive(...)                  stores shimmerActive flag
 * private  ovSetReadout(...)                        stores readout Label  ============================================================================
 */

;;GETTER
static f32 ovRectX(const Rect *r)
{
    if (!r)
        return 0.0f;

    return (*r).x;
}

;;GETTER
static f32 ovRectY(const Rect *r)
{
    if (!r)
        return 0.0f;

    return (*r).y;
}

;;GETTER
static f32 ovRectH(const Rect *r)
{
    if (!r)
        return 0.0f;

    return (*r).height;
}

;;GETTER
static Panel ovGetRoot(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn ovSetRoot(OverlaysFeedbackPage *p, Panel root)
{
    if (!p)
        return;

    (*p).root = root;
}

;;SETTER
static fn ovSetFlow(OverlaysFeedbackPage *p, FlexPanel flow)
{
    if (!p)
        return;

    (*p).flow = flow;
}

;;GETTER
static Frame ovGetFrame(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Frame_zero();

    return (*p).frame;
}

;;SETTER
static fn ovSetFrame(OverlaysFeedbackPage *p, Frame frame)
{
    if (!p)
        return;

    (*p).frame = frame;
}

;;GETTER
static Button ovGetTooltipTarget(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).tooltipTarget;
}

;;SETTER
static fn ovSetTooltipTarget(OverlaysFeedbackPage *p, Button b)
{
    if (!p)
        return;

    (*p).tooltipTarget = b;
}

;;GETTER
static Button ovGetPopoverTrigger(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).popoverTrigger;
}

;;SETTER
static fn ovSetPopoverTrigger(OverlaysFeedbackPage *p, Button b)
{
    if (!p)
        return;

    (*p).popoverTrigger = b;
}

;;GETTER
static Panel ovGetContextCard(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).contextCard;
}

;;SETTER
static fn ovSetContextCard(OverlaysFeedbackPage *p, Panel card)
{
    if (!p)
        return;

    (*p).contextCard = card;
}

;;GETTER
static Button ovGetContextBtn(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).contextFallbackBtn;
}

;;SETTER
static fn ovSetContextBtn(OverlaysFeedbackPage *p, Button b)
{
    if (!p)
        return;

    (*p).contextFallbackBtn = b;
}

;;GETTER
static Tooltip ovGetTooltip(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Tooltip_zero();

    return (*p).tooltip;
}

;;SETTER
static fn ovSetTooltip(OverlaysFeedbackPage *p, Tooltip tt)
{
    if (!p)
        return;

    (*p).tooltip = tt;
}

;;GETTER
static Popover ovGetPopover(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Popover_zero();

    return (*p).popover;
}

;;SETTER
static fn ovSetPopover(OverlaysFeedbackPage *p, Popover pop)
{
    if (!p)
        return;

    (*p).popover = pop;
}

;;GETTER
static ContextMenu ovGetContextMenu(const OverlaysFeedbackPage *p)
{
    if (!p)
        return ContextMenu_zero();

    return (*p).contextMenu;
}

;;SETTER
static fn ovSetContextMenu(OverlaysFeedbackPage *p, ContextMenu cm)
{
    if (!p)
        return;

    (*p).contextMenu = cm;
}

;;GETTER
static ToastStack ovGetToastStack(const OverlaysFeedbackPage *p)
{
    if (!p)
        return ToastStack_zero();

    return (*p).toastStack;
}

;;SETTER
static fn ovSetToastStack(OverlaysFeedbackPage *p, ToastStack ts)
{
    if (!p)
        return;

    (*p).toastStack = ts;
}

;;GETTER
static Sheet ovGetSheet(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Sheet_zero();

    return (*p).sheet;
}

;;SETTER
static fn ovSetSheet(OverlaysFeedbackPage *p, Sheet s)
{
    if (!p)
        return;

    (*p).sheet = s;
}

;;GETTER
static CommandPalette ovGetPalette(const OverlaysFeedbackPage *p)
{
    if (!p)
        return CommandPalette_zero();

    return (*p).palette;
}

;;SETTER
static fn ovSetPalette(OverlaysFeedbackPage *p, CommandPalette cp)
{
    if (!p)
        return;

    (*p).palette = cp;
}

;;GETTER
static Spinner ovGetSpinner(const OverlaysFeedbackPage *p, u32 idx)
{
    if (!p || idx >= 3u)
        return Spinner_zero();

    return (*p).spinners[idx];
}

;;SETTER
static fn ovSetSpinner(OverlaysFeedbackPage *p, u32 idx, Spinner sp)
{
    if (!p || idx >= 3u)
        return;

    (*p).spinners[idx] = sp;
}

;;GETTER
static Skeleton ovGetSkeleton(const OverlaysFeedbackPage *p, u32 idx)
{
    if (!p || idx >= 8u)
        return Skeleton_zero();

    return (*p).skeletons[idx];
}

;;SETTER
static fn ovSetSkeleton(OverlaysFeedbackPage *p, u32 idx, Skeleton sk)
{
    if (!p || idx >= 8u)
        return;

    (*p).skeletons[idx] = sk;
}

;;GETTER
static bool ovGetSpinnersActive(const OverlaysFeedbackPage *p)
{
    if (!p)
        return false;

    return (*p).spinnersActive;
}

;;SETTER
static fn ovSetSpinnersActive(OverlaysFeedbackPage *p, bool active)
{
    if (!p)
        return;

    (*p).spinnersActive = active;
}

;;GETTER
static bool ovGetShimmerActive(const OverlaysFeedbackPage *p)
{
    if (!p)
        return false;

    return (*p).shimmerActive;
}

;;SETTER
static fn ovSetShimmerActive(OverlaysFeedbackPage *p, bool active)
{
    if (!p)
        return;

    (*p).shimmerActive = active;
}

;;GETTER
static Label ovGetReadout(const OverlaysFeedbackPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn ovSetReadout(OverlaysFeedbackPage *p, Label label)
{
    if (!p)
        return;

    (*p).readout = label;
}

;;GETTER
static utf8 *ovGetBuf(OverlaysFeedbackPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

static fn ovSyncStatus(OverlaysFeedbackPage *p, string msg)
{
    if (!p)
        return;

    Label ro = ovGetReadout(p);
    utf8 *buf = ovGetBuf(p);
    if (ro.pointer && buf) {
        snprintf(buf, 256u, "%s", msg ? msg : "");
        Label_setText(ro, buf);
    }
}

static fn addOvLabel(Panel parent, string text, f32 x, f32 y)
{
    if (!parent.pointer || !text)
        return;

    Label lbl = Label(text, ColorRGBA_pack(190u, 215u, 250u, 255u));
    if (!lbl.pointer)
        return;

    Label_setFont(lbl, "Helvetica Neue", 15.0f, true);
    Label_setOffset(lbl, x, y);
    Panel_addLabel(parent, lbl);
}

static Button makeOvBtn(string label, f32 width, ButtonClickFn cb, any ud)
{
    Button b = Button(label, width, 36.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Helvetica Neue", 13.5f, true);
    Button_onClick(b, cb, ud);
    return b;
}

static fn onTooltipBtnClick([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Tooltip tt = ovGetTooltip(p);
    if (!tt.pointer)
        return;

    if (Tooltip_isOpen(tt)) {
        Tooltip_hide(tt);
        ovSyncStatus(p, "Tooltip hidden (hover target again for 0.35s delay)");
    } else {
        Tooltip_showNow(tt);
        ovSyncStatus(p, "Tooltip shown immediately over target button");
    }
}

static fn onPopoverCloseClick([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Popover pop = ovGetPopover(p);
    if (pop.pointer)
        Popover_close(pop);
}

static fn onPopoverClosed([[maybe_unused]] Popover pop, any ud)
{
    ovSyncStatus((OverlaysFeedbackPage*) ud, "Popover closed (light-dismiss or action)");
}

static fn onPopoverTrigger([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Frame f = ovGetFrame(p);
    Popover pop = ovGetPopover(p);
    Button trig = ovGetPopoverTrigger(p);
    if (!f.pointer || !pop.pointer || !trig.pointer) {
        ovSyncStatus(p, "Frame not bound yet for Popover");
        return;
    }

    if (Popover_isOpen(pop)) {
        Popover_close(pop);
    } else {
        Popover_openFor(pop, f, Button_panel(trig));
        ovSyncStatus(p, "Popover opened anchored to trigger button");
    }
}

static fn onContextAction([[maybe_unused]] Menu m, u32 itemId, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "ContextMenu item triggered: id=%u", itemId);
    ovSyncStatus(p, msg);
}

static fn onOpenContextMenuBtn([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Frame f = ovGetFrame(p);
    ContextMenu cm = ovGetContextMenu(p);
    Button btn = ovGetContextBtn(p);
    if (!f.pointer || !cm.pointer || !btn.pointer) {
        ovSyncStatus(p, "Frame not bound yet for ContextMenu");
        return;
    }

    Rect r = Panel_resolvedRect(Button_panel(btn));
    f32 x = ovRectX(&r);
    f32 y = ovRectY(&r) + ovRectH(&r) + 6.0f;
    ContextMenu_openAt(cm, f, x, y);
    ovSyncStatus(p, "ContextMenu opened from fallback button");
}

static fn pushToastVariant(OverlaysFeedbackPage *p, ToastVariant variant, string title, string body)
{
    ToastStack ts = ovGetToastStack(p);
    if (!ts.pointer)
        return;

    Toast t = ToastStack_push(ts, title, body, variant, 4.5f);
    if (t.pointer) {
        utf8 msg[256];
        snprintf(msg, sizeof(msg), "ToastStack pushed \"%s\" (active=%u)",
                 title ? title : "", ToastStack_count(ts));
        ovSyncStatus(p, msg);
    }
}

static fn onPushInfoToast([[maybe_unused]] Button b, any ud)
{
    pushToastVariant((OverlaysFeedbackPage*) ud, TOAST_INFO,
                     "Asset Indexed", "Glyph atlas cached in ImageArena.");
}

static fn onPushSuccessToast([[maybe_unused]] Button b, any ud)
{
    pushToastVariant((OverlaysFeedbackPage*) ud, TOAST_SUCCESS,
                     "Build Succeeded", "All 4 showcase targets compiled cleanly.");
}

static fn onPushWarningToast([[maybe_unused]] Button b, any ud)
{
    pushToastVariant((OverlaysFeedbackPage*) ud, TOAST_WARNING,
                     "Arena High-Water", "Transient pool reached 78% capacity.");
}

static fn onPushErrorToast([[maybe_unused]] Button b, any ud)
{
    pushToastVariant((OverlaysFeedbackPage*) ud, TOAST_ERROR,
                     "Shader Missing", "Fallback blit pipeline engaged safely.");
}

static fn onClearToasts([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    ToastStack ts = ovGetToastStack(p);
    if (ts.pointer)
        ToastStack_clear(ts);

    ovSyncStatus(p, "ToastStack cleared");
}

static fn openSheetSide(OverlaysFeedbackPage *p, SheetSide side, f32 extent, string title)
{
    Frame f = ovGetFrame(p);
    Sheet s = ovGetSheet(p);
    if (!f.pointer || !s.pointer) {
        ovSyncStatus(p, "Frame not bound yet for Sheet drawer");
        return;
    }

    Sheet_setSide(s, side);
    Sheet_setExtent(s, extent);
    Sheet_setTitle(s, title);
    if (Sheet_open(s, f)) {
        utf8 msg[256];
        snprintf(msg, sizeof(msg), "Opened %s", title ? title : "Sheet");
        ovSyncStatus(p, msg);
    }
}

static fn onOpenLeftSheet([[maybe_unused]] Button b, any ud)
{
    openSheetSide((OverlaysFeedbackPage*) ud, SHEET_LEFT, 340.0f, "Left Navigation Sheet");
}

static fn onOpenRightSheet([[maybe_unused]] Button b, any ud)
{
    openSheetSide((OverlaysFeedbackPage*) ud, SHEET_RIGHT, 380.0f, "Right Inspector Sheet");
}

static fn onOpenBottomSheet([[maybe_unused]] Button b, any ud)
{
    openSheetSide((OverlaysFeedbackPage*) ud, SHEET_BOTTOM, 260.0f, "Bottom Console Sheet");
}

static fn onSheetDismissBtn([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Sheet s = ovGetSheet(p);
    if (s.pointer)
        Sheet_close(s);
}

static fn onSheetClosed([[maybe_unused]] Sheet s, any ud)
{
    ovSyncStatus((OverlaysFeedbackPage*) ud, "Sheet drawer closed");
}

static fn onOpenPalette([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    Frame f = ovGetFrame(p);
    CommandPalette cp = ovGetPalette(p);
    if (!f.pointer || !cp.pointer) {
        ovSyncStatus(p, "Frame not bound yet for CommandPalette");
        return;
    }

    CommandPalette_setQuery(cp, "");
    CommandPalette_open(cp, f);
    ovSyncStatus(p, "CommandPalette opened (type to filter, Enter to execute, Esc to close)");
}

static fn onPaletteCommand([[maybe_unused]] CommandPalette cp, u32 commandId, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    utf8 msg[256];
    snprintf(msg, sizeof(msg), "CommandPalette executed command id=%u", commandId);
    ovSyncStatus(p, msg);
}

static fn onBannerAction([[maybe_unused]] AlertBanner ab, any ud)
{
    ovSyncStatus((OverlaysFeedbackPage*) ud, "AlertBanner action triggered: Re-synced metrics");
}

static fn onBannerDismiss([[maybe_unused]] AlertBanner ab, any ud)
{
    ovSyncStatus((OverlaysFeedbackPage*) ud, "AlertBanner dismissed by user");
}

static fn onToggleSpinners([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    bool next = !ovGetSpinnersActive(p);
    ovSetSpinnersActive(p, next);
    for (u32 i = 0u; i < 3u; i++) {
        Spinner sp = ovGetSpinner(p, i);
        if (sp.pointer)
            Spinner_setSpinning(sp, next);
    }
    ovSyncStatus(p, next ? "Spinners spinning" : "Spinners paused");
}

static fn onToggleShimmer([[maybe_unused]] Button b, any ud)
{
    OverlaysFeedbackPage *p = (OverlaysFeedbackPage*) ud;
    bool next = !ovGetShimmerActive(p);
    ovSetShimmerActive(p, next);
    for (u32 i = 0u; i < 8u; i++) {
        Skeleton sk = ovGetSkeleton(p, i);
        if (sk.pointer)
            Skeleton_setAnimated(sk, next);
    }
    ovSyncStatus(p, next ? "Skeleton shimmer ON" : "Skeleton shimmer PAUSED");
}

static Panel makePopoverBody(OverlaysFeedbackPage *page)
{
    Panel body = Panel(280.0f, 150.0f);
    if (!body.pointer)
        return Panel_zero();

    Panel_setBackground(body, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Label t = Label("Anchored Popover", ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label d = Label("Mounts on Frame_overlay with automatic viewport clamping and outside-click dismissal.",
                     ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (t.pointer) {
        Label_setFont(t, "Helvetica Neue", 16.0f, true);
        Label_setOffset(t, 16.0f, 14.0f);
        Panel_addLabel(body, t);
    }
    if (d.pointer) {
        Label_setFont(d, "Helvetica Neue", 13.0f, false);
        Label_setMaxWidth(d, 248.0f);
        Label_setWrap(d, LABEL_WRAP_WORD);
        Label_setOffset(d, 16.0f, 42.0f);
        Panel_addLabel(body, d);
    }
    Button closeBtn = makeOvBtn("Close Popover", 136.0f, onPopoverCloseClick, page);
    if (closeBtn.pointer) {
        Panel_setLocation(closeBtn, 16.0f, 102.0f);
        Panel_add(body, closeBtn);
    }
    return body;
}

static Panel makeSheetBody(OverlaysFeedbackPage *page)
{
    Panel body = Panel(320.0f, 180.0f);
    if (!body.pointer)
        return Panel_zero();

    Panel_setBackground(body, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Label t = Label("Slide-In Modal Sheet Content", ColorRGBA_pack(240u, 246u, 255u, 255u));
    Label d = Label("Animates along the chosen edge (Left, Right, or Bottom) over a dimmed modal scrim.",
                     ColorRGBA_pack(146u, 174u, 214u, 255u));
    if (t.pointer) {
        Label_setFont(t, "Helvetica Neue", 16.0f, true);
        Label_setOffset(t, 18.0f, 18.0f);
        Panel_addLabel(body, t);
    }
    if (d.pointer) {
        Label_setFont(d, "Helvetica Neue", 13.5f, false);
        Label_setMaxWidth(d, 284.0f);
        Label_setWrap(d, LABEL_WRAP_WORD);
        Label_setOffset(d, 18.0f, 48.0f);
        Panel_addLabel(body, d);
    }
    Button dismiss = makeOvBtn("Dismiss Sheet", 150.0f, onSheetDismissBtn, page);
    if (dismiss.pointer) {
        Panel_setLocation(dismiss, 18.0f, 112.0f);
        Panel_add(body, dismiss);
    }
    return body;
}

;;CONSTRUCTOR
OverlaysFeedbackPage *OverlaysFeedbackPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    OverlaysFeedbackPage *page = (OverlaysFeedbackPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(OverlaysFeedbackPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(OverlaysFeedbackPage));
    ovSetSpinnersActive(page, true);
    ovSetShimmerActive(page, true);

    f32 pageH = height > 1060.0f ? height : 1060.0f;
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
    Panel_setTag(root, "page_overlays_feedback");
    ovSetRoot(page, root);
    ovSetFlow(page, flow);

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
        Label t = Label("Overlays & Feedback",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Tooltip, Popover, ContextMenu, ToastStack, Sheet drawers, CommandPalette, AlertBanner, Spinner & Skeleton",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 38.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel roBar = Panel(innerW, 46.0f);
    if (roBar.pointer) {
        Panel_setRadius(roBar, 5.0f);
        Panel_setBackground(roBar, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(roBar, ColorRGBA_pack(52u, 72u, 110u, 255u), 1.5f);
        Label ro = Label("Hover or click any overlay trigger, push toasts, slide sheets, or open the Cmd+K palette",
                          ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 13.0f);
            Panel_addLabel(roBar, ro);
            ovSetReadout(page, ro);
        }
        FlexPanel_add(flow, roBar);
    }

    Tooltip tt = Tooltip("Hover Tooltip (0.35s delay, auto-flips at viewport edge)", 0.35f);
    if (tt.pointer) {
        Tooltip_setPlacement(tt, TOOLTIP_TOP);
        ovSetTooltip(page, tt);
    }

    Popover pop = Popover(280.0f, 150.0f);
    if (pop.pointer) {
        Popover_setContent(pop, makePopoverBody(page));
        Popover_onClose(pop, onPopoverClosed, page);
        ovSetPopover(page, pop);
    }

    ContextMenu cm = ContextMenu(230.0f);
    if (cm.pointer) {
        ContextMenu_addItem(cm, 1u, "Inspect Element", "Cmd+I", onContextAction, page);
        ContextMenu_addItem(cm, 2u, "Pin Inspector", "Cmd+P", onContextAction, page);
        ContextMenu_setItemChecked(cm, 2u, true);
        ContextMenu_addSeparator(cm);
        ContextMenu_addItem(cm, 3u, "Duplicate Node", "Cmd+D", onContextAction, page);
        ContextMenu_addItem(cm, 4u, "Locked Action", nullptr, onContextAction, page);
        ContextMenu_setItemEnabled(cm, 4u, false);
        ovSetContextMenu(page, cm);
    }

    ToastStack ts = ToastStack(340.0f);
    if (ts.pointer)
        ovSetToastStack(page, ts);

    Sheet sheet = Sheet(SHEET_RIGHT, 380.0f, "Inspector Sheet");
    if (sheet.pointer) {
        Sheet_setContent(sheet, makeSheetBody(page));
        Sheet_onClose(sheet, onSheetClosed, page);
        ovSetSheet(page, sheet);
    }

    CommandPalette cp = CommandPalette(520.0f, 340.0f);
    if (cp.pointer) {
        CommandPalette_addCommand(cp, 101u, "Jump to Text Inputs", "Cmd+1", onPaletteCommand, page);
        CommandPalette_addCommand(cp, 102u, "Push Success Toast", "Cmd+T", onPaletteCommand, page);
        CommandPalette_addCommand(cp, 103u, "Toggle Right Sheet", "Cmd+B", onPaletteCommand, page);
        CommandPalette_addCommand(cp, 104u, "Inspect Memory Arena", "Cmd+M", onPaletteCommand, page);
        CommandPalette_addCommand(cp, 105u, "Switch Theme Tokens", "Cmd+K", onPaletteCommand, page);
        CommandPalette_addCommand(cp, 106u, "Export Frame PNG", "Cmd+E", onPaletteCommand, page);
        ovSetPalette(page, cp);
    }

    Panel ovCard = Panel(innerW, 250.0f);
    if (ovCard.pointer) {
        Panel_setRadius(ovCard, 6.0f);
        Panel_setBackground(ovCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(ovCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addOvLabel(ovCard, "Interactive Overlay Triggers (Tooltip, Popover, ContextMenu, ToastStack, Sheet, Cmd+K)",
                   18.0f, 14.0f);

        FlexPanel row1 = FlexPanel(FLEX_ROW, innerW - 36.0f, 40.0f);
        if (row1.pointer) {
            Panel_setStickiness(row1, true, true, false, false);
            Panel_setPaddingEdges(row1, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(row1, 0.0f, 46.0f);
            Panel_setBackground(row1, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row1, 12.0f);

            Button ttBtn = makeOvBtn("Hover / Click Tooltip", 184.0f, onTooltipBtnClick, page);
            Button popBtn = makeOvBtn("Toggle Popover", 156.0f, onPopoverTrigger, page);
            Button ctxBtn = makeOvBtn("Open Context Menu", 174.0f, onOpenContextMenuBtn, page);
            Button palBtn = makeOvBtn("Open Command Palette (Cmd+K)", 240.0f, onOpenPalette, page);
            if (ttBtn.pointer)
                FlexPanel_add(row1, ttBtn);
            if (popBtn.pointer)
                FlexPanel_add(row1, popBtn);
            if (ctxBtn.pointer)
                FlexPanel_add(row1, ctxBtn);
            if (palBtn.pointer)
                FlexPanel_add(row1, palBtn);
            ovSetTooltipTarget(page, ttBtn);
            ovSetPopoverTrigger(page, popBtn);
            ovSetContextBtn(page, ctxBtn);
            Panel_add(ovCard, row1);
        }

        Panel ctxZone = Panel(260.0f, 134.0f);
        if (ctxZone.pointer) {
            Panel_setLocation(ctxZone, 18.0f, 100.0f);
            Panel_setRadius(ctxZone, 5.0f);
            Panel_setBackground(ctxZone, ColorRGBA_pack(24u, 34u, 54u, 255u));
            Panel_setBorder(ctxZone, ColorRGBA_pack(72u, 110u, 168u, 255u), 1.5f);
            Label czT = Label("Right-Click ContextMenu Zone", ColorRGBA_pack(236u, 243u, 255u, 255u));
            Label czS = Label("Right-click anywhere inside this card (or use button above)",
                               ColorRGBA_pack(146u, 174u, 214u, 255u));
            if (czT.pointer) {
                Label_setFont(czT, "Helvetica Neue", 14.5f, true);
                Label_setOffset(czT, 16.0f, 22.0f);
                Panel_addLabel(ctxZone, czT);
            }
            if (czS.pointer) {
                Label_setFont(czS, "Helvetica Neue", 13.0f, false);
                Label_setMaxWidth(czS, 228.0f);
                Label_setWrap(czS, LABEL_WRAP_WORD);
                Label_setOffset(czS, 16.0f, 52.0f);
                Panel_addLabel(ctxZone, czS);
            }
            Panel_add(ovCard, ctxZone);
            ovSetContextCard(page, ctxZone);
        }

        FlexPanel toastRow = FlexPanel(FLEX_ROW, innerW - 310.0f, 40.0f);
        if (toastRow.pointer) {
            Panel_setStickiness(toastRow, true, true, false, false);
            Panel_setPaddingEdges(toastRow, 0.0f, 18.0f, 0.0f, 294.0f);
            Panel_setLocation(toastRow, 0.0f, 102.0f);
            Panel_setBackground(toastRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(toastRow, 8.0f);
            Button tInfo = makeOvBtn("Info Toast", 94.0f, onPushInfoToast, page);
            Button tOk = makeOvBtn("Success Toast", 114.0f, onPushSuccessToast, page);
            Button tWarn = makeOvBtn("Warn Toast", 104.0f, onPushWarningToast, page);
            Button tErr = makeOvBtn("Error Toast", 102.0f, onPushErrorToast, page);
            Button tClr = makeOvBtn("Clear", 70.0f, onClearToasts, page);
            if (tInfo.pointer)
                FlexPanel_add(toastRow, tInfo);
            if (tOk.pointer)
                FlexPanel_add(toastRow, tOk);
            if (tWarn.pointer)
                FlexPanel_add(toastRow, tWarn);
            if (tErr.pointer)
                FlexPanel_add(toastRow, tErr);
            if (tClr.pointer)
                FlexPanel_add(toastRow, tClr);
            Panel_add(ovCard, toastRow);
        }

        FlexPanel sheetRow = FlexPanel(FLEX_ROW, innerW - 310.0f, 40.0f);
        if (sheetRow.pointer) {
            Panel_setStickiness(sheetRow, true, true, false, false);
            Panel_setPaddingEdges(sheetRow, 0.0f, 18.0f, 0.0f, 294.0f);
            Panel_setLocation(sheetRow, 0.0f, 164.0f);
            Panel_setBackground(sheetRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(sheetRow, 10.0f);
            Button sL = makeOvBtn("Left Sheet", 124.0f, onOpenLeftSheet, page);
            Button sR = makeOvBtn("Right Sheet", 128.0f, onOpenRightSheet, page);
            Button sB = makeOvBtn("Bottom Sheet", 136.0f, onOpenBottomSheet, page);
            if (sL.pointer)
                FlexPanel_add(sheetRow, sL);
            if (sR.pointer)
                FlexPanel_add(sheetRow, sR);
            if (sB.pointer)
                FlexPanel_add(sheetRow, sB);
            Panel_add(ovCard, sheetRow);
        }

        FlexPanel_add(flow, ovCard);
    }

    Panel alertCard = Panel(innerW, 336.0f);
    if (alertCard.pointer) {
        Panel_setRadius(alertCard, 6.0f);
        Panel_setBackground(alertCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(alertCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addOvLabel(alertCard, "AlertBanner Semantic Variants (Info, Success, Warning with Action, Error)",
                   18.0f, 14.0f);

        f32 bw = innerW - 36.0f;
        AlertBanner ab0 = AlertBanner(ALERT_INFO, "Info -- New Layout Diagnostics",
                                       "Per-corner SDF rendering active across all cards.", bw);
        AlertBanner ab1 = AlertBanner(ALERT_SUCCESS, "Success -- Zero Arena Leaks",
                                       "Every allocation verified under Darling_arena().", bw);
        AlertBanner ab2 = AlertBanner(ALERT_WARNING, "Warning -- Frame Budget Tight",
                                       "Shadow pass exceeded 2.1ms; click Retry to re-sample.", bw);
        AlertBanner ab3 = AlertBanner(ALERT_ERROR, "Error -- Missing Texture Fallback",
                                       "Using procedural fallback surface for missing resource.", bw);

        if (ab0.pointer) {
            AlertBanner_setDismissible(ab0, true);
            AlertBanner_onDismiss(ab0, onBannerDismiss, page);
            Panel_setStickiness(AlertBanner_panel(ab0), true, true, false, false);
            Panel_setPaddingEdges(AlertBanner_panel(ab0), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(AlertBanner_panel(ab0), 0.0f, 44.0f);
            Panel_add(alertCard, ab0);
        }
        if (ab1.pointer) {
            Panel_setStickiness(AlertBanner_panel(ab1), true, true, false, false);
            Panel_setPaddingEdges(AlertBanner_panel(ab1), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(AlertBanner_panel(ab1), 0.0f, 114.0f);
            Panel_add(alertCard, ab1);
        }
        if (ab2.pointer) {
            AlertBanner_setAction(ab2, "Retry", onBannerAction, page);
            Panel_setStickiness(AlertBanner_panel(ab2), true, true, false, false);
            Panel_setPaddingEdges(AlertBanner_panel(ab2), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(AlertBanner_panel(ab2), 0.0f, 184.0f);
            Panel_add(alertCard, ab2);
        }
        if (ab3.pointer) {
            Panel_setStickiness(AlertBanner_panel(ab3), true, true, false, false);
            Panel_setPaddingEdges(AlertBanner_panel(ab3), 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(AlertBanner_panel(ab3), 0.0f, 254.0f);
            Panel_add(alertCard, ab3);
        }

        FlexPanel_add(flow, alertCard);
    }

    Panel loadCard = Panel(innerW, 240.0f);
    if (loadCard.pointer) {
        Panel_setRadius(loadCard, 6.0f);
        Panel_setBackground(loadCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(loadCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

        addOvLabel(loadCard, "Animated Spinners & Shimmering Skeleton Loading Cards", 18.0f, 14.0f);

        static const f32 spSizes[3] = { 24.0f, 34.0f, 44.0f };
        static const u32 spCols[3] = { 0x38BDF8FFu, 0x34D399FFu, 0xA78BFAFFu };
        for (u32 i = 0u; i < 3u; i++) {
            Spinner sp = Spinner(spSizes[i]);
            if (sp.pointer) {
                Spinner_setColor(sp, spCols[i]);
                Spinner_setSpeed(sp, 1.0f + (f32) i * 0.35f);
                Panel_setLocation(Spinner_panel(sp), 28.0f + (f32) i * 62.0f, 72.0f - spSizes[i] * 0.5f);
                Panel_add(loadCard, sp);
                ovSetSpinner(page, i, sp);
            }
        }

        Button togSp = makeOvBtn("Toggle Spinners", 160.0f, onToggleSpinners, page);
        Button togSk = makeOvBtn("Toggle Shimmer", 160.0f, onToggleShimmer, page);
        if (togSp.pointer) {
            Panel_setLocation(togSp, 24.0f, 126.0f);
            Panel_add(loadCard, togSp);
        }
        if (togSk.pointer) {
            Panel_setLocation(togSk, 24.0f, 174.0f);
            Panel_add(loadCard, togSk);
        }

        f32 skBaseX = 250.0f;
        f32 cardW = (innerW - skBaseX - 36.0f) * 0.5f;
        u32 skIdx = 0u;
        for (u32 c = 0u; c < 2u; c++) {
            Panel skCard = Panel(cardW, 166.0f);
            if (!skCard.pointer)
                continue;

            f32 cx = skBaseX + (f32) c * (cardW + 16.0f);
            Panel_setLocation(skCard, cx, 50.0f);
            Panel_setRadius(skCard, 5.0f);
            Panel_setBackground(skCard, ColorRGBA_pack(13u, 18u, 30u, 255u));
            Panel_setBorder(skCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.0f);

            Skeleton av = Skeleton(44.0f);
            if (av.pointer) {
                Skeleton_setCircle(av, true);
                Panel_setLocation(Skeleton_panel(av), 16.0f, 16.0f);
                Panel_add(skCard, av);
                ovSetSkeleton(page, skIdx, av);
            }
            skIdx += 1u;

            Skeleton h1 = Skeleton(cardW - 92.0f, 16.0f);
            Skeleton h2 = Skeleton(cardW - 128.0f, 12.0f);
            Skeleton b1 = Skeleton(cardW - 32.0f, 14.0f);
            if (h1.pointer) {
                Panel_setLocation(Skeleton_panel(h1), 74.0f, 20.0f);
                Panel_add(skCard, h1);
                ovSetSkeleton(page, skIdx, h1);
            }
            skIdx += 1u;
            if (h2.pointer) {
                Panel_setLocation(Skeleton_panel(h2), 74.0f, 44.0f);
                Panel_add(skCard, h2);
                ovSetSkeleton(page, skIdx, h2);
            }
            skIdx += 1u;
            if (b1.pointer) {
                Panel_setLocation(Skeleton_panel(b1), 16.0f, 84.0f);
                Panel_add(skCard, b1);
                ovSetSkeleton(page, skIdx, b1);
            }
            skIdx += 1u;

            Skeleton b2 = Skeleton(cardW - 64.0f, 14.0f);
            if (b2.pointer) {
                Panel_setLocation(Skeleton_panel(b2), 16.0f, 112.0f);
                Panel_add(skCard, b2);
            }

            Panel_add(loadCard, skCard);
        }

        FlexPanel_add(flow, loadCard);
    }

    return page;
}

;;DECONSTRUCT
fn OverlaysFeedbackPage_destroy(OverlaysFeedbackPage *page)
{
    if (!page)
        return;

    Tooltip tt = ovGetTooltip(page);
    if (tt.pointer) {
        Tooltip_destroy(&tt);
        ovSetTooltip(page, Tooltip_zero());
    }

    ContextMenu cm = ovGetContextMenu(page);
    if (cm.pointer) {
        ContextMenu_destroy(&cm);
        ovSetContextMenu(page, ContextMenu_zero());
    }

    Popover pop = ovGetPopover(page);
    if (pop.pointer) {
        Popover_destroy(&pop);
        ovSetPopover(page, Popover_zero());
    }

    ToastStack ts = ovGetToastStack(page);
    if (ts.pointer) {
        ToastStack_destroy(&ts);
        ovSetToastStack(page, ToastStack_zero());
    }

    Sheet sheet = ovGetSheet(page);
    if (sheet.pointer) {
        Sheet_destroy(&sheet);
        ovSetSheet(page, Sheet_zero());
    }

    CommandPalette cp = ovGetPalette(page);
    if (cp.pointer) {
        CommandPalette_destroy(&cp);
        ovSetPalette(page, CommandPalette_zero());
    }

    Panel root = ovGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel OverlaysFeedbackPage_panel(const OverlaysFeedbackPage *page)
{
    return ovGetRoot(page);
}

fn OverlaysFeedbackPage_bindFrame(OverlaysFeedbackPage *page, Frame frame)
{
    if (!page)
        return;

    ovSetFrame(page, frame);

    Tooltip tt = ovGetTooltip(page);
    Button ttBtn = ovGetTooltipTarget(page);
    if (tt.pointer) {
        if (frame.pointer && ttBtn.pointer)
            Tooltip_attach(tt, frame, Button_panel(ttBtn));
        else
            Tooltip_detach(tt);
    }

    ContextMenu cm = ovGetContextMenu(page);
    Panel ctxCard = ovGetContextCard(page);
    if (cm.pointer) {
        if (frame.pointer && ctxCard.pointer)
            ContextMenu_attach(cm, frame, ctxCard);
        else
            ContextMenu_detach(cm);
    }

    ToastStack ts = ovGetToastStack(page);
    if (ts.pointer)
        ToastStack_bindFrame(ts, frame);
}

Tooltip OverlaysFeedbackPage_tooltip(const OverlaysFeedbackPage *page)
{
    return ovGetTooltip(page);
}

Popover OverlaysFeedbackPage_popover(const OverlaysFeedbackPage *page)
{
    return ovGetPopover(page);
}

ContextMenu OverlaysFeedbackPage_contextMenu(const OverlaysFeedbackPage *page)
{
    return ovGetContextMenu(page);
}

ToastStack OverlaysFeedbackPage_toastStack(const OverlaysFeedbackPage *page)
{
    return ovGetToastStack(page);
}

Sheet OverlaysFeedbackPage_sheet(const OverlaysFeedbackPage *page)
{
    return ovGetSheet(page);
}

CommandPalette OverlaysFeedbackPage_commandPalette(const OverlaysFeedbackPage *page)
{
    return ovGetPalette(page);
}
