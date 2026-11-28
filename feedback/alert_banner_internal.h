#ifndef DARLING_FEEDBACK_ALERT_BANNER_INTERNAL_H
#define DARLING_FEEDBACK_ALERT_BANNER_INTERNAL_H

#include "feedback/alert_banner.h"
#include "panel/panel_element.h"

/**
 * Internal storage for AlertBanner embedding Panel at offset 0.
 *
 * Panel base                   - embedded banner Panel at offset 0
 * Panel *accentBar             - owned vertical left accent strip Panel
 * Label *badgeLabel            - owned variant icon/glyph Label
 * Label *titleLabel            - owned headline Label
 * Label *messageLabel          - owned wrapped body message Label
 * Button *actionButton         - owned optional action Button
 * Button *dismissButton        - owned dismiss 'x' Button
 * AlertVariant variant         - active AlertVariant
 * f32 width                    - configured banner width
 * bool dismissible             - true when dismiss Button is shown
 * bool hasAction               - true when action Button is configured
 * bool dismissed               - true after AlertBanner_dismiss
 * utf8 title[]                 - NUL-terminated headline buffer
 * utf8 message[]               - NUL-terminated message buffer
 * utf8 actionLabel[]           - NUL-terminated action button text
 * AlertBannerActionFn onActionCb  - optional action callback
 * any onActionUd               - caller context for onActionCb
 * AlertBannerDismissFn onDismissCb - optional dismiss callback
 * any onDismissUd              - caller context for onDismissCb
 */
struct AlertBanner {
    ContentPanel base;
    Panel *accentBar;
    Label *badgeLabel;
    Label *titleLabel;
    Label *messageLabel;
    Button *actionButton;
    Button *dismissButton;
    AlertVariant variant;
    f32 width;
    bool dismissible;
    bool hasAction;
    bool dismissed;
    utf8 title[ALERT_BANNER_TITLE_CAP];
    utf8 message[ALERT_BANNER_MESSAGE_CAP];
    utf8 actionLabel[ALERT_BANNER_ACTION_CAP];
    AlertBannerActionFn onActionCb;
    any onActionUd;
    AlertBannerDismissFn onDismissCb;
    any onDismissUd;
};

#endif
