#ifndef DARLING_PANEL_ELEMENT_H
#define DARLING_PANEL_ELEMENT_H

/**
 * darling/panel/panel_element.h -- internal Panel element hierarchy and
 * single-block offset-0 inheritance layouts for darling.
 *
 * Hierarchy:
 *   Panel         (pure rect-first base: geometry, mat4 transform, renderBounds,
 *                  hitRect, styling, labels, images -- zero child array)
 *    +-- LeafPanel    (Panel + leafId; cannot hold child panels)
 *    |     +-- Button, SvgPanel, ScenePanel, ...
 *    +-- ContentPanel (Panel + children[]; owns child tree & mount semantics)
 *          +-- SplitPanel, ScrollPanel, FlexPanel, GridPanel, LayeredPanel,
 *              CardPanel, TabPanel, ListPanel, TablePanel, ...
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/scroll_panel.h"
#include "panel/flex_panel.h"
#include "panel/split_panel.h"
#include "panel/grid_panel.h"
#include "panel/layered_panel.h"
#include "panel/card_panel.h"
#include "panel/tab_panel.h"
#include "button/button.h"
#include "overlay/overlay_root.h"
#include "panel/markdown_panel.h"
#include "panel/svg_panel.h"
#include "overlay/menu.h"
#include "overlay/menu_bar.h"
#include "feedback/progress_bar.h"
#include "input/slider.h"
#include "combo/combo_box.h"
#include "list/list_panel.h"
#include "list/collapse_list_panel.h"
#include "panel/table_panel.h"

#define PANEL_MAX_IMAGES   4u
#define PANEL_MAX_LABELS   8u
#define TAB_PANEL_MAX_TABS 16u

;;CLASSNAME("PanelInternalLayer")

/**
 * Internal-only privileged stacking layer strictly above public LAYER_TOP4.
 * Excluded from public PanelLayer so callers cannot pass it into
 * Element_setLayer / Panel_setLayer. Reserved for internal overlays
 * (OverlayRoot, ComboBox popup, Menu, ContextMenu, Popover, Tooltip,
 * CommandPalette, ToastStack, Sheet).
 */
typedef enum PanelInternalLayer {
    LAYER_TOP_MAXIMUM = 5
} PanelInternalLayer;

