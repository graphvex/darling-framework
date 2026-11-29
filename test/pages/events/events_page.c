/**
 * darling/test/pages/events/events_page.c -- demonstrates darling pointer events:
 * hover feedback, click counter, hold & release live timer, and wide drag arena.
 */

#include "vex.h"
#include "pages/events/events_page.h"
#include "panel/grid_panel.h"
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
 * public   EventsPage_panel(...)         returns root Panel*
 * public   EventsPage_dragCard(...)      returns draggable CardPanel base Panel*
 * public   EventsPage_clickButtonPanel() returns Click Me Button base Panel*
 * public   EventsPage_resetButtonPanel() returns Reset Button base Panel*
 * public   EventsPage_clickCount(...)    returns current click count
 * private  eventsUpdateHover(...)        updates hover status label
 * private  eventsUpdateClicks(...)       updates click counter label
 * private  eventsUpdateHold(...)         updates hold & release status label
 * private  eventsUpdateDrag(...)         updates drag coordinates label
 * ============================================================================
 */

;;GETTER
static Panel *eventsGetRoot(const EventsPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn eventsSetRoot(EventsPage *p, Panel *r)
{
    if (p)
        (*p).root = r;
}
;;SETTER
static fn eventsSetHoverPad(EventsPage *p, Panel *pad)
{
    if (p)
        (*p).hoverPad = pad;
}
;;GETTER
static Label *eventsGetHoverStatus(const EventsPage *p)
{
    return p ? (*p).hoverStatus : nullptr;
}
;;SETTER
static fn eventsSetHoverStatus(EventsPage *p, Label *l)
{
    if (p)
        (*p).hoverStatus = l;
}
;;GETTER
static Label *eventsGetClickStatus(const EventsPage *p)
{
    return p ? (*p).clickStatus : nullptr;
}
;;SETTER
static fn eventsSetClickStatus(EventsPage *p, Label *l)
{
    if (p)
        (*p).clickStatus = l;
}
;;GETTER
static Button *eventsGetClickBtn(const EventsPage *p)
{
    return p ? (*p).clickBtn : nullptr;
}
;;SETTER
static fn eventsSetClickBtn(EventsPage *p, Button *b)
{
    if (p)
        (*p).clickBtn = b;
}
;;GETTER
static Button *eventsGetResetBtn(const EventsPage *p)
{
    return p ? (*p).resetBtn : nullptr;
}
;;SETTER
static fn eventsSetResetBtn(EventsPage *p, Button *b)
{
    if (p)
        (*p).resetBtn = b;
}
;;SETTER
static fn eventsSetHoldPad(EventsPage *p, Panel *pad)
{
    if (p)
        (*p).holdPad = pad;
}
;;GETTER
static Label *eventsGetHoldStatus(const EventsPage *p)
{
    return p ? (*p).holdStatus : nullptr;
}
;;SETTER
static fn eventsSetHoldStatus(EventsPage *p, Label *l)
{
    if (p)
        (*p).holdStatus = l;
}
;;SETTER
static fn eventsSetDragArena(EventsPage *p, Panel *a)
{
    if (p)
        (*p).dragArena = a;
}
;;GETTER
static CardPanel *eventsGetDragCard(const EventsPage *p)
{
    return p ? (*p).dragCard : nullptr;
}
;;SETTER
static fn eventsSetDragCard(EventsPage *p, CardPanel *c)
{
    if (p)
        (*p).dragCard = c;
}
;;GETTER
static Label *eventsGetDragStatus(const EventsPage *p)
{
    return p ? (*p).dragStatus : nullptr;
}
;;SETTER
static fn eventsSetDragStatus(EventsPage *p, Label *l)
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
static TextAtlas *eventsThemeTitle(const DemoTheme *t)
{
    return t ? (*t).titleAtlas : nullptr;
}
;;GETTER
static TextAtlas *eventsThemeBody(const DemoTheme *t)
{
    return t ? (*t).bodyAtlas : nullptr;
}
;;GETTER
static TextAtlas *eventsThemeSmall(const DemoTheme *t)
{
    return t ? (*t).smallAtlas : nullptr;
}

static fn eventsUpdateHover(EventsPage *page, bool hovered)
{
    Label *hs = eventsGetHoverStatus(page);
    utf8 *buf = eventsGetHoverText(page);
    if (!hs || !buf)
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
    Label *cs = eventsGetClickStatus(page);
    utf8 *buf = eventsGetClickText(page);
    if (!cs || !buf)
        return;

    snprintf(buf, 32u, "Clicks: %u", eventsGetClicks(page));
    Label_setText(cs, (string) buf);
}

static fn eventsUpdateHold(EventsPage *page)
{
    Label *hs = eventsGetHoldStatus(page);
    utf8 *buf = eventsGetHoldText(page);
    if (!hs || !buf)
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
    Label *ds = eventsGetDragStatus(page);
    CardPanel *dc = eventsGetDragCard(page);
    utf8 *buf = eventsGetDragText(page);
    if (!ds || !dc || !buf)
        return;

    f32 ox = Panel_locationX(dc);
    f32 oy = Panel_locationY(dc);
    snprintf(buf, 96u,
             "Card Offset: (%.0f, %.0f)  -- drag anywhere inside this arena",
             (d64) ox, (d64) oy);
    Label_setText(ds, (string) buf);
}

static fn onHoverPad(Panel *panel, bool hovered, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel)
        return;

    eventsUpdateHover(page, hovered);
    Panel_setBackgroundColor(panel,
                             hovered ? 26u : 18u,
                             hovered ? 42u : 25u,
                             hovered ? 68u : 40u,
                             255u);
}

