#ifndef DARLING_OVERLAY_TOAST_STACK_H
#define DARLING_OVERLAY_TOAST_STACK_H

/**
 * darling/overlay/toast_stack.h -- retained ToastStack notification coordinator.
 *
 * Embeds Panel at offset 0 and manages up to TOAST_STACK_MAX_ITEMS Toast cards.
 * When bound to a Frame via ToastStack_bindFrame, mounts bottom-right inside
 * Frame_overlay(frame) while active; or renders inside its own container Panel
 * when mounted directly in a Panel tree. Ticks auto-dismiss deadlines via
 * Panel_onTick without spawning background threads.
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"
#include "overlay/toast.h"

#define TOAST_STACK_MAX_ITEMS     16u
#define TOAST_STACK_DEFAULT_WIDTH 340.0f
#define TOAST_STACK_GAP           10.0f
#define TOAST_STACK_MARGIN        16.0f

;;CLASSNAME("ToastStack")

typedef struct ToastStack ToastStack;

/**
 * Allocates a ToastStack with default card width (340.0f).
 * @return newly allocated ToastStack, or nullptr on allocation failure
 */
ToastStack *ToastStack_0();

/**
 * Allocates a ToastStack with the specified card width.
 * @param width toast stack width in Frame units
 * @return newly allocated ToastStack, or nullptr on allocation failure
 */
ToastStack *ToastStack_1(f32 width);

#define ToastStack(...) CONSTRUCTOR_DISPATCH(ToastStack, __VA_ARGS__)

/**
 * Unmounts the ToastStack if open and destroys all active Toast children.
 * @param ts toast stack instance to destroy
 */
fn ToastStack_destroy(ToastStack *ts);

/**
 * Returns the embedded base Panel pointer for this ToastStack.
 * @param ts toast stack instance
 * @return base Panel pointer, or nullptr if ts is nullptr
 */
;;GETTER
Panel *ToastStack_panel(const ToastStack *ts);

/**
 * Binds a host Frame so the ToastStack renders bottom-right inside Frame_overlay.
 * @param ts    toast stack instance
 * @param frame borrowed host Frame (or nullptr to unbind)
 */
fn ToastStack_bindFrame(ToastStack *ts, Frame *frame);

/**
 * Creates and appends a Toast notification card to the stack.
 * @param ts          toast stack instance
 * @param title       notification headline text
 * @param message     notification body text
 * @param variant     semantic ToastVariant
 * @param durationSec auto-dismiss timeout in seconds (<= 0 disables timer)
 * @return borrowed Toast pointer (owned by ToastStack), or nullptr on failure
 */
Toast *ToastStack_push(ToastStack *ts, string title, string message,
                       ToastVariant variant, f32 durationSec);

/**
 * Dismisses and destroys the Toast at index, shifting newer toasts cleanly.
 * @param ts    toast stack instance
 * @param index zero-based active toast index
 * @return true if removed, false if index out of range
 */
bool ToastStack_dismiss(ToastStack *ts, u32 index);

/**
 * Dismisses and destroys all active Toasts in the stack.
 * @param ts toast stack instance
 */
fn ToastStack_clear(ToastStack *ts);

/**
 * Returns the number of active Toasts currently in the stack.
 * @param ts toast stack instance
 * @return active toast count
 */
u32 ToastStack_count(const ToastStack *ts);

/**
 * Returns the borrowed Toast pointer at index, or nullptr if out of range.
 * @param ts    toast stack instance
 * @param index zero-based toast index
 * @return Toast pointer or nullptr
 */
Toast *ToastStack_at(const ToastStack *ts, u32 index);

/**
 * Recomputes vertical stacking geometry for active Toast children.
 * @param ts           toast stack instance
 * @param resolvedRect resolved container bounds
 */
fn ToastStack_onResolveLayout(ToastStack *ts, Rect resolvedRect);

/**
 * Cleans up mounted overlay state before destruction.
 * @param ts toast stack instance
 */
fn ToastStack_onCleanup(ToastStack *ts);

#endif