/**
 * Canonical rect-first base Panel storage embedded at offset 0 of LeafPanel
 * and ContentPanel. Carries zero child-array storage; child ownership lives
 * strictly in ContentPanel.
 *
 * PanelHandler handler            - typed identity & concrete kind discriminant
 * PanelClass panelClass           - PANEL_CLASS_CONTENT or PANEL_CLASS_LEAF
 * u32 id                          - caller-assigned numeric identifier
 * string tag                      - optional symbolic tag
 * Panel *parent                   - borrowed parent node in Panel tree
 * f32 width / height              - authored (initial) dimensions in unscaled logical units
 * f32 currentWidth / currentHeight - current resolved dimensions (scale-agnostic, uiScale-applied)
 * f32 layoutWidth / layoutHeight  - optional parent-container layout size override
 * bool hasLayoutSize              - true when parent container overrides resolved size
 * f32 min/maxWidth, min/maxHeight - clamping bounds (0 = unclamped max)
 * f32 aspectRatio                 - locked width/height ratio
 * f32 locationX / locationY       - authored (initial) location relative to anchor
 * f32 currentLocationX / Y        - current resolved parent-relative location (scale-agnostic)
 * f32 layoutLocationX / Y         - optional parent-container layout location override
 * bool hasLayoutLocation          - true when parent container overrides resolved location
 * f32 min/maxLocX, min/maxLocY    - location clamp bounds when enabled
 * bool hasMinLoc / hasMaxLoc      - location clamp activation flags
 * f32 scaleX / scaleY             - element-local visual transform scale factors
 * f32 min/maxScaleX, min/maxScaleY - scale bounds
 * f32 uiScale                     - UI scale multiplier applied recursively to children/content only
 * f32 minUiScale / maxUiScale     - UI scale bounds
 * f32 inheritedUiScale            - accumulated ancestor uiScale applied to this panel itself
 * f32 rotation                    - clockwise Z rotation in degrees around pivot
 * f32 rotationX / rotationY       - 3D X/Y tilt angles in degrees
 * f32 perspective                 - 3D perspective distance
 * f32 minRotation / maxRotation   - rotation clamp bounds
 * PanelOrigin origin              - coordinate origin anchor on parent
 * PanelAnchor anchor              - attachment point on parent
 * PanelAnchor pivot               - reference pivot point on self
 * u32 stickyEdges                 - bitmask of PanelStickyEdge parent pins
 * PanelInsets margin              - inner inset applied to child bounds
 * PanelInsets padding             - outer inset applied to self inside parent
 * PanelInsets hitSlop             - pointer hit expansion insets
 * PanelLayer layer                - 9-band stacking layer (B4..B1, M, T1..T4)
 * i32 zIndex                      - per-layer sibling stacking order (push-down on collision)
 * Rect resolvedRect               - last layout-resolved rectangle in Frame space
 * Rect renderBounds               - absolute visual render envelope (with shadow/filter/badge/transform)
 * Rect hitRect                    - local interactive hit-test rectangle (with hitSlop only)
 * CornerRadius radius             - four independent corner radii (TL/TR/BR/BL)
 * f32 minRadius / maxRadius       - corner radius clamp bounds
 * u32 backgroundRGBA              - packed RGBA8 fill color
 * Gradient backgroundGradient     - optional multi-stop fill gradient
 * bool hasBackgroundGradient      - true when backgroundGradient is active
 * f32 resolvedUiScale             - inherited effective UI scale down the subtree
 * mat4f worldMatrix               - composed 3D model matrix in Frame units
 * f32 worldHomography[9]          - composed 3x3 planar homography to screen space
 * f32 invHomography[9]            - inverse 3x3 planar homography for hit-testing
 * bool hasWorldTransform          - true when any ancestor or self has transform
 * bool homographyInvertible       - true when worldHomography is invertible
 * u32 foregroundRGBA              - default RGBA8 text color for Labels
 * u32 borderRGBA                  - packed RGBA8 border stroke color
 * f32 borderWidth                 - scalar/max border width in Frame units
 * f32 min/maxBorderWidth          - border width clamp bounds
 * PanelInsets borderWidths        - per-edge CSS border widths (top/right/bottom/left)
 * f32 shadowOffsetX / Y / Blur    - drop shadow offset and Gaussian blur radius
 * u32 shadowRGBA                  - packed RGBA8 drop shadow color
 * f32 opacity                     - surface opacity in [0.0, 1.0]
 * f32 minOpacity / maxOpacity     - opacity clamp bounds
 * PanelBlendMode blendMode        - compositing blend mode (17 W3C modes)
 * ElementFilter *elementFilter    - whole-element GPU filter pointer (borrowed)
 * ElementFilter *backdropFilter   - backdrop behind-panel GPU filter pointer (borrowed)
 * ElementFilter *childFilter      - child-subtree GPU filter pointer (borrowed)
 * PanelVisibility visibility      - VISIBLE / HIDDEN / COLLAPSED mode
 * PanelPointerEvents pointerEvents - AUTO / NONE hit-test participation
 * i32 cursorType                  - OS cursor preference hint
 * bool hasBadge                   - accent badge circle toggle
 * f32 badgeOffsetX / Y / Radius   - badge geometry
 * u32 badgeFillRGBA / BorderRGBA  - badge colors
 * PanelImageSlot images[]         - attached image slots
 * u32 imageCount                  - active attached image count
 * Label *labels[]                 - owned Label pointers
 * u32 labelCount                  - active Label count
 * bool visible                    - visibility flag
 * bool clipLeft/Right/Up/Down     - per-edge child clipping flags
 * bool enabled/focusable/focused  - interaction state flags
 * bool resizable                  - interactive corner/edge resize flag
 * ElementResizeMode resizeAs      - interactive resize target (ELEMENT_RESIZE_SIZE or SCALE)
 * bool locked / lock*             - Figma-style mutation lock flags
 * bool draggable/hovered/pressed  - pointer interaction flags
 * bool fillParent                 - fill parent inner rect flag
 * bool ownedByFrame               - true when Frame owns root lifetime
 * u32 hoverBorderRGBA             - border color override while hovered
 * f32 hoverBorderWidth            - border width override while hovered
 * f32 hoverLiftY / pressLiftY     - vertical micro-elevation on hover/press
 * PanelTickFn onTickCb            - optional user per-frame tick hook
 * any onTickUd                    - user tick callback context
 * PanelLayoutFn onLayoutCb        - optional user post-layout hook
 * any onLayoutUd                  - user layout callback context
 * PanelKeyFn onKeyCb              - optional keyboard key callback
 * any onKeyUd                     - user key callback context
 * PanelCharFn onCharCb            - optional UTF-32 character input callback
 * any onCharUd                    - user char callback context
 * PanelFocusFn onFocusCb          - optional focus-changed callback
 * any onFocusUd                   - user focus callback context
 * PanelCleanupFn onCleanupCb      - optional subclass teardown hook
 * any onCleanupUd                 - user cleanup callback context
 * PanelContextMenuFn onContextMenuCb - optional right-click context menu hook
 * any onContextMenuUd             - user context menu callback context
 */
