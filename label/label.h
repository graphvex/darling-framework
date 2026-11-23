#ifndef DARLING_LABEL_LABEL_H
#define DARLING_LABEL_LABEL_H

/**
 * darling/label/label.h -- Swing-style interactive text Label over collage/text.
 *
 * Constructors use Label(...) with SIZE_AUTO default (auto-computed from text,
 * font size, and padding):
 * Label()                           -- empty label, 14pt default font, SIZE_AUTO
 * Label("Hello")                    -- text label, 14pt default font, SIZE_AUTO
 * Label("Hello", rgba)              -- text + color, 14pt default font, SIZE_AUTO
 * Label(atlas, "Hello", rgba)       -- explicit TextAtlas override
 */

#include "vex.h"
#include "collage.h"

#define LABEL_DEFAULT_FONT_SIZE 14.0f
#define LABEL_FAMILY_CAP        64u

;;CLASSNAME("Label")

typedef struct Label Label;

/**
 * Cached TextAtlas entry keyed by graphics device, arena, font family, height, and weight.
 *
 * Fields:
 *   graphics    : Graphics device owning the atlas texture
 *   arena       : VideoArena backing the atlas texture
 *   family      : NUL-terminated font family name
 *   pixelHeight : quantized pixel height used to rasterize glyphs
 *   bold        : true for bold weight
 *   atlas       : cached TextAtlas instance
 */
typedef struct LabelAtlasEntry {
    Graphics *graphics;
    VideoArena *arena;
    utf8 family[LABEL_FAMILY_CAP];
    f32 pixelHeight;
    bool bold;
    TextAtlas *atlas;
} LabelAtlasEntry;

Label *Label_0();
Label *Label_1(const utf8 *text);
Label *Label_2(const utf8 *text, u32 colorRGBA);
Label *Label_3(const TextAtlas *atlas, const utf8 *text, u32 colorRGBA);
#define LABEL_CHOOSER(_0, _1, _2, _3, NAME, ...) NAME
#define Label(...) LABEL_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__, Label_3, Label_2, Label_1, Label_0)(__VA_ARGS__)

fn Label_destroy(Label *label);

/** Active Graphics/VideoArena context for automatic TextAtlas caching (bound by Frame). */
fn Label_bindFontContext(Graphics *g, VideoArena *assetArena);
fn Label_unbindFontContext(Graphics *g, VideoArena *assetArena);

/** Swing-style setters */
fn Label_setText(Label *label, const utf8 *text);
fn Label_setFontSize(Label *label, f32 size);
fn Label_setFontFamily(Label *label, const utf8 *family);
fn Label_setBold(Label *label, bool bold);
fn Label_setFont(Label *label, const utf8 *family, f32 size, bool bold);
fn Label_setSize(Label *label, f32 width, f32 height);
fn Label_setPadding(Label *label, f32 padX, f32 padY);
fn Label_setAtlas(Label *label, const TextAtlas *atlas);
fn Label_setColor(Label *label, u32 rgba);
fn Label_setOffset(Label *label, f32 x, f32 y);
fn Label_setVisible(Label *label, bool visible);

/** Queries (null-safe; width/height resolve SIZE_AUTO from font + text + padding) */
const utf8 *Label_text(const Label *label);
f32 Label_fontSize(const Label *label);
const utf8 *Label_fontFamily(const Label *label);
bool Label_isBold(const Label *label);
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
const TextAtlas *Label_resolveAtlas(const Label *label, Graphics *g, VideoArena *assetArena, f32 scale);
bool Label_pushScaled(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                      f32 originX, f32 originY, f32 scale, Rect clip);
bool Label_push(const Label *label, TextBatch *batch,
                f32 originX, f32 originY, Rect clip);
bool Label_render(const Label *label, TextBatch *batch, Graphics *g, VideoArena *arena,
                  GraphicsImage *target, f32 originX, f32 originY, Rect clip);

#endif
