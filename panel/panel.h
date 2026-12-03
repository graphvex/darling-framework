#ifndef DARLING_PANEL_H
#define DARLING_PANEL_H

/**
 * darling/panel/panel.h -- canonical base Panel widget over collage RectBatch.
 *
 * Boundary:
 * darling Panel owns pure geometry, layout, visual styling, filters, blend
 * modes, lock metadata, and typed PanelHandler identity.
 * MouseEvent (darling/event) owns all pointer/mouse/text-drag event bindings,
 * keeping rendering and event dispatch cleanly separated.
 * Every specialized panel (ScrollPanel, FlexPanel, SplitPanel, GridPanel,
 * LayeredPanel, CardPanel, TabPanel) extends Panel via PanelHandler_of(...)
 * C23 _Generic polymorphic dispatch so every Panel_* function works directly
 * on any panel pointer without unwrapping.
 */

#include "vex.h"
#include "collage.h"
#include "label/label.h"

;;CLASSNAME("PanelAnchor")

typedef enum PanelAnchor {
    PART_TOP_LEFT     = 0,
    PART_TOP          = 1,
    PART_TOP_RIGHT    = 2,
    PART_LEFT         = 3,
    PART_CENTER       = 4,
    PART_RIGHT        = 5,
    PART_BOTTOM_LEFT  = 6,
    PART_BOTTOM       = 7,
    PART_BOTTOM_RIGHT = 8
} PanelAnchor;

typedef PanelAnchor PanelOrigin;

;;CLASSNAME("PanelStickyEdge")

typedef enum PanelStickyEdge {
    STICKY_NONE       = 0u,
    STICKY_LEFT       = 1u << 0,
    STICKY_TOP        = 1u << 1,
    STICKY_RIGHT      = 1u << 2,
    STICKY_BOTTOM     = 1u << 3,
    STICKY_HORIZONTAL = (1u << 0) | (1u << 2),
    STICKY_VERTICAL   = (1u << 1) | (1u << 3),
    STICKY_ALL        = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3),
} PanelStickyEdge;

;;CLASSNAME("PanelVisibility")

typedef enum PanelVisibility {
    PANEL_VISIBLE   = 0,
    PANEL_HIDDEN    = 1,
    PANEL_COLLAPSED = 2,
} PanelVisibility;

;;CLASSNAME("PanelPointerEvents")

typedef enum PanelPointerEvents {
    PANEL_POINTER_AUTO = 0,
    PANEL_POINTER_NONE = 1,
} PanelPointerEvents;

;;CLASSNAME("PanelLayer")

/**
 * Explicit 9-band stacking layer evaluated strictly before per-layer zIndex.
 * Every Panel defaults to LAYER_MIDDLE. A higher layer always renders and
 * hit-tests above a lower layer regardless of zIndex.
 */
typedef enum PanelLayer {
    LAYER_BOTTOM4 = -4,
    LAYER_BOTTOM3 = -3,
    LAYER_BOTTOM2 = -2,
    LAYER_BOTTOM1 = -1,
    LAYER_MIDDLE  = 0,
    LAYER_TOP1    = 1,
    LAYER_TOP2    = 2,
    LAYER_TOP3    = 3,
    LAYER_TOP4    = 4
} PanelLayer;

;;CLASSNAME("ElementResizeMode")

/**
 * Controls how interactive edge/corner resizing mutates a Panel.
 *
 * ELEMENT_RESIZE_SIZE  - mutates authored initialWidth and initialHeight (default)
 * ELEMENT_RESIZE_SCALE - mutates scaleX and scaleY while preserving initial dimensions
 */
typedef enum ElementResizeMode {
    ELEMENT_RESIZE_SIZE  = 0,
    ELEMENT_RESIZE_SCALE = 1
} ElementResizeMode;

;;CLASSNAME("PanelBlendMode")

/**
 * Compositing blend mode for a Panel surface.
 */
typedef enum PanelBlendMode {
    BLEND_NORMAL      = 0,
    BLEND_MULTIPLY    = 1,
    BLEND_SCREEN      = 2,
    BLEND_OVERLAY     = 3,
    BLEND_DARKEN      = 4,
    BLEND_LIGHTEN     = 5,
    BLEND_COLOR_DODGE = 6,
    BLEND_COLOR_BURN  = 7,
    BLEND_HARD_LIGHT  = 8,
    BLEND_SOFT_LIGHT  = 9,
    BLEND_DIFFERENCE  = 10,
    BLEND_EXCLUSION   = 11,
    BLEND_HUE         = 12,
    BLEND_SATURATION  = 13,
    BLEND_COLOR       = 14,
    BLEND_LUMINOSITY  = 15,
    BLEND_ADD         = 16
} PanelBlendMode;

;;CLASSNAME("PanelInsets")

/**
 * Four-edge inset value used for Panel margin (inner child inset), padding
 * (outer self inset), border widths, and pointer hit slop.
 *
 * f32 top    - top inset in logical pixels
 * f32 right  - right inset in logical pixels
 * f32 bottom - bottom inset in logical pixels
 * f32 left   - left inset in logical pixels
 */
typedef struct PanelInsets {
    f32 top;
    f32 right;
    f32 bottom;
    f32 left;
} PanelInsets;

PanelInsets PanelInsets_0();
PanelInsets PanelInsets_1(f32 all);
PanelInsets PanelInsets_4(f32 top, f32 right, f32 bottom, f32 left);
#define PanelInsets(...) CONSTRUCTOR_DISPATCH(PanelInsets, __VA_ARGS__)

;;CLASSNAME("ElementFilter")

;;CLASSNAME("PanelBlurMode")

/**
 * Blur algorithm selection for ElementFilter passes.
 *
 * BLUR_DUAL_KAWASE - multi-level downsample/upsample Kawase pyramid (default)
 * BLUR_GAUSSIAN    - separable 1D Gaussian convolution
 * BLUR_KAWASE      - single-resolution multi-pass diagonal Kawase blur
 * BLUR_BOX         - uniform separable box blur
 */
typedef enum PanelBlurMode {
    BLUR_DUAL_KAWASE = 0,
    BLUR_GAUSSIAN    = 1,
    BLUR_KAWASE      = 2,
    BLUR_BOX         = 3
} PanelBlurMode;

/**
 * Pointer-based visual filter style attachable to a Panel's element, backdrop,
 * or child filter slot (GPU filter shader passes).
 *
 * f32 blurRadius        - blur radius in pixels
 * f32 brightness        - brightness multiplier (default 1.0)
 * f32 contrast          - contrast multiplier (default 1.0)
 * f32 saturation        - saturation multiplier (default 1.0)
 * f32 grayscale         - grayscale blend [0.0, 1.0]
 * f32 hueRotate         - hue rotation in degrees
 * f32 invert            - color inversion blend [0.0, 1.0]
 * f32 sepia             - sepia tone blend [0.0, 1.0]
 * PanelBlurMode blurMode - blur algorithm (default BLUR_DUAL_KAWASE)
 * u32 _pad[7]           - alignment padding to 64 bytes
 */