struct Panel {
    PanelHandler handler;
    PanelClass panelClass;
    u32 id;
    string tag;

    Panel *parent;

    f32 width;
    f32 height;
    f32 currentWidth;
    f32 currentHeight;
    f32 layoutWidth;
    f32 layoutHeight;
    bool hasLayoutSize;
    f32 minWidth;
    f32 minHeight;
    f32 maxWidth;
    f32 maxHeight;
    f32 aspectRatio;

    f32 locationX;
    f32 locationY;
    f32 currentLocationX;
    f32 currentLocationY;
    f32 layoutLocationX;
    f32 layoutLocationY;
    bool hasLayoutLocation;
    f32 minLocX;
    f32 minLocY;
    f32 maxLocX;
    f32 maxLocY;
    bool hasMinLoc;
    bool hasMaxLoc;

    f32 scaleX;
    f32 scaleY;
    f32 minScaleX;
    f32 minScaleY;
    f32 maxScaleX;
    f32 maxScaleY;
    f32 uiScale;
    f32 minUiScale;
    f32 maxUiScale;
    f32 rotation;
    f32 rotationX;
    f32 rotationY;
    f32 perspective;
    f32 minRotation;
    f32 maxRotation;

    PanelOrigin origin;
    PanelAnchor anchor;
    PanelAnchor pivot;
    u32 stickyEdges;
    PanelInsets margin;
    PanelInsets padding;
    PanelInsets hitSlop;
    PanelLayer layer;
    i32 zIndex;
    Rect resolvedRect;
    Rect renderBounds;
    Rect hitRect;

    CornerRadius radius;
    f32 minRadius;
    f32 maxRadius;
    u32 backgroundRGBA;
    Gradient backgroundGradient;
    bool hasBackgroundGradient;
    f32 inheritedUiScale;
    f32 resolvedUiScale;
    mat4f worldMatrix;
    f32 worldHomography[9];
    f32 invHomography[9];
    bool hasWorldTransform;
    bool homographyInvertible;
    u32 foregroundRGBA;
    u32 borderRGBA;
    f32 borderWidth;
    f32 minBorderWidth;
    f32 maxBorderWidth;
    PanelInsets borderWidths;
    f32 shadowOffsetX;
    f32 shadowOffsetY;
    f32 shadowBlur;
    u32 shadowRGBA;
    f32 opacity;
    f32 minOpacity;
    f32 maxOpacity;
    PanelBlendMode blendMode;
    ElementFilter *elementFilter;
    ElementFilter *backdropFilter;
    ElementFilter *childFilter;

    PanelVisibility visibility;
    PanelPointerEvents pointerEvents;
    i32 cursorType;

    bool hasBadge;
    f32 badgeOffsetX;
    f32 badgeOffsetY;
    f32 badgeRadius;
    u32 badgeFillRGBA;
    u32 badgeBorderRGBA;

    PanelImageSlot images[PANEL_MAX_IMAGES];
    u32 imageCount;
    Label *labels[PANEL_MAX_LABELS];
    u32 labelCount;

    bool visible;
    bool clipLeft;
    bool clipRight;
    bool clipUp;
    bool clipDown;
    bool enabled;
    bool focusable;
    bool focused;
    bool hideFocusRing;
    bool resizable;
    ElementResizeMode resizeAs;
    bool locked;
    bool lockLocation;
    bool lockSize;
    bool lockRotation;
    bool lockScale;
    bool lockAspectRatio;
    bool draggable;
    bool hovered;
    bool pressed;
    bool fillParent;
    bool overridePlacement;
    bool ownedByFrame;

