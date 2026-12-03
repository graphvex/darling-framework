/**
 * darling/test/pages/events/events_page.c -- demonstrates darling pointer events:
 * hover feedback, click counter, hold & release live timer, and wide drag arena.
 */

#include "vex.h"
#include "pages/events/events_page.h"
#include "panel/grid_panel.h"
#include "panel/flex_panel.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: EventsPage
 * ============================================================================
 * Interactive Hit_resolve showcase featuring a 3-column top sensor strip
 * (Hover Sensor Pad, Click Counter, Hold & Release Timer) and a wide lower
 * clipped Drag Arena with live coordinate telemetry.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: EventsPage (test/pages/events/events_page.c)
 * ============================================================================
 *
 * --CONSTRUCTORS-------------------------
 * public   EventsPage_3(...)             builds top 3-col sensors + wide drag arena
 * public   EventsPage_destroy(...)       releases EventsPage wrapper
 *
 * --FUNCTIONS----------------------------
 * public   EventsPage_panel(...)         returns root Panel 
 * public   EventsPage_dragCard(...)      returns draggable CardPanel base Panel 
 * public   EventsPage_clickButtonPanel() returns Click Me Button base Panel 
 * public   EventsPage_resetButtonPanel() returns Reset Button base Panel 
 * public   EventsPage_clickCount(...)    returns current click count
 * private  eventsUpdateHover(...)        updates hover status label
 * private  eventsUpdateClicks(...)       updates click counter label
 * private  eventsUpdateHold(...)         updates hold & release status label
 * private  eventsUpdateDrag(...)         updates drag coordinates label
 * ============================================================================
 */