CLASS(ElementFilter) {
    f32 blurRadius;
    f32 brightness;
    f32 contrast;
    f32 saturation;
    f32 grayscale;
    f32 hueRotate;
    f32 invert;
    f32 sepia;
    PanelBlurMode blurMode;
    u32 _pad[7];
};
static inline ElementFilter ElementFilter_zero()
{
    ElementFilter out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


_Static_assert(sizeof(ElementFilterData) == 64, "ElementFilter obeys 32-byte multiple (64B)");

ElementFilter ElementFilter_0();
#define ElementFilter(...) CONSTRUCTOR_DISPATCH(ElementFilter, __VA_ARGS__)
fn ElementFilter_destroy(ElementFilter *filter);
fn ElementFilter_setBlur(ElementFilter filter, f32 radius);
fn ElementFilter_setBlurMode(ElementFilter filter, PanelBlurMode mode);
PanelBlurMode ElementFilter_blurMode(ElementFilter filter);
fn ElementFilter_setBrightness(ElementFilter filter, f32 value);
fn ElementFilter_setContrast(ElementFilter filter, f32 value);
fn ElementFilter_setSaturation(ElementFilter filter, f32 value);
fn ElementFilter_setGrayscale(ElementFilter filter, f32 amount);
fn ElementFilter_setHueRotate(ElementFilter filter, f32 degrees);
fn ElementFilter_setInvert(ElementFilter filter, f32 amount);
fn ElementFilter_setSepia(ElementFilter filter, f32 amount);

;;CLASSNAME("ImageFitMode")

/**
 * Scaling and alignment policy for attached Panel images (12 modes).
 *
 * IMAGE_FIT_TOP_LEFT / IMAGE_FIT_NATIVE - 1:1 native pixels anchored top-left
 * IMAGE_FIT_ZOOM_FIT / IMAGE_FIT_CONTAIN - aspect-preserving fit inside box
 * IMAGE_FIT_ZOOM_FILL / IMAGE_FIT_COVER - aspect-preserving fill (cropped)
 * IMAGE_FIT_ZOOM_SCALE / IMAGE_FIT_STRETCH - fill box ignoring aspect ratio
 * IMAGE_FIT_TOP .. IMAGE_FIT_BOTTOM_RIGHT - 1:1 native pixels at 9 anchors
 */
typedef enum ImageFitMode {
    IMAGE_FIT_TOP_LEFT     = 0,
    IMAGE_FIT_NATIVE       = 0,
    IMAGE_FIT_ZOOM_FIT     = 1,
    IMAGE_FIT_CONTAIN      = 1,
    IMAGE_FIT_ZOOM_FILL    = 2,
    IMAGE_FIT_COVER        = 2,
    IMAGE_FIT_ZOOM_SCALE   = 3,
    IMAGE_FIT_STRETCH      = 3,
    IMAGE_FIT_TOP          = 4,
    IMAGE_FIT_TOP_RIGHT    = 5,
    IMAGE_FIT_LEFT         = 6,
    IMAGE_FIT_CENTER       = 7,
    IMAGE_FIT_RIGHT        = 8,
    IMAGE_FIT_BOTTOM_LEFT  = 9,
    IMAGE_FIT_BOTTOM       = 10,
    IMAGE_FIT_BOTTOM_RIGHT = 11
} ImageFitMode;

;;CLASSNAME("Panel")

/**
 * Attached collage Image surface (value GraphicsImage or borrowed universal
 * Image pointer such as zero-copy GraphicsBackingImage), placement box, fit
 * mode, and styling.
 *
 * GraphicsImage image  - value-copied GraphicsImage handle (when imageRef is nullptr)
 * const Image *imageRef - borrowed universal Image pointer (GraphicsImage or GraphicsBackingImage)
 * AnimatedImage anim  - optional multi-frame AnimatedImage sequence (borrowed)
 * u32 animFrame        - active animated frame index
 * f32 animElapsedMs    - accumulated time on active animated frame
 * i32 offsetX          - horizontal offset in logical pixels
 * i32 offsetY          - vertical offset in logical pixels
 * f32 width            - target width in logical pixels (0 = native width)
 * f32 height           - target height in logical pixels (0 = native height)
 * f32 opacity          - alpha multiplier in [0.0, 1.0]
 * ImageFitMode fit     - scaling and aspect fit policy
 * bool clipRadius      - true to clip image to owning Panel's corner radii
 */
typedef struct PanelImageSlot {
    GraphicsImage image;
    const Image *imageRef;
    AnimatedImage anim;
    u32 animFrame;
    f32 animElapsedMs;
    i32 offsetX;
    i32 offsetY;
    f32 width;
    f32 height;
    f32 opacity;
    ImageFitMode fit;
    bool clipRadius;
} PanelImageSlot;

;;CLASSNAME("PanelClass")

/**
 * Structural class discriminant separating child-owning ContentPanels from
 * child-free LeafPanels.
 *
 * PANEL_CLASS_CONTENT - ContentPanel owning a growable child Panel array
 * PANEL_CLASS_LEAF    - LeafPanel with leafId and zero child storage
 */
typedef enum PanelClass {
    PANEL_CLASS_CONTENT = 0,
    PANEL_CLASS_LEAF    = 1
} PanelClass;

CLASS(Panel);
static inline Panel Panel_zero()
{
    Panel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(LeafPanel);
static inline LeafPanel LeafPanel_zero()
{
    LeafPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ContentPanel);
static inline ContentPanel ContentPanel_zero()
{
    ContentPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}
static inline LeafPanel LeafPanel_fromPanel(Panel p)
{
    LeafPanel out;
    out.id = p.id;
    out.pointer = (LeafPanelData*) p.pointer;
    return out;
}
static inline ContentPanel ContentPanel_fromPanel(Panel p)
{
    ContentPanel out;
    out.id = p.id;
    out.pointer = (ContentPanelData*) p.pointer;
    return out;
}


CLASS(Accordion);
static inline Accordion Accordion_zero()
{
    Accordion out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(AlertBanner);
static inline AlertBanner AlertBanner_zero()
{
    AlertBanner out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Avatar);
static inline Avatar Avatar_zero()
{
    Avatar out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Badge);
static inline Badge Badge_zero()
{
    Badge out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Breadcrumb);
static inline Breadcrumb Breadcrumb_zero()
{
    Breadcrumb out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Canvas);
static inline Canvas Canvas_zero()
{
    Canvas out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(CardPanel);
static inline CardPanel CardPanel_zero()
{
    CardPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Checkbox);
static inline Checkbox Checkbox_zero()
{
    Checkbox out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Chip);
static inline Chip Chip_zero()
{
    Chip out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(CodeField);
static inline CodeField CodeField_zero()
{
    CodeField out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(CollapseListPanel);
static inline CollapseListPanel CollapseListPanel_zero()
{
    CollapseListPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ColorPicker);
static inline ColorPicker ColorPicker_zero()
{
    ColorPicker out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ColorSwatch);
static inline ColorSwatch ColorSwatch_zero()
{
    ColorSwatch out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ComboBox);
static inline ComboBox ComboBox_zero()
{
    ComboBox out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(CommandPalette);
static inline CommandPalette CommandPalette_zero()
{
    CommandPalette out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(DatePicker);
static inline DatePicker DatePicker_zero()
{
    DatePicker out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(FlexPanel);
static inline FlexPanel FlexPanel_zero()
{
    FlexPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(GridPanel);
static inline GridPanel GridPanel_zero()
{
    GridPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(InputOTP);
static inline InputOTP InputOTP_zero()
{
    InputOTP out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Kbd);
static inline Kbd Kbd_zero()
{
    Kbd out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Knob);
static inline Knob Knob_zero()
{
    Knob out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(LayeredPanel);
static inline LayeredPanel LayeredPanel_zero()
{
    LayeredPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ListPanel);
static inline ListPanel ListPanel_zero()
{
    ListPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(MarkdownPanel);
static inline MarkdownPanel MarkdownPanel_zero()
{
    MarkdownPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Menu);
static inline Menu Menu_zero()
{
    Menu out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(MenuBar);
static inline MenuBar MenuBar_zero()
{
    MenuBar out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(NumberInput);
static inline NumberInput NumberInput_zero()
{
    NumberInput out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(OverlayRoot);
static inline OverlayRoot OverlayRoot_zero()
{
    OverlayRoot out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Pagination);
static inline Pagination Pagination_zero()
{
    Pagination out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(PasswordField);
static inline PasswordField PasswordField_zero()
{
    PasswordField out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Pill);
static inline Pill Pill_zero()
{
    Pill out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Plot);
static inline Plot Plot_zero()
{
    Plot out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Popover);
static inline Popover Popover_zero()
{
    Popover out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ProgressBar);
static inline ProgressBar ProgressBar_zero()
{
    ProgressBar out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(RadioGroup);
static inline RadioGroup RadioGroup_zero()
{
    RadioGroup out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(RangeSlider);
static inline RangeSlider RangeSlider_zero()
{
    RangeSlider out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(RichLabel);
static inline RichLabel RichLabel_zero()
{
    RichLabel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ScrollBar);
static inline ScrollBar ScrollBar_zero()
{
    ScrollBar out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ScrollPanel);
static inline ScrollPanel ScrollPanel_zero()
{
    ScrollPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(SearchField);
static inline SearchField SearchField_zero()
{
    SearchField out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(SectionPanel);
static inline SectionPanel SectionPanel_zero()
{
    SectionPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Separator);
static inline Separator Separator_zero()
{
    Separator out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Sheet);
static inline Sheet Sheet_zero()
{
    Sheet out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Skeleton);
static inline Skeleton Skeleton_zero()
{
    Skeleton out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Slider);
static inline Slider Slider_zero()
{
    Slider out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Spinner);
static inline Spinner Spinner_zero()
{
    Spinner out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(SplitPanel);
static inline SplitPanel SplitPanel_zero()
{
    SplitPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(StatCard);
static inline StatCard StatCard_zero()
{
    StatCard out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Switch);
static inline Switch Switch_zero()
{
    Switch out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(TabPanel);
static inline TabPanel TabPanel_zero()
{
    TabPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(TablePanel);
static inline TablePanel TablePanel_zero()
{
    TablePanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(TextInput);
static inline TextInput TextInput_zero()
{
    TextInput out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Toast);
static inline Toast Toast_zero()
{
    Toast out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ToastStack);
static inline ToastStack ToastStack_zero()
{
    ToastStack out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ToggleGroup);
static inline ToggleGroup ToggleGroup_zero()
{
    ToggleGroup out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(VideoPanel);
static inline VideoPanel VideoPanel_zero()
{
    VideoPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(Button);
static inline Button Button_zero()
{
    Button out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(ScenePanel);
static inline ScenePanel ScenePanel_zero()
{
    ScenePanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

CLASS(SvgPanel);
static inline SvgPanel SvgPanel_zero()
{
    SvgPanel out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}


Panel LeafPanel_panel(LeafPanel leaf);
Panel ContentPanel_panel(ContentPanel content);
Panel Accordion_panel(Accordion target);
Panel AlertBanner_panel(AlertBanner target);
Panel Avatar_panel(Avatar target);
Panel Badge_panel(Badge target);
Panel Breadcrumb_panel(Breadcrumb target);
Panel Canvas_panel(Canvas target);
Panel CardPanel_panel(CardPanel target);
Panel Checkbox_panel(Checkbox target);
Panel Chip_panel(Chip target);
Panel CodeField_panel(CodeField target);
Panel CollapseListPanel_panel(CollapseListPanel target);
Panel ColorPicker_panel(ColorPicker target);
Panel ColorSwatch_panel(ColorSwatch target);
Panel ComboBox_panel(ComboBox target);
Panel CommandPalette_panel(CommandPalette target);
Panel DatePicker_panel(DatePicker target);
Panel FlexPanel_panel(FlexPanel target);
Panel GridPanel_panel(GridPanel target);
Panel InputOTP_panel(InputOTP target);
Panel Kbd_panel(Kbd target);
Panel Knob_panel(Knob target);
Panel LayeredPanel_panel(LayeredPanel target);
Panel ListPanel_panel(ListPanel target);
Panel MarkdownPanel_panel(MarkdownPanel target);
Panel Menu_panel(Menu target);
Panel MenuBar_panel(MenuBar target);
Panel NumberInput_panel(NumberInput target);
Panel OverlayRoot_panel(OverlayRoot target);
Panel Pagination_panel(Pagination target);
Panel PasswordField_panel(PasswordField target);
Panel Pill_panel(Pill target);
Panel Plot_panel(Plot target);
Panel Popover_panel(Popover target);
Panel ProgressBar_panel(ProgressBar target);
Panel RadioGroup_panel(RadioGroup target);
Panel RangeSlider_panel(RangeSlider target);
Panel RichLabel_panel(RichLabel target);
Panel ScrollBar_panel(ScrollBar target);
Panel ScrollPanel_panel(ScrollPanel target);
Panel SearchField_panel(SearchField target);
Panel SectionPanel_panel(SectionPanel target);
Panel Separator_panel(Separator target);
Panel Sheet_panel(Sheet target);
Panel Skeleton_panel(Skeleton target);
Panel Slider_panel(Slider target);
Panel Spinner_panel(Spinner target);
Panel SplitPanel_panel(SplitPanel target);
Panel StatCard_panel(StatCard target);
Panel Switch_panel(Switch target);
Panel TabPanel_panel(TabPanel target);
Panel TablePanel_panel(TablePanel target);
Panel TextInput_panel(TextInput target);
Panel Toast_panel(Toast target);
Panel ToastStack_panel(ToastStack target);
Panel ToggleGroup_panel(ToggleGroup target);
Panel VideoPanel_panel(VideoPanel target);
Panel Button_panel(Button target);
Panel ScenePanel_panel(ScenePanel target);
Panel SvgPanel_panel(SvgPanel target);

;;CLASSNAME("PanelKind")

/**
 * Runtime discriminant identifying which darling Panel type is bound inside a
 * generic PanelHandler slot or Panel base header.
 */
typedef enum PanelKind {
    PANEL_KIND_NONE    = 0,
    PANEL_KIND_PANEL   = 1,
    PANEL_KIND_SCROLL  = 2,
    PANEL_KIND_FLEX    = 3,
    PANEL_KIND_SPLIT   = 4,
    PANEL_KIND_GRID    = 5,
    PANEL_KIND_LAYERED = 6,
    PANEL_KIND_CARD          = 7,
    PANEL_KIND_TAB           = 8,
    PANEL_KIND_BUTTON        = 9,
    PANEL_KIND_OVERLAY       = 10,
    PANEL_KIND_PROGRESS_BAR  = 11,
    PANEL_KIND_SLIDER        = 12,
    PANEL_KIND_COMBO_BOX     = 13,
    PANEL_KIND_LIST          = 14,
    PANEL_KIND_COLLAPSE_LIST = 15,
    PANEL_KIND_TABLE         = 16,
    PANEL_KIND_MARKDOWN      = 17,
    PANEL_KIND_SVG           = 18,
    PANEL_KIND_MENU          = 19,
    PANEL_KIND_MENU_BAR      = 20
} PanelKind;

;;CLASSNAME("PanelHandler")

/**
 * Generic typed handle for any darling Panel container (strictly panels only).
 * Carries the underlying Panel pointer, the concrete typed container pointer,
 * and its runtime PanelKind identifier.
 *
 * Panel panel   - underlying darling Panel node
 * any instance   - concrete panel pointer (e.g. ScrollPanel , FlexPanel )
 * PanelKind kind - runtime discriminant identifying the concrete panel type
 */
typedef struct PanelHandler {
    Panel panel;
    any instance;
    PanelKind kind;
} PanelHandler;

static inline PanelHandler PanelHandler_fromSelf(PanelHandler h) {
    return h;
}
static inline PanelHandler PanelHandler_fromPanel(Panel p) {
    PanelHandler h;
    h.panel = p;
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_PANEL : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromScroll(ScrollPanel p) {
    PanelHandler h;
    h.panel = ScrollPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_SCROLL : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromFlex(FlexPanel p) {
    PanelHandler h;
    h.panel = FlexPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_FLEX : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromLeaf(LeafPanel p) {
    PanelHandler h;
    h.panel = LeafPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_PANEL : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromContent(ContentPanel p) {
    PanelHandler h;
    h.panel = ContentPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_PANEL : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromSplit(SplitPanel p) {
    PanelHandler h;
    h.panel = SplitPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_SPLIT : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromGrid(GridPanel p) {
    PanelHandler h;
    h.panel = GridPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_GRID : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromLayered(LayeredPanel p) {
    PanelHandler h;
    h.panel = LayeredPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_LAYERED : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromCard(CardPanel p) {
    PanelHandler h;
    h.panel = CardPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_CARD : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromTab(TabPanel p) {
    PanelHandler h;
    h.panel = TabPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_TAB : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromButton(Button p) {
    PanelHandler h;
    h.panel = Button_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_BUTTON : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromOverlay(OverlayRoot p) {
    PanelHandler h;
    h.panel = OverlayRoot_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_OVERLAY : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromProgressBar(ProgressBar p) {
    PanelHandler h;
    h.panel = ProgressBar_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_PROGRESS_BAR : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromSlider(Slider p) {
    PanelHandler h;
    h.panel = Slider_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_SLIDER : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromComboBox(ComboBox p) {
    PanelHandler h;
    h.panel = ComboBox_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_COMBO_BOX : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromList(ListPanel p) {
    PanelHandler h;
    h.panel = ListPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_LIST : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromCollapseList(CollapseListPanel p) {
    PanelHandler h;
    h.panel = CollapseListPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_COLLAPSE_LIST : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromTable(TablePanel p) {
    PanelHandler h;
    h.panel = TablePanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_TABLE : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromMarkdown(MarkdownPanel p) {
    PanelHandler h;
    h.panel = MarkdownPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_MARKDOWN : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromSvg(SvgPanel p) {
    PanelHandler h;
    h.panel = SvgPanel_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_SVG : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromMenu(Menu p) {
    PanelHandler h;
    h.panel = Menu_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_MENU : PANEL_KIND_NONE;
    return h;
}
static inline PanelHandler PanelHandler_fromMenuBar(MenuBar p) {
    PanelHandler h;
    h.panel = MenuBar_panel(p);
    h.instance = p.pointer;
    h.kind = p.pointer ? PANEL_KIND_MENU_BAR : PANEL_KIND_NONE;
    return h;
}

#define PanelHandler_of(target) _Generic((target), \
    PanelHandler: PanelHandler_fromSelf, \
    Panel : PanelHandler_fromPanel, \
    ScrollPanel : PanelHandler_fromScroll, \
    FlexPanel : PanelHandler_fromFlex, \
    LeafPanel : PanelHandler_fromLeaf, \
    ContentPanel : PanelHandler_fromContent, \
    SplitPanel : PanelHandler_fromSplit, \
    GridPanel : PanelHandler_fromGrid, \
    LayeredPanel : PanelHandler_fromLayered, \
    CardPanel : PanelHandler_fromCard, \
    TabPanel : PanelHandler_fromTab, \
    Button : PanelHandler_fromButton, \
    OverlayRoot : PanelHandler_fromOverlay, \
    ProgressBar : PanelHandler_fromProgressBar, \
    Slider : PanelHandler_fromSlider, \
    ComboBox : PanelHandler_fromComboBox, \
    ListPanel : PanelHandler_fromList, \
    CollapseListPanel : PanelHandler_fromCollapseList, \
    TablePanel : PanelHandler_fromTable, \
    MarkdownPanel : PanelHandler_fromMarkdown, \
    SvgPanel : PanelHandler_fromSvg, \
    Menu : PanelHandler_fromMenu, \
    MenuBar : PanelHandler_fromMenuBar \
)(target)

static inline Panel Panel_selfMut(Panel p)
{
    return p;
}
static inline Panel Panel_fromHandler(PanelHandler h)
{
    return h.panel;
}

#define ContentPanel_as(target) _Generic((target), \
    PanelHandler: Panel_fromHandler, \
    Panel : Panel_selfMut, \
    ContentPanel : ContentPanel_panel, \
    Accordion : Accordion_panel, \
    AlertBanner : AlertBanner_panel, \
    Avatar : Avatar_panel, \
    Badge : Badge_panel, \
    Breadcrumb : Breadcrumb_panel, \
    Canvas : Canvas_panel, \
    CardPanel : CardPanel_panel, \
    Checkbox : Checkbox_panel, \
    Chip : Chip_panel, \
    CodeField : CodeField_panel, \
    CollapseListPanel : CollapseListPanel_panel, \
    ColorPicker : ColorPicker_panel, \
    ColorSwatch : ColorSwatch_panel, \
    ComboBox : ComboBox_panel, \
    CommandPalette : CommandPalette_panel, \
    DatePicker : DatePicker_panel, \
    FlexPanel : FlexPanel_panel, \
    GridPanel : GridPanel_panel, \
    InputOTP : InputOTP_panel, \
    Kbd : Kbd_panel, \
    Knob : Knob_panel, \
    LayeredPanel : LayeredPanel_panel, \
    ListPanel : ListPanel_panel, \
    MarkdownPanel : MarkdownPanel_panel, \
    Menu : Menu_panel, \
    MenuBar : MenuBar_panel, \
    NumberInput : NumberInput_panel, \
    OverlayRoot : OverlayRoot_panel, \
    Pagination : Pagination_panel, \
    PasswordField : PasswordField_panel, \
    Pill : Pill_panel, \
    Plot : Plot_panel, \
    Popover : Popover_panel, \
    ProgressBar : ProgressBar_panel, \
    RadioGroup : RadioGroup_panel, \
    RangeSlider : RangeSlider_panel, \
    RichLabel : RichLabel_panel, \
    ScrollBar : ScrollBar_panel, \
    ScrollPanel : ScrollPanel_panel, \
    SearchField : SearchField_panel, \
    SectionPanel : SectionPanel_panel, \
    Separator : Separator_panel, \
    Sheet : Sheet_panel, \
    Skeleton : Skeleton_panel, \
    Slider : Slider_panel, \
    Spinner : Spinner_panel, \
    SplitPanel : SplitPanel_panel, \
    StatCard : StatCard_panel, \
    Switch : Switch_panel, \
    TabPanel : TabPanel_panel, \
    TablePanel : TablePanel_panel, \
    TextInput : TextInput_panel, \
    Toast : Toast_panel, \
    ToastStack : ToastStack_panel, \
    ToggleGroup : ToggleGroup_panel, \
    VideoPanel : VideoPanel_panel \
)(target)

#define Panel_as(target) _Generic((target), \
    PanelHandler: Panel_fromHandler, \
    Panel : Panel_selfMut, \
    ContentPanel : ContentPanel_panel, \
    Accordion : Accordion_panel, \
    AlertBanner : AlertBanner_panel, \
    Avatar : Avatar_panel, \
    Badge : Badge_panel, \
    Breadcrumb : Breadcrumb_panel, \
    Canvas : Canvas_panel, \
    CardPanel : CardPanel_panel, \
    Checkbox : Checkbox_panel, \
    Chip : Chip_panel, \
    CodeField : CodeField_panel, \
    CollapseListPanel : CollapseListPanel_panel, \
    ColorPicker : ColorPicker_panel, \
    ColorSwatch : ColorSwatch_panel, \
    ComboBox : ComboBox_panel, \
    CommandPalette : CommandPalette_panel, \
    DatePicker : DatePicker_panel, \
    FlexPanel : FlexPanel_panel, \
    GridPanel : GridPanel_panel, \
    InputOTP : InputOTP_panel, \
    Kbd : Kbd_panel, \
    Knob : Knob_panel, \
    LayeredPanel : LayeredPanel_panel, \
    ListPanel : ListPanel_panel, \
    MarkdownPanel : MarkdownPanel_panel, \
    Menu : Menu_panel, \
    MenuBar : MenuBar_panel, \
    NumberInput : NumberInput_panel, \
    OverlayRoot : OverlayRoot_panel, \
    Pagination : Pagination_panel, \
    PasswordField : PasswordField_panel, \
    Pill : Pill_panel, \
    Plot : Plot_panel, \
    Popover : Popover_panel, \
    ProgressBar : ProgressBar_panel, \
    RadioGroup : RadioGroup_panel, \
    RangeSlider : RangeSlider_panel, \
    RichLabel : RichLabel_panel, \
    ScrollBar : ScrollBar_panel, \
    ScrollPanel : ScrollPanel_panel, \
    SearchField : SearchField_panel, \
    SectionPanel : SectionPanel_panel, \
    Separator : Separator_panel, \
    Sheet : Sheet_panel, \
    Skeleton : Skeleton_panel, \
    Slider : Slider_panel, \
    Spinner : Spinner_panel, \
    SplitPanel : SplitPanel_panel, \
    StatCard : StatCard_panel, \
    Switch : Switch_panel, \
    TabPanel : TabPanel_panel, \
    TablePanel : TablePanel_panel, \
    TextInput : TextInput_panel, \
    Toast : Toast_panel, \
    ToastStack : ToastStack_panel, \
    ToggleGroup : ToggleGroup_panel, \
    VideoPanel : VideoPanel_panel, \
    LeafPanel : LeafPanel_panel, \
    Button : Button_panel, \
    ScenePanel : ScenePanel_panel, \
    SvgPanel : SvgPanel_panel \
)(target)

;;CLASSNAME("TextDragEvent")

/**
 * Scope-based text drag-selection event dispatched by Frame_handlePointer
 * whenever the user drags or multi-clicks across highlightable Labels inside a
 * Panel scope.
 *
 * Panel scope        - owning scope Panel whose highlightable Labels participate
 * Label anchorLabel  - first selected Label in document order (or nullptr)
 * Label focusLabel   - last selected Label in document order (or nullptr)
 * i32 anchorIndex     - anchor character offset in anchorLabel
 * i32 focusIndex      - focus character offset in focusLabel
 * f32 startX          - drag start X in Frame units
 * f32 startY          - drag start Y in Frame units
 * f32 currentX        - current pointer X in Frame units
 * f32 currentY        - current pointer Y in Frame units
 * u32 selectedLabels  - count of Labels currently carrying a non-empty selection
 * bool dragging       - true while mouse button is held, false on release
 */
typedef struct TextDragEvent {
    Panel scope;
    Label anchorLabel;
    Label focusLabel;
    i32 anchorIndex;
    i32 focusIndex;
    f32 startX;
    f32 startY;
    f32 currentX;
    f32 currentY;
    u32 selectedLabels;
    bool dragging;
} TextDragEvent;

#define PANEL_KEY_MOD_SHIFT (1u << 0)
#define PANEL_KEY_MOD_CTRL  (1u << 1)
#define PANEL_KEY_MOD_ALT   (1u << 2)
#define PANEL_KEY_MOD_CMD   (1u << 3)

typedef fn (*PanelHoverFn)(Panel panel, bool hovered, any userdata);
typedef fn (*PanelPointerFn)(Panel panel, f32 localX, f32 localY, any userdata);
typedef fn (*PanelDragFn)(Panel panel, f32 dx, f32 dy, any userdata);
typedef bool (*PanelScrollFn)(Panel panel, f32 dx, f32 dy, any userdata);
typedef bool (*PanelTickFn)(Panel panel, f32 dtSeconds, any userdata);
typedef fn (*PanelLayoutFn)(Panel panel, Rect resolvedRect, any userdata);
typedef fn (*PanelTextDragFn)(Panel panel, const TextDragEvent *event, any userdata);
typedef bool (*PanelKeyFn)(Panel panel, i32 keyCode, u32 modifiers, bool isRepeat, any userdata);
typedef bool (*PanelCharFn)(Panel panel, u32 codepoint, any userdata);
typedef fn (*PanelFocusFn)(Panel panel, bool focused, any userdata);
typedef fn (*PanelCleanupFn)(Panel panel, any userdata);
typedef fn (*PanelContextMenuFn)(Panel panel, f32 x, f32 y, any userdata);

;;CLASSNAME("MouseAdapter")

/**
 * Unified mouse event adapter bound through MouseEvent_setMouseAdapter.
 * Supports both inline MouseAdapter(hover, press, release, drag, scroll, ud)
 * construction and value-builder setters (MouseAdapter_setMouseHovered, etc.).
 *
 * PanelHoverFn onHovered    - hover enter/exit callback
 * PanelPointerFn onPressed  - mouse button press callback
 * PanelPointerFn onReleased - mouse button release callback
 * PanelDragFn onDragged     - mouse drag delta callback
 * PanelScrollFn onScrolled  - mouse wheel/trackpad scroll callback
 * any userdata              - caller context forwarded to callbacks
 */
typedef struct MouseAdapter {
    PanelHoverFn onHovered;
    PanelPointerFn onPressed;
    PanelPointerFn onReleased;
    PanelDragFn onDragged;
    PanelScrollFn onScrolled;
    any userdata;
} MouseAdapter;

MouseAdapter MouseAdapter_0();
MouseAdapter MouseAdapter_6(PanelHoverFn onHovered, PanelPointerFn onPressed,
                            PanelPointerFn onReleased, PanelDragFn onDragged,
                            PanelScrollFn onScrolled, any userdata);
#define MouseAdapter(...) CONSTRUCTOR_DISPATCH(MouseAdapter, __VA_ARGS__)

fn MouseAdapter_setMouseHovered(MouseAdapter *adapter, PanelHoverFn cb);
fn MouseAdapter_setMousePressed(MouseAdapter *adapter, PanelPointerFn cb);
fn MouseAdapter_setMouseReleased(MouseAdapter *adapter, PanelPointerFn cb);
fn MouseAdapter_setMouseDragged(MouseAdapter *adapter, PanelDragFn cb);
fn MouseAdapter_setMouseScrolled(MouseAdapter *adapter, PanelScrollFn cb);
fn MouseAdapter_setUserdata(MouseAdapter *adapter, any userdata);

/** Decoupled MouseEvent binding API (separates event handling from Panel rendering). */
fn MouseEvent_bindAdapter(Panel panel, MouseAdapter adapter);
fn MouseEvent_clearPanel(Panel panel);
#define MouseEvent_setMouseAdapter(container, adapter) \
    MouseEvent_bindAdapter(Panel_as(container), (adapter))

Panel Panel_0();
Panel Panel_2(f32 width, f32 height);
#define Panel(...) CONSTRUCTOR_DISPATCH(Panel, __VA_ARGS__)
fn Panel_destroy(Panel *panel);

LeafPanel LeafPanel_0();
LeafPanel LeafPanel_2(f32 width, f32 height);
#define LeafPanel(...) CONSTRUCTOR_DISPATCH(LeafPanel, __VA_ARGS__)
fn LeafPanel_destroy(LeafPanel *leaf);
u32 LeafPanel_leafId(LeafPanel leaf);
fn LeafPanel_setLeafId(LeafPanel leaf, u32 leafId);

ContentPanel ContentPanel_0();
ContentPanel ContentPanel_2(f32 width, f32 height);
#define ContentPanel(...) CONSTRUCTOR_DISPATCH(ContentPanel, __VA_ARGS__)
fn ContentPanel_destroy(ContentPanel *content);
bool ContentPanel_addPanel(ContentPanel parent, Panel child);
bool ContentPanel_removePanel(ContentPanel parent, Panel child);
#define ContentPanel_add(parent, child) \
    ContentPanel_addPanel(ContentPanel_fromPanel(ContentPanel_as(parent)), Panel_as(child))
#define ContentPanel_remove(parent, child) \
    ContentPanel_removePanel(ContentPanel_fromPanel(ContentPanel_as(parent)), Panel_as(child))
fn ContentPanel_clearChildren(ContentPanel parent);
bool ContentPanel_reorderChild(ContentPanel parent, Panel child, i32 newIndex);
i32 ContentPanel_childCount(ContentPanel parent);
Panel ContentPanel_child(ContentPanel parent, i32 index);

PanelClass Panel_class(Panel panel);
bool Panel_isContent(Panel panel);
bool Panel_isLeaf(Panel panel);

/** Identity, Handler & Tree hierarchy */
fn Panel_setHandler(Panel panel, PanelHandler handler);
PanelHandler Panel_handler(Panel panel);
PanelKind Panel_kind(Panel panel);
fn Panel_setId(Panel panel, u32 id);
u32 Panel_id(Panel panel);
fn Panel_setTag(Panel panel, string tag);
string Panel_tag(Panel panel);
bool Panel_add(Panel parent, Panel child);
bool Panel_remove(Panel parent, Panel child);
fn Panel_clearChildren(Panel parent);
bool Panel_reorderChild(Panel parent, Panel child, i32 newIndex);
i32 Panel_childCount(Panel panel);
Panel Panel_child(Panel panel, i32 index);
Panel Panel_parent(Panel panel);
bool Panel_isOwnedByFrame(Panel panel);
fn Panel_setOwnedByFrame(Panel panel, bool owned);

/** Location, Size, Min/Max bounds & Aspect Ratio Lock */
fn Panel_setLocation(Panel panel, f32 x, f32 y);
fn Panel_setLocationX(Panel panel, f32 x);
fn Panel_setLocationY(Panel panel, f32 y);
fn Panel_moveBy(Panel panel, f32 dx, f32 dy);
fn Panel_setMinLocation(Panel panel, f32 minX, f32 minY);
fn Panel_setMaxLocation(Panel panel, f32 maxX, f32 maxY);
fn Panel_clearLocationBounds(Panel panel);
fn Panel_setSize(Panel panel, f32 width, f32 height);
fn Panel_setWidth(Panel panel, f32 width);
fn Panel_setHeight(Panel panel, f32 height);
fn Panel_setMinSize(Panel panel, f32 minWidth, f32 minHeight);
fn Panel_setMaxSize(Panel panel, f32 maxWidth, f32 maxHeight);
fn Panel_setMinWidth(Panel panel, f32 minWidth);
fn Panel_setMaxWidth(Panel panel, f32 maxWidth);
fn Panel_setMinHeight(Panel panel, f32 minHeight);
fn Panel_setMaxHeight(Panel panel, f32 maxHeight);

/** Origin, Anchor, Pivot, 4-Edge Stickiness, Margin (children), Padding (self) & Z */
fn Panel_setOrigin(Panel panel, PanelOrigin origin);
fn Panel_setAnchor(Panel panel, PanelAnchor anchor);
fn Panel_setPivot(Panel panel, PanelAnchor pivot);
fn Panel_setStickiness(Panel panel, bool left, bool right, bool up, bool down);
fn Panel_setSticky(Panel panel, u32 stickyEdges);
fn Panel_setMargin(Panel panel, PanelInsets margin);
fn Panel_setMarginEdges(Panel panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setPadding(Panel panel, PanelInsets padding);
fn Panel_setPaddingEdges(Panel panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setLayer(Panel panel, PanelLayer layer);
fn Panel_setZ(Panel panel, i32 zIndex);
fn Panel_setZIndex(Panel panel, i32 zIndex);
fn Panel_setFillParent(Panel panel, bool fill);
fn Panel_setOverridePlacement(Panel panel, bool overridePlacement);
fn Panel_setOnLayout(Panel panel, PanelLayoutFn cb, any userdata);

/** Transforms (Scale, UI Scale, Rotation) & Min/Max clamps */
fn Panel_setScale(Panel panel, f32 scaleX, f32 scaleY);
fn Panel_setScaleX(Panel panel, f32 scaleX);
fn Panel_setScaleY(Panel panel, f32 scaleY);
fn Panel_setMinScale(Panel panel, f32 minScaleX, f32 minScaleY);
fn Panel_setMaxScale(Panel panel, f32 maxScaleX, f32 maxScaleY);
fn Panel_setUiScale(Panel panel, f32 uiScale);
fn Panel_setMinUiScale(Panel panel, f32 minUiScale);
fn Panel_setMaxUiScale(Panel panel, f32 maxUiScale);
fn Panel_setRotation(Panel panel, f32 degrees);
fn Panel_setRotation_2(Panel panel, f32 zDegrees);
fn Panel_setRotation_4(Panel panel, f32 xDegrees, f32 yDegrees, f32 zDegrees);
fn Panel_setRotationX(Panel panel, f32 degrees);
fn Panel_setRotationY(Panel panel, f32 degrees);
fn Panel_setRotationZ(Panel panel, f32 degrees);
fn Panel_setPerspective(Panel panel, f32 distance);
fn Panel_setMinRotation(Panel panel, f32 minDegrees);
fn Panel_setMaxRotation(Panel panel, f32 maxDegrees);

/** Colors (u8 0..255), Borders, Radius, Shadow, Opacity, BlendMode & ElementFilter slots */
fn Panel_setBackgroundColor(Panel panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBackground(Panel panel, u32 rgba);
fn Panel_setBackgroundGradient(Panel panel, Gradient grad);
fn Panel_clearBackgroundGradient(Panel panel);
fn Panel_setForegroundColor(Panel panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBorderColor(Panel panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBorderWidth(Panel panel, f32 width);
fn Panel_setBorderWidths(Panel panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setMinBorderWidth(Panel panel, f32 minW);
fn Panel_setMaxBorderWidth(Panel panel, f32 maxW);
fn Panel_setBorder(Panel panel, u32 rgba, f32 width);
fn Panel_setRadius(Panel panel, f32 radius);
fn Panel_setCornerRadius(Panel panel, CornerRadius radius);
fn Panel_setCornerRadii(Panel panel, f32 tl, f32 tr, f32 br, f32 bl);
fn Panel_setMinRadius(Panel panel, f32 minRadius);
fn Panel_setMaxRadius(Panel panel, f32 maxRadius);
fn Panel_setShadow(Panel panel, f32 offsetX, f32 offsetY, f32 blur, u32 rgba);
fn Panel_setShadowColor(Panel panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_clearShadow(Panel panel);
fn Panel_setBadge(Panel panel, f32 offsetX, f32 offsetY, f32 radius, u32 fillRGBA, u32 borderRGBA);
fn Panel_setOpacity(Panel panel, f32 opacity);
fn Panel_setMinOpacity(Panel panel, f32 minOpacity);
fn Panel_setMaxOpacity(Panel panel, f32 maxOpacity);
fn Panel_setBlendMode(Panel panel, PanelBlendMode mode);
fn Panel_setElementFilter(Panel panel, ElementFilter filter);
fn Panel_setBackdropFilter(Panel panel, ElementFilter filter);
fn Panel_setChildFilter(Panel panel, ElementFilter filter);
fn Panel_clearFilters(Panel panel);

/** Visibility, Per-Edge Clipping, Figma Locks, Resizable, HitSlop & State */
fn Panel_setVisibility(Panel panel, PanelVisibility visibility);
fn Panel_setVisible(Panel panel, bool visible);
fn Panel_setClipChildren(Panel panel, bool left, bool right, bool up, bool down);
fn Panel_setClipsChildren(Panel panel, bool clips);
fn Panel_setPointerEvents(Panel panel, PanelPointerEvents mode);
fn Panel_setCursor(Panel panel, i32 cursorType);
fn Panel_setEnabled(Panel panel, bool enabled);
fn Panel_setFocusable(Panel panel, bool focusable);
fn Panel_setFocused(Panel panel, bool focused);
fn Panel_setFocusRingVisible(Panel panel, bool visible);
fn Panel_setResizable(Panel panel, bool resizable);
fn Panel_setResizeAs(Panel panel, ElementResizeMode mode);
fn Panel_setHitSlop(Panel panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setLocked(Panel panel, bool locked);
fn Panel_setLockLocation(Panel panel, bool locked);
fn Panel_setLockSize(Panel panel, bool locked);
fn Panel_setLockRotation(Panel panel, bool locked);
fn Panel_setLockScale(Panel panel, bool locked);
fn Panel_setLockAspectRatio(Panel panel, bool locked);

/** Attached Media & Labels */
bool Panel_addImage(Panel panel, GraphicsImage image, i32 offsetX, i32 offsetY);
bool Panel_addImageFitted(Panel panel, GraphicsImage image, f32 x, f32 y,
                          f32 width, f32 height, ImageFitMode fit,
                          f32 opacity, bool clipRadius);
bool Panel_addImageRef(Panel panel, const Image *image, i32 offsetX, i32 offsetY);
bool Panel_addImageRefFitted(Panel panel, const Image *image, f32 x, f32 y,
                             f32 width, f32 height, ImageFitMode fit,
                             f32 opacity, bool clipRadius);
bool Panel_addAnimatedImage(Panel panel, AnimatedImage anim, f32 x, f32 y,
                            f32 width, f32 height, ImageFitMode fit,
                            f32 opacity, bool clipRadius);
fn Panel_clearImages(Panel panel);
bool Panel_addLabel(Panel panel, Label label);
u32 Panel_labelCount(Panel panel);
Label Panel_label(Panel panel, u32 index);
bool Panel_subtreeNeedsOffscreen(Panel panel);

/** Interactive state & event bindings (routed through decoupled MouseEvent registry) */
fn Panel_setHoverStyle(Panel panel, u32 borderRGBA, f32 borderWidth, f32 liftY);
fn Panel_setPressLift(Panel panel, f32 liftY);
fn Panel_setDraggable(Panel panel, bool draggable);
fn Panel_setHovered(Panel panel, bool hovered);
fn Panel_setPressed(Panel panel, bool pressed);
fn Panel_setMouseEvent(Panel panel, MouseAdapter adapter);
fn Panel_onHover(Panel panel, PanelHoverFn cb, any userdata);
fn Panel_onPress(Panel panel, PanelPointerFn cb, any userdata);
fn Panel_onRelease(Panel panel, PanelPointerFn cb, any userdata);
fn Panel_onDrag(Panel panel, PanelDragFn cb, any userdata);
fn Panel_onScroll(Panel panel, PanelScrollFn cb, any userdata);
fn Panel_onTick(Panel panel, PanelTickFn cb, any userdata);
fn Panel_onTextDrag(Panel panel, PanelTextDragFn cb, any userdata);
fn Panel_setOnKey(Panel panel, PanelKeyFn cb, any userdata);
fn Panel_setOnChar(Panel panel, PanelCharFn cb, any userdata);
fn Panel_setOnFocus(Panel panel, PanelFocusFn cb, any userdata);
fn Panel_setOnCleanup(Panel panel, PanelCleanupFn cb, any userdata);
fn Panel_setOnContextMenu(Panel panel, PanelContextMenuFn cb, any userdata);
bool Panel_dispatchKey(Panel panel, i32 keyCode, u32 modifiers, bool isRepeat);
bool Panel_dispatchChar(Panel panel, u32 codepoint);
fn Panel_dispatchFocus(Panel panel, bool focused);
bool Panel_dispatchContextMenu(Panel panel, f32 x, f32 y);

/** Queries (null-safe) */
f32 Panel_width(Panel panel);
f32 Panel_height(Panel panel);
f32 Panel_initialWidth(Panel panel);
f32 Panel_initialHeight(Panel panel);
f32 Panel_minWidth(Panel panel);
f32 Panel_minHeight(Panel panel);
f32 Panel_maxWidth(Panel panel);
f32 Panel_maxHeight(Panel panel);
f32 Panel_locationX(Panel panel);
f32 Panel_locationY(Panel panel);
f32 Panel_initialLocationX(Panel panel);
f32 Panel_initialLocationY(Panel panel);
f32 Panel_minLocationX(Panel panel);
f32 Panel_minLocationY(Panel panel);
f32 Panel_maxLocationX(Panel panel);
f32 Panel_maxLocationY(Panel panel);
f32 Panel_scaleX(Panel panel);
f32 Panel_scaleY(Panel panel);
f32 Panel_minScaleX(Panel panel);
f32 Panel_minScaleY(Panel panel);
f32 Panel_maxScaleX(Panel panel);
f32 Panel_maxScaleY(Panel panel);
f32 Panel_uiScale(Panel panel);
f32 Panel_minUiScale(Panel panel);
f32 Panel_maxUiScale(Panel panel);
f32 Panel_rotation(Panel panel);
f32 Panel_rotationX(Panel panel);
f32 Panel_rotationY(Panel panel);
f32 Panel_rotationZ(Panel panel);
f32 Panel_perspective(Panel panel);
f32 Panel_minRotation(Panel panel);
f32 Panel_maxRotation(Panel panel);
f32 Panel_radius(Panel panel);
CornerRadius Panel_cornerRadius(Panel panel);
f32 Panel_minRadius(Panel panel);
f32 Panel_maxRadius(Panel panel);
u32 Panel_backgroundColor(Panel panel);
u32 Panel_foregroundColor(Panel panel);
u32 Panel_borderColor(Panel panel);
f32 Panel_borderWidth(Panel panel);
PanelInsets Panel_borderWidths(Panel panel);
PanelInsets Panel_margin(Panel panel);
PanelInsets Panel_padding(Panel panel);
PanelInsets Panel_hitSlop(Panel panel);
PanelOrigin Panel_origin(Panel panel);
PanelAnchor Panel_anchor(Panel panel);
PanelAnchor Panel_pivot(Panel panel);
u32 Panel_sticky(Panel panel);
bool Panel_isStickyLeft(Panel panel);
bool Panel_isStickyRight(Panel panel);
bool Panel_isStickyUp(Panel panel);
bool Panel_isStickyDown(Panel panel);
PanelLayer Panel_layer(Panel panel);
i32 Panel_z(Panel panel);
i32 Panel_zIndex(Panel panel);
bool Panel_overridePlacement(Panel panel);
f32 Panel_opacity(Panel panel);
f32 Panel_minOpacity(Panel panel);
f32 Panel_maxOpacity(Panel panel);
PanelBlendMode Panel_blendMode(Panel panel);
ElementFilter Panel_elementFilter(Panel panel);
ElementFilter Panel_backdropFilter(Panel panel);
ElementFilter Panel_childFilter(Panel panel);
PanelVisibility Panel_visibility(Panel panel);
PanelPointerEvents Panel_pointerEvents(Panel panel);
i32 Panel_cursor(Panel panel);
bool Panel_isVisible(Panel panel);
bool Panel_clipsChildren(Panel panel);
bool Panel_isClipLeft(Panel panel);
bool Panel_isClipRight(Panel panel);
bool Panel_isClipUp(Panel panel);
bool Panel_isClipDown(Panel panel);
bool Panel_isEnabled(Panel panel);
bool Panel_isFocusable(Panel panel);
bool Panel_isFocused(Panel panel);
bool Panel_focusRingVisible(Panel panel);
bool Panel_isResizable(Panel panel);
ElementResizeMode Panel_resizeAs(Panel panel);
bool Panel_isLocked(Panel panel);
bool Panel_isLocationLocked(Panel panel);
bool Panel_isSizeLocked(Panel panel);
bool Panel_isRotationLocked(Panel panel);
bool Panel_isScaleLocked(Panel panel);
bool Panel_isAspectRatioLocked(Panel panel);
bool Panel_isHovered(Panel panel);
bool Panel_isPressed(Panel panel);
bool Panel_isDraggable(Panel panel);
bool Panel_fillsParent(Panel panel);
Rect Panel_resolvedRect(Panel panel);
f32 Panel_inheritedUiScale(Panel panel);
f32 Panel_effectiveUiScale(Panel panel);
Rect Panel_screenBounds(Panel panel);
Rect Panel_renderBounds(Panel panel);
Rect Panel_hitRect(Panel panel);
mat4f Panel_worldMatrix(Panel panel);
bool Panel_projectPoint(Panel panel, f32 localX, f32 localY, f32 *outX, f32 *outY);
bool Panel_unprojectPoint(Panel panel, f32 screenX, f32 screenY, f32 *outLocalX, f32 *outLocalY);
bool Panel_hasTransform(Panel panel);
bool Panel_homographyInvertible(Panel panel);
bool Panel_copyInvHomography(Panel panel, f32 outInvH[9]);

/**
 * Layout resolution (single source of truth for both Hit_resolve and rendering)
 * and collage rendering handoff.
 */
fn Panel_resolveLayout(Panel panel, Rect parentRect);
bool Panel_renderScaled(Panel panel, RectBatch batch, TextBatch textBatch,
                        Graphics g, ImageArena assetArena, ImageArena frameArena,
                        Image *target, Rect clip, f32 scale);
bool Panel_render(Panel panel, RectBatch batch, TextBatch textBatch,
                  Graphics g, ImageArena arena, Image *target, Rect clip);
bool Panel_renderWireframeScaled(Panel panel, RectBatch batch, Graphics g,
                                 ImageArena assetArena, ImageArena frameArena,
                                 Image *target, Rect clip, f32 scale);

/** Event firing hooks called by darling/frame pointer dispatcher. */
fn Panel_fireHover(Panel panel, bool hovered);
fn Panel_firePress(Panel panel, f32 localX, f32 localY);
fn Panel_fireRelease(Panel panel, f32 localX, f32 localY);
fn Panel_fireDrag(Panel panel, f32 dx, f32 dy);
bool Panel_fireScroll(Panel panel, f32 dx, f32 dy);
bool Panel_fireScrollAt(Panel panel, f32 dx, f32 dy, u64 nowMs);
fn Panel_resetScrollLatches(Panel panel);
fn Panel_fireTextDrag(Panel panel, const TextDragEvent *event);
bool Panel_tickTree(Panel panel, f32 dtSeconds);
bool Panel_syncReactiveTree(Panel panel);

/**
 * Polymorphic extends-Panel C23 _Generic dispatch: every Panel_* setter and
 * core operation works directly on Panel , ScrollPanel , FlexPanel ,
 * SplitPanel , GridPanel , LayeredPanel , CardPanel , TabPanel , or
 * PanelHandler without manual *_panel(...) unwrapping.
 */
#ifndef DARLING_PANEL_IMPL
#define Panel_add(parent, child) (Panel_add)(ContentPanel_as(parent), Panel_as(child))
#define Panel_remove(parent, child) (Panel_remove)(ContentPanel_as(parent), Panel_as(child))
#define Panel_setLocation(p, x, y) (Panel_setLocation)(Panel_as(p), (x), (y))
#define Panel_setLocationX(p, x) (Panel_setLocationX)(Panel_as(p), (x))
#define Panel_setLocationY(p, y) (Panel_setLocationY)(Panel_as(p), (y))
#define Panel_setMinLocation(p, x, y) (Panel_setMinLocation)(Panel_as(p), (x), (y))
#define Panel_setMaxLocation(p, x, y) (Panel_setMaxLocation)(Panel_as(p), (x), (y))
#define Panel_setSize(p, w, h) (Panel_setSize)(Panel_as(p), (w), (h))
#define Panel_setWidth(p, w) (Panel_setWidth)(Panel_as(p), (w))
#define Panel_setHeight(p, h) (Panel_setHeight)(Panel_as(p), (h))
#define Panel_setMinSize(p, w, h) (Panel_setMinSize)(Panel_as(p), (w), (h))
#define Panel_setMaxSize(p, w, h) (Panel_setMaxSize)(Panel_as(p), (w), (h))
#define Panel_setMinWidth(p, w) (Panel_setMinWidth)(Panel_as(p), (w))
#define Panel_setMaxWidth(p, w) (Panel_setMaxWidth)(Panel_as(p), (w))
#define Panel_setMinHeight(p, h) (Panel_setMinHeight)(Panel_as(p), (h))
#define Panel_setMaxHeight(p, h) (Panel_setMaxHeight)(Panel_as(p), (h))
#define Panel_setOrigin(p, o) (Panel_setOrigin)(Panel_as(p), (o))
#define Panel_setAnchor(p, a) (Panel_setAnchor)(Panel_as(p), (a))
#define Panel_setPivot(p, pv) (Panel_setPivot)(Panel_as(p), (pv))
#define Panel_setStickiness(p, l, r, u, d) (Panel_setStickiness)(Panel_as(p), (l), (r), (u), (d))
#define Panel_setMargin(p, m) (Panel_setMargin)(Panel_as(p), (m))
#define Panel_setMarginEdges(p, t, r, b, l) (Panel_setMarginEdges)(Panel_as(p), (t), (r), (b), (l))
#define Panel_setPadding(p, pd) (Panel_setPadding)(Panel_as(p), (pd))
#define Panel_setPaddingEdges(p, t, r, b, l) (Panel_setPaddingEdges)(Panel_as(p), (t), (r), (b), (l))
#define Panel_setLayer(p, l) (Panel_setLayer)(Panel_as(p), (l))
#define Panel_setZ(p, z) (Panel_setZ)(Panel_as(p), (z))
#define Panel_setZIndex(p, z) (Panel_setZIndex)(Panel_as(p), (z))
#define Panel_setFillParent(p, f) (Panel_setFillParent)(Panel_as(p), (f))
#define Panel_setOverridePlacement(p, o) (Panel_setOverridePlacement)(Panel_as(p), (o))
#define Panel_setScale(p, sx, sy) (Panel_setScale)(Panel_as(p), (sx), (sy))
#define Panel_setScaleX(p, sx) (Panel_setScaleX)(Panel_as(p), (sx))
#define Panel_setScaleY(p, sy) (Panel_setScaleY)(Panel_as(p), (sy))
#define Panel_setUiScale(p, s) (Panel_setUiScale)(Panel_as(p), (s))
#define Panel_setRotation_2(p, deg) (Panel_setRotation_2)(Panel_as(p), (deg))
#define Panel_setRotation_4(p, rx, ry, rz) (Panel_setRotation_4)(Panel_as(p), (rx), (ry), (rz))
#define Panel_setRotation_SELECT(_1, _2, _3, _4, NAME, ...) NAME
#define Panel_setRotation(...) \
    Panel_setRotation_SELECT(__VA_ARGS__, Panel_setRotation_4, _INVALID, Panel_setRotation_2)(__VA_ARGS__)
#define Panel_setRotationX(p, deg) (Panel_setRotationX)(Panel_as(p), (deg))
#define Panel_setRotationY(p, deg) (Panel_setRotationY)(Panel_as(p), (deg))
#define Panel_setRotationZ(p, deg) (Panel_setRotationZ)(Panel_as(p), (deg))
#define Panel_setPerspective(p, d) (Panel_setPerspective)(Panel_as(p), (d))
#define Panel_setBackgroundColor(p, r, g, b, a) (Panel_setBackgroundColor)(Panel_as(p), (r), (g), (b), (a))
#define Panel_setBackground(p, rgba) (Panel_setBackground)(Panel_as(p), (rgba))
#define Panel_setBackgroundGradient(p, grad) (Panel_setBackgroundGradient)(Panel_as(p), (grad))
#define Panel_clearBackgroundGradient(p) (Panel_clearBackgroundGradient)(Panel_as(p))
#define Panel_setForegroundColor(p, r, g, b, a) (Panel_setForegroundColor)(Panel_as(p), (r), (g), (b), (a))
#define Panel_setBorderColor(p, r, g, b, a) (Panel_setBorderColor)(Panel_as(p), (r), (g), (b), (a))
#define Panel_setBorderWidth(p, w) (Panel_setBorderWidth)(Panel_as(p), (w))
#define Panel_setBorderWidths(p, t, r, b, l) (Panel_setBorderWidths)(Panel_as(p), (t), (r), (b), (l))
#define Panel_setBorder(p, rgba, w) (Panel_setBorder)(Panel_as(p), (rgba), (w))
#define Panel_setRadius(p, r) (Panel_setRadius)(Panel_as(p), (r))
#define Panel_setCornerRadius(p, cr) (Panel_setCornerRadius)(Panel_as(p), (cr))
#define Panel_setCornerRadii(p, tl, tr, br, bl) (Panel_setCornerRadii)(Panel_as(p), (tl), (tr), (br), (bl))
#define Panel_setShadow(p, ox, oy, b, c) (Panel_setShadow)(Panel_as(p), (ox), (oy), (b), (c))
#define Panel_setShadowColor(p, r, g, b, a) (Panel_setShadowColor)(Panel_as(p), (r), (g), (b), (a))
#define Panel_clearShadow(p) (Panel_clearShadow)(Panel_as(p))
#define Panel_setBadge(p, ox, oy, rad, f, b) (Panel_setBadge)(Panel_as(p), (ox), (oy), (rad), (f), (b))
#define Panel_setOpacity(p, o) (Panel_setOpacity)(Panel_as(p), (o))
#define Panel_setBlendMode(p, m) (Panel_setBlendMode)(Panel_as(p), (m))
#define Panel_setElementFilter(p, f) (Panel_setElementFilter)(Panel_as(p), (f))
#define Panel_setBackdropFilter(p, f) (Panel_setBackdropFilter)(Panel_as(p), (f))
#define Panel_setChildFilter(p, f) (Panel_setChildFilter)(Panel_as(p), (f))
#define Panel_setVisible(p, v) (Panel_setVisible)(Panel_as(p), (v))
#define Panel_setClipChildren(p, l, r, u, d) (Panel_setClipChildren)(Panel_as(p), (l), (r), (u), (d))
#define Panel_setClipsChildren(p, c) (Panel_setClipsChildren)(Panel_as(p), (c))
#define Panel_setDraggable(p, d) (Panel_setDraggable)(Panel_as(p), (d))
#define Panel_setHoverStyle(p, c, w, l) (Panel_setHoverStyle)(Panel_as(p), (c), (w), (l))
#define Panel_setPressLift(p, l) (Panel_setPressLift)(Panel_as(p), (l))
#define Panel_addImage(p, img, ox, oy) (Panel_addImage)(Panel_as(p), (img), (ox), (oy))
#define Panel_addImageFitted(p, img, x, y, w, h, fit, op, cr) \
    (Panel_addImageFitted)(Panel_as(p), (img), (x), (y), (w), (h), (fit), (op), (cr))
#define Panel_addAnimatedImage(p, anim, x, y, w, h, fit, op, cr) \
    (Panel_addAnimatedImage)(Panel_as(p), (anim), (x), (y), (w), (h), (fit), (op), (cr))
#define Panel_clearImages(p) (Panel_clearImages)(Panel_as(p))
#define Panel_addLabel(p, lbl) (Panel_addLabel)(Panel_as(p), (lbl))
#define Panel_setFocusable(p, f) (Panel_setFocusable)(Panel_as(p), (f))
#define Panel_setFocused(p, f) (Panel_setFocused)(Panel_as(p), (f))
#define Panel_setEnabled(p, e) (Panel_setEnabled)(Panel_as(p), (e))
#define Panel_setCursor(p, c) (Panel_setCursor)(Panel_as(p), (c))
#define Panel_setLocked(p, l) (Panel_setLocked)(Panel_as(p), (l))
#define Panel_setLockLocation(p, l) (Panel_setLockLocation)(Panel_as(p), (l))
#define Panel_setLockSize(p, l) (Panel_setLockSize)(Panel_as(p), (l))
#define Panel_setLockRotation(p, l) (Panel_setLockRotation)(Panel_as(p), (l))
#define Panel_setLockScale(p, l) (Panel_setLockScale)(Panel_as(p), (l))
#define Panel_setLockAspectRatio(p, l) (Panel_setLockAspectRatio)(Panel_as(p), (l))
#define Panel_setResizable(p, r) (Panel_setResizable)(Panel_as(p), (r))
#define Panel_setResizeAs(p, m) (Panel_setResizeAs)(Panel_as(p), (m))
#define Panel_setHitSlop(p, t, r, b, l) (Panel_setHitSlop)(Panel_as(p), (t), (r), (b), (l))
#define Panel_setTag(p, t) (Panel_setTag)(Panel_as(p), (t))
#define Panel_onHover(p, cb, ud) (Panel_onHover)(Panel_as(p), (cb), (ud))
#define Panel_onPress(p, cb, ud) (Panel_onPress)(Panel_as(p), (cb), (ud))
#define Panel_onRelease(p, cb, ud) (Panel_onRelease)(Panel_as(p), (cb), (ud))
#define Panel_onDrag(p, cb, ud) (Panel_onDrag)(Panel_as(p), (cb), (ud))
#define Panel_onScroll(p, cb, ud) (Panel_onScroll)(Panel_as(p), (cb), (ud))
#define Panel_onTick(p, cb, ud) (Panel_onTick)(Panel_as(p), (cb), (ud))
#define Panel_onTextDrag(p, cb, ud) (Panel_onTextDrag)(Panel_as(p), (cb), (ud))
#define Panel_setOnLayout(p, cb, ud) (Panel_setOnLayout)(Panel_as(p), (cb), (ud))
#define Panel_setOnKey(p, cb, ud) (Panel_setOnKey)(Panel_as(p), (cb), (ud))
#define Panel_setOnChar(p, cb, ud) (Panel_setOnChar)(Panel_as(p), (cb), (ud))
#define Panel_setOnFocus(p, cb, ud) (Panel_setOnFocus)(Panel_as(p), (cb), (ud))
#define Panel_setOnCleanup(p, cb, ud) (Panel_setOnCleanup)(Panel_as(p), (cb), (ud))
#define Panel_setOnContextMenu(p, cb, ud) (Panel_setOnContextMenu)(Panel_as(p), (cb), (ud))
#define Panel_width(p) (Panel_width)(Panel_as(p))
#define Panel_height(p) (Panel_height)(Panel_as(p))
#define Panel_initialWidth(p) (Panel_initialWidth)(Panel_as(p))
#define Panel_initialHeight(p) (Panel_initialHeight)(Panel_as(p))
#define Panel_locationX(p) (Panel_locationX)(Panel_as(p))
#define Panel_locationY(p) (Panel_locationY)(Panel_as(p))
#define Panel_initialLocationX(p) (Panel_initialLocationX)(Panel_as(p))
#define Panel_initialLocationY(p) (Panel_initialLocationY)(Panel_as(p))
#define Panel_resizeAs(p) (Panel_resizeAs)(Panel_as(p))
#define Panel_inheritedUiScale(p) (Panel_inheritedUiScale)(Panel_as(p))
#define Panel_effectiveUiScale(p) (Panel_effectiveUiScale)(Panel_as(p))
#define Panel_parent(p) (Panel_parent)(Panel_as(p))
#define Panel_layer(p) (Panel_layer)(Panel_as(p))
#define Panel_z(p) (Panel_z)(Panel_as(p))
#define Panel_zIndex(p) (Panel_zIndex)(Panel_as(p))
#define Panel_overridePlacement(p) (Panel_overridePlacement)(Panel_as(p))
#define Panel_isVisible(p) (Panel_isVisible)(Panel_as(p))
#define Panel_resolvedRect(p) (Panel_resolvedRect)(Panel_as(p))

/**
 * Canonical Element_* polymorphic C23 _Generic surface mirroring every
 * Panel_* operation across all concrete darling element types.
 */
#define Element_add(parent, child) (Panel_add)(ContentPanel_as(parent), Panel_as(child))
#define Element_remove(parent, child) (Panel_remove)(ContentPanel_as(parent), Panel_as(child))
#define Element_clearChildren(el) (Panel_clearChildren)(Panel_as(el))
#define Element_reorderChild(parent, child, idx) (Panel_reorderChild)(ContentPanel_as(parent), Panel_as(child), (idx))
#define Element_childCount(el) (Panel_childCount)(Panel_as(el))
#define Element_child(el, idx) (Panel_child)(Panel_as(el), (idx))
#define Element_parent(el) (Panel_parent)(Panel_as(el))
#define Element_setId(el, id) (Panel_setId)(Panel_as(el), (id))
#define Element_id(el) (Panel_id)(Panel_as(el))
#define Element_setTag(el, t) (Panel_setTag)(Panel_as(el), (t))
#define Element_tag(el) (Panel_tag)(Panel_as(el))
#define Element_setLocation(el, x, y) (Panel_setLocation)(Panel_as(el), (x), (y))
#define Element_setLocationX(el, x) (Panel_setLocationX)(Panel_as(el), (x))
#define Element_setLocationY(el, y) (Panel_setLocationY)(Panel_as(el), (y))
#define Element_moveBy(el, dx, dy) (Panel_moveBy)(Panel_as(el), (dx), (dy))
#define Element_setMinLocation(el, x, y) (Panel_setMinLocation)(Panel_as(el), (x), (y))
#define Element_setMaxLocation(el, x, y) (Panel_setMaxLocation)(Panel_as(el), (x), (y))
#define Element_clearLocationBounds(el) (Panel_clearLocationBounds)(Panel_as(el))
#define Element_setSize(el, w, h) (Panel_setSize)(Panel_as(el), (w), (h))
#define Element_setWidth(el, w) (Panel_setWidth)(Panel_as(el), (w))
#define Element_setHeight(el, h) (Panel_setHeight)(Panel_as(el), (h))
#define Element_setMinSize(el, w, h) (Panel_setMinSize)(Panel_as(el), (w), (h))
#define Element_setMaxSize(el, w, h) (Panel_setMaxSize)(Panel_as(el), (w), (h))
#define Element_setMinWidth(el, w) (Panel_setMinWidth)(Panel_as(el), (w))
#define Element_setMaxWidth(el, w) (Panel_setMaxWidth)(Panel_as(el), (w))
#define Element_setMinHeight(el, h) (Panel_setMinHeight)(Panel_as(el), (h))
#define Element_setMaxHeight(el, h) (Panel_setMaxHeight)(Panel_as(el), (h))
#define Element_setOrigin(el, o) (Panel_setOrigin)(Panel_as(el), (o))
#define Element_setAnchor(el, a) (Panel_setAnchor)(Panel_as(el), (a))
#define Element_setPivot(el, pv) (Panel_setPivot)(Panel_as(el), (pv))
#define Element_setStickiness(el, l, r, u, d) (Panel_setStickiness)(Panel_as(el), (l), (r), (u), (d))
#define Element_setSticky(el, s) (Panel_setSticky)(Panel_as(el), (s))
#define Element_setMargin(el, m) (Panel_setMargin)(Panel_as(el), (m))
#define Element_setMarginEdges(el, t, r, b, l) (Panel_setMarginEdges)(Panel_as(el), (t), (r), (b), (l))
#define Element_setPadding(el, pd) (Panel_setPadding)(Panel_as(el), (pd))
#define Element_setPaddingEdges(el, t, r, b, l) (Panel_setPaddingEdges)(Panel_as(el), (t), (r), (b), (l))
#define Element_setLayer(el, l) (Panel_setLayer)(Panel_as(el), (l))
#define Element_layer(el) (Panel_layer)(Panel_as(el))
#define Element_setZ(el, z) (Panel_setZ)(Panel_as(el), (z))
#define Element_z(el) (Panel_z)(Panel_as(el))
#define Element_setZIndex(el, z) (Panel_setZIndex)(Panel_as(el), (z))
#define Element_zIndex(el) (Panel_zIndex)(Panel_as(el))
#define Element_setFillParent(el, f) (Panel_setFillParent)(Panel_as(el), (f))
#define Element_setOverridePlacement(el, o) (Panel_setOverridePlacement)(Panel_as(el), (o))
#define Element_setScale(el, sx, sy) (Panel_setScale)(Panel_as(el), (sx), (sy))
#define Element_setScaleX(el, sx) (Panel_setScaleX)(Panel_as(el), (sx))
#define Element_setScaleY(el, sy) (Panel_setScaleY)(Panel_as(el), (sy))
#define Element_setMinScale(el, sx, sy) (Panel_setMinScale)(Panel_as(el), (sx), (sy))
#define Element_setMaxScale(el, sx, sy) (Panel_setMaxScale)(Panel_as(el), (sx), (sy))
#define Element_setUiScale(el, s) (Panel_setUiScale)(Panel_as(el), (s))
#define Element_setMinUiScale(el, s) (Panel_setMinUiScale)(Panel_as(el), (s))
#define Element_setMaxUiScale(el, s) (Panel_setMaxUiScale)(Panel_as(el), (s))
#define Element_setRotation(...) \
    Panel_setRotation_SELECT(__VA_ARGS__, Panel_setRotation_4, _INVALID, Panel_setRotation_2)(__VA_ARGS__)
#define Element_setRotationX(el, deg) (Panel_setRotationX)(Panel_as(el), (deg))
#define Element_setRotationY(el, deg) (Panel_setRotationY)(Panel_as(el), (deg))
#define Element_setRotationZ(el, deg) (Panel_setRotationZ)(Panel_as(el), (deg))
#define Element_setMinRotation(el, deg) (Panel_setMinRotation)(Panel_as(el), (deg))
#define Element_setMaxRotation(el, deg) (Panel_setMaxRotation)(Panel_as(el), (deg))
#define Element_setPerspective(el, d) (Panel_setPerspective)(Panel_as(el), (d))
#define Element_setBackgroundColor(el, r, g, b, a) (Panel_setBackgroundColor)(Panel_as(el), (r), (g), (b), (a))
#define Element_setBackground(el, rgba) (Panel_setBackground)(Panel_as(el), (rgba))
#define Element_setBackgroundGradient(el, grad) (Panel_setBackgroundGradient)(Panel_as(el), (grad))
#define Element_clearBackgroundGradient(el) (Panel_clearBackgroundGradient)(Panel_as(el))
#define Element_setForegroundColor(el, r, g, b, a) (Panel_setForegroundColor)(Panel_as(el), (r), (g), (b), (a))
#define Element_setBorderColor(el, r, g, b, a) (Panel_setBorderColor)(Panel_as(el), (r), (g), (b), (a))
#define Element_setBorderWidth(el, w) (Panel_setBorderWidth)(Panel_as(el), (w))
#define Element_setBorderWidths(el, t, r, b, l) (Panel_setBorderWidths)(Panel_as(el), (t), (r), (b), (l))
#define Element_setMinBorderWidth(el, w) (Panel_setMinBorderWidth)(Panel_as(el), (w))
#define Element_setMaxBorderWidth(el, w) (Panel_setMaxBorderWidth)(Panel_as(el), (w))
#define Element_setBorder(el, rgba, w) (Panel_setBorder)(Panel_as(el), (rgba), (w))
#define Element_setRadius(el, r) (Panel_setRadius)(Panel_as(el), (r))
#define Element_setCornerRadius(el, cr) (Panel_setCornerRadius)(Panel_as(el), (cr))
#define Element_setCornerRadii(el, tl, tr, br, bl) (Panel_setCornerRadii)(Panel_as(el), (tl), (tr), (br), (bl))
#define Element_setMinRadius(el, r) (Panel_setMinRadius)(Panel_as(el), (r))
#define Element_setMaxRadius(el, r) (Panel_setMaxRadius)(Panel_as(el), (r))
#define Element_setShadow(el, ox, oy, b, c) (Panel_setShadow)(Panel_as(el), (ox), (oy), (b), (c))
#define Element_setShadowColor(el, r, g, b, a) (Panel_setShadowColor)(Panel_as(el), (r), (g), (b), (a))
#define Element_clearShadow(el) (Panel_clearShadow)(Panel_as(el))
#define Element_setBadge(el, ox, oy, rad, f, b) (Panel_setBadge)(Panel_as(el), (ox), (oy), (rad), (f), (b))
#define Element_setOpacity(el, o) (Panel_setOpacity)(Panel_as(el), (o))
#define Element_setMinOpacity(el, o) (Panel_setMinOpacity)(Panel_as(el), (o))
#define Element_setMaxOpacity(el, o) (Panel_setMaxOpacity)(Panel_as(el), (o))
#define Element_setBlendMode(el, m) (Panel_setBlendMode)(Panel_as(el), (m))
#define Element_setElementFilter(el, f) (Panel_setElementFilter)(Panel_as(el), (f))
#define Element_setBackdropFilter(el, f) (Panel_setBackdropFilter)(Panel_as(el), (f))
#define Element_setChildFilter(el, f) (Panel_setChildFilter)(Panel_as(el), (f))
#define Element_clearFilters(el) (Panel_clearFilters)(Panel_as(el))
#define Element_setVisibility(el, v) (Panel_setVisibility)(Panel_as(el), (v))
#define Element_setVisible(el, v) (Panel_setVisible)(Panel_as(el), (v))
#define Element_setClipChildren(el, l, r, u, d) (Panel_setClipChildren)(Panel_as(el), (l), (r), (u), (d))
#define Element_setClipsChildren(el, c) (Panel_setClipsChildren)(Panel_as(el), (c))
#define Element_setPointerEvents(el, m) (Panel_setPointerEvents)(Panel_as(el), (m))
#define Element_setCursor(el, c) (Panel_setCursor)(Panel_as(el), (c))
#define Element_setEnabled(el, e) (Panel_setEnabled)(Panel_as(el), (e))
#define Element_setFocusable(el, f) (Panel_setFocusable)(Panel_as(el), (f))
#define Element_setFocused(el, f) (Panel_setFocused)(Panel_as(el), (f))
#define Element_setResizable(el, r) (Panel_setResizable)(Panel_as(el), (r))
#define Element_setResizeAs(el, m) (Panel_setResizeAs)(Panel_as(el), (m))
#define Element_setHitSlop(el, t, r, b, l) (Panel_setHitSlop)(Panel_as(el), (t), (r), (b), (l))
#define Element_setLocked(el, l) (Panel_setLocked)(Panel_as(el), (l))
#define Element_setLockLocation(el, l) (Panel_setLockLocation)(Panel_as(el), (l))
#define Element_setLockSize(el, l) (Panel_setLockSize)(Panel_as(el), (l))
#define Element_setLockRotation(el, l) (Panel_setLockRotation)(Panel_as(el), (l))
#define Element_setLockScale(el, l) (Panel_setLockScale)(Panel_as(el), (l))
#define Element_setLockAspectRatio(el, l) (Panel_setLockAspectRatio)(Panel_as(el), (l))
#define Element_setDraggable(el, d) (Panel_setDraggable)(Panel_as(el), (d))
#define Element_setHoverStyle(el, c, w, l) (Panel_setHoverStyle)(Panel_as(el), (c), (w), (l))
#define Element_setPressLift(el, l) (Panel_setPressLift)(Panel_as(el), (l))
#define Element_addImage(el, img, ox, oy) (Panel_addImage)(Panel_as(el), (img), (ox), (oy))
#define Element_addImageFitted(el, img, x, y, w, h, fit, op, cr) \
    (Panel_addImageFitted)(Panel_as(el), (img), (x), (y), (w), (h), (fit), (op), (cr))
#define Element_addAnimatedImage(el, anim, x, y, w, h, fit, op, cr) \
    (Panel_addAnimatedImage)(Panel_as(el), (anim), (x), (y), (w), (h), (fit), (op), (cr))
#define Element_clearImages(el) (Panel_clearImages)(Panel_as(el))
#define Element_addLabel(el, lbl) (Panel_addLabel)(Panel_as(el), (lbl))
#define Element_labelCount(el) (Panel_labelCount)(Panel_as(el))
#define Element_label(el, idx) (Panel_label)(Panel_as(el), (idx))
#define Element_onHover(el, cb, ud) (Panel_onHover)(Panel_as(el), (cb), (ud))
#define Element_onPress(el, cb, ud) (Panel_onPress)(Panel_as(el), (cb), (ud))
#define Element_onRelease(el, cb, ud) (Panel_onRelease)(Panel_as(el), (cb), (ud))
#define Element_onDrag(el, cb, ud) (Panel_onDrag)(Panel_as(el), (cb), (ud))
#define Element_onScroll(el, cb, ud) (Panel_onScroll)(Panel_as(el), (cb), (ud))
#define Element_onTick(el, cb, ud) (Panel_onTick)(Panel_as(el), (cb), (ud))
#define Element_onTextDrag(el, cb, ud) (Panel_onTextDrag)(Panel_as(el), (cb), (ud))
#define Element_setOnLayout(el, cb, ud) (Panel_setOnLayout)(Panel_as(el), (cb), (ud))
#define Element_setOnKey(el, cb, ud) (Panel_setOnKey)(Panel_as(el), (cb), (ud))
#define Element_setOnChar(el, cb, ud) (Panel_setOnChar)(Panel_as(el), (cb), (ud))
#define Element_setOnFocus(el, cb, ud) (Panel_setOnFocus)(Panel_as(el), (cb), (ud))
#define Element_setOnCleanup(el, cb, ud) (Panel_setOnCleanup)(Panel_as(el), (cb), (ud))
#define Element_setOnContextMenu(el, cb, ud) (Panel_setOnContextMenu)(Panel_as(el), (cb), (ud))
#define Element_width(el) (Panel_width)(Panel_as(el))
#define Element_height(el) (Panel_height)(Panel_as(el))
#define Element_initialWidth(el) (Panel_initialWidth)(Panel_as(el))
#define Element_initialHeight(el) (Panel_initialHeight)(Panel_as(el))
#define Element_minWidth(el) (Panel_minWidth)(Panel_as(el))
#define Element_minHeight(el) (Panel_minHeight)(Panel_as(el))
#define Element_maxWidth(el) (Panel_maxWidth)(Panel_as(el))
#define Element_maxHeight(el) (Panel_maxHeight)(Panel_as(el))
#define Element_locationX(el) (Panel_locationX)(Panel_as(el))
#define Element_locationY(el) (Panel_locationY)(Panel_as(el))
#define Element_initialLocationX(el) (Panel_initialLocationX)(Panel_as(el))
#define Element_initialLocationY(el) (Panel_initialLocationY)(Panel_as(el))
#define Element_minLocationX(el) (Panel_minLocationX)(Panel_as(el))
#define Element_minLocationY(el) (Panel_minLocationY)(Panel_as(el))
#define Element_maxLocationX(el) (Panel_maxLocationX)(Panel_as(el))
#define Element_maxLocationY(el) (Panel_maxLocationY)(Panel_as(el))
#define Element_scaleX(el) (Panel_scaleX)(Panel_as(el))
#define Element_scaleY(el) (Panel_scaleY)(Panel_as(el))
#define Element_uiScale(el) (Panel_uiScale)(Panel_as(el))
#define Element_inheritedUiScale(el) (Panel_inheritedUiScale)(Panel_as(el))
#define Element_effectiveUiScale(el) (Panel_effectiveUiScale)(Panel_as(el))
#define Element_rotation(el) (Panel_rotation)(Panel_as(el))
#define Element_rotationX(el) (Panel_rotationX)(Panel_as(el))
#define Element_rotationY(el) (Panel_rotationY)(Panel_as(el))
#define Element_rotationZ(el) (Panel_rotationZ)(Panel_as(el))
#define Element_perspective(el) (Panel_perspective)(Panel_as(el))
#define Element_radius(el) (Panel_radius)(Panel_as(el))
#define Element_cornerRadius(el) (Panel_cornerRadius)(Panel_as(el))
#define Element_backgroundColor(el) (Panel_backgroundColor)(Panel_as(el))
#define Element_foregroundColor(el) (Panel_foregroundColor)(Panel_as(el))
#define Element_borderColor(el) (Panel_borderColor)(Panel_as(el))
#define Element_borderWidth(el) (Panel_borderWidth)(Panel_as(el))
#define Element_borderWidths(el) (Panel_borderWidths)(Panel_as(el))
#define Element_margin(el) (Panel_margin)(Panel_as(el))
#define Element_padding(el) (Panel_padding)(Panel_as(el))
#define Element_hitSlop(el) (Panel_hitSlop)(Panel_as(el))
#define Element_origin(el) (Panel_origin)(Panel_as(el))
#define Element_anchor(el) (Panel_anchor)(Panel_as(el))
#define Element_pivot(el) (Panel_pivot)(Panel_as(el))
#define Element_sticky(el) (Panel_sticky)(Panel_as(el))
#define Element_overridePlacement(el) (Panel_overridePlacement)(Panel_as(el))
#define Element_opacity(el) (Panel_opacity)(Panel_as(el))
#define Element_blendMode(el) (Panel_blendMode)(Panel_as(el))
#define Element_visibility(el) (Panel_visibility)(Panel_as(el))
#define Element_pointerEvents(el) (Panel_pointerEvents)(Panel_as(el))
#define Element_cursor(el) (Panel_cursor)(Panel_as(el))
#define Element_isVisible(el) (Panel_isVisible)(Panel_as(el))
#define Element_clipsChildren(el) (Panel_clipsChildren)(Panel_as(el))
#define Element_isEnabled(el) (Panel_isEnabled)(Panel_as(el))
#define Element_isFocusable(el) (Panel_isFocusable)(Panel_as(el))
#define Element_isFocused(el) (Panel_isFocused)(Panel_as(el))
#define Element_isResizable(el) (Panel_isResizable)(Panel_as(el))
#define Element_resizeAs(el) (Panel_resizeAs)(Panel_as(el))
#define Element_isLocked(el) (Panel_isLocked)(Panel_as(el))
#define Element_isLocationLocked(el) (Panel_isLocationLocked)(Panel_as(el))
#define Element_isSizeLocked(el) (Panel_isSizeLocked)(Panel_as(el))
#define Element_isRotationLocked(el) (Panel_isRotationLocked)(Panel_as(el))
#define Element_isScaleLocked(el) (Panel_isScaleLocked)(Panel_as(el))
#define Element_isAspectRatioLocked(el) (Panel_isAspectRatioLocked)(Panel_as(el))
#define Element_isHovered(el) (Panel_isHovered)(Panel_as(el))
#define Element_isPressed(el) (Panel_isPressed)(Panel_as(el))
#define Element_isDraggable(el) (Panel_isDraggable)(Panel_as(el))
#define Element_fillsParent(el) (Panel_fillsParent)(Panel_as(el))
#define Element_resolvedRect(el) (Panel_resolvedRect)(Panel_as(el))
#define Element_screenBounds(el) (Panel_screenBounds)(Panel_as(el))
#define Element_renderBounds(el) (Panel_renderBounds)(Panel_as(el))
#define Element_hitRect(el) (Panel_hitRect)(Panel_as(el))
#define Element_worldMatrix(el) (Panel_worldMatrix)(Panel_as(el))
#define Element_projectPoint(el, lx, ly, ox, oy) (Panel_projectPoint)(Panel_as(el), (lx), (ly), (ox), (oy))
#define Element_unprojectPoint(el, sx, sy, olx, oly) (Panel_unprojectPoint)(Panel_as(el), (sx), (sy), (olx), (oly))
#define Element_hasTransform(el) (Panel_hasTransform)(Panel_as(el))
#define Element_homographyInvertible(el) (Panel_homographyInvertible)(Panel_as(el))
#define Element_copyInvHomography(el, outInv) (Panel_copyInvHomography)(Panel_as(el), (outInv))
#endif

#endif
