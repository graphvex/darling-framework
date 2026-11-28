#ifndef DARLING_OVERLAY_TOAST_INTERNAL_H
#define DARLING_OVERLAY_TOAST_INTERNAL_H

#include "overlay/toast.h"
#include "panel/panel_element.h"

/**
 * Internal storage for Toast embedding Panel at offset 0.
 *
 * Panel base               - embedded notification card Panel at offset 0
 * Panel *accentBar         - owned vertical left variant accent bar Panel
 * Label *titleLabel        - owned headline Label
 * Label *messageLabel      - owned wrapped body message Label
 * Button *dismissButton    - owned top-right 'x' dismiss Button
 * ToastVariant variant     - active semantic ToastVariant
 * f32 width                - card width in Frame units
 * f32 durationSec          - auto-dismiss timeout (<= 0 disables timer)
 * f32 elapsedSec           - accumulated visible elapsed seconds
 * bool dismissible         - true when 'x' button is shown
 * bool dismissed           - true once dismissed or expired
 * bool managedByStack      - true when owned and ticked by a ToastStack
 * utf8 title[]             - NUL-terminated title buffer
 * utf8 message[]           - NUL-terminated message buffer
 * ToastDismissFn onDismissCb - optional dismiss notification callback
 * any onDismissUd          - caller context passed to onDismissCb
 */
struct Toast {
    ContentPanel base;
    Panel *accentBar;
    Label *titleLabel;
    Label *messageLabel;
    Button *dismissButton;
    ToastVariant variant;
    f32 width;
    f32 durationSec;
    f32 elapsedSec;
    bool dismissible;
    bool dismissed;
    bool managedByStack;
    utf8 title[TOAST_TITLE_CAP];
    utf8 message[TOAST_MESSAGE_CAP];
    ToastDismissFn onDismissCb;
    any onDismissUd;
};

fn Toast_setManagedByStack(Toast *t, bool managed);

#endif