;;GETTER
static Panel eventsGetRoot(const EventsPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn eventsSetRoot(EventsPage *p, Panel r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn eventsSetHoverPad(EventsPage *p, Panel pad)
{
    if (p)
        (*p).hoverPad = pad;
}
;;GETTER
static Label eventsGetHoverStatus(const EventsPage *p)
{
    return p ? (*p).hoverStatus : Label_zero();
}
;;SETTER
static fn eventsSetHoverStatus(EventsPage *p, Label l)
{
    if (p)
        (*p).hoverStatus = l;
}
;;GETTER
static Label eventsGetClickStatus(const EventsPage *p)
{
    return p ? (*p).clickStatus : Label_zero();
}
;;SETTER
static fn eventsSetClickStatus(EventsPage *p, Label l)
{
    if (p)
        (*p).clickStatus = l;
}
;;GETTER
static Button eventsGetClickBtn(const EventsPage *p)
{
    return p ? (*p).clickBtn : Button_zero();
}
;;SETTER
static fn eventsSetClickBtn(EventsPage *p, Button b)
{
    if (p)
        (*p).clickBtn = b;
}
;;GETTER
static Button eventsGetResetBtn(const EventsPage *p)
{
    return p ? (*p).resetBtn : Button_zero();
}
;;SETTER
static fn eventsSetResetBtn(EventsPage *p, Button b)
{
    if (p)
        (*p).resetBtn = b;
}
;;SETTER
static fn eventsSetHoldPad(EventsPage *p, Panel pad)
{
    if (p)
        (*p).holdPad = pad;
}
;;GETTER
static Label eventsGetHoldStatus(const EventsPage *p)
{
    return p ? (*p).holdStatus : Label_zero();
}
;;SETTER
static fn eventsSetHoldStatus(EventsPage *p, Label l)
{
    if (p)
        (*p).holdStatus = l;
}
;;SETTER
static fn eventsSetDragArena(EventsPage *p, Panel a)
{
    if (p)
        (*p).dragArena = a;
}
;;GETTER
static CardPanel eventsGetDragCard(const EventsPage *p)
{
    return p ? (*p).dragCard : CardPanel_zero();
}
;;SETTER
static fn eventsSetDragCard(EventsPage *p, CardPanel c)
{
    if (p)
        (*p).dragCard = c;
}
;;GETTER
static Label eventsGetDragStatus(const EventsPage *p)
{
    return p ? (*p).dragStatus : Label_zero();
}
;;SETTER
static fn eventsSetDragStatus(EventsPage *p, Label l)
{
    if (p)
        (*p).dragStatus = l;
}
;;GETTER
static u32 eventsGetClicks(const EventsPage *p)
{
    return p ? (*p).clicks : 0u;
}
;;SETTER
static fn eventsSetClicks(EventsPage *p, u32 c)
{
    if (p)
        (*p).clicks = c;
}
;;GETTER
static u32 eventsGetHoverCount(const EventsPage *p)
{
    return p ? (*p).hoverCount : 0u;
}
;;SETTER
static fn eventsSetHoverCount(EventsPage *p, u32 c)
{
    if (p)
        (*p).hoverCount = c;
}
;;GETTER
static u32 eventsGetReleaseCount(const EventsPage *p)
{
    return p ? (*p).releaseCount : 0u;
}
;;SETTER
static fn eventsSetReleaseCount(EventsPage *p, u32 c)
{
    if (p)
        (*p).releaseCount = c;
}
;;GETTER
static bool eventsGetHolding(const EventsPage *p)
{
    return p ? (*p).holding : false;
}
;;SETTER
static fn eventsSetHolding(EventsPage *p, bool h)
{
    if (p)
        (*p).holding = h;
}
;;GETTER
static f32 eventsGetHoldSeconds(const EventsPage *p)
{
    return p ? (*p).holdSeconds : 0.0f;
}
;;SETTER
static fn eventsSetHoldSeconds(EventsPage *p, f32 s)
{
    if (p)
        (*p).holdSeconds = s;
}
;;GETTER
static f32 eventsGetLastReleaseX(const EventsPage *p)
{
    return p ? (*p).lastReleaseX : 0.0f;
}
;;GETTER
static f32 eventsGetLastReleaseY(const EventsPage *p)
{
    return p ? (*p).lastReleaseY : 0.0f;
}
;;SETTER
static fn eventsSetLastRelease(EventsPage *p, f32 x, f32 y) {
    if (!p)
        return;
    (*p).lastReleaseX = x;
    (*p).lastReleaseY = y;
}
;;GETTER
static utf8 *eventsGetHoverText(EventsPage *p)
{
    return p ? (*p).hoverText : nullptr;
}
;;GETTER
static utf8 *eventsGetClickText(EventsPage *p)
{
    return p ? (*p).clickText : nullptr;
}
;;GETTER
static utf8 *eventsGetHoldText(EventsPage *p)
{
    return p ? (*p).holdText : nullptr;
}
;;GETTER
static utf8 *eventsGetDragText(EventsPage *p)
{
    return p ? (*p).dragText : nullptr;
}
;;GETTER
static TextAtlas eventsThemeTitle(const DemoTheme *t)
{
    if (t)
        return (*t).titleAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}
;;GETTER
static TextAtlas eventsThemeBody(const DemoTheme *t)
{
    if (t)
        return (*t).bodyAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}
;;GETTER
static TextAtlas eventsThemeSmall(const DemoTheme *t)
{
    if (t)
        return (*t).smallAtlas;
    TextAtlas z;
    memset(&z, 0, sizeof(z));
    return z;
}

static fn eventsUpdateHover(EventsPage *page, bool hovered)
{
    Label hs = eventsGetHoverStatus(page);
    utf8 *buf = eventsGetHoverText(page);
    if (!hs.pointer || !buf)
        return;

    if (hovered)
        eventsSetHoverCount(page, eventsGetHoverCount(page) + 1u);

    snprintf(buf, 64u,
             "State: %s  (entries: %u)",
             hovered ? "HOVERED" : "idle",
             eventsGetHoverCount(page));
    Label_setText(hs, (string) buf);
    Label_setColor(hs,
                   hovered ? ColorRGBA_pack(134u, 239u, 172u, 255u)
                           : ColorRGBA_pack(125u, 211u, 252u, 255u));
}

static fn eventsUpdateClicks(EventsPage *page)
{
    Label cs = eventsGetClickStatus(page);
    utf8 *buf = eventsGetClickText(page);
    if (!cs.pointer || !buf)
        return;

    snprintf(buf, 32u, "Clicks: %u", eventsGetClicks(page));
    Label_setText(cs, (string) buf);
}

static fn eventsUpdateHold(EventsPage *page)
{
    Label hs = eventsGetHoldStatus(page);
    utf8 *buf = eventsGetHoldText(page);
    if (!hs.pointer || !buf)
        return;

    snprintf(buf, 96u,
             "%s %.2fs\nReleases: %u (%.0f, %.0f)",
             eventsGetHolding(page) ? "HOLDING:" : "Last hold:",
             (d64) eventsGetHoldSeconds(page),
             eventsGetReleaseCount(page),
             (d64) eventsGetLastReleaseX(page),
             (d64) eventsGetLastReleaseY(page));
    Label_setText(hs, (string) buf);
}

static fn eventsUpdateDrag(EventsPage *page)
{
    Label ds = eventsGetDragStatus(page);
    CardPanel dc = eventsGetDragCard(page);
    utf8 *buf = eventsGetDragText(page);
    if (!ds.pointer || !dc.pointer || !buf)
        return;

    f32 ox = Panel_locationX(dc);
    f32 oy = Panel_locationY(dc);
    snprintf(buf, 96u,
             "Card Offset: (%.0f, %.0f)  -- drag anywhere inside this arena",
             (d64) ox, (d64) oy);
    Label_setText(ds, (string) buf);
}

static fn onHoverPad(Panel panel, bool hovered, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel.pointer)
        return;

    eventsUpdateHover(page, hovered);
    Panel_setBackgroundColor(panel,
                             hovered ? 26u : 18u,
                             hovered ? 42u : 25u,
                             hovered ? 68u : 40u,
                             255u);
}

static fn onClickMe([[maybe_unused]] Button btn, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsSetClicks(page, eventsGetClicks(page) + 1u);
    eventsUpdateClicks(page);
}

static fn onResetClicks([[maybe_unused]] Button btn, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsSetClicks(page, 0u);
    eventsSetHoverCount(page, 0u);
    eventsSetReleaseCount(page, 0u);
    eventsSetHoldSeconds(page, 0.0f);
    eventsSetHolding(page, false);
    eventsUpdateClicks(page);
    eventsUpdateHover(page, false);
    eventsUpdateHold(page);
    CardPanel dc = eventsGetDragCard(page);
    if (dc.pointer) {
        Panel_setLocation(dc, 28.0f, 56.0f);
        eventsUpdateDrag(page);
    }
}

static fn onHoldPress(Panel panel, [[maybe_unused]] f32 localX, [[maybe_unused]] f32 localY, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel.pointer)
        return;

    eventsSetHolding(page, true);
    eventsSetHoldSeconds(page, 0.0f);
    Panel_setBackgroundColor(panel, 44u, 28u, 68u, 255u);
    Panel_setBorderColor(panel, 192u, 132u, 252u, 255u);
    eventsUpdateHold(page);
}

