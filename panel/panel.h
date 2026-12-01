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
typedef struct ElementFilter {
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
} ElementFilter;

_Static_assert(sizeof(ElementFilter) == 64, "ElementFilter obeys 32-byte multiple (64B)");

ElementFilter *ElementFilter_0();
#define ElementFilter(...) CONSTRUCTOR_DISPATCH(ElementFilter, __VA_ARGS__)
fn ElementFilter_destroy(ElementFilter *filter);
fn ElementFilter_setBlur(ElementFilter *filter, f32 radius);
fn ElementFilter_setBlurMode(ElementFilter *filter, PanelBlurMode mode);
PanelBlurMode ElementFilter_blurMode(const ElementFilter *filter);
fn ElementFilter_setBrightness(ElementFilter *filter, f32 value);
fn ElementFilter_setContrast(ElementFilter *filter, f32 value);
fn ElementFilter_setSaturation(ElementFilter *filter, f32 value);
fn ElementFilter_setGrayscale(ElementFilter *filter, f32 amount);
fn ElementFilter_setHueRotate(ElementFilter *filter, f32 degrees);
fn ElementFilter_setInvert(ElementFilter *filter, f32 amount);
fn ElementFilter_setSepia(ElementFilter *filter, f32 amount);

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
 * AnimatedImage *anim  - optional multi-frame AnimatedImage sequence (borrowed)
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
    AnimatedImage *anim;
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

typedef struct Panel Panel;
typedef struct LeafPanel LeafPanel;
typedef struct ContentPanel ContentPanel;

typedef struct Accordion Accordion;
typedef struct AlertBanner AlertBanner;
typedef struct Avatar Avatar;
typedef struct Badge Badge;
typedef struct Breadcrumb Breadcrumb;
typedef struct Canvas Canvas;
typedef struct CardPanel CardPanel;
typedef struct Checkbox Checkbox;
typedef struct Chip Chip;
typedef struct CodeField CodeField;
typedef struct CollapseListPanel CollapseListPanel;
typedef struct ColorPicker ColorPicker;
typedef struct ColorSwatch ColorSwatch;
typedef struct ComboBox ComboBox;
typedef struct CommandPalette CommandPalette;
typedef struct DatePicker DatePicker;
typedef struct FlexPanel FlexPanel;
typedef struct GridPanel GridPanel;
typedef struct InputOTP InputOTP;
typedef struct Kbd Kbd;
typedef struct Knob Knob;
typedef struct LayeredPanel LayeredPanel;
typedef struct ListPanel ListPanel;
typedef struct MarkdownPanel MarkdownPanel;
typedef struct Menu Menu;
typedef struct MenuBar MenuBar;
typedef struct NumberInput NumberInput;
typedef struct OverlayRoot OverlayRoot;
typedef struct Pagination Pagination;
typedef struct PasswordField PasswordField;
typedef struct Pill Pill;
typedef struct Plot Plot;
typedef struct Popover Popover;
typedef struct ProgressBar ProgressBar;
typedef struct RadioGroup RadioGroup;
typedef struct RangeSlider RangeSlider;
typedef struct RichLabel RichLabel;
typedef struct ScrollBar ScrollBar;
typedef struct ScrollPanel ScrollPanel;
typedef struct SearchField SearchField;
typedef struct SectionPanel SectionPanel;
typedef struct Separator Separator;
typedef struct Sheet Sheet;
typedef struct Skeleton Skeleton;
typedef struct Slider Slider;
typedef struct Spinner Spinner;
typedef struct SplitPanel SplitPanel;
typedef struct StatCard StatCard;
typedef struct Switch Switch;
typedef struct TabPanel TabPanel;
typedef struct TablePanel TablePanel;
typedef struct TextInput TextInput;
typedef struct Toast Toast;
typedef struct ToastStack ToastStack;
typedef struct ToggleGroup ToggleGroup;
typedef struct VideoPanel VideoPanel;
typedef struct Button Button;
typedef struct ScenePanel ScenePanel;
typedef struct SvgPanel SvgPanel;

Panel *LeafPanel_panel(const LeafPanel *leaf);
Panel *ContentPanel_panel(const ContentPanel *content);
Panel *Accordion_panel(const Accordion *target);
Panel *AlertBanner_panel(const AlertBanner *target);
Panel *Avatar_panel(const Avatar *target);
Panel *Badge_panel(const Badge *target);
Panel *Breadcrumb_panel(const Breadcrumb *target);
Panel *Canvas_panel(const Canvas *target);
Panel *CardPanel_panel(const CardPanel *target);
Panel *Checkbox_panel(const Checkbox *target);
Panel *Chip_panel(const Chip *target);
Panel *CodeField_panel(const CodeField *target);
Panel *CollapseListPanel_panel(const CollapseListPanel *target);
Panel *ColorPicker_panel(const ColorPicker *target);
Panel *ColorSwatch_panel(const ColorSwatch *target);
Panel *ComboBox_panel(const ComboBox *target);
Panel *CommandPalette_panel(const CommandPalette *target);
Panel *DatePicker_panel(const DatePicker *target);
Panel *FlexPanel_panel(const FlexPanel *target);
Panel *GridPanel_panel(const GridPanel *target);
Panel *InputOTP_panel(const InputOTP *target);
Panel *Kbd_panel(const Kbd *target);
Panel *Knob_panel(const Knob *target);
Panel *LayeredPanel_panel(const LayeredPanel *target);
Panel *ListPanel_panel(const ListPanel *target);
Panel *MarkdownPanel_panel(const MarkdownPanel *target);
Panel *Menu_panel(const Menu *target);
Panel *MenuBar_panel(const MenuBar *target);
Panel *NumberInput_panel(const NumberInput *target);
Panel *OverlayRoot_panel(const OverlayRoot *target);
Panel *Pagination_panel(const Pagination *target);
Panel *PasswordField_panel(const PasswordField *target);
Panel *Pill_panel(const Pill *target);
Panel *Plot_panel(const Plot *target);
Panel *Popover_panel(const Popover *target);
Panel *ProgressBar_panel(const ProgressBar *target);
Panel *RadioGroup_panel(const RadioGroup *target);
Panel *RangeSlider_panel(const RangeSlider *target);
Panel *RichLabel_panel(const RichLabel *target);
Panel *ScrollBar_panel(const ScrollBar *target);
Panel *ScrollPanel_panel(const ScrollPanel *target);
Panel *SearchField_panel(const SearchField *target);
Panel *SectionPanel_panel(const SectionPanel *target);
Panel *Separator_panel(const Separator *target);
Panel *Sheet_panel(const Sheet *target);
Panel *Skeleton_panel(const Skeleton *target);
Panel *Slider_panel(const Slider *target);
Panel *Spinner_panel(const Spinner *target);
Panel *SplitPanel_panel(const SplitPanel *target);
Panel *StatCard_panel(const StatCard *target);
Panel *Switch_panel(const Switch *target);
Panel *TabPanel_panel(const TabPanel *target);
Panel *TablePanel_panel(const TablePanel *target);
Panel *TextInput_panel(const TextInput *target);
Panel *Toast_panel(const Toast *target);
Panel *ToastStack_panel(const ToastStack *target);
Panel *ToggleGroup_panel(const ToggleGroup *target);
Panel *VideoPanel_panel(const VideoPanel *target);
Panel *Button_panel(const Button *target);
Panel *ScenePanel_panel(const ScenePanel *target);
Panel *SvgPanel_panel(const SvgPanel *target);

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
 * Panel *panel   - underlying darling Panel node
 * any instance   - concrete panel pointer (e.g. ScrollPanel *, FlexPanel *)
 * PanelKind kind - runtime discriminant identifying the concrete panel type
 */