    u32 hoverBorderRGBA;
    f32 hoverBorderWidth;
    f32 hoverLiftY;
    f32 pressLiftY;

    PanelTickFn onTickCb;
    any onTickUd;
    PanelLayoutFn onLayoutCb;
    any onLayoutUd;
    PanelKeyFn onKeyCb;
    any onKeyUd;
    PanelCharFn onCharCb;
    any onCharUd;
    PanelFocusFn onFocusCb;
    any onFocusUd;
    PanelCleanupFn onCleanupCb;
    any onCleanupUd;
    PanelContextMenuFn onContextMenuCb;
    any onContextMenuUd;
};

/**
 * LeafPanel storage inheriting Panel at offset 0 with zero child-array storage.
 *
 * Panel base - embedded rect-first Panel at offset 0
 * u32 leafId - caller or widget leaf identity
 */
struct LeafPanel {
    Panel base;
    u32 leafId;
};

/**
 * ContentPanel storage inheriting Panel at offset 0 and owning child Panels.
 *
 * Panel base       - embedded rect-first Panel at offset 0
 * Panel **children - owned growable child Panel pointer array
 * i32 childCount   - number of mounted children
 * i32 childCap     - allocated capacity of children array
 */
struct ContentPanel {
    Panel base;
    Panel **children;
    i32 childCount;
    i32 childCap;
};

/**
 * ScrollPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base      - embedded outer clipped viewport ContentPanel
 * Panel *contentHost     - inner transparent clip host keeping thumbs on top
 * Panel *content         - attached scrollable content Panel
 * Panel *hThumb          - horizontal scrollthumb Panel
 * Panel *vThumb          - vertical scrollthumb Panel
 * f32 viewW / viewH      - resolved viewport width and height
 * f32 contentW / H       - effective content width and height
 * f32 minContentW / H    - natural minimum content bounds before scrolling engages
 * f32 offsetX / offsetY  - clamped scroll offsets
 * f32 velocityX / Y      - momentum velocity in units/sec
 * f32 overshootX / Y     - elastic overscroll offset (STRETCH keystone)
 * f32 scrollFriction     - exponential damping rate
 * f32 scrollAcceleration - wheel impulse multiplier
 * ScrollKeystone keystone - active scroll feel preset
 * f32 thumbThickness     - scrollthumb bar thickness
 * f32 thumbRadius        - scrollthumb corner radius
 * f32 thumbInset         - margin from viewport edge
 * u32 thumbColorRGBA     - packed RGBA8 thumb color
 * bool fitWidth          - expand content to at least viewport bounds
 * u64 lastScrollActiveMs - clock timestamp of last active movement/latch
 * i8 lastScrollDirX      - latched horizontal scroll direction (-1, 0, +1)
 * i8 lastScrollDirY      - latched vertical scroll direction (-1, 0, +1)
 */
struct ScrollPanel {
    INHERITS(ContentPanel) ContentPanel base;
    Panel *contentHost;
    Panel *content;
    Panel *hThumb;
    Panel *vThumb;
    f32 viewW;
    f32 viewH;
    f32 contentW;
    f32 contentH;
    f32 minContentW;
    f32 minContentH;
    f32 offsetX;
    f32 offsetY;
    f32 velocityX;
    f32 velocityY;
    f32 overshootX;
    f32 overshootY;
    f32 stretchPeakX;
    f32 stretchPeakY;
    f32 stretchSettleSec;
    f32 stretchRetractSec;
    f32 scrollFriction;
    f32 scrollAcceleration;
    ScrollKeystone keystone;
    f32 thumbThickness;
    f32 thumbRadius;
    f32 thumbInset;
    u32 thumbColorRGBA;
    bool fitWidth;
    u64 lastScrollActiveMs;
    i8 lastScrollDirX;
    i8 lastScrollDirY;
};

/**
 * FlexPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base       - embedded host ContentPanel
 * FlexDirection direction - primary layout axis (FLEX_ROW or FLEX_COLUMN)
 * FlexAlign crossAlign    - cross-axis alignment (START, CENTER, END, STRETCH)
 * f32 gap                 - spacing between consecutive children
 * f32 padX / padY         - horizontal and vertical container padding
 */