static fn onClickMe([[maybe_unused]] Button *btn, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsSetClicks(page, eventsGetClicks(page) + 1u);
    eventsUpdateClicks(page);
}

static fn onResetClicks([[maybe_unused]] Button *btn, any ud)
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
    CardPanel *dc = eventsGetDragCard(page);
    if (dc) {
        Panel_setLocation(dc, 28.0f, 56.0f);
        eventsUpdateDrag(page);
    }
}

static fn onHoldPress(Panel *panel, [[maybe_unused]] f32 localX, [[maybe_unused]] f32 localY, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel)
        return;

    eventsSetHolding(page, true);
    eventsSetHoldSeconds(page, 0.0f);
    Panel_setBackgroundColor(panel, 44u, 28u, 68u, 255u);
    Panel_setBorderColor(panel, 192u, 132u, 252u, 255u);
    eventsUpdateHold(page);
}

static fn onHoldRelease(Panel *panel, f32 localX, f32 localY, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !panel)
        return;

    eventsSetHolding(page, false);
    eventsSetReleaseCount(page, eventsGetReleaseCount(page) + 1u);
    eventsSetLastRelease(page, localX, localY);
    Panel_setBackgroundColor(panel, 18u, 25u, 40u, 255u);
    Panel_setBorderColor(panel, 139u, 92u, 246u, 255u);
    eventsUpdateHold(page);
}

static bool onHoldTick([[maybe_unused]] Panel *panel, f32 dtSeconds, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page || !eventsGetHolding(page))
        return false;

    eventsSetHoldSeconds(page, eventsGetHoldSeconds(page) + dtSeconds);
    eventsUpdateHold(page);
    return true;
}

static fn onCardDrag([[maybe_unused]] Panel *panel, [[maybe_unused]] f32 dx, [[maybe_unused]] f32 dy, any ud)
{
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;

    eventsUpdateDrag(page);
}

