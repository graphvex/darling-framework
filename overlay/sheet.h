#ifndef DARLING_OVERLAY_SHEET_H
#define DARLING_OVERLAY_SHEET_H

/**
 * darling/overlay/sheet.h -- anchored slide-in modal Sheet drawer widget.
 *
 * Embeds Panel at offset 0 and mounts onto Frame_overlay(frame) with a dimmed
 * modal scrim, outside-click dismissal, Esc dismissal, animated slide-in
 * transition via Panel_onTick, and a title header with Close button.
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"

#define SHEET_DEFAULT_EXTENT 360.0f
#define SHEET_TITLE_CAP      128u

;;CLASSNAME("SheetSide")

/**
 * Anchor edge from which a Sheet drawer slides into the Frame viewport.
 *
 * SHEET_LEFT   - slides in from left edge
 * SHEET_RIGHT  - slides in from right edge
 * SHEET_TOP    - slides in from top edge
 * SHEET_BOTTOM - slides in from bottom edge
 */
typedef enum SheetSide {
    SHEET_LEFT   = 0,
    SHEET_RIGHT  = 1,
    SHEET_TOP    = 2,
    SHEET_BOTTOM = 3
} SheetSide;

;;CLASSNAME("Sheet")

typedef struct Sheet Sheet;

typedef fn (*SheetCloseFn)(Sheet *sheet, any userdata);

/**
 * Allocates a right-side Sheet drawer with default extent (360.0f).
 * @return newly allocated Sheet, or nullptr on allocation failure
 */
Sheet *Sheet_0();

/**
 * Allocates a Sheet drawer anchored to side with default extent (360.0f).
 * @param side anchored SheetSide
 * @return newly allocated Sheet, or nullptr on allocation failure
 */
Sheet *Sheet_1(SheetSide side);

/**
 * Allocates a Sheet drawer anchored to side with explicit extentPx.
 * @param side     anchored SheetSide
 * @param extentPx drawer width (left/right) or height (top/bottom) in Frame units
 * @return newly allocated Sheet, or nullptr on allocation failure
 */
Sheet *Sheet_2(SheetSide side, f32 extentPx);

/**
 * Allocates a titled Sheet drawer anchored to side with explicit extentPx.
 * @param side     anchored SheetSide
 * @param extentPx drawer width or height in Frame units
 * @param title    header title string
 * @return newly allocated Sheet, or nullptr on allocation failure
 */
Sheet *Sheet_3(SheetSide side, f32 extentPx, string title);

#define Sheet(...) CONSTRUCTOR_DISPATCH(Sheet, __VA_ARGS__)

/**
 * Closes the Sheet if open and destroys its Panel tree.
 * @param s sheet instance to destroy
 */
fn Sheet_destroy(Sheet *s);

/**
 * Returns the embedded base Panel pointer for this Sheet.
 * @param s sheet instance
 * @return base Panel pointer, or nullptr if s is nullptr
 */
;;GETTER
Panel *Sheet_panel(const Sheet *s);

/**
 * Returns the anchored SheetSide.
 * @param s sheet instance
 * @return active SheetSide
 */
SheetSide Sheet_side(const Sheet *s);

/**
 * Updates the anchored SheetSide and repositions if currently open.
 * @param s    sheet instance
 * @param side new SheetSide
 */
fn Sheet_setSide(Sheet *s, SheetSide side);

/**
 * Returns the configured extent in Frame units.
 * @param s sheet instance
 * @return extent in Frame units
 */
f32 Sheet_extent(const Sheet *s);

/**
 * Updates the drawer extent in Frame units.
 * @param s        sheet instance
 * @param extentPx new extent (> 0)
 */
fn Sheet_setExtent(Sheet *s, f32 extentPx);

/**
 * Updates the header title text.
 * @param s     sheet instance
 * @param title new title string
 */
fn Sheet_setTitle(Sheet *s, string title);

/**
 * Returns the header title string.
 * @param s sheet instance
 * @return NUL-terminated title string
 */
string Sheet_title(const Sheet *s);

/**
 * Replaces the content Panel inside the Sheet body slot.
 * @param s       sheet instance
 * @param content content Panel to mount (or nullptr to clear)
 */
fn Sheet_setContentRaw(Sheet *s, Panel *content);

#define Sheet_setContent(s, contentLike) \
    Sheet_setContentRaw((s), Panel_as(contentLike))

/**
 * Returns the currently bound content Panel inside the Sheet body slot.
 * @param s sheet instance
 * @return content Panel pointer, or nullptr if unset
 */
Panel *Sheet_content(const Sheet *s);

/**
 * Opens the Sheet modal drawer in Frame_overlay(frame) and starts slide-in animation.
 * @param s     sheet instance
 * @param frame target Frame owning OverlayRoot
 * @return true on success, false on invalid handles or overlay push failure
 */
bool Sheet_open(Sheet *s, Frame *frame);

/**
 * Closes the Sheet drawer and unmounts it from Frame_overlay if open.
 * @param s sheet instance
 */
fn Sheet_close(Sheet *s);

/**
 * Queries whether the Sheet is currently open.
 * @param s sheet instance
 * @return true while open, false otherwise
 */
bool Sheet_isOpen(const Sheet *s);

/**
 * Returns normalized slide-in animation progress in [0.0, 1.0].
 * @param s sheet instance
 * @return animation progress
 */
f32 Sheet_progress(const Sheet *s);

/**
 * Registers a close notification callback invoked when the Sheet dismisses.
 * @param s        sheet instance
 * @param cb       close callback
 * @param userdata caller context pointer
 */
fn Sheet_onClose(Sheet *s, SheetCloseFn cb, any userdata);

#endif
