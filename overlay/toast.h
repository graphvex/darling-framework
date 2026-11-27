#ifndef DARLING_OVERLAY_TOAST_H
#define DARLING_OVERLAY_TOAST_H

/**
 * darling/overlay/toast.h -- non-modal Toast notification card widget.
 *
 * Embeds Panel at offset 0 with a semantic variant accent bar, title and
 * wrapped message Labels, optional 'x' dismiss Button, and configurable
 * auto-dismiss timer stepped by an owner ToastStack or Panel_onTick.
 */

#include "vex.h"
#include "panel/panel.h"

#define TOAST_DEFAULT_WIDTH    340.0f
#define TOAST_DEFAULT_DURATION 4.0f
#define TOAST_TITLE_CAP        128u
#define TOAST_MESSAGE_CAP      512u

;;CLASSNAME("ToastVariant")

/**
 * Visual semantic variant for Toast cards.
 *
 * TOAST_INFO    - informational cyan/blue accent
 * TOAST_SUCCESS - success emerald accent
 * TOAST_WARNING - warning amber accent
 * TOAST_ERROR   - error crimson accent
 */
typedef enum ToastVariant {
    TOAST_INFO    = 0,
    TOAST_SUCCESS = 1,
    TOAST_WARNING = 2,
    TOAST_ERROR   = 3
} ToastVariant;

;;CLASSNAME("Toast")

typedef struct Toast Toast;

typedef fn (*ToastDismissFn)(Toast *toast, any userdata);

/**
 * Allocates an informational Toast card with default width (340.0f).
 * @param title   headline text
 * @param message body text
 * @return newly allocated Toast, or nullptr on allocation failure
 */
Toast *Toast_2(string title, string message);

/**
 * Allocates a Toast card with explicit variant and default width (340.0f).
 * @param title   headline text
 * @param message body text
 * @param variant semantic ToastVariant
 * @return newly allocated Toast, or nullptr on allocation failure
 */
Toast *Toast_3(string title, string message, ToastVariant variant);

/**
 * Allocates a Toast card with explicit variant and width.
 * @param title   headline text
 * @param message body text
 * @param variant semantic ToastVariant
 * @param width   card width in Frame units
 * @return newly allocated Toast, or nullptr on allocation failure
 */
Toast *Toast_4(string title, string message, ToastVariant variant, f32 width);

#define Toast(...) CONSTRUCTOR_DISPATCH(Toast, __VA_ARGS__)

/**
 * Destroys a detached Toast card and its child widgets.
 * @param t toast instance to destroy
 */
fn Toast_destroy(Toast *t);

/**
 * Returns the embedded base Panel pointer for this Toast.
 * @param t toast instance
 * @return base Panel pointer, or nullptr if t is nullptr
 */
;;GETTER
Panel *Toast_panel(const Toast *t);

/**
 * Returns the current semantic ToastVariant.
 * @param t toast instance
 * @return active ToastVariant
 */
ToastVariant Toast_variant(const Toast *t);

/**
 * Updates the Toast semantic variant and accent bar color.
 * @param t       toast instance
 * @param variant new ToastVariant
 */
fn Toast_setVariant(Toast *t, ToastVariant variant);

/**
 * Returns the Toast headline string.
 * @param t toast instance
 * @return NUL-terminated title text
 */
string Toast_title(const Toast *t);

/**
 * Updates the Toast headline text and recomputes card height.
 * @param t     toast instance
 * @param title new title string
 */
fn Toast_setTitle(Toast *t, string title);

/**
 * Returns the Toast message string.
 * @param t toast instance
 * @return NUL-terminated message text
 */
string Toast_message(const Toast *t);

/**
 * Updates the Toast message text and recomputes card height.
 * @param t       toast instance
 * @param message new message string
 */
fn Toast_setMessage(Toast *t, string message);

/**
 * Sets auto-dismiss duration in seconds (<= 0.0f disables auto-dismiss).
 * @param t       toast instance
 * @param seconds auto-dismiss timeout in seconds
 */
fn Toast_setDuration(Toast *t, f32 seconds);

/**
 * Returns the configured auto-dismiss duration in seconds.
 * @param t toast instance
 * @return duration in seconds
 */
f32 Toast_duration(const Toast *t);

/**
 * Returns remaining seconds before auto-dismiss (0.0f if sticky or expired).
 * @param t toast instance
 * @return remaining seconds
 */
f32 Toast_remaining(const Toast *t);

/**
 * Shows or hides the top-right dismiss 'x' Button.
 * @param t           toast instance
 * @param dismissible true to show dismiss button, false to hide
 */
fn Toast_setDismissible(Toast *t, bool dismissible);

/**
 * Queries whether the dismiss 'x' Button is visible.
 * @param t toast instance
 * @return true if dismissible
 */
bool Toast_isDismissible(const Toast *t);

/**
 * Registers a callback fired when the Toast is dismissed or expires.
 * @param t        toast instance
 * @param cb       dismiss callback
 * @param userdata caller context pointer
 */
fn Toast_onDismiss(Toast *t, ToastDismissFn cb, any userdata);

/**
 * Marks the Toast dismissed and invokes any registered dismiss callback.
 * @param t toast instance
 */
fn Toast_dismiss(Toast *t);

/**
 * Queries whether the Toast has already been dismissed.
 * @param t toast instance
 * @return true if dismissed
 */
bool Toast_isDismissed(const Toast *t);

/**
 * Advances the auto-dismiss timer by dtSeconds.
 * @param t         toast instance
 * @param dtSeconds elapsed seconds (> 0)
 * @return true if the Toast expired or is dismissed, false while active
 */
bool Toast_step(Toast *t, f32 dtSeconds);

#endif
