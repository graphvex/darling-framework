#ifndef DARLING_C23_EVENT_INVOKE_H
#define DARLING_C23_EVENT_INVOKE_H

#include "vex.h"
#include "ui/element.h"

/**
 * darling R4, c23/event_invoke.h
 *
 * THE EVENT INVOKER. Every element is an event target. Each event KIND has a
 * handler struct (its (discard)()s); each class opts in with IMPLEMENT_<KIND>_EVENT,
 * which generates <Class>_add<Kind>Event from the class name, the `##` IS the
 * class:
 *
 * // textarea.h
 * DECLARE_DOCUMENT_EVENT(Textarea);
 * // textarea.c
 * IMPLEMENT_EVENT(Textarea);      // all kinds, or one:
 * IMPLEMENT_DOCUMENT_EVENT(Textarea);   //  to  Textarea_addDocumentEvent(...)
 *
 * The generated wrapper finds the class's Element through <Class>_graphics and
 * registers there. The base register is Element_add<Kind>Event (Element is
 * itself a target). Dispatch hit-tests the tree and BUBBLES: the deepest element
 * under the point runs first, then each ancestor that registered.
 */

/** ── event kinds ───────────────────────────────────────────────────────────── */
enum {
    EV_MOUSE_DOWN = 0, EV_MOUSE_UP, EV_MOUSE_MOVE, EV_MOUSE_DRAG,
    EV_MOUSE_ENTER, EV_MOUSE_LEAVE,
    EV_SCROLL, EV_ZOOM,
    EV_KEY_DOWN, EV_KEY_UP,
    EV_TOUCH_DOWN, EV_TOUCH_MOVE, EV_TOUCH_UP,
    EV_DOCUMENT_CHANGED, EV_DOCUMENT_SELECTED,
    EV_KIND_COUNT
};

/** ── payloads (what a handler receives) ────────────────────────────────────── */
typedef struct Mouse { f32 x, y; i32 button; } Mouse;
typedef struct Scroll { f32 x, y, dx, dy; } Scroll;
typedef struct Zoom { f32 x, y, magnitude; } Zoom;
typedef struct Key { i32 code; } Key;
typedef struct Touch { f32 x, y; i32 id; } Touch;
typedef struct Document { string text; u32 start, end; } Document;

/** ── handler structs (the (discard)()s) ───────────────────────────────────────────── */
typedef struct MouseEvent {
    fn (*onDown)(Element *element, const Mouse *mouse, any userdata);
    fn (*onUp)(Element *element, const Mouse *mouse, any userdata);
    fn (*onMove)(Element *element, const Mouse *mouse, any userdata);
    fn (*onDrag)(Element *element, const Mouse *mouse, any userdata);
    fn (*onEnter)(Element *element, const Mouse *mouse, any userdata);
    fn (*onLeave)(Element *element, const Mouse *mouse, any userdata);
    any userdata;
} MouseEvent;
typedef struct ScrollEvent {
    fn (*onScroll)(Element *element, const Scroll *scroll, any userdata);
    any userdata;
} ScrollEvent;
typedef struct ZoomEvent {
    fn (*onZoom)(Element *element, const Zoom *zoom, any userdata);
    any userdata;
} ZoomEvent;
typedef struct KeyEvent {
    fn (*onDown)(Element *element, const Key *key, any userdata);
    fn (*onUp)(Element *element, const Key *key, any userdata);
    any userdata;
} KeyEvent;
typedef struct TouchEvent {
    fn (*onDown)(Element *element, const Touch *touch, any userdata);
    fn (*onMove)(Element *element, const Touch *touch, any userdata);
    fn (*onUp)(Element *element, const Touch *touch, any userdata);
    any userdata;
} TouchEvent;
typedef struct DocumentEvent {
    fn (*onChanged)(Element *element, const Document *document, any userdata);
    fn (*onSelected)(Element *element, const Document *document, any userdata);
    any userdata;
} DocumentEvent;

/** ── the base register (Element is itself a target) ────────────────────────── */
Element *Element_addMouseEvent(Element *element, MouseEvent handlers);
Element *Element_addScrollEvent(Element *element, ScrollEvent handlers);
Element *Element_addZoomEvent(Element *element, ZoomEvent handlers);
Element *Element_addKeyEvent(Element *element, KeyEvent handlers);
Element *Element_addTouchEvent(Element *element, TouchEvent handlers);
Element *Element_addDocumentEvent(Element *element, DocumentEvent handlers);

