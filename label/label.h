#ifndef DARLING_LABEL_LABEL_H
#define DARLING_LABEL_LABEL_H

/**
 * darling/label/label.h -- Swing-style interactive text Label over collage/text.
 *
 * Constructors use Label(...) with SIZE_AUTO default (auto-computed from text,
 * font size, wrap mode, and padding):
 * Label()                           -- empty label, 14pt default font, SIZE_AUTO
 * Label("Hello")                    -- text label, 14pt default font, SIZE_AUTO
 * Label("Hello", rgba)              -- text + color, 14pt default font, SIZE_AUTO
 * Label(atlas, "Hello", rgba)       -- explicit TextAtlas override
 */

#include "vex.h"
#include "collage.h"

#define LABEL_DEFAULT_FONT_SIZE 14.0f
#define LABEL_FAMILY_CAP        64u
#define LABEL_MAX_LINES         128u

;;CLASSNAME("Label")

/**
 * Line-wrapping mode for a Label.
 * LABEL_WRAP_NONE - no automatic wrap (breaks only on explicit '\n')
 * LABEL_WRAP_WORD - word-boundary wrap (falls back to char break if a single word overflows)
 * LABEL_WRAP_CHAR - character-boundary wrap at maxWidth plus explicit '\n'
 */
typedef enum LabelWrap {
    LABEL_WRAP_NONE = 0,
    LABEL_WRAP_WORD = 1,
    LABEL_WRAP_CHAR = 2
} LabelWrap;

/**
 * Computed byte span for one rendered line of a Label.
 *
 * bytes start - inclusive start byte offset in label text
 * bytes end   - exclusive end byte offset in label text
 * f32 width   - measured pixel width of this line in atlas pixels
 */
typedef struct LabelLineSpan {
    bytes start;
    bytes end;
    f32 width;
} LabelLineSpan;

typedef struct Label Label;

/**
 * Cached TextAtlas entry keyed by graphics device, arena, font family, height, and weight.
 *
 * Graphics *graphics  - Graphics device owning the atlas texture
 * ImageArena *arena   - ImageArena backing the atlas texture
 * utf8 family[]       - NUL-terminated font family name
 * f32 pixelHeight     - quantized pixel height used to rasterize glyphs
 * bool bold           - true for bold weight
 * TextAtlas *atlas    - cached TextAtlas instance
 */
typedef struct LabelAtlasEntry {
    Graphics *graphics;
    ImageArena *arena;
    utf8 family[LABEL_FAMILY_CAP];
    f32 pixelHeight;
    bool bold;
    TextAtlas *atlas;
} LabelAtlasEntry;

Label *Label_0();
Label *Label_1(string text);
Label *Label_2(string text, u32 colorRGBA);
Label *Label_3(const TextAtlas *atlas, string text, u32 colorRGBA);
#define Label(...) CONSTRUCTOR_DISPATCH(Label, __VA_ARGS__)

fn Label_destroy(Label *label);

/** Active Graphics/ImageArena context for automatic TextAtlas caching (bound by Frame). */
fn Label_bindFontContext(Graphics *g, ImageArena *assetArena);
fn Label_unbindFontContext(Graphics *g, ImageArena *assetArena);

/** Swing-style typography, sizing, and decoration setters */
fn Label_setText(Label *label, string text);
fn Label_setTextArgs(Label *label, const PrintArg *args, bytes count);
#define Label_setText(label, ...) \
    Label_setTextArgs((label), PRINT_ARGS(__VA_ARGS__), (bytes) PRINT_COUNT(__VA_ARGS__))
fn Label_setFontSize(Label *label, f32 size);
fn Label_setFontFamily(Label *label, string family);
fn Label_setBold(Label *label, bool bold);
fn Label_setFont(Label *label, string family, f32 size, bool bold);
fn Label_setSize(Label *label, f32 width, f32 height);
fn Label_setMaxWidth(Label *label, f32 maxWidth);
fn Label_setWrap(Label *label, LabelWrap wrap);
fn Label_setLigatures(Label *label, bool enabled);
fn Label_setUnderline(Label *label, bool enabled);
fn Label_setMnemonic(Label *label, utf8 ch);
fn Label_setMnemonicIndex(Label *label, i32 index);
fn Label_setHighlightable(Label *label, bool enabled);
fn Label_setHighlightColor(Label *label, u32 rgba);
fn Label_setSelection(Label *label, i32 start, i32 end);
fn Label_clearSelection(Label *label);
fn Label_setPadding(Label *label, f32 padX, f32 padY);
fn Label_setAtlas(Label *label, const TextAtlas *atlas);
fn Label_setColor(Label *label, u32 rgba);
fn Label_setOffset(Label *label, f32 x, f32 y);
fn Label_setVisible(Label *label, bool visible);
bool Label_syncReactive(Label *label);