typedef struct PanelHandler {
    Panel *panel;
    any instance;
    PanelKind kind;
} PanelHandler;

static inline PanelHandler PanelHandler_fromSelf(PanelHandler h) {
    return h;
}
static inline PanelHandler PanelHandler_fromPanel(Panel *p) {
    PanelHandler h = { p, p, p ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstPanel(const Panel *p) {
    Panel *mp = (Panel*) p;
    PanelHandler h = { mp, mp, mp ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromScroll(ScrollPanel *p) {
    PanelHandler h = { ScrollPanel_panel(p), p, p ? PANEL_KIND_SCROLL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstScroll(const ScrollPanel *p) {
    Panel *mp = ScrollPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_SCROLL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromFlex(FlexPanel *p) {
    PanelHandler h = { FlexPanel_panel(p), p, p ? PANEL_KIND_FLEX : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstFlex(const FlexPanel *p) {
    Panel *mp = FlexPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_FLEX : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromLeaf(LeafPanel *p) {
    PanelHandler h = { LeafPanel_panel(p), p, p ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstLeaf(const LeafPanel *p) {
    Panel *mp = LeafPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromContent(ContentPanel *p) {
    PanelHandler h = { ContentPanel_panel(p), p, p ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstContent(const ContentPanel *p) {
    Panel *mp = ContentPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_PANEL : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromSplit(SplitPanel *p) {
    PanelHandler h = { SplitPanel_panel(p), p, p ? PANEL_KIND_SPLIT : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstSplit(const SplitPanel *p) {
    Panel *mp = SplitPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_SPLIT : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromGrid(GridPanel *p) {
    PanelHandler h = { GridPanel_panel(p), p, p ? PANEL_KIND_GRID : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstGrid(const GridPanel *p) {
    Panel *mp = GridPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_GRID : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromLayered(LayeredPanel *p) {
    PanelHandler h = { LayeredPanel_panel(p), p, p ? PANEL_KIND_LAYERED : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstLayered(const LayeredPanel *p) {
    Panel *mp = LayeredPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_LAYERED : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromCard(CardPanel *p) {
    PanelHandler h = { CardPanel_panel(p), p, p ? PANEL_KIND_CARD : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstCard(const CardPanel *p) {
    Panel *mp = CardPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_CARD : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromTab(TabPanel *p) {
    PanelHandler h = { TabPanel_panel(p), p, p ? PANEL_KIND_TAB : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstTab(const TabPanel *p) {
    Panel *mp = TabPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_TAB : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromButton(Button *p) {
    PanelHandler h = { Button_panel(p), p, p ? PANEL_KIND_BUTTON : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstButton(const Button *p) {
    Panel *mp = Button_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_BUTTON : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromOverlay(OverlayRoot *p) {
    PanelHandler h = { OverlayRoot_panel(p), p, p ? PANEL_KIND_OVERLAY : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstOverlay(const OverlayRoot *p) {
    Panel *mp = OverlayRoot_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_OVERLAY : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromProgressBar(ProgressBar *p) {
    PanelHandler h = { ProgressBar_panel(p), p, p ? PANEL_KIND_PROGRESS_BAR : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstProgressBar(const ProgressBar *p) {
    Panel *mp = ProgressBar_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_PROGRESS_BAR : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromSlider(Slider *p) {
    PanelHandler h = { Slider_panel(p), p, p ? PANEL_KIND_SLIDER : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstSlider(const Slider *p) {
    Panel *mp = Slider_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_SLIDER : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromComboBox(ComboBox *p) {
    PanelHandler h = { ComboBox_panel(p), p, p ? PANEL_KIND_COMBO_BOX : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstComboBox(const ComboBox *p) {
    Panel *mp = ComboBox_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_COMBO_BOX : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromList(ListPanel *p) {
    PanelHandler h = { ListPanel_panel(p), p, p ? PANEL_KIND_LIST : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstList(const ListPanel *p) {
    Panel *mp = ListPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_LIST : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromCollapseList(CollapseListPanel *p) {
    PanelHandler h = { CollapseListPanel_panel(p), p, p ? PANEL_KIND_COLLAPSE_LIST : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstCollapseList(const CollapseListPanel *p) {
    Panel *mp = CollapseListPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_COLLAPSE_LIST : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromTable(TablePanel *p) {
    PanelHandler h = { TablePanel_panel(p), p, p ? PANEL_KIND_TABLE : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstTable(const TablePanel *p) {
    Panel *mp = TablePanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_TABLE : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromMarkdown(MarkdownPanel *p) {
    PanelHandler h = { MarkdownPanel_panel(p), p, p ? PANEL_KIND_MARKDOWN : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstMarkdown(const MarkdownPanel *p) {
    Panel *mp = MarkdownPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_MARKDOWN : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromSvg(SvgPanel *p) {
    PanelHandler h = { SvgPanel_panel(p), p, p ? PANEL_KIND_SVG : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstSvg(const SvgPanel *p) {
    Panel *mp = SvgPanel_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_SVG : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromMenu(Menu *p) {
    PanelHandler h = { Menu_panel(p), p, p ? PANEL_KIND_MENU : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstMenu(const Menu *p) {
    Panel *mp = Menu_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_MENU : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromMenuBar(MenuBar *p) {
    PanelHandler h = { MenuBar_panel(p), p, p ? PANEL_KIND_MENU_BAR : PANEL_KIND_NONE };
    return h;
}
static inline PanelHandler PanelHandler_fromConstMenuBar(const MenuBar *p) {
    Panel *mp = MenuBar_panel(p);
    PanelHandler h = { mp, (any) p, p ? PANEL_KIND_MENU_BAR : PANEL_KIND_NONE };
    return h;
}

#define PanelHandler_of(target) _Generic((target), \
    PanelHandler: PanelHandler_fromSelf, \
    Panel *: PanelHandler_fromPanel, \
    const Panel *: PanelHandler_fromConstPanel, \
    ScrollPanel *: PanelHandler_fromScroll, \
    const ScrollPanel *: PanelHandler_fromConstScroll, \
    FlexPanel *: PanelHandler_fromFlex, \
    const FlexPanel *: PanelHandler_fromConstFlex, \
    LeafPanel *: PanelHandler_fromLeaf, \
    const LeafPanel *: PanelHandler_fromConstLeaf, \
    ContentPanel *: PanelHandler_fromContent, \
    const ContentPanel *: PanelHandler_fromConstContent, \
    SplitPanel *: PanelHandler_fromSplit, \
    const SplitPanel *: PanelHandler_fromConstSplit, \
    GridPanel *: PanelHandler_fromGrid, \
    const GridPanel *: PanelHandler_fromConstGrid, \
    LayeredPanel *: PanelHandler_fromLayered, \
    const LayeredPanel *: PanelHandler_fromConstLayered, \
    CardPanel *: PanelHandler_fromCard, \
    const CardPanel *: PanelHandler_fromConstCard, \
    TabPanel *: PanelHandler_fromTab, \
    const TabPanel *: PanelHandler_fromConstTab, \
    Button *: PanelHandler_fromButton, \
    const Button *: PanelHandler_fromConstButton, \
    OverlayRoot *: PanelHandler_fromOverlay, \
    const OverlayRoot *: PanelHandler_fromConstOverlay, \
    ProgressBar *: PanelHandler_fromProgressBar, \
    const ProgressBar *: PanelHandler_fromConstProgressBar, \
    Slider *: PanelHandler_fromSlider, \
    const Slider *: PanelHandler_fromConstSlider, \
    ComboBox *: PanelHandler_fromComboBox, \
    const ComboBox *: PanelHandler_fromConstComboBox, \
    ListPanel *: PanelHandler_fromList, \
    const ListPanel *: PanelHandler_fromConstList, \
    CollapseListPanel *: PanelHandler_fromCollapseList, \
    const CollapseListPanel *: PanelHandler_fromConstCollapseList, \
    TablePanel *: PanelHandler_fromTable, \
    const TablePanel *: PanelHandler_fromConstTable, \
    MarkdownPanel *: PanelHandler_fromMarkdown, \
    const MarkdownPanel *: PanelHandler_fromConstMarkdown, \
    SvgPanel *: PanelHandler_fromSvg, \
    const SvgPanel *: PanelHandler_fromConstSvg, \
    Menu *: PanelHandler_fromMenu, \
    const Menu *: PanelHandler_fromConstMenu, \
    MenuBar *: PanelHandler_fromMenuBar, \
    const MenuBar *: PanelHandler_fromConstMenuBar \
)(target)

static inline Panel *Panel_selfMut(Panel *p)
{
    return p;
}
static inline Panel *Panel_selfConst(const Panel *p)
{
    return (Panel*) p;
}
static inline Panel *Panel_fromHandler(PanelHandler h)
{
    return h.panel;
}

#define ContentPanel_as(target) _Generic((target), \
    PanelHandler: Panel_fromHandler, \
    Panel *: Panel_selfMut, \
    const Panel *: Panel_selfConst, \
    ContentPanel *: ContentPanel_panel, \
    const ContentPanel *: ContentPanel_panel, \
    Accordion *: Accordion_panel, \
    const Accordion *: Accordion_panel, \
    AlertBanner *: AlertBanner_panel, \
    const AlertBanner *: AlertBanner_panel, \
    Avatar *: Avatar_panel, \
    const Avatar *: Avatar_panel, \
    Badge *: Badge_panel, \
    const Badge *: Badge_panel, \
    Breadcrumb *: Breadcrumb_panel, \
    const Breadcrumb *: Breadcrumb_panel, \
    Canvas *: Canvas_panel, \
    const Canvas *: Canvas_panel, \
    CardPanel *: CardPanel_panel, \
    const CardPanel *: CardPanel_panel, \
    Checkbox *: Checkbox_panel, \
    const Checkbox *: Checkbox_panel, \
    Chip *: Chip_panel, \
    const Chip *: Chip_panel, \
    CodeField *: CodeField_panel, \
    const CodeField *: CodeField_panel, \
    CollapseListPanel *: CollapseListPanel_panel, \
    const CollapseListPanel *: CollapseListPanel_panel, \
    ColorPicker *: ColorPicker_panel, \
    const ColorPicker *: ColorPicker_panel, \
    ColorSwatch *: ColorSwatch_panel, \
    const ColorSwatch *: ColorSwatch_panel, \
    ComboBox *: ComboBox_panel, \
    const ComboBox *: ComboBox_panel, \
    CommandPalette *: CommandPalette_panel, \
    const CommandPalette *: CommandPalette_panel, \
    DatePicker *: DatePicker_panel, \
    const DatePicker *: DatePicker_panel, \
    FlexPanel *: FlexPanel_panel, \
    const FlexPanel *: FlexPanel_panel, \
    GridPanel *: GridPanel_panel, \
    const GridPanel *: GridPanel_panel, \
    InputOTP *: InputOTP_panel, \
    const InputOTP *: InputOTP_panel, \
    Kbd *: Kbd_panel, \
    const Kbd *: Kbd_panel, \
    Knob *: Knob_panel, \
    const Knob *: Knob_panel, \
    LayeredPanel *: LayeredPanel_panel, \
    const LayeredPanel *: LayeredPanel_panel, \
    ListPanel *: ListPanel_panel, \
    const ListPanel *: ListPanel_panel, \
    MarkdownPanel *: MarkdownPanel_panel, \
    const MarkdownPanel *: MarkdownPanel_panel, \
    Menu *: Menu_panel, \
    const Menu *: Menu_panel, \
    MenuBar *: MenuBar_panel, \
    const MenuBar *: MenuBar_panel, \
    NumberInput *: NumberInput_panel, \
    const NumberInput *: NumberInput_panel, \
    OverlayRoot *: OverlayRoot_panel, \
    const OverlayRoot *: OverlayRoot_panel, \
    Pagination *: Pagination_panel, \
    const Pagination *: Pagination_panel, \
    PasswordField *: PasswordField_panel, \
    const PasswordField *: PasswordField_panel, \
    Pill *: Pill_panel, \
    const Pill *: Pill_panel, \
    Plot *: Plot_panel, \
    const Plot *: Plot_panel, \
    Popover *: Popover_panel, \
    const Popover *: Popover_panel, \
    ProgressBar *: ProgressBar_panel, \
    const ProgressBar *: ProgressBar_panel, \
    RadioGroup *: RadioGroup_panel, \
    const RadioGroup *: RadioGroup_panel, \
    RangeSlider *: RangeSlider_panel, \
    const RangeSlider *: RangeSlider_panel, \
    RichLabel *: RichLabel_panel, \
    const RichLabel *: RichLabel_panel, \
    ScrollBar *: ScrollBar_panel, \
    const ScrollBar *: ScrollBar_panel, \
    ScrollPanel *: ScrollPanel_panel, \
    const ScrollPanel *: ScrollPanel_panel, \
    SearchField *: SearchField_panel, \
    const SearchField *: SearchField_panel, \
    SectionPanel *: SectionPanel_panel, \
    const SectionPanel *: SectionPanel_panel, \
    Separator *: Separator_panel, \
    const Separator *: Separator_panel, \
    Sheet *: Sheet_panel, \
    const Sheet *: Sheet_panel, \
    Skeleton *: Skeleton_panel, \
    const Skeleton *: Skeleton_panel, \
    Slider *: Slider_panel, \
    const Slider *: Slider_panel, \
    Spinner *: Spinner_panel, \
    const Spinner *: Spinner_panel, \
    SplitPanel *: SplitPanel_panel, \
    const SplitPanel *: SplitPanel_panel, \
    StatCard *: StatCard_panel, \
    const StatCard *: StatCard_panel, \
    Switch *: Switch_panel, \
    const Switch *: Switch_panel, \
    TabPanel *: TabPanel_panel, \
    const TabPanel *: TabPanel_panel, \
    TablePanel *: TablePanel_panel, \
    const TablePanel *: TablePanel_panel, \
    TextInput *: TextInput_panel, \
    const TextInput *: TextInput_panel, \
    Toast *: Toast_panel, \
    const Toast *: Toast_panel, \
    ToastStack *: ToastStack_panel, \
    const ToastStack *: ToastStack_panel, \
    ToggleGroup *: ToggleGroup_panel, \
    const ToggleGroup *: ToggleGroup_panel, \
    VideoPanel *: VideoPanel_panel, \
    const VideoPanel *: VideoPanel_panel \
)(target)

#define Panel_as(target) _Generic((target), \
    PanelHandler: Panel_fromHandler, \
    Panel *: Panel_selfMut, \
    const Panel *: Panel_selfConst, \
    ContentPanel *: ContentPanel_panel, \
    const ContentPanel *: ContentPanel_panel, \
    Accordion *: Accordion_panel, \
    const Accordion *: Accordion_panel, \
    AlertBanner *: AlertBanner_panel, \
    const AlertBanner *: AlertBanner_panel, \
    Avatar *: Avatar_panel, \
    const Avatar *: Avatar_panel, \
    Badge *: Badge_panel, \
    const Badge *: Badge_panel, \
    Breadcrumb *: Breadcrumb_panel, \
    const Breadcrumb *: Breadcrumb_panel, \
    Canvas *: Canvas_panel, \
    const Canvas *: Canvas_panel, \
    CardPanel *: CardPanel_panel, \
    const CardPanel *: CardPanel_panel, \
    Checkbox *: Checkbox_panel, \
    const Checkbox *: Checkbox_panel, \
    Chip *: Chip_panel, \
    const Chip *: Chip_panel, \
    CodeField *: CodeField_panel, \
    const CodeField *: CodeField_panel, \
    CollapseListPanel *: CollapseListPanel_panel, \
    const CollapseListPanel *: CollapseListPanel_panel, \
    ColorPicker *: ColorPicker_panel, \
    const ColorPicker *: ColorPicker_panel, \
    ColorSwatch *: ColorSwatch_panel, \
    const ColorSwatch *: ColorSwatch_panel, \
    ComboBox *: ComboBox_panel, \
    const ComboBox *: ComboBox_panel, \
    CommandPalette *: CommandPalette_panel, \
    const CommandPalette *: CommandPalette_panel, \
    DatePicker *: DatePicker_panel, \
    const DatePicker *: DatePicker_panel, \
    FlexPanel *: FlexPanel_panel, \
    const FlexPanel *: FlexPanel_panel, \
    GridPanel *: GridPanel_panel, \
    const GridPanel *: GridPanel_panel, \
    InputOTP *: InputOTP_panel, \
    const InputOTP *: InputOTP_panel, \
    Kbd *: Kbd_panel, \
    const Kbd *: Kbd_panel, \
    Knob *: Knob_panel, \
    const Knob *: Knob_panel, \
    LayeredPanel *: LayeredPanel_panel, \
    const LayeredPanel *: LayeredPanel_panel, \
    ListPanel *: ListPanel_panel, \
    const ListPanel *: ListPanel_panel, \
    MarkdownPanel *: MarkdownPanel_panel, \
    const MarkdownPanel *: MarkdownPanel_panel, \
    Menu *: Menu_panel, \
    const Menu *: Menu_panel, \
    MenuBar *: MenuBar_panel, \
    const MenuBar *: MenuBar_panel, \
    NumberInput *: NumberInput_panel, \
    const NumberInput *: NumberInput_panel, \
    OverlayRoot *: OverlayRoot_panel, \
    const OverlayRoot *: OverlayRoot_panel, \
    Pagination *: Pagination_panel, \
    const Pagination *: Pagination_panel, \
    PasswordField *: PasswordField_panel, \
    const PasswordField *: PasswordField_panel, \
    Pill *: Pill_panel, \
    const Pill *: Pill_panel, \
    Plot *: Plot_panel, \
    const Plot *: Plot_panel, \
    Popover *: Popover_panel, \
    const Popover *: Popover_panel, \
    ProgressBar *: ProgressBar_panel, \
    const ProgressBar *: ProgressBar_panel, \
    RadioGroup *: RadioGroup_panel, \
    const RadioGroup *: RadioGroup_panel, \
    RangeSlider *: RangeSlider_panel, \
    const RangeSlider *: RangeSlider_panel, \
    RichLabel *: RichLabel_panel, \
    const RichLabel *: RichLabel_panel, \
    ScrollBar *: ScrollBar_panel, \
    const ScrollBar *: ScrollBar_panel, \
    ScrollPanel *: ScrollPanel_panel, \
    const ScrollPanel *: ScrollPanel_panel, \
    SearchField *: SearchField_panel, \
    const SearchField *: SearchField_panel, \
    SectionPanel *: SectionPanel_panel, \
    const SectionPanel *: SectionPanel_panel, \
    Separator *: Separator_panel, \
    const Separator *: Separator_panel, \
    Sheet *: Sheet_panel, \
    const Sheet *: Sheet_panel, \
    Skeleton *: Skeleton_panel, \
    const Skeleton *: Skeleton_panel, \
    Slider *: Slider_panel, \
    const Slider *: Slider_panel, \
    Spinner *: Spinner_panel, \
    const Spinner *: Spinner_panel, \
    SplitPanel *: SplitPanel_panel, \
    const SplitPanel *: SplitPanel_panel, \
    StatCard *: StatCard_panel, \
    const StatCard *: StatCard_panel, \
    Switch *: Switch_panel, \
    const Switch *: Switch_panel, \
    TabPanel *: TabPanel_panel, \
    const TabPanel *: TabPanel_panel, \
    TablePanel *: TablePanel_panel, \
    const TablePanel *: TablePanel_panel, \
    TextInput *: TextInput_panel, \
    const TextInput *: TextInput_panel, \
    Toast *: Toast_panel, \
    const Toast *: Toast_panel, \
    ToastStack *: ToastStack_panel, \
    const ToastStack *: ToastStack_panel, \
    ToggleGroup *: ToggleGroup_panel, \
    const ToggleGroup *: ToggleGroup_panel, \
    VideoPanel *: VideoPanel_panel, \
    const VideoPanel *: VideoPanel_panel, \
    LeafPanel *: LeafPanel_panel, \
    const LeafPanel *: LeafPanel_panel, \
    Button *: Button_panel, \
    const Button *: Button_panel, \
    ScenePanel *: ScenePanel_panel, \
    const ScenePanel *: ScenePanel_panel, \
    SvgPanel *: SvgPanel_panel, \
    const SvgPanel *: SvgPanel_panel \
)(target)

;;CLASSNAME("TextDragEvent")

/**
 * Scope-based text drag-selection event dispatched by Frame_handlePointer
 * whenever the user drags or multi-clicks across highlightable Labels inside a
 * Panel scope.
 *
 * Panel *scope        - owning scope Panel whose highlightable Labels participate
 * Label *anchorLabel  - first selected Label in document order (or nullptr)
 * Label *focusLabel   - last selected Label in document order (or nullptr)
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
    Panel *scope;
    Label *anchorLabel;
    Label *focusLabel;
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

typedef fn (*PanelHoverFn)(Panel *panel, bool hovered, any userdata);
typedef fn (*PanelPointerFn)(Panel *panel, f32 localX, f32 localY, any userdata);
typedef fn (*PanelDragFn)(Panel *panel, f32 dx, f32 dy, any userdata);
typedef bool (*PanelScrollFn)(Panel *panel, f32 dx, f32 dy, any userdata);
typedef bool (*PanelTickFn)(Panel *panel, f32 dtSeconds, any userdata);
typedef fn (*PanelLayoutFn)(Panel *panel, Rect resolvedRect, any userdata);
typedef fn (*PanelTextDragFn)(Panel *panel, const TextDragEvent *event, any userdata);
typedef bool (*PanelKeyFn)(Panel *panel, i32 keyCode, u32 modifiers, bool isRepeat, any userdata);
typedef bool (*PanelCharFn)(Panel *panel, u32 codepoint, any userdata);
typedef fn (*PanelFocusFn)(Panel *panel, bool focused, any userdata);
typedef fn (*PanelCleanupFn)(Panel *panel, any userdata);
typedef fn (*PanelContextMenuFn)(Panel *panel, f32 x, f32 y, any userdata);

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
fn MouseEvent_bindAdapter(Panel *panel, MouseAdapter adapter);
fn MouseEvent_clearPanel(Panel *panel);
#define MouseEvent_setMouseAdapter(container, adapter) \
    MouseEvent_bindAdapter(Panel_as(container), (adapter))

Panel *Panel_0();
Panel *Panel_2(f32 width, f32 height);
#define Panel(...) CONSTRUCTOR_DISPATCH(Panel, __VA_ARGS__)
fn Panel_destroy(Panel *panel);

LeafPanel *LeafPanel_0();
LeafPanel *LeafPanel_2(f32 width, f32 height);
#define LeafPanel(...) CONSTRUCTOR_DISPATCH(LeafPanel, __VA_ARGS__)
fn LeafPanel_destroy(LeafPanel *leaf);
u32 LeafPanel_leafId(const LeafPanel *leaf);
fn LeafPanel_setLeafId(LeafPanel *leaf, u32 leafId);

ContentPanel *ContentPanel_0();
ContentPanel *ContentPanel_2(f32 width, f32 height);
#define ContentPanel(...) CONSTRUCTOR_DISPATCH(ContentPanel, __VA_ARGS__)
fn ContentPanel_destroy(ContentPanel *content);
bool ContentPanel_addPanel(ContentPanel *parent, Panel *child);
bool ContentPanel_removePanel(ContentPanel *parent, Panel *child);
#define ContentPanel_add(parent, child) \
    ContentPanel_addPanel((ContentPanel*) ContentPanel_as(parent), Panel_as(child))
#define ContentPanel_remove(parent, child) \
    ContentPanel_removePanel((ContentPanel*) ContentPanel_as(parent), Panel_as(child))
fn ContentPanel_clearChildren(ContentPanel *parent);
bool ContentPanel_reorderChild(ContentPanel *parent, Panel *child, i32 newIndex);
i32 ContentPanel_childCount(const ContentPanel *parent);
Panel *ContentPanel_child(const ContentPanel *parent, i32 index);

PanelClass Panel_class(const Panel *panel);
bool Panel_isContent(const Panel *panel);
bool Panel_isLeaf(const Panel *panel);

/** Identity, Handler & Tree hierarchy */
fn Panel_setHandler(Panel *panel, PanelHandler handler);
PanelHandler Panel_handler(const Panel *panel);
PanelKind Panel_kind(const Panel *panel);
fn Panel_setId(Panel *panel, u32 id);
u32 Panel_id(const Panel *panel);
fn Panel_setTag(Panel *panel, string tag);
string Panel_tag(const Panel *panel);
bool Panel_add(Panel *parent, Panel *child);
bool Panel_remove(Panel *parent, Panel *child);
fn Panel_clearChildren(Panel *parent);
bool Panel_reorderChild(Panel *parent, Panel *child, i32 newIndex);
i32 Panel_childCount(const Panel *panel);
Panel *Panel_child(const Panel *panel, i32 index);
Panel *Panel_parent(const Panel *panel);
bool Panel_isOwnedByFrame(const Panel *panel);
fn Panel_setOwnedByFrame(Panel *panel, bool owned);

/** Location, Size, Min/Max bounds & Aspect Ratio Lock */
fn Panel_setLocation(Panel *panel, f32 x, f32 y);
fn Panel_setLocationX(Panel *panel, f32 x);
fn Panel_setLocationY(Panel *panel, f32 y);
fn Panel_moveBy(Panel *panel, f32 dx, f32 dy);
fn Panel_setMinLocation(Panel *panel, f32 minX, f32 minY);
fn Panel_setMaxLocation(Panel *panel, f32 maxX, f32 maxY);
fn Panel_clearLocationBounds(Panel *panel);
fn Panel_setSize(Panel *panel, f32 width, f32 height);
fn Panel_setWidth(Panel *panel, f32 width);
fn Panel_setHeight(Panel *panel, f32 height);
fn Panel_setMinSize(Panel *panel, f32 minWidth, f32 minHeight);
fn Panel_setMaxSize(Panel *panel, f32 maxWidth, f32 maxHeight);
fn Panel_setMinWidth(Panel *panel, f32 minWidth);
fn Panel_setMaxWidth(Panel *panel, f32 maxWidth);
fn Panel_setMinHeight(Panel *panel, f32 minHeight);
fn Panel_setMaxHeight(Panel *panel, f32 maxHeight);

/** Origin, Anchor, Pivot, 4-Edge Stickiness, Margin (children), Padding (self) & Z */
fn Panel_setOrigin(Panel *panel, PanelOrigin origin);
fn Panel_setAnchor(Panel *panel, PanelAnchor anchor);
fn Panel_setPivot(Panel *panel, PanelAnchor pivot);
fn Panel_setStickiness(Panel *panel, bool left, bool right, bool up, bool down);
fn Panel_setSticky(Panel *panel, u32 stickyEdges);
fn Panel_setMargin(Panel *panel, PanelInsets margin);
fn Panel_setMarginEdges(Panel *panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setPadding(Panel *panel, PanelInsets padding);
fn Panel_setPaddingEdges(Panel *panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setLayer(Panel *panel, PanelLayer layer);
fn Panel_setZ(Panel *panel, i32 zIndex);
fn Panel_setZIndex(Panel *panel, i32 zIndex);
fn Panel_setFillParent(Panel *panel, bool fill);
fn Panel_setOverridePlacement(Panel *panel, bool overridePlacement);
fn Panel_setOnLayout(Panel *panel, PanelLayoutFn cb, any userdata);

/** Transforms (Scale, UI Scale, Rotation) & Min/Max clamps */
fn Panel_setScale(Panel *panel, f32 scaleX, f32 scaleY);
fn Panel_setScaleX(Panel *panel, f32 scaleX);
fn Panel_setScaleY(Panel *panel, f32 scaleY);
fn Panel_setMinScale(Panel *panel, f32 minScaleX, f32 minScaleY);
fn Panel_setMaxScale(Panel *panel, f32 maxScaleX, f32 maxScaleY);
fn Panel_setUiScale(Panel *panel, f32 uiScale);
fn Panel_setMinUiScale(Panel *panel, f32 minUiScale);
fn Panel_setMaxUiScale(Panel *panel, f32 maxUiScale);
fn Panel_setRotation(Panel *panel, f32 degrees);
fn Panel_setRotation_2(Panel *panel, f32 zDegrees);
fn Panel_setRotation_4(Panel *panel, f32 xDegrees, f32 yDegrees, f32 zDegrees);
fn Panel_setRotationX(Panel *panel, f32 degrees);
fn Panel_setRotationY(Panel *panel, f32 degrees);
fn Panel_setRotationZ(Panel *panel, f32 degrees);
fn Panel_setPerspective(Panel *panel, f32 distance);
fn Panel_setMinRotation(Panel *panel, f32 minDegrees);
fn Panel_setMaxRotation(Panel *panel, f32 maxDegrees);

/** Colors (u8 0..255), Borders, Radius, Shadow, Opacity, BlendMode & ElementFilter slots */
fn Panel_setBackgroundColor(Panel *panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBackground(Panel *panel, u32 rgba);
fn Panel_setBackgroundGradient(Panel *panel, Gradient grad);
fn Panel_clearBackgroundGradient(Panel *panel);
fn Panel_setForegroundColor(Panel *panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBorderColor(Panel *panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_setBorderWidth(Panel *panel, f32 width);
fn Panel_setBorderWidths(Panel *panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setMinBorderWidth(Panel *panel, f32 minW);
fn Panel_setMaxBorderWidth(Panel *panel, f32 maxW);
fn Panel_setBorder(Panel *panel, u32 rgba, f32 width);
fn Panel_setRadius(Panel *panel, f32 radius);
fn Panel_setCornerRadius(Panel *panel, CornerRadius radius);
fn Panel_setCornerRadii(Panel *panel, f32 tl, f32 tr, f32 br, f32 bl);
fn Panel_setMinRadius(Panel *panel, f32 minRadius);
fn Panel_setMaxRadius(Panel *panel, f32 maxRadius);
fn Panel_setShadow(Panel *panel, f32 offsetX, f32 offsetY, f32 blur, u32 rgba);
fn Panel_setShadowColor(Panel *panel, u8 r, u8 g, u8 b, u8 a);
fn Panel_clearShadow(Panel *panel);
fn Panel_setBadge(Panel *panel, f32 offsetX, f32 offsetY, f32 radius, u32 fillRGBA, u32 borderRGBA);
fn Panel_setOpacity(Panel *panel, f32 opacity);
fn Panel_setMinOpacity(Panel *panel, f32 minOpacity);
fn Panel_setMaxOpacity(Panel *panel, f32 maxOpacity);
fn Panel_setBlendMode(Panel *panel, PanelBlendMode mode);
fn Panel_setElementFilter(Panel *panel, ElementFilter *filter);
fn Panel_setBackdropFilter(Panel *panel, ElementFilter *filter);
fn Panel_setChildFilter(Panel *panel, ElementFilter *filter);
fn Panel_clearFilters(Panel *panel);

/** Visibility, Per-Edge Clipping, Figma Locks, Resizable, HitSlop & State */
fn Panel_setVisibility(Panel *panel, PanelVisibility visibility);
fn Panel_setVisible(Panel *panel, bool visible);
fn Panel_setClipChildren(Panel *panel, bool left, bool right, bool up, bool down);
fn Panel_setClipsChildren(Panel *panel, bool clips);
fn Panel_setPointerEvents(Panel *panel, PanelPointerEvents mode);
fn Panel_setCursor(Panel *panel, i32 cursorType);
fn Panel_setEnabled(Panel *panel, bool enabled);
fn Panel_setFocusable(Panel *panel, bool focusable);
fn Panel_setFocused(Panel *panel, bool focused);
fn Panel_setFocusRingVisible(Panel *panel, bool visible);
fn Panel_setResizable(Panel *panel, bool resizable);
fn Panel_setResizeAs(Panel *panel, ElementResizeMode mode);
fn Panel_setHitSlop(Panel *panel, f32 top, f32 right, f32 bottom, f32 left);
fn Panel_setLocked(Panel *panel, bool locked);
fn Panel_setLockLocation(Panel *panel, bool locked);
fn Panel_setLockSize(Panel *panel, bool locked);
fn Panel_setLockRotation(Panel *panel, bool locked);
fn Panel_setLockScale(Panel *panel, bool locked);
fn Panel_setLockAspectRatio(Panel *panel, bool locked);

/** Attached Media & Labels */
bool Panel_addImage(Panel *panel, GraphicsImage image, i32 offsetX, i32 offsetY);
bool Panel_addImageFitted(Panel *panel, GraphicsImage image, f32 x, f32 y,
                          f32 width, f32 height, ImageFitMode fit,
                          f32 opacity, bool clipRadius);
bool Panel_addImageRef(Panel *panel, const Image *image, i32 offsetX, i32 offsetY);
bool Panel_addImageRefFitted(Panel *panel, const Image *image, f32 x, f32 y,
                             f32 width, f32 height, ImageFitMode fit,
                             f32 opacity, bool clipRadius);
bool Panel_addAnimatedImage(Panel *panel, AnimatedImage *anim, f32 x, f32 y,
                            f32 width, f32 height, ImageFitMode fit,
                            f32 opacity, bool clipRadius);
fn Panel_clearImages(Panel *panel);
bool Panel_addLabel(Panel *panel, Label *label);
u32 Panel_labelCount(const Panel *panel);
Label *Panel_label(const Panel *panel, u32 index);
bool Panel_subtreeNeedsOffscreen(const Panel *panel);

/** Interactive state & event bindings (routed through decoupled MouseEvent registry) */
fn Panel_setHoverStyle(Panel *panel, u32 borderRGBA, f32 borderWidth, f32 liftY);
fn Panel_setPressLift(Panel *panel, f32 liftY);
fn Panel_setDraggable(Panel *panel, bool draggable);
fn Panel_setHovered(Panel *panel, bool hovered);
fn Panel_setPressed(Panel *panel, bool pressed);
fn Panel_setMouseEvent(Panel *panel, MouseAdapter adapter);
fn Panel_onHover(Panel *panel, PanelHoverFn cb, any userdata);
fn Panel_onPress(Panel *panel, PanelPointerFn cb, any userdata);
fn Panel_onRelease(Panel *panel, PanelPointerFn cb, any userdata);
fn Panel_onDrag(Panel *panel, PanelDragFn cb, any userdata);
fn Panel_onScroll(Panel *panel, PanelScrollFn cb, any userdata);
fn Panel_onTick(Panel *panel, PanelTickFn cb, any userdata);
fn Panel_onTextDrag(Panel *panel, PanelTextDragFn cb, any userdata);
fn Panel_setOnKey(Panel *panel, PanelKeyFn cb, any userdata);
fn Panel_setOnChar(Panel *panel, PanelCharFn cb, any userdata);
fn Panel_setOnFocus(Panel *panel, PanelFocusFn cb, any userdata);
fn Panel_setOnCleanup(Panel *panel, PanelCleanupFn cb, any userdata);
fn Panel_setOnContextMenu(Panel *panel, PanelContextMenuFn cb, any userdata);
bool Panel_dispatchKey(Panel *panel, i32 keyCode, u32 modifiers, bool isRepeat);
bool Panel_dispatchChar(Panel *panel, u32 codepoint);
fn Panel_dispatchFocus(Panel *panel, bool focused);
bool Panel_dispatchContextMenu(Panel *panel, f32 x, f32 y);

/** Queries (null-safe) */
f32 Panel_width(const Panel *panel);
f32 Panel_height(const Panel *panel);
f32 Panel_initialWidth(const Panel *panel);
f32 Panel_initialHeight(const Panel *panel);
f32 Panel_minWidth(const Panel *panel);
f32 Panel_minHeight(const Panel *panel);
f32 Panel_maxWidth(const Panel *panel);
f32 Panel_maxHeight(const Panel *panel);
f32 Panel_locationX(const Panel *panel);
f32 Panel_locationY(const Panel *panel);
f32 Panel_initialLocationX(const Panel *panel);
f32 Panel_initialLocationY(const Panel *panel);
f32 Panel_minLocationX(const Panel *panel);
f32 Panel_minLocationY(const Panel *panel);
f32 Panel_maxLocationX(const Panel *panel);
f32 Panel_maxLocationY(const Panel *panel);
f32 Panel_scaleX(const Panel *panel);
f32 Panel_scaleY(const Panel *panel);
f32 Panel_minScaleX(const Panel *panel);
f32 Panel_minScaleY(const Panel *panel);
f32 Panel_maxScaleX(const Panel *panel);
f32 Panel_maxScaleY(const Panel *panel);
f32 Panel_uiScale(const Panel *panel);
f32 Panel_minUiScale(const Panel *panel);
f32 Panel_maxUiScale(const Panel *panel);
f32 Panel_rotation(const Panel *panel);
f32 Panel_rotationX(const Panel *panel);
f32 Panel_rotationY(const Panel *panel);
f32 Panel_rotationZ(const Panel *panel);
f32 Panel_perspective(const Panel *panel);
f32 Panel_minRotation(const Panel *panel);
f32 Panel_maxRotation(const Panel *panel);
f32 Panel_radius(const Panel *panel);
CornerRadius Panel_cornerRadius(const Panel *panel);
f32 Panel_minRadius(const Panel *panel);
f32 Panel_maxRadius(const Panel *panel);
u32 Panel_backgroundColor(const Panel *panel);
u32 Panel_foregroundColor(const Panel *panel);
u32 Panel_borderColor(const Panel *panel);
f32 Panel_borderWidth(const Panel *panel);
PanelInsets Panel_borderWidths(const Panel *panel);
PanelInsets Panel_margin(const Panel *panel);
PanelInsets Panel_padding(const Panel *panel);
PanelInsets Panel_hitSlop(const Panel *panel);
PanelOrigin Panel_origin(const Panel *panel);
PanelAnchor Panel_anchor(const Panel *panel);
PanelAnchor Panel_pivot(const Panel *panel);
u32 Panel_sticky(const Panel *panel);
bool Panel_isStickyLeft(const Panel *panel);
bool Panel_isStickyRight(const Panel *panel);
bool Panel_isStickyUp(const Panel *panel);
bool Panel_isStickyDown(const Panel *panel);
PanelLayer Panel_layer(const Panel *panel);
i32 Panel_z(const Panel *panel);
i32 Panel_zIndex(const Panel *panel);
bool Panel_overridePlacement(const Panel *panel);
f32 Panel_opacity(const Panel *panel);
f32 Panel_minOpacity(const Panel *panel);
f32 Panel_maxOpacity(const Panel *panel);
PanelBlendMode Panel_blendMode(const Panel *panel);
ElementFilter *Panel_elementFilter(const Panel *panel);
ElementFilter *Panel_backdropFilter(const Panel *panel);
ElementFilter *Panel_childFilter(const Panel *panel);
PanelVisibility Panel_visibility(const Panel *panel);
PanelPointerEvents Panel_pointerEvents(const Panel *panel);
i32 Panel_cursor(const Panel *panel);
bool Panel_isVisible(const Panel *panel);
bool Panel_clipsChildren(const Panel *panel);
bool Panel_isClipLeft(const Panel *panel);
bool Panel_isClipRight(const Panel *panel);
bool Panel_isClipUp(const Panel *panel);
bool Panel_isClipDown(const Panel *panel);
bool Panel_isEnabled(const Panel *panel);
bool Panel_isFocusable(const Panel *panel);
bool Panel_isFocused(const Panel *panel);
bool Panel_focusRingVisible(const Panel *panel);
bool Panel_isResizable(const Panel *panel);
ElementResizeMode Panel_resizeAs(const Panel *panel);
bool Panel_isLocked(const Panel *panel);
bool Panel_isLocationLocked(const Panel *panel);
bool Panel_isSizeLocked(const Panel *panel);
bool Panel_isRotationLocked(const Panel *panel);
bool Panel_isScaleLocked(const Panel *panel);
bool Panel_isAspectRatioLocked(const Panel *panel);
bool Panel_isHovered(const Panel *panel);
bool Panel_isPressed(const Panel *panel);
bool Panel_isDraggable(const Panel *panel);
bool Panel_fillsParent(const Panel *panel);
Rect Panel_resolvedRect(const Panel *panel);
f32 Panel_inheritedUiScale(const Panel *panel);
f32 Panel_effectiveUiScale(const Panel *panel);
Rect Panel_screenBounds(const Panel *panel);
Rect Panel_renderBounds(const Panel *panel);
Rect Panel_hitRect(const Panel *panel);
mat4f Panel_worldMatrix(const Panel *panel);
bool Panel_projectPoint(const Panel *panel, f32 localX, f32 localY, f32 *outX, f32 *outY);
bool Panel_unprojectPoint(const Panel *panel, f32 screenX, f32 screenY, f32 *outLocalX, f32 *outLocalY);
bool Panel_hasTransform(const Panel *panel);
bool Panel_homographyInvertible(const Panel *panel);
bool Panel_copyInvHomography(const Panel *panel, f32 outInvH[9]);

/**
 * Layout resolution (single source of truth for both Hit_resolve and rendering)
 * and collage rendering handoff.
 */
fn Panel_resolveLayout(Panel *panel, Rect parentRect);
bool Panel_renderScaled(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                        Graphics *g, ImageArena *assetArena, ImageArena *frameArena,
                        Image *target, Rect clip, f32 scale);
bool Panel_render(const Panel *panel, RectBatch *batch, TextBatch *textBatch,
                  Graphics *g, ImageArena *arena, Image *target, Rect clip);
bool Panel_renderWireframeScaled(const Panel *panel, RectBatch *batch, Graphics *g,
                                 ImageArena *assetArena, ImageArena *frameArena,
                                 Image *target, Rect clip, f32 scale);

/** Event firing hooks called by darling/frame pointer dispatcher. */
fn Panel_fireHover(Panel *panel, bool hovered);
fn Panel_firePress(Panel *panel, f32 localX, f32 localY);
fn Panel_fireRelease(Panel *panel, f32 localX, f32 localY);
fn Panel_fireDrag(Panel *panel, f32 dx, f32 dy);
bool Panel_fireScroll(Panel *panel, f32 dx, f32 dy);
bool Panel_fireScrollAt(Panel *panel, f32 dx, f32 dy, u64 nowMs);
fn Panel_resetScrollLatches(Panel *panel);
fn Panel_fireTextDrag(Panel *panel, const TextDragEvent *event);
bool Panel_tickTree(Panel *panel, f32 dtSeconds);
bool Panel_syncReactiveTree(Panel *panel);

/**
 * Polymorphic extends-Panel C23 _Generic dispatch: every Panel_* setter and
 * core operation works directly on Panel *, ScrollPanel *, FlexPanel *,
 * SplitPanel *, GridPanel *, LayeredPanel *, CardPanel *, TabPanel *, or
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
