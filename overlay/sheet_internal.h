#ifndef DARLING_OVERLAY_SHEET_INTERNAL_H
#define DARLING_OVERLAY_SHEET_INTERNAL_H

#include "overlay/sheet.h"
#include "panel/panel_element.h"

/**
 * Internal storage for Sheet embedding Panel at offset 0.
 *
 * Panel base            - embedded drawer container Panel at offset 0
 * Panel *headerBar      - owned top header chrome Panel
 * Label *titleLabel     - owned title Label inside headerBar
 * Button *closeButton   - owned 'X' close Button inside headerBar
 * Panel *bodySlot       - owned clipped body host Panel below headerBar
 * Panel *content        - child content Panel mounted inside bodySlot
 * Frame *hostFrame      - borrowed Frame while open in OverlayRoot
 * Panel *previousFocus  - borrowed Panel focused prior to opening
 * SheetSide side        - anchored viewport edge
 * f32 extentPx          - configured drawer width or height
 * f32 progress          - normalized slide-in progress in [0.0, 1.0]
 * bool open             - true while mounted in OverlayRoot
 * bool closing          - re-entrancy guard during close
 * utf8 title[]          - NUL-terminated header title buffer
 * SheetCloseFn onCloseCb - optional close callback
 * any onCloseUd         - caller userdata passed to onCloseCb
 */
struct Sheet {
    ContentPanel base;
    Panel *headerBar;
    Label *titleLabel;
    Button *closeButton;
    Panel *bodySlot;
    Panel *content;
    Frame *hostFrame;
    Panel *previousFocus;
    SheetSide side;
    f32 extentPx;
    f32 progress;
    bool open;
    bool closing;
    utf8 title[SHEET_TITLE_CAP];
    SheetCloseFn onCloseCb;
    any onCloseUd;
};

#endif