struct FlexPanel {
    ContentPanel base;
    FlexDirection direction;
    FlexAlign crossAlign;
    f32 gap;
    f32 padX;
    f32 padY;
};

/**
 * SplitPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base                - embedded host ContentPanel
 * SplitOrientation orientation     - SPLIT_ROW or SPLIT_COLUMN
 * Panel *panes[]                   - mounted pane Panels in order
 * f32 fixedSizes[]                 - fixed pixel size for anchored/non-resizable panes
 * f32 weights[]                    - normalized flex share weights
 * bool anchored[]                  - per-pane anchor lock flags (default false)
 * bool resizable[]                 - per-pane divider resizable flags (default true)
 * u32 paneCount                    - number of mounted panes
 * SplitDivider dividers[]          - draggable divider handles between adjacent panes
 * u32 dividerCount                 - allocated divider handle count
 * f32 gap                          - spacing between split panes
 * f32 padX / padY                  - outer container padding
 * f32 minPaneSize                  - minimum draggable pane dimension in Frame units
 * bool dividersEnabled             - true when split dividers are visible/draggable
 * f32 dividerThickness             - divider grab-bar thickness
 * u32 dividerColorRGBA             - resting divider fill color
 * u32 dividerHoverRGBA             - hovered divider border color
 */
struct SplitPanel {
    INHERITS(ContentPanel) ContentPanel base;
    SplitOrientation orientation;
    Panel *panes[SPLIT_PANEL_MAX_PANES];
    f32 fixedSizes[SPLIT_PANEL_MAX_PANES];
    f32 weights[SPLIT_PANEL_MAX_PANES];
    bool anchored[SPLIT_PANEL_MAX_PANES];
    bool resizable[SPLIT_PANEL_MAX_PANES];
    u32 paneCount;
    SplitDivider dividers[SPLIT_PANEL_MAX_PANES];
    u32 dividerCount;
    f32 gap;
    f32 padX;
    f32 padY;
    f32 minPaneSize;
    bool dividersEnabled;
    f32 dividerThickness;
    u32 dividerColorRGBA;
    u32 dividerHoverRGBA;
};

/**
 * GridPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base - embedded host ContentPanel
 * u32 columns       - number of grid columns (>= 1)
 * f32 gapX/gapY     - horizontal and vertical cell gaps
 * f32 padX/padY     - outer grid padding
 * f32 rowHeight     - fixed row height (> 0) or 0 for equal auto split
 */
struct GridPanel {
    ContentPanel base;
    u32 columns;
    f32 gapX;
    f32 gapY;
    f32 padX;
    f32 padY;
    f32 rowHeight;
};

/**
 * LayeredPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base  - embedded host ContentPanel
 * LayeredSlot *slots - growable z-sorted layer slot array
 * u32 count          - active layer count
 * u32 capacity       - allocated slot capacity
 */
struct LayeredPanel {
    ContentPanel base;
    LayeredSlot *slots;
    u32 count;
    u32 capacity;
};

/**
 * CardPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base    - embedded card surface ContentPanel
 * Label *titleLabel    - card headline Label (owned by base)
 * Label *subtitleLabel - card subhead Label (owned by base)
 * u32 accentRGBA       - packed RGBA8 accent dot and hover border color
 */
struct CardPanel {
    ContentPanel base;
    Label *titleLabel;
    Label *subtitleLabel;
    u32 accentRGBA;
};

/**
 * TabPanel storage inheriting ContentPanel at offset 0.
 *
 * ContentPanel base         - embedded outer container ContentPanel
 * FlexPanel *bar            - top horizontal tab bar FlexPanel (child of base)
 * const TextAtlas *tabAtlas - optional custom TextAtlas for tab labels
 * f32 tabBarHeight          - tab bar height in Frame units
 * TabSlot slots[]           - registered tab button/page bindings
 * u32 count                 - active tab count
 * u32 activeIndex           - active tab index
 * TabChangeFn onChangeCb    - optional tab change callback
 * any onChangeUd            - tab change callback context
 */
struct TabPanel {
    ContentPanel base;
    FlexPanel *bar;
    const TextAtlas *tabAtlas;
    f32 tabBarHeight;
    TabSlot slots[TAB_PANEL_MAX_TABS];
    u32 count;
    u32 activeIndex;
    TabChangeFn onChangeCb;
    any onChangeUd;
};

