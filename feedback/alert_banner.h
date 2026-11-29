#ifndef DARLING_FEEDBACK_ALERT_BANNER_H
#define DARLING_FEEDBACK_ALERT_BANNER_H

/**
 * darling/feedback/alert_banner.h -- semantic AlertBanner feedback widget.
 *
 * Embeds Panel at offset 0 with variant-colored surface/border/accent bar,
 * title and wrapped message Labels, optional action Button, and optional
 * dismiss 'x' Button.
 */

#include "vex.h"
#include "panel/panel.h"

#define ALERT_BANNER_DEFAULT_WIDTH 420.0f
#define ALERT_BANNER_TITLE_CAP     128u
#define ALERT_BANNER_MESSAGE_CAP   512u
#define ALERT_BANNER_ACTION_CAP    64u

;;CLASSNAME("AlertVariant")

/**
 * Semantic tone variants for AlertBanner.
 *
 * ALERT_INFO    - informational cyan/blue banner
 * ALERT_SUCCESS - success emerald banner
 * ALERT_WARNING - warning amber banner
 * ALERT_ERROR   - error crimson banner
 */
typedef enum AlertVariant {
    ALERT_INFO    = 0,
    ALERT_SUCCESS = 1,
    ALERT_WARNING = 2,
    ALERT_ERROR   = 3
} AlertVariant;

;;CLASSNAME("AlertBanner")

typedef struct AlertBanner AlertBanner;

typedef fn (*AlertBannerActionFn)(AlertBanner *banner, any userdata);
typedef fn (*AlertBannerDismissFn)(AlertBanner *banner, any userdata);

/**
 * Allocates an AlertBanner with default width (420.0f).
 * @param variant semantic AlertVariant
 * @param title   headline text
 * @param message body text
 * @return newly allocated AlertBanner, or nullptr on allocation failure
 */
AlertBanner *AlertBanner_3(AlertVariant variant, string title, string message);

/**
 * Allocates an AlertBanner with explicit width.
 * @param variant semantic AlertVariant
 * @param title   headline text
 * @param message body text
 * @param width   banner width in Frame units
 * @return newly allocated AlertBanner, or nullptr on allocation failure
 */
AlertBanner *AlertBanner_4(AlertVariant variant, string title, string message, f32 width);

#define AlertBanner(...) CONSTRUCTOR_DISPATCH(AlertBanner, __VA_ARGS__)

/**
 * Destroys a detached AlertBanner and its child widgets.
 * @param ab alert banner instance to destroy
 */
fn AlertBanner_destroy(AlertBanner *ab);

/**
 * Returns the embedded base Panel pointer for this AlertBanner.
 * @param ab alert banner instance
 * @return base Panel pointer, or nullptr if ab is nullptr
 */
;;GETTER
Panel *AlertBanner_panel(const AlertBanner *ab);

/**
 * Updates the AlertVariant and refreshes banner colors and badge glyph.
 * @param ab      alert banner instance
 * @param variant new AlertVariant
 */
fn AlertBanner_setVariant(AlertBanner *ab, AlertVariant variant);

/**
 * Returns the active AlertVariant.
 * @param ab alert banner instance
 * @return active AlertVariant
 */
AlertVariant AlertBanner_variant(const AlertBanner *ab);

/**
 * Updates the banner headline text and recomputes layout.
 * @param ab    alert banner instance
 * @param title new headline string
 */
fn AlertBanner_setTitle(AlertBanner *ab, string title);
fn AlertBanner_setTitleArgs(AlertBanner *ab, const PrintArg *args, bytes count);
#define AlertBanner_setTitle(ab, ...) \
    AlertBanner_setTitleArgs((ab), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))

/**
 * Returns the banner headline string.
 * @param ab alert banner instance
 * @return NUL-terminated title text
 */
string AlertBanner_title(const AlertBanner *ab);

/**
 * Updates the banner message text and recomputes layout.
 * @param ab      alert banner instance
 * @param message new message string
 */
fn AlertBanner_setMessage(AlertBanner *ab, string message);
fn AlertBanner_setMessageArgs(AlertBanner *ab, const PrintArg *args, bytes count);
#define AlertBanner_setMessage(ab, ...) \
    AlertBanner_setMessageArgs((ab), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))

/**
 * Returns the banner message string.
 * @param ab alert banner instance
 * @return NUL-terminated message text
 */
string AlertBanner_message(const AlertBanner *ab);

/**
 * Shows or hides the dismiss 'x' Button.
 * @param ab          alert banner instance
 * @param dismissible true to allow dismissal, false to hide button
 */
fn AlertBanner_setDismissible(AlertBanner *ab, bool dismissible);

/**
 * Queries whether the dismiss 'x' Button is visible.
 * @param ab alert banner instance
 * @return true if dismissible
 */
bool AlertBanner_isDismissible(const AlertBanner *ab);

/**
 * Queries whether the AlertBanner has been dismissed.
 * @param ab alert banner instance
 * @return true if dismissed
 */
bool AlertBanner_isDismissed(const AlertBanner *ab);

/**
 * Configures and displays an optional right-side action Button.
 * @param ab       alert banner instance
 * @param label    action button label text
 * @param cb       click callback invoked when clicked
 * @param userdata caller context pointer passed to cb
 */
fn AlertBanner_setAction(AlertBanner *ab, string label,
                         AlertBannerActionFn cb, any userdata);

/**
 * Hides and clears the optional action Button.
 * @param ab alert banner instance
 */
fn AlertBanner_clearAction(AlertBanner *ab);

/**
 * Registers a callback invoked when the AlertBanner is dismissed.
 * @param ab       alert banner instance
 * @param cb       dismiss callback
 * @param userdata caller context pointer
 */
fn AlertBanner_onDismiss(AlertBanner *ab, AlertBannerDismissFn cb, any userdata);

/**
 * Dismisses the AlertBanner (hides base Panel and fires onDismiss callback).
 * @param ab alert banner instance
 */
fn AlertBanner_dismiss(AlertBanner *ab);

/**
 * Recomputes child layout inside resolvedRect.
 * @param ab           alert banner instance
 * @param resolvedRect resolved bounds in Frame space
 */
fn AlertBanner_onResolveLayout(AlertBanner *ab, Rect resolvedRect);

#endif