/** ── declarations (put in a class header) ──────────────────────────────────── */
#define DECLARE_MOUSE_EVENT(Class)    Class *Class##_addMouseEvent(Class *self, MouseEvent handlers)
#define DECLARE_SCROLL_EVENT(Class)   Class *Class##_addScrollEvent(Class *self, ScrollEvent handlers)
#define DECLARE_ZOOM_EVENT(Class)     Class *Class##_addZoomEvent(Class *self, ZoomEvent handlers)
#define DECLARE_KEY_EVENT(Class)      Class *Class##_addKeyEvent(Class *self, KeyEvent handlers)
#define DECLARE_TOUCH_EVENT(Class)    Class *Class##_addTouchEvent(Class *self, TouchEvent handlers)
#define DECLARE_DOCUMENT_EVENT(Class) Class *Class##_addDocumentEvent(Class *self, DocumentEvent handlers)
#define DECLARE_EVENTS(Class)                                                       \
    DECLARE_MOUSE_EVENT(Class); DECLARE_SCROLL_EVENT(Class); DECLARE_ZOOM_EVENT(Class); \
    DECLARE_KEY_EVENT(Class); DECLARE_TOUCH_EVENT(Class); DECLARE_DOCUMENT_EVENT(Class)

/** ── implementations (put in a class .c; the `##` IS the class) ────────────── */
#define IMPLEMENT_MOUSE_EVENT(Class)    Class *Class##_addMouseEvent(Class *self, MouseEvent h)    { Element_addMouseEvent(Class##_graphics(self), h);    return self; }
#define IMPLEMENT_SCROLL_EVENT(Class)   Class *Class##_addScrollEvent(Class *self, ScrollEvent h)  { Element_addScrollEvent(Class##_graphics(self), h);   return self; }
#define IMPLEMENT_ZOOM_EVENT(Class)     Class *Class##_addZoomEvent(Class *self, ZoomEvent h)      { Element_addZoomEvent(Class##_graphics(self), h);     return self; }
#define IMPLEMENT_KEY_EVENT(Class)      Class *Class##_addKeyEvent(Class *self, KeyEvent h)        { Element_addKeyEvent(Class##_graphics(self), h);      return self; }
#define IMPLEMENT_TOUCH_EVENT(Class)    Class *Class##_addTouchEvent(Class *self, TouchEvent h)    { Element_addTouchEvent(Class##_graphics(self), h);    return self; }
#define IMPLEMENT_DOCUMENT_EVENT(Class) Class *Class##_addDocumentEvent(Class *self, DocumentEvent h) { Element_addDocumentEvent(Class##_graphics(self), h); return self; }
#define IMPLEMENT_EVENTS(Class)                                                     \
    IMPLEMENT_MOUSE_EVENT(Class) IMPLEMENT_SCROLL_EVENT(Class) IMPLEMENT_ZOOM_EVENT(Class) \
    IMPLEMENT_KEY_EVENT(Class) IMPLEMENT_TOUCH_EVENT(Class) IMPLEMENT_DOCUMENT_EVENT(Class)

/**
 * ── dispatch ────────────────────────────────────────────────────────────────
 *
 * f32 x, y      - pointer (native px, top-left origin)
 * f32 dx, dy    - scroll / drag delta
 * f32 magnitude - zoom scale (1.0 = none)
 * i32 key       - key code or drag button
 * any native    - borrowed OS event (nullable)
 */
typedef struct Event {
    i32   kind;
    f32 x, y;
    f32 dx, dy;
    f32 magnitude;
    i32   key;
    any native;
} Event;

/** Tagged union storing one event group's handler table. */
typedef union EventHandlers {
    MouseEvent    mouse;
    ScrollEvent   scroll;
    ZoomEvent     zoom;
    KeyEvent      key;
    TouchEvent    touch;
    DocumentEvent document;
} EventHandlers;

/** Registry row binding one Element and event group to its handler table. */
typedef struct EventBinding {
    Element *element;
    i32      group;
    EventHandlers h;
} EventBinding;

bool Element_dispatchEvent(Element *root, const Event *event);
fn Element_clearEvents(Element *root);
i32  Element_eventBindingCount();

#endif /** DARLING_C23_EVENT_INVOKE_H */