/** Queries (null-safe; width/height resolve SIZE_AUTO from font + wrap + text + padding) */
string Label_text(const Label *label);
bool Label_hasReactive(const Label *label);
f32 Label_fontSize(const Label *label);
string Label_fontFamily(const Label *label);
bool Label_isBold(const Label *label);
LabelWrap Label_wrap(const Label *label);
f32 Label_maxWidth(const Label *label);
bool Label_hasLigatures(const Label *label);
bool Label_isUnderlined(const Label *label);
utf8 Label_mnemonic(const Label *label);
i32 Label_mnemonicIndex(const Label *label);
bool Label_isHighlightable(const Label *label);
u32 Label_highlightColor(const Label *label);
i32 Label_selectionStart(const Label *label);
i32 Label_selectionEnd(const Label *label);
i32 Label_hitIndex(const Label *label, f32 localX, f32 localY);
fn Label_wordBounds(const Label *label, i32 charIndex, i32 *outStart, i32 *outEnd);
fn Label_lineBounds(const Label *label, i32 charIndex, i32 *outStart, i32 *outEnd);
f32 Label_width(const Label *label);
f32 Label_height(const Label *label);
f32 Label_rawWidth(const Label *label);
f32 Label_rawHeight(const Label *label);
f32 Label_padX(const Label *label);
f32 Label_padY(const Label *label);
const TextAtlas *Label_atlas(const Label *label);
u32 Label_color(const Label *label);
f32 Label_offsetX(const Label *label);
f32 Label_offsetY(const Label *label);
bool Label_isVisible(const Label *label);
fn Label_measure(const Label *label, f32 *outW, f32 *outH);

/** Scaled atlas resolution and batch push (used by Panel_renderScaled) */
const TextAtlas *Label_resolveAtlas(const Label *label, Graphics *g, ImageArena *assetArena, f32 scale);
bool Label_pushHighlightsScaled(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                f32 originX, f32 originY, f32 scale, Rect clip);
bool Label_pushHighlightsScaledOpacity(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                       f32 originX, f32 originY, f32 scale, f32 opacity, Rect clip);
bool Label_pushHighlightsMatrix(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                f32 originX, f32 originY, f32 scale, f32 opacity,
                                const f32 h[9], Rect clip);
bool Label_pushDecorationsScaled(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                 f32 originX, f32 originY, f32 scale, Rect clip);
bool Label_pushDecorationsScaledOpacity(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                        f32 originX, f32 originY, f32 scale, f32 opacity, Rect clip);
bool Label_pushDecorationsMatrix(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                                 f32 originX, f32 originY, f32 scale, f32 opacity,
                                 const f32 h[9], Rect clip);
bool Label_pushScaledRotated(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                             f32 originX, f32 originY, f32 scale,
                             f32 rotationRad, f32 pivotX, f32 pivotY, Rect clip);
bool Label_pushScaledTransform(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                               f32 originX, f32 originY, f32 scale, f32 opacity,
                               f32 rotXRad, f32 rotYRad, f32 rotZRad,
                               f32 perspective, f32 pivotX, f32 pivotY, Rect clip);
bool Label_pushScaledMatrix(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                            f32 originX, f32 originY, f32 scale, f32 opacity,
                            const f32 h[9], Rect clip);
bool Label_pushScaled(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                      f32 originX, f32 originY, f32 scale, Rect clip);
bool Label_push(const Label *label, TextBatch *batch,
                f32 originX, f32 originY, Rect clip);
bool Label_pushWireframe(const Label *label, RectBatch *rectBatch, const TextAtlas *atlas,
                         f32 originX, f32 originY, f32 scale, const f32 h[9], Rect clip);
bool Label_render(const Label *label, TextBatch *batch, Graphics *g, ImageArena *arena,
                  Image *target, f32 originX, f32 originY, Rect clip);

#endif