;;CONSTRUCTOR
EventsPage *EventsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    EventsPage *page = (EventsPage*) Memory_alloc(0, Darling_arena(), sizeof(EventsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(EventsPage));

    f32 w = width > 320.0f ? width : 860.0f;
    f32 h = height > 680.0f ? height : 680.0f;
    Panel *root = Panel(w, h);
    if (!root) {
        EventsPage_destroy(page);
        return nullptr;
    }
    eventsSetRoot(page, root);

    TextAtlas *ta = eventsThemeTitle(theme);
    TextAtlas *ba = eventsThemeBody(theme);
    TextAtlas *sa = eventsThemeSmall(theme);

    Label *title = ta
        ? Label(ta, "Events & Hit-Testing", ColorRGBA_pack(241u, 245u, 249u, 255u))
        : Label("Events & Hit-Testing", ColorRGBA_pack(241u, 245u, 249u, 255u));
    Label *sub = sa
        ? Label(sa,
                "Hover, click, press-hold timer, release coordinates, and wide clipped dragging via Hit_resolve.",
                ColorRGBA_pack(148u, 163u, 184u, 255u))
        : Label("Hover, click, press-hold timer, release coordinates, and wide clipped dragging via Hit_resolve.",
                ColorRGBA_pack(148u, 163u, 184u, 255u));
    if (title) {
        Label_setOffset(title, 24.0f, 18.0f);
        Panel_addLabel(root, title);
    }
    if (sub) {
        Label_setWrap(sub, LABEL_WRAP_WORD);
        Label_setMaxWidth(sub, w - 48.0f);
        Label_setOffset(sub, 24.0f, 54.0f);
        Panel_addLabel(root, sub);
    }

    f32 innerW = w - 48.0f;
    GridPanel *topRow = GridPanel(3u, innerW, 184.0f);
    if (topRow) {
        Panel_setStickiness(topRow, true, true, false, false);
        Panel_setPaddingEdges(topRow, 0.0f, 24.0f, 0.0f, 24.0f);
        Panel_setLocation(topRow, 0.0f, 92.0f);
        GridPanel_setGap(topRow, 14.0f, 0.0f);
        GridPanel_setRowHeight(topRow, 180.0f);
        Panel_add(root, topRow);

        Panel *hoverPad = Panel(280.0f, 180.0f);
        if (hoverPad) {
            Panel_setBackgroundColor(hoverPad, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(hoverPad, 59u, 130u, 246u, 255u);
            Panel_setBorderWidth(hoverPad, 1.5f);
            Panel_setRadius(hoverPad, 6.0f);
            Panel_onHover(hoverPad, onHoverPad, page);

            Label *hl = ba
                ? Label(ba, "Hover Sensor Pad", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Hover Sensor Pad", ColorRGBA_pack(226u, 232u, 240u, 255u));
            Label *hs = sa
                ? Label(sa, "State: idle  (entries: 0)", ColorRGBA_pack(125u, 211u, 252u, 255u))
                : Label("State: idle  (entries: 0)", ColorRGBA_pack(125u, 211u, 252u, 255u));
            if (hl) {
                Label_setOffset(hl, 16.0f, 16.0f);
                Panel_addLabel(hoverPad, hl);
            }
            if (hs) {
                Label_setWrap(hs, LABEL_WRAP_WORD);
                Label_setMaxWidth(hs, 240.0f);
                Label_setOffset(hs, 16.0f, 50.0f);
                Panel_addLabel(hoverPad, hs);
                eventsSetHoverStatus(page, hs);
            }
            eventsSetHoverPad(page, hoverPad);
            GridPanel_add(topRow, hoverPad);
        }

        Panel *clickCard = Panel(280.0f, 180.0f);
        if (clickCard) {
            Panel_setBackgroundColor(clickCard, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(clickCard, 52u, 211u, 153u, 255u);
            Panel_setBorderWidth(clickCard, 1.5f);
            Panel_setRadius(clickCard, 6.0f);

            Label *cs = ba
                ? Label(ba, "Clicks: 0", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Clicks: 0", ColorRGBA_pack(226u, 232u, 240u, 255u));
            if (cs) {
                Label_setOffset(cs, 16.0f, 16.0f);
                Panel_addLabel(clickCard, cs);
                eventsSetClickStatus(page, cs);
            }

            Button *cb = sa ? Button(sa, "Click Me", 112.0f, 38.0f) : Button("Click Me", 112.0f, 38.0f);
            if (cb) {
                Panel_setLocation(cb, 16.0f, 64.0f);
                if (!sa)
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

            Button *rb = sa ? Button(sa, "Reset All", 112.0f, 38.0f) : Button("Reset All", 112.0f, 38.0f);
            if (rb) {
                Panel_setLocation(rb, 140.0f, 64.0f);
                if (!sa)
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

        Panel *holdPad = Panel(280.0f, 180.0f);
        if (holdPad) {
            Panel_setBackgroundColor(holdPad, 18u, 25u, 40u, 255u);
            Panel_setBorderColor(holdPad, 139u, 92u, 246u, 255u);
            Panel_setBorderWidth(holdPad, 1.5f);
            Panel_setRadius(holdPad, 6.0f);
            Panel_onPress(holdPad, onHoldPress, page);
            Panel_onRelease(holdPad, onHoldRelease, page);
            Panel_onTick(holdPad, onHoldTick, page);

            Label *ht = ba
                ? Label(ba, "Hold & Release Pad", ColorRGBA_pack(226u, 232u, 240u, 255u))
                : Label("Hold & Release Pad", ColorRGBA_pack(226u, 232u, 240u, 255u));
            Label *hs = sa
                ? Label(sa, "Last hold: 0.00s\nReleases: 0 (0, 0)", ColorRGBA_pack(216u, 180u, 254u, 255u))
                : Label("Last hold: 0.00s\nReleases: 0 (0, 0)", ColorRGBA_pack(216u, 180u, 254u, 255u));
            if (ht) {
                Label_setOffset(ht, 16.0f, 16.0f);
                Panel_addLabel(holdPad, ht);
            }
            if (hs) {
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

    Panel *arena = Panel(innerW, 330.0f);
    if (arena) {
        Panel_setStickiness(arena, true, true, true, true);
        Panel_setPaddingEdges(arena, 298.0f, 24.0f, 24.0f, 24.0f);
        Panel_setLocation(arena, 0.0f, 0.0f);
        Panel_setBackgroundColor(arena, 11u, 16u, 26u, 255u);
        Panel_setBorderColor(arena, 45u, 64u, 96u, 255u);
        Panel_setBorderWidth(arena, 1.5f);
        Panel_setRadius(arena, 6.0f);
        Panel_setClipsChildren(arena, true);

        Label *arenaTitle = ba
            ? Label(ba, "Drag Arena", ColorRGBA_pack(244u, 114u, 182u, 255u))
            : Label("Drag Arena", ColorRGBA_pack(244u, 114u, 182u, 255u));
        Label *arenaMeta = sa
            ? Label(sa, "", ColorRGBA_pack(148u, 163u, 184u, 255u))
            : Label("", ColorRGBA_pack(148u, 163u, 184u, 255u));
        if (arenaTitle) {
            Label_setOffset(arenaTitle, 18.0f, 14.0f);
            Panel_addLabel(arena, arenaTitle);
        }
        if (arenaMeta) {
            Label_setOffset(arenaMeta, 128.0f, 17.0f);
            Panel_addLabel(arena, arenaMeta);
            eventsSetDragStatus(page, arenaMeta);
        }

        CardPanel *dc = CardPanel(
            ba,
            sa,
            "Drag Me",
            "Wide clipped arena with live pointer drag tracking",
            260.0f, 116.0f);
        if (dc) {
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

    return page;
}

;;DECONSTRUCT
fn EventsPage_destroy(EventsPage *page)
{
    if (page)
        MemoryArena_free(Darling_arena(), page);
}

Panel *EventsPage_panel(const EventsPage *page)
{
    return eventsGetRoot(page);
}

Panel *EventsPage_dragCard(const EventsPage *page)
{
    return eventsGetDragCard(page) ? CardPanel_panel(eventsGetDragCard(page)) : nullptr;
}

Panel *EventsPage_clickButtonPanel(const EventsPage *page)
{
    return eventsGetClickBtn(page) ? Button_panel(eventsGetClickBtn(page)) : nullptr;
}

Panel *EventsPage_resetButtonPanel(const EventsPage *page)
{
    return eventsGetResetBtn(page) ? Button_panel(eventsGetResetBtn(page)) : nullptr;
}

u32 EventsPage_clickCount(const EventsPage *page)
{
    return eventsGetClicks(page);
}
