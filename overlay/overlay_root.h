#ifndef DARLING_OVERLAY_OVERLAY_ROOT_H
#define DARLING_OVERLAY_OVERLAY_ROOT_H

#include "vex.h"
#include "panel/panel.h"

#define OVERLAY_MAX_ENTRIES 32u

;;CLASSNAME("OverlayRoot")

typedef struct OverlayRoot OverlayRoot;

typedef fn (*OverlayDismissFn)(OverlayRoot *root, Panel *content, any userdata);

/**
 * Single mounted overlay entry inside OverlayRoot.
 *
 * Panel *scrim               - backdrop scrim Panel (owned by OverlayRoot)
 * Panel *content             - mounted overlay content Panel (borrowed)
 * Panel *owner               - optional owning anchor Panel whose visibility governs lifetime
 * bool modal                 - true to block background pointer/scroll events
 * bool dismissOnOutsideClick - true to pop on outside click
 * u32 scrimRGBA              - packed RGBA8 scrim color
 * OverlayDismissFn onDismiss - optional callback fired when dismissed
 * any userdata               - caller context passed to onDismiss
 */
typedef struct OverlayEntry {
    Panel *scrim;
    Panel *content;
    Panel *owner;
    bool modal;
    bool dismissOnOutsideClick;
    u32 scrimRGBA;
    OverlayDismissFn onDismiss;
    any userdata;
} OverlayEntry;

OverlayRoot *OverlayRoot_0();
OverlayRoot *OverlayRoot_2(f32 width, f32 height);
#define OverlayRoot(...) CONSTRUCTOR_DISPATCH(OverlayRoot, __VA_ARGS__)
fn OverlayRoot_destroy(OverlayRoot *root);

;;GETTER
Panel *OverlayRoot_panel(const OverlayRoot *root);

bool OverlayRoot_pushRaw(OverlayRoot *root, Panel *content, bool modal,
                         bool dismissOnOutsideClick, u32 scrimRGBA,
                         OverlayDismissFn onDismiss, any userdata);
#define OverlayRoot_push(root, contentLike, modal, dismissOnOutside, scrimRGBA, onDismiss, ud) \
    OverlayRoot_pushRaw((root), Panel_as(contentLike), (modal), (dismissOnOutside), \
                        (scrimRGBA), (onDismiss), (ud))

fn OverlayRoot_setEntryOwner(OverlayRoot *root, Panel *content, Panel *owner);
bool OverlayRoot_pruneHiddenOwners(OverlayRoot *root, Panel *const *roots, i32 rootCount);

bool OverlayRoot_removeRaw(OverlayRoot *root, Panel *content);
#define OverlayRoot_remove(root, contentLike) \
    OverlayRoot_removeRaw((root), Panel_as(contentLike))

fn OverlayRoot_clear(OverlayRoot *root);
u32 OverlayRoot_count(const OverlayRoot *root);
bool OverlayRoot_hasModal(const OverlayRoot *root);
bool OverlayRoot_topDismissOnOutside(const OverlayRoot *root);
fn OverlayRoot_dismissTop(OverlayRoot *root);
bool OverlayRoot_isScrimPanel(const OverlayRoot *root, const Panel *panel);
fn OverlayRoot_onResolveLayout(OverlayRoot *root, Rect resolvedRect);

#endif
