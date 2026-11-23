/**
 * darling/test/pages/events/events_page.c -- demonstrates darling pointer events:
 * hover feedback, click counter Button, draggable CardPanel, and Reset action.
 */

#include "vex.h"
#include "pages/events/events_page.h"
#include "panel/card_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct EventsPage {
    Panel *root;
    Panel *hoverPad;
    Label *hoverStatus;
    Label *clickStatus;
    Button *clickBtn;
    Button *resetBtn;
    CardPanel *dragCard;
    u32 clicks;
    utf8 clickText[32];
};

;;DEFINITION
/** Demonstrates hover callbacks, click counting, and clipped CardPanel dragging. */

;;OVERVIEW
/**
 * CLASS: EventsPage (test/pages/events/events_page.c)
 * Wires hover pad, click/reset buttons, and draggable card over Hit_resolve.
 */

;;GETTER
static Panel *eventsGetRoot(const EventsPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn EventsPage_setRoot(EventsPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn EventsPage_setHoverPad(EventsPage *p, Panel *pad)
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
static fn EventsPage_setHoverStatus(EventsPage *p, Label *lbl)
{
    if (p)
        (*p).hoverStatus = lbl;
}
;;GETTER
static Label *eventsGetClickStatus(const EventsPage *p)
{
    return p ? (*p).clickStatus : nullptr;
}
;;SETTER
static fn EventsPage_setClickStatus(EventsPage *p, Label *lbl)
{
    if (p)
        (*p).clickStatus = lbl;
}
;;GETTER
static Button *eventsGetClickBtn(const EventsPage *p)
{
    return p ? (*p).clickBtn : nullptr;
}
;;SETTER
static fn EventsPage_setClickBtn(EventsPage *p, Button *btn)
{
    if (p)
        (*p).clickBtn = btn;
}
;;GETTER
static Button *eventsGetResetBtn(const EventsPage *p)
{
    return p ? (*p).resetBtn : nullptr;
}
;;SETTER
static fn EventsPage_setResetBtn(EventsPage *p, Button *btn)
{
    if (p)
        (*p).resetBtn = btn;
}
;;GETTER
static CardPanel *eventsGetDragCard(const EventsPage *p)
{
    return p ? (*p).dragCard : nullptr;
}
;;SETTER
static fn EventsPage_setDragCard(EventsPage *p, CardPanel *card)
{
    if (p)
        (*p).dragCard = card;
}
;;GETTER
static u32 eventsGetClicks(const EventsPage *p)
{
    return p ? (*p).clicks : 0u;
}
;;SETTER
static fn EventsPage_setClicks(EventsPage *p, u32 clicks)
{
    if (p)
        (*p).clicks = clicks;
}
;;GETTER
static utf8 *eventsClickBuf(EventsPage *p)
{
    return p ? (*p).clickText : nullptr;
}

/** Formats "Clicks: <n>" into dst without libc formatting calls. */
static fn formatClickLabel(utf8 *dst, u32 n) {
    static const utf8 prefix[9] = "Clicks: ";
    u32 pos = 0u;
    for (u32 i = 0u; i < 8u; i++) {
        dst[pos++] = prefix[i];
    }
    utf8 digits[12] = { 0 };
    u32 d = 0u;
    u32 v = n;
    if (v == 0u) {
        digits[d++] = '0';
    } else {
        while (v > 0u && d < 10u) {
            digits[d++] = (utf8) ('0' + (v % 10u));
            v /= 10u;
        }
    }
    while (d > 0u) {
        dst[pos++] = digits[--d];
    }
    dst[pos] = '\0';
}

/** Updates the hover status label when the pointer enters or leaves the hover pad. */
static fn onHoverPad(Panel *panel, bool hovered, any ud) {
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;
    Panel_setBackground(panel, hovered
        ? ColorRGBA_pack(36u, 62u, 102u, 255u)
        : ColorRGBA_pack(24u, 33u, 52u, 255u));
    Label *lbl = eventsGetHoverStatus(page);
    if (lbl) {
        Label_setText(lbl, hovered ? "State: HOVERED" : "State: idle");
    }
}

/** Increments the click counter when the Click Me button fires. */
static fn onClickCounter([[maybe_unused]] Button *btn, any ud) {
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;
    u32 next = eventsGetClicks(page) + 1u;
    EventsPage_setClicks(page, next);
    utf8 *buf = eventsClickBuf(page);
    formatClickLabel(buf, next);
    Label_setText(eventsGetClickStatus(page), buf);
}

/** Resets the draggable card position and click counter back to baseline. */
static fn onResetEvents([[maybe_unused]] Button *btn, any ud) {
    EventsPage *page = (EventsPage*) ud;
    if (!page)
        return;
    EventsPage_setClicks(page, 0u);
    utf8 *buf = eventsClickBuf(page);
    formatClickLabel(buf, 0u);
    Label_setText(eventsGetClickStatus(page), buf);
    CardPanel *card = eventsGetDragCard(page);
    if (card) {
        Panel_setOffset(CardPanel_panel(card), 24.0f, 24.0f);
    }
}

/** Builds the Events & Hit-Testing showcase page. */
;;CONSTRUCTOR
EventsPage *EventsPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    EventsPage *page = (EventsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(EventsPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(EventsPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_events");
    EventsPage_setRoot(page, root);
    EventsPage_setClicks(page, 0u);
    formatClickLabel(eventsClickBuf(page), 0u);

    Label *hdr = Label("Events & Hit-Testing", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("Hover callbacks, click counters, and live Panel dragging via Hit_resolve",
                       ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (hdr) {
        Label_setFont(hdr, "Comic Sans MS", 24.0f, true);
        Label_setOffset(hdr, 24.0f, 18.0f);
        Panel_addLabel(root, hdr);
    }
    if (sub) {
        Label_setFont(sub, "Comic Sans MS", 14.0f, false);
        Label_setOffset(sub, 24.0f, 52.0f);
        Panel_addLabel(root, sub);
    }

    Panel *hoverPad = Panel(380.0f, 120.0f);
    if (!hoverPad) {
        EventsPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(hoverPad, 24.0f, 96.0f);
    Panel_setRadius(hoverPad, 12.0f);
    Panel_setBackground(hoverPad, ColorRGBA_pack(24u, 33u, 52u, 255u));
    Panel_setBorder(hoverPad, 0x60A5FAFFu, 1.5f);
    Panel_setHoverStyle(hoverPad, 0x93C5FDFFu, 2.0f, -2.0f);
    Panel_onHover(hoverPad, onHoverPad, page);

    Label *hpTitle = Label("Hover Sensor Pad", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *hpState = Label("State: idle", ColorRGBA_pack(148u, 214u, 255u, 255u));
    if (hpTitle) {
        Label_setFont(hpTitle, "Comic Sans MS", 18.0f, false);
        Label_setOffset(hpTitle, 18.0f, 22.0f);
        Panel_addLabel(hoverPad, hpTitle);
    }
    if (hpState) {
        Label_setFont(hpState, "Comic Sans MS", 14.0f, false);
        Label_setOffset(hpState, 18.0f, 62.0f);
        Panel_addLabel(hoverPad, hpState);
    }
    EventsPage_setHoverStatus(page, hpState);
    EventsPage_setHoverPad(page, hoverPad);
    Panel_add(root, hoverPad);

    Panel *clickBox = Panel(380.0f, 140.0f);
    if (!clickBox) {
        EventsPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(clickBox, 24.0f, 236.0f);
    Panel_setRadius(clickBox, 12.0f);
    Panel_setBackground(clickBox, ColorRGBA_pack(24u, 33u, 52u, 255u));
    Panel_setBorder(clickBox, 0x34D399FFu, 1.5f);

    Label *clickLbl = Label(eventsClickBuf(page), ColorRGBA_pack(236u, 243u, 255u, 255u));
    if (clickLbl) {
        Label_setFont(clickLbl, "Comic Sans MS", 18.0f, false);
        Label_setOffset(clickLbl, 18.0f, 20.0f);
        Panel_addLabel(clickBox, clickLbl);
    }
    EventsPage_setClickStatus(page, clickLbl);

    Button *clickBtn = Button("Click Me", 150.0f, 42.0f);
    Button *resetBtn = Button("Reset", 140.0f, 42.0f);
    if (!clickBtn || !resetBtn) {
        Button_destroy(clickBtn);
        Button_destroy(resetBtn);
        EventsPage_destroy(page);
        return nullptr;
    }
    Button_setFont(clickBtn, "Comic Sans MS", 14.0f, false);
    Button_setFont(resetBtn, "Comic Sans MS", 14.0f, false);
    Panel_setOffset(Button_panel(clickBtn), 18.0f, 76.0f);
    Panel_setOffset(Button_panel(resetBtn), 184.0f, 76.0f);
    Button_onClick(clickBtn, onClickCounter, page);
    Button_onClick(resetBtn, onResetEvents, page);
    Panel_add(clickBox, Button_panel(clickBtn));
    Panel_add(clickBox, Button_panel(resetBtn));
    EventsPage_setClickBtn(page, clickBtn);
    EventsPage_setResetBtn(page, resetBtn);
    Panel_add(root, clickBox);

    Panel *dragArena = Panel(480.0f, 520.0f);
    if (!dragArena) {
        EventsPage_destroy(page);
        return nullptr;
    }
    Panel_setOffset(dragArena, 428.0f, 96.0f);
    Panel_setRadius(dragArena, 12.0f);
    Panel_setBackground(dragArena, ColorRGBA_pack(12u, 16u, 26u, 255u));
    Panel_setBorder(dragArena, ColorRGBA_pack(56u, 76u, 112u, 255u), 1.5f);
    Panel_setClipsChildren(dragArena, true);

    CardPanel *dragCard = CardPanel("Drag Me", "Clipped inside drag arena", 260.0f, 150.0f);
    if (!dragCard) {
        EventsPage_destroy(page);
        return nullptr;
    }
    CardPanel_setAccent(dragCard, 0xF472B6FFu);
    Panel_setOffset(CardPanel_panel(dragCard), 24.0f, 24.0f);
    Panel_setDraggable(CardPanel_panel(dragCard), true);
    Panel_add(dragArena, CardPanel_panel(dragCard));
    EventsPage_setDragCard(page, dragCard);
    Panel_add(root, dragArena);

    return page;
}

;;DECONSTRUCT
fn EventsPage_destroy(EventsPage *page) {
    if (!page)
        return;
    CardPanel_destroy(eventsGetDragCard(page));
    Button_destroy(eventsGetClickBtn(page));
    Button_destroy(eventsGetResetBtn(page));
    Panel *root = eventsGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *EventsPage_panel(const EventsPage *page) {
    return page ? eventsGetRoot(page) : nullptr;
}

Panel *EventsPage_dragCard(const EventsPage *page) {
    if (!page)
        return nullptr;
    CardPanel *card = eventsGetDragCard(page);
    return card ? CardPanel_panel(card) : nullptr;
}

Panel *EventsPage_clickButtonPanel(const EventsPage *page) {
    if (!page)
        return nullptr;
    Button *btn = eventsGetClickBtn(page);
    return btn ? Button_panel(btn) : nullptr;
}

Panel *EventsPage_resetButtonPanel(const EventsPage *page) {
    if (!page)
        return nullptr;
    Button *btn = eventsGetResetBtn(page);
    return btn ? Button_panel(btn) : nullptr;
}

u32 EventsPage_clickCount(const EventsPage *page) {
    return page ? eventsGetClicks(page) : 0u;
}