static fn onHoldRelease(Panel panel, f32 localX, f32 localY, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel.pointer)
        return;

    eventsSetHolding(page, false);
    eventsSetReleaseCount(page, eventsGetReleaseCount(page) + 1u);
    eventsSetLastRelease(page, localX, localY);
    Panel_setBackgroundColor(panel, 18u, 25u, 40u, 255u);
    Panel_setBorderColor(panel, 139u, 92u, 246u, 255u);
    eventsUpdateHold(page);
}

static bool onHoldTick([[maybe_unused]] Panel panel, f32 dtSeconds, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !eventsGetHolding(page))
        return false;

    eventsSetHoldSeconds(page, eventsGetHoldSeconds(page) + dtSeconds);
    eventsUpdateHold(page);
    return true;
}

static fn onCardDrag([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dx, [[maybe_unused]] f32 dy, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsUpdateDrag(page);
}

;;GETTER
static Label eventsGetKeyBadge(const EventsPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).keyEventBadge;
}

;;SETTER
static fn eventsSetKeyBadge(EventsPage *p, Label l)
{
    if (!p)
        return;

    (*p).keyEventBadge = l;
}

;;GETTER
static Label eventsGetKeyStats(const EventsPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).keyEventStats;
}

;;SETTER
static fn eventsSetKeyStats(EventsPage *p, Label l)
{
    if (!p)
        return;

    (*p).keyEventStats = l;
}

;;GETTER
static KeyOverlayPanel *eventsGetKeyOverlay(const EventsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).keyOverlay;
}

;;SETTER
static fn eventsSetKeyOverlay(EventsPage *p, KeyOverlayPanel *ko)
{
    if (!p)
        return;

    (*p).keyOverlay = ko;
}

;;GETTER
static bool eventsGetKeyEventBound(const EventsPage *p)
{
    if (!p)
        return false;

    return (*p).keyEventBound;
}

;;SETTER
static fn eventsSetKeyEventBound(EventsPage *p, bool bound)
{
    if (!p)
        return;

    (*p).keyEventBound = bound;
}

;;GETTER
static utf8 *eventsGetKeyBadgeBuf(EventsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).keyBadgeText;
}

;;GETTER
static utf8 *eventsGetKeyStatsBuf(EventsPage *p)
{
    if (!p)
        return nullptr;

    return (*p).keyStatsText;
}

;;GETTER
static u32 eventsGetKeyPresses(const EventsPage *p)
{
    if (!p)
        return 0u;

    return (*p).keyPressCount;
}

;;GETTER
static u32 eventsGetKeyDoubles(const EventsPage *p)
{
    if (!p)
        return 0u;

    return (*p).keyDoubleCount;
}

;;GETTER
static u32 eventsGetKeyTriples(const EventsPage *p)
{
    if (!p)
        return 0u;

    return (*p).keyTripleCount;
}

;;GETTER
static u32 eventsGetKeyHolds(const EventsPage *p)
{
    if (!p)
        return 0u;

    return (*p).keyHoldCount;
}

;;GETTER
static u32 eventsGetKeyReleases(const EventsPage *p)
{
    if (!p)
        return 0u;

    return (*p).keyReleaseCount;
}

;;SETTER
static fn eventsBumpKeyKind(EventsPage *p, KeyEventKind kind)
{
    if (!p)
        return;

    if (kind == KEY_EVENT_PRESS)
        (*p).keyPressCount = eventsGetKeyPresses(p) + 1u;
    else if (kind == KEY_EVENT_DOUBLE_CLICK)
        (*p).keyDoubleCount = eventsGetKeyDoubles(p) + 1u;
    else if (kind == KEY_EVENT_TRIPLE_CLICK)
        (*p).keyTripleCount = eventsGetKeyTriples(p) + 1u;
    else if (kind == KEY_EVENT_HOLD)
        (*p).keyHoldCount = eventsGetKeyHolds(p) + 1u;
    else if (kind == KEY_EVENT_RELEASE)
        (*p).keyReleaseCount = eventsGetKeyReleases(p) + 1u;
}