/**
 * Button storage inheriting LeafPanel at offset 0 (zero child array).
 *
 * LeafPanel base       - embedded clickable button LeafPanel
 * Label *label         - centered caption Label (owned by base)
 * f32 rawWidth         - requested width or SIZE_AUTO
 * f32 rawHeight        - requested height or SIZE_AUTO
 * u32 normalBgRGBA     - resting fill color
 * u32 hoverBgRGBA      - hovered fill color
 * u32 pressBgRGBA      - pressed fill color
 * u32 activeBgRGBA     - active/selected fill color
 * u32 normalBorderRGBA - resting border color
 * u32 hoverBorderRGBA  - hovered/active border color
 * f32 borderWidth      - border stroke width
 * bool active          - selected/toggled state
 * ButtonClickFn onClickCb - click handler callback
 * any onClickUd        - click handler context
 */
struct Button {
    LeafPanel base;
    Label *label;
    f32 rawWidth;
    f32 rawHeight;
    u32 normalBgRGBA;
    u32 hoverBgRGBA;
    u32 pressBgRGBA;
    u32 activeBgRGBA;
    u32 normalBorderRGBA;
    u32 hoverBorderRGBA;
    f32 borderWidth;
    bool active;
    ButtonClickFn onClickCb;
    any onClickUd;
};

/** Base Panel, LeafPanel, and ContentPanel in-place initializers. */
bool Panel_initBase(Panel *p, f32 width, f32 height, PanelHandler handler);
bool LeafPanel_initBase(LeafPanel *lp, f32 width, f32 height, PanelHandler handler);
bool ContentPanel_initBase(ContentPanel *cp, f32 width, f32 height, PanelHandler handler);
fn ContentPanel_setParentLink(Panel *child, Panel *parent);
fn ContentPanel_destroyChildren(ContentPanel *cp);
fn Panel_setLayoutSize(Panel *panel, f32 width, f32 height);
fn Panel_setLayoutLocation(Panel *panel, f32 x, f32 y);
fn Panel_clearLayoutOverrides(Panel *panel);
fn Panel_setTopMaximumLayer(Panel *panel);
bool Panel_isTopMaximumLayer(const Panel *panel);

/** Flat type-switched internal lifecycle hooks (zero vtables). */
fn SplitPanel_onResolveLayout(SplitPanel *split, Rect resolvedRect);
fn ScrollPanel_onResolveLayout(ScrollPanel *scroll, Rect resolvedRect);
bool ScrollPanel_onPostResolveLayout(ScrollPanel *scroll);
bool ScrollPanel_onTickStep(ScrollPanel *scroll, f32 dtSeconds);
fn FlexPanel_onResolveLayout(FlexPanel *flex, Rect resolvedRect);
bool FlexPanel_onPostResolveLayout(FlexPanel *flex);
fn FlexPanel_contentExtent(const FlexPanel *flex, f32 *outW, f32 *outH);
fn GridPanel_onResolveLayout(GridPanel *grid, Rect resolvedRect);
fn TabPanel_onResolveLayout(TabPanel *tabs, Rect resolvedRect);
fn CardPanel_onResolveLayout(CardPanel *card, Rect resolvedRect);
fn Button_onResolveLayout(Button *button, Rect resolvedRect);
fn OverlayRoot_onResolveLayout(OverlayRoot *root, Rect resolvedRect);
fn MarkdownPanel_onResolveLayout(MarkdownPanel *mp, Rect resolvedRect);
fn MarkdownPanel_onCleanup(MarkdownPanel *mp);
fn SvgPanel_onResolveLayout(SvgPanel *p, Rect resolvedRect);
fn SvgPanel_onCleanup(SvgPanel *p);
fn LayeredPanel_onCleanup(LayeredPanel *layered);

/** Clock-aware scroll dispatch & latch helpers used by darling/frame. */
bool Panel_fireScrollAt(Panel *panel, f32 dx, f32 dy, u64 nowMs);
fn Panel_resetScrollLatches(Panel *panel);

/** Legacy ownership seam retained for ops layer compatibility. */
fn Panel_ownChild(Panel *parent, Panel *child);
bool Panel_disownChild(Panel *parent, Panel *child);

#endif