;;SETTER
static fn eventsResetKeyCounts(EventsPage *p)
{
    if (!p)
        return;

    (*p).keyPressCount = 0u;
    (*p).keyDoubleCount = 0u;
    (*p).keyTripleCount = 0u;
    (*p).keyHoldCount = 0u;
    (*p).keyReleaseCount = 0u;
}

;;GETTER
static i32 keyEvCode(const KeyEvent *ev)
{
    if (!ev)
        return -1;

    return (*ev).keyCode;
}

;;GETTER
static KeyEventKind keyEvKind(const KeyEvent *ev)
{
    if (!ev)
        return KEY_EVENT_PRESS;

    return (*ev).kind;
}

;;GETTER
static u32 keyEvClicks(const KeyEvent *ev)
{
    if (!ev)
        return 0u;

    return (*ev).clickCount;
}

;;GETTER
static u64 keyEvHoldNs(const KeyEvent *ev)
{
    if (!ev)
        return 0ULL;

    return (*ev).holdDurationNs;
}

static string keyEventKindName(KeyEventKind kind)
{
    if (kind == KEY_EVENT_PRESS)
        return "PRESS";
    if (kind == KEY_EVENT_DOUBLE_CLICK)
        return "DOUBLE-CLICK";
    if (kind == KEY_EVENT_TRIPLE_CLICK)
        return "TRIPLE-CLICK";
    if (kind == KEY_EVENT_HOLD)
        return "HOLD";
    if (kind == KEY_EVENT_RELEASE)
        return "RELEASE";
    return "UNKNOWN";
}

static fn eventsSyncKeyLabels(EventsPage *page, string lastLine)
{
    if (!page)
        return;

    Label badge = eventsGetKeyBadge(page);
    utf8 *badgeBuf = eventsGetKeyBadgeBuf(page);
    if (badge.pointer && badgeBuf && lastLine) {
        snprintf(badgeBuf, 128u, "%s", lastLine);
        Label_setText(badge, (string) badgeBuf);
    }

    Label stats = eventsGetKeyStats(page);
    utf8 *statsBuf = eventsGetKeyStatsBuf(page);
    if (stats.pointer && statsBuf) {
        snprintf(statsBuf, 160u,
                 "Press: %u | Double: %u | Triple: %u | Hold: %u | Release: %u",
                 eventsGetKeyPresses(page),
                 eventsGetKeyDoubles(page),
                 eventsGetKeyTriples(page),
                 eventsGetKeyHolds(page),
                 eventsGetKeyReleases(page));
        Label_setText(stats, (string) statsBuf);
    }
}

static fn onDiscreteKeyEvent(const KeyEvent *ev, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !ev)
        return;

    KeyEventKind kind = keyEvKind(ev);
    eventsBumpKeyKind(page, kind);
    string kname = Key_name(keyEvCode(ev));
    if (!kname || kname[0] == 0)
        kname = "Key";

    d64 holdMs = (d64) keyEvHoldNs(ev) / 1000000.0;
    utf8 line[128];
    snprintf(line, sizeof(line), "Last: %s [%s]  clicks=%u  hold=%.1f ms",
             keyEventKindName(kind), kname, keyEvClicks(ev), holdMs);
    eventsSyncKeyLabels(page, (string) line);
}

static fn onResetDiscreteKeys([[maybe_unused]] Button btn, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsResetKeyCounts(page);
    eventsSyncKeyLabels(page, "Press, double-tap, triple-tap, hold (400ms), or release any key");
}

static fn onOverlaySlow([[maybe_unused]] Button btn, any ud)
{
    KeyOverlayPanel *ko = eventsGetKeyOverlay((EventsPage*) ud);
    if (ko)
        KeyOverlayPanel_setBarSpeed(ko, 220.0f);
}

static fn onOverlayNormal([[maybe_unused]] Button btn, any ud)
{
    KeyOverlayPanel *ko = eventsGetKeyOverlay((EventsPage*) ud);
    if (ko)
        KeyOverlayPanel_setBarSpeed(ko, 340.0f);
}

static fn onOverlayFast([[maybe_unused]] Button btn, any ud)
{
    KeyOverlayPanel *ko = eventsGetKeyOverlay((EventsPage*) ud);
    if (ko)
        KeyOverlayPanel_setBarSpeed(ko, 540.0f);
}

static fn onOverlayReset([[maybe_unused]] Button btn, any ud)
{
    KeyOverlayPanel *ko = eventsGetKeyOverlay((EventsPage*) ud);
    if (ko)
        KeyOverlayPanel_reset(ko);
}

;;CONSTRUCTOR
EventsPage *EventsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    EventsPage *page = (EventsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(EventsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(EventsPage));

    f32 w = width > 320.0f ? width : 860.0f;
    f32 h = height > 1390.0f ? height : 1390.0f;
    Panel root = Panel(w, h);
    if (!root.pointer) {
        EventsPage_destroy(page);
        return nullptr;
    }
    eventsSetRoot(page, root);

    TextAtlas ta = eventsThemeTitle(theme);
    TextAtlas ba = eventsThemeBody(theme);
    TextAtlas sa = eventsThemeSmall(theme);

    Label title = ta.pointer
        ? Label(ta, "Events & Hit-Testing", ColorRGBA_pack(241u, 245u, 249u, 255u))
        : Label("Events & Hit-Testing", ColorRGBA_pack(241u, 245u, 249u, 255u));
    Label sub = sa.pointer
        ? Label(sa,
                "Hover, click, press-hold timer, release coordinates, and wide clipped dragging via Hit_resolve.",
                ColorRGBA_pack(148u, 163u, 184u, 255u))
        : Label("Hover, click, press-hold timer, release coordinates, and wide clipped dragging via Hit_resolve.",
                ColorRGBA_pack(148u, 163u, 184u, 255u));
    if (title.pointer) {
        Label_setOffset(title, 24.0f, 18.0f);
        Panel_addLabel(root, title);
    }
    if (sub.pointer) {
        Label_setWrap(sub, LABEL_WRAP_WORD);
        Label_setMaxWidth(sub, w - 48.0f);
        Label_setOffset(sub, 24.0f, 54.0f);
        Panel_addLabel(root, sub);
    }

    f32 innerW = w - 48.0f;
    GridPanel topRow = GridPanel(3u, innerW, 184.0f);
    if (topRow.pointer) {
        Panel_setStickiness(topRow, true, true, false, false);
        Panel_setPaddingEdges(topRow, 0.0f, 24.0f, 0.0f, 24.0f);
        Panel_setLocation(topRow, 0.0f, 92.0f);
        GridPanel_setGap(topRow, 14.0f, 0.0f);
        GridPanel_setRowHeight(topRow, 180.0f);
        Panel_add(root, topRow);

        Panel hoverPad = Panel(280.0f, 180.0f);
        if (hoverPad.pointer) {
            Panel_setBackgroundColor(hoverPad, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(hoverPad, 59u, 130u, 246u, 255u);
            Panel_setBorderWidth(hoverPad, 1.5f);
            Panel_setRadius(hoverPad, 6.0f);
            Panel_onHover(hoverPad, onHoverPad, page);

            Label hl = ba.pointer
                ? Label(ba, "Hover Sensor Pad", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Hover Sensor Pad", ColorRGBA_pack(226u, 232u, 240u, 255u));
            Label hs = sa.pointer
                ? Label(sa, "State: idle  (entries: 0)", ColorRGBA_pack(125u, 211u, 252u, 255u))
                : Label("State: idle  (entries: 0)", ColorRGBA_pack(125u, 211u, 252u, 255u));
            if (hl.pointer) {
                Label_setOffset(hl, 16.0f, 16.0f);
                Panel_addLabel(hoverPad, hl);
            }
            if (hs.pointer) {
                Label_setWrap(hs, LABEL_WRAP_WORD);
                Label_setMaxWidth(hs, 240.0f);
                Label_setOffset(hs, 16.0f, 50.0f);
                Panel_addLabel(hoverPad, hs);
                eventsSetHoverStatus(page, hs);
            }
            eventsSetHoverPad(page, hoverPad);
            GridPanel_add(topRow, hoverPad);
        }

        Panel clickCard = Panel(280.0f, 180.0f);
        if (clickCard.pointer) {
            Panel_setBackgroundColor(clickCard, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(clickCard, 52u, 211u, 153u, 255u);
            Panel_setBorderWidth(clickCard, 1.5f);
            Panel_setRadius(clickCard, 6.0f);

            Label cs = ba.pointer
                ? Label(ba, "Clicks: 0", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Clicks: 0", ColorRGBA_pack(226u, 232u, 240u, 255u));
            if (cs.pointer) {
                Label_setOffset(cs, 16.0f, 16.0f);
                Panel_addLabel(clickCard, cs);
                eventsSetClickStatus(page, cs);
            }

            Button cb = sa.pointer ? Button(sa, "Click Me", 112.0f, 38.0f) : Button("Click Me", 112.0f, 38.0f);
            if (cb.pointer) {
                Panel_setLocation(cb, 16.0f, 64.0f);
                if (!sa.pointer)
                    Button_setFont(cb, "Helvetica Neue", 14.0f, true);
                Button_setColors(cb,
                                 ColorRGBA_pack(26u, 44u, 72u, 255u),
                                 ColorRGBA_pack(37u, 99u, 235u, 255u),
                                 ColorRGBA_pack(29u, 78u, 216u, 255u));
                Button_setBorderColors(cb,
                                       ColorRGBA_pack(96u, 165u, 250u, 255u),
                                       ColorRGBA_pack(147u, 197u, 253u, 255u),
                                       1.5f);
                Panel_setRadius(cb, 8.0f);
                Button_onClick(cb, onClickMe, page);
                Panel_add(clickCard, cb);
                eventsSetClickBtn(page, cb);
            }

            Button rb = sa.pointer ? Button(sa, "Reset All", 112.0f, 38.0f) : Button("Reset All", 112.0f, 38.0f);
            if (rb.pointer) {
                Panel_setLocation(rb, 140.0f, 64.0f);
                if (!sa.pointer)
                    Button_setFont(rb, "Helvetica Neue", 14.0f, false);
                Button_setColors(rb,
                                 ColorRGBA_pack(30u, 36u, 52u, 255u),
                                 ColorRGBA_pack(56u, 68u, 96u, 255u),
                                 ColorRGBA_pack(71u, 85u, 105u, 255u));
                Button_setBorderColors(rb,
                                       ColorRGBA_pack(94u, 112u, 148u, 255u),
                                       ColorRGBA_pack(148u, 163u, 184u, 255u),
                                       1.5f);
                Panel_setRadius(rb, 8.0f);
                Button_onClick(rb, onResetClicks, page);
                Panel_add(clickCard, rb);
                eventsSetResetBtn(page, rb);
            }
            GridPanel_add(topRow, clickCard);
        }

        Panel holdPad = Panel(280.0f, 180.0f);
        if (holdPad.pointer) {
            Panel_setBackgroundColor(holdPad, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(holdPad, 139u, 92u, 246u, 255u);
            Panel_setBorderWidth(holdPad, 1.5f);
            Panel_setRadius(holdPad, 6.0f);
            Panel_onPress(holdPad, onHoldPress, page);
            Panel_onRelease(holdPad, onHoldRelease, page);
            Panel_onTick(holdPad, onHoldTick, page);

            Label ht = ba.pointer
                ? Label(ba, "Hold & Release Pad", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Hold & Release Pad", ColorRGBA_pack(226u, 232u, 240u, 255u));
            Label hs = sa.pointer
                ? Label(sa, "Last hold: 0.00s\nReleases: 0 (0, 0)", ColorRGBA_pack(216u, 180u, 254u, 255u))
                : Label("Last hold: 0.00s\nReleases: 0 (0, 0)", ColorRGBA_pack(216u, 180u, 254u, 255u));
            if (ht.pointer) {
                Label_setOffset(ht, 16.0f, 16.0f);
                Panel_addLabel(holdPad, ht);
            }
            if (hs.pointer) {
                Label_setWrap(hs, LABEL_WRAP_WORD);
                Label_setMaxWidth(hs, 248.0f);
                Label_setOffset(hs, 16.0f, 50.0f);
                Panel_addLabel(holdPad, hs);
                eventsSetHoldStatus(page, hs);
            }
            eventsSetHoldPad(page, holdPad);
            GridPanel_add(topRow, holdPad);
        }
    }

    Panel arena = Panel(innerW, 210.0f);
    if (arena.pointer) {
        Panel_setStickiness(arena, true, true, false, false);
        Panel_setPaddingEdges(arena, 0.0f, 24.0f, 0.0f, 24.0f);
        Panel_setLocation(arena, 0.0f, 294.0f);
        Panel_setBackgroundColor(arena, 11u, 16u, 26u, 255u);
        Panel_setBorderColor(arena, 45u, 64u, 96u, 255u);
        Panel_setBorderWidth(arena, 1.5f);
        Panel_setRadius(arena, 6.0f);
        Panel_setClipsChildren(arena, true);

        Label arenaTitle = ba.pointer
            ? Label(ba, "Drag Arena", ColorRGBA_pack(244u, 114u, 182u, 255u))
            : Label("Drag Arena", ColorRGBA_pack(244u, 114u, 182u, 255u));
        Label arenaMeta = sa.pointer
            ? Label(sa, "", ColorRGBA_pack(148u, 163u, 184u, 255u))
            : Label("", ColorRGBA_pack(148u, 163u, 184u, 255u));
        if (arenaTitle.pointer) {
            Label_setOffset(arenaTitle, 18.0f, 14.0f);
            Panel_addLabel(arena, arenaTitle);
        }
        if (arenaMeta.pointer) {
            Label_setOffset(arenaMeta, 128.0f, 17.0f);
            Panel_addLabel(arena, arenaMeta);
            eventsSetDragStatus(page, arenaMeta);
        }

        CardPanel dc = CardPanel(
            ba,
            sa,
            "Drag Me",
            "Wide clipped arena with live pointer drag tracking",
            260.0f, 116.0f);
        if (dc.pointer) {
            Panel_setLocation(dc, 28.0f, 56.0f);
            Panel_setBorderColor(dc, 244u, 114u, 182u, 255u);
            Panel_setBorderWidth(dc, 2.0f);
            Panel_setDraggable(dc, true);
            CardPanel_setAccent(dc, ColorRGBA_pack(244u, 114u, 182u, 255u));
            Panel_onDrag(dc, onCardDrag, page);
            Panel_add(arena, dc);
            eventsSetDragCard(page, dc);
        }
        eventsSetDragArena(page, arena);
        eventsUpdateDrag(page);
        Panel_add(root, arena);
    }

    GridPanel keyRow = GridPanel(2u, innerW, 830.0f);
    if (keyRow.pointer) {
        Panel_setStickiness(keyRow, true, true, false, false);
        Panel_setPaddingEdges(keyRow, 0.0f, 24.0f, 0.0f, 24.0f);
        Panel_setLocation(keyRow, 0.0f, 524.0f);
        GridPanel_setGap(keyRow, 16.0f, 0.0f);
        GridPanel_setRowHeight(keyRow, 822.0f);
        Panel_add(root, keyRow);

        f32 halfW = (innerW - 16.0f) * 0.5f;
        if (halfW < 280.0f)
            halfW = 280.0f;

        Panel keyEvCard = Panel(halfW, 822.0f);
        if (keyEvCard.pointer) {
            Panel_setBackgroundColor(keyEvCard, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(keyEvCard, 56u, 189u, 248u, 200u);
            Panel_setBorderWidth(keyEvCard, 1.5f);
            Panel_setRadius(keyEvCard, 8.0f);

            Label kt = Label("KeyEvent (Discrete Gestures)", ColorRGBA_pack(241u, 245u, 249u, 255u));
            if (kt.pointer) {
                Label_setFont(kt, "Helvetica Neue", 18.0f, true);
                Label_setOffset(kt, 16.0f, 14.0f);
                Panel_addLabel(keyEvCard, kt);
            }

            Label ks = Label("Event-driven press, double-click, triple-click, hold (400ms), and release -- zero polling, no live thread.",
                              ColorRGBA_pack(148u, 163u, 184u, 255u));
            if (ks.pointer) {
                Label_setFont(ks, "Helvetica Neue", 13.0f, false);
                Label_setWrap(ks, LABEL_WRAP_WORD);
                Label_setMaxWidth(ks, halfW - 32.0f);
                Label_setOffset(ks, 16.0f, 44.0f);
                Panel_addLabel(keyEvCard, ks);
            }

            Panel badgeBox = Panel(halfW - 32.0f, 64.0f);
            if (badgeBox.pointer) {
                Panel_setLocation(badgeBox, 16.0f, 96.0f);
                Panel_setBackgroundColor(badgeBox, 11u, 16u, 28u, 255u);
                Panel_setBorderColor(badgeBox, 51u, 65u, 85u, 220u);
                Panel_setBorderWidth(badgeBox, 1.0f);
                Panel_setRadius(badgeBox, 6.0f);

                Label kb = Label("Press, double-tap, triple-tap, hold (400ms), or release any key",
                                  ColorRGBA_pack(94u, 234u, 212u, 255u));
                if (kb.pointer) {
                    Label_setFont(kb, "Menlo", 13.0f, false);
                    Label_setWrap(kb, LABEL_WRAP_WORD);
                    Label_setMaxWidth(kb, halfW - 56.0f);
                    Label_setOffset(kb, 12.0f, 14.0f);
                    Panel_addLabel(badgeBox, kb);
                    eventsSetKeyBadge(page, kb);
                }
                Panel_add(keyEvCard, badgeBox);
            }

            Label kstats = Label("Press: 0 | Double: 0 | Triple: 0 | Hold: 0 | Release: 0",
                                  ColorRGBA_pack(186u, 230u, 253u, 255u));
            if (kstats.pointer) {
                Label_setFont(kstats, "Menlo", 12.0f, false);
                Label_setWrap(kstats, LABEL_WRAP_WORD);
                Label_setMaxWidth(kstats, halfW - 32.0f);
                Label_setOffset(kstats, 16.0f, 178.0f);
                Panel_addLabel(keyEvCard, kstats);
                eventsSetKeyStats(page, kstats);
            }

            Button kReset = Button("Reset Key Counters", 170.0f, 36.0f);
            if (kReset.pointer) {
                Panel_setLocation(kReset, 16.0f, 230.0f);
                Button_setFont(kReset, "Menlo", 13.0f, true);
                Button_onClick(kReset, onResetDiscreteKeys, page);
                Panel_add(keyEvCard, kReset);
            }

            if (Key_addEvent(KEY_ANY, onDiscreteKeyEvent, page))
                eventsSetKeyEventBound(page, true);

            GridPanel_add(keyRow, keyEvCard);
        }

        Panel liveCard = Panel(halfW, 822.0f);
        if (liveCard.pointer) {
            Panel_setBackgroundColor(liveCard, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(liveCard, 167u, 139u, 250u, 200u);
            Panel_setBorderWidth(liveCard, 1.5f);
            Panel_setRadius(liveCard, 8.0f);

            Label lt = Label("KeyLiveEvent -- Live Key Overlay (D F J K)",
                              ColorRGBA_pack(241u, 245u, 249u, 255u));
            if (lt.pointer) {
                Label_setFont(lt, "Helvetica Neue", 18.0f, true);
                Label_setOffset(lt, 16.0f, 14.0f);
                Panel_addLabel(liveCard, lt);
            }

            Label ls = Label("Press and hold D / F / J / K for live rising bars and KPS powered by Key_addLiveEvent.",
                              ColorRGBA_pack(148u, 163u, 184u, 255u));
            if (ls.pointer) {
                Label_setFont(ls, "Helvetica Neue", 13.0f, false);
                Label_setOffset(ls, 16.0f, 44.0f);
                Panel_addLabel(liveCard, ls);
            }

            KeyOverlayPanel *ko = KeyOverlayPanel(halfW - 32.0f, 682.0f);
            if (ko) {
                Panel koPanel = KeyOverlayPanel_panel(ko);
                Panel_setLocation(koPanel, 16.0f, 74.0f);
                (discard) KeyOverlayPanel_addKey(ko, KEY_D, "D", ColorRGBA_pack(56u, 189u, 248u, 255u));
                (discard) KeyOverlayPanel_addKey(ko, KEY_F, "F", ColorRGBA_pack(167u, 139u, 250u, 255u));
                (discard) KeyOverlayPanel_addKey(ko, KEY_J, "J", ColorRGBA_pack(244u, 114u, 182u, 255u));
                (discard) KeyOverlayPanel_addKey(ko, KEY_K, "K", ColorRGBA_pack(251u, 191u, 36u, 255u));
                Panel_add(liveCard, koPanel);
                eventsSetKeyOverlay(page, ko);
            }

            FlexPanel spRow = FlexPanel(FLEX_ROW, halfW - 32.0f, 34.0f);
            if (spRow.pointer) {
                Panel_setLocation(spRow, 16.0f, 770.0f);
                Panel_setBackground(spRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
                FlexPanel_setGap(spRow, 8.0f);
                FlexPanel_setAlign(spRow, FLEX_CENTER);

                Button bSlow = Button("Slow", SIZE_AUTO, 32.0f);
                Button bNorm = Button("Normal", SIZE_AUTO, 32.0f);
                Button bFast = Button("Fast", SIZE_AUTO, 32.0f);
                Button bClr = Button("Reset", SIZE_AUTO, 32.0f);
                if (bSlow.pointer) {
                    Button_setFont(bSlow, "Menlo", 12.0f, true);
                    Button_onClick(bSlow, onOverlaySlow, page);
                    FlexPanel_add(spRow, bSlow);
                }
                if (bNorm.pointer) {
                    Button_setFont(bNorm, "Menlo", 12.0f, true);
                    Button_onClick(bNorm, onOverlayNormal, page);
                    FlexPanel_add(spRow, bNorm);
                }
                if (bFast.pointer) {
                    Button_setFont(bFast, "Menlo", 12.0f, true);
                    Button_onClick(bFast, onOverlayFast, page);
                    FlexPanel_add(spRow, bFast);
                }
                if (bClr.pointer) {
                    Button_setFont(bClr, "Menlo", 12.0f, true);
                    Button_onClick(bClr, onOverlayReset, page);
                    FlexPanel_add(spRow, bClr);
                }
                Panel_add(liveCard, spRow);
            }

            GridPanel_add(keyRow, liveCard);
        }
    }

    return page;
}

;;DECONSTRUCT
fn EventsPage_destroy(EventsPage *page)
{
    if (!page)
        return;

    if (eventsGetKeyEventBound(page)) {
        (discard) Key_removeEvent(KEY_ANY, onDiscreteKeyEvent, page);
        eventsSetKeyEventBound(page, false);
    }

    MemoryArena_free(Darling_arena(), page);
}

Panel EventsPage_panel(const EventsPage *page)
{
    return eventsGetRoot(page);
}

Panel EventsPage_dragCard(const EventsPage *page)
{
    return eventsGetDragCard(page).pointer ? CardPanel_panel(eventsGetDragCard(page)) : Panel_zero();
}

Panel EventsPage_clickButtonPanel(const EventsPage *page)
{
    return eventsGetClickBtn(page).pointer ? Button_panel(eventsGetClickBtn(page)) : Panel_zero();
}

Panel EventsPage_resetButtonPanel(const EventsPage *page)
{
    return eventsGetResetBtn(page).pointer ? Button_panel(eventsGetResetBtn(page)) : Panel_zero();
}

KeyOverlayPanel *EventsPage_keyOverlay(const EventsPage *page)
{
    return eventsGetKeyOverlay(page);
}

u32 EventsPage_clickCount(const EventsPage *page)
{
    return eventsGetClicks(page);
}
