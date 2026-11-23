/** darling/label/label.c -- Swing-style Label widget backed by collage TextBatch + cached TextAtlas. */

#include "vex.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define LABEL_ATLAS_CACHE_CAP 64u
#define LABEL_DEFAULT_COLOR   ColorRGBA_pack(226u, 236u, 255u, 255u)

struct Label {
    const TextAtlas *explicitAtlas;
    const utf8 *text;
    const utf8 *fontFamily;
    f32 fontSize;
    bool bold;
    f32 width;
    f32 height;
    f32 padX;
    f32 padY;
    f32 offsetX;
    f32 offsetY;
    u32 colorRGBA;
    bool visible;
};

static Graphics *s_fontGraphics = nullptr;
static VideoArena *s_fontArena = nullptr;
static LabelAtlasEntry s_atlasCache[LABEL_ATLAS_CACHE_CAP];
static u32 s_atlasCacheCount = 0u;

;;DEFINITION
/**
 * Swing-style text Label widget backed by collage TextBatch and a cached
 * TextAtlas table keyed by Graphics device, VideoArena, family, size, and weight.
 */

;;OVERVIEW
/**
 * CLASS: Label (label/label.c)
 * Owns typography, padding, color, and visibility state; borrows text and
 * font family strings. Resolves SIZE_AUTO via TextAtlas_measure and pushes
 * scaled glyphs into a caller-supplied TextBatch.
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static const TextAtlas *Label_explicitAtlasField(const Label *l)
{
    return l ? (*l).explicitAtlas : nullptr;
}
;;SETTER
static fn Label_setExplicitAtlasField(Label *l, const TextAtlas *a)
{
    if (l)
        (*l).explicitAtlas = a;
}
;;GETTER
static const utf8 *Label_textField(const Label *l)
{
    return l ? (*l).text : nullptr;
}
;;SETTER
static fn Label_setTextField(Label *l, const utf8 *t)
{
    if (l)
        (*l).text = t;
}
;;GETTER
static const utf8 *Label_fontFamilyField(const Label *l)
{
    return l ? (*l).fontFamily : nullptr;
}
;;SETTER
static fn Label_setFontFamilyField(Label *l, const utf8 *f)
{
    if (l)
        (*l).fontFamily = f;
}
;;GETTER
static f32 Label_fontSizeField(const Label *l)
{
    return l ? (*l).fontSize : LABEL_DEFAULT_FONT_SIZE;
}
;;SETTER
static fn Label_setFontSizeField(Label *l, f32 sz)
{
    if (l)
        (*l).fontSize = sz;
}
;;GETTER
static bool Label_boldField(const Label *l)
{
    return l ? (*l).bold : false;
}
;;SETTER
static fn Label_setBoldField(Label *l, bool b)
{
    if (l)
        (*l).bold = b;
}
;;GETTER
static f32 Label_widthField(const Label *l)
{
    return l ? (*l).width : SIZE_AUTO;
}
;;GETTER
static f32 Label_heightField(const Label *l)
{
    return l ? (*l).height : SIZE_AUTO;
}
;;SETTER
static fn Label_setSizeFields(Label *l, f32 w, f32 h) {
    if (!l)
        return;
    (*l).width = w;
    (*l).height = h;
}
;;GETTER
static f32 Label_padXField(const Label *l)
{
    return l ? (*l).padX : 0.0f;
}
;;GETTER
static f32 Label_padYField(const Label *l)
{
    return l ? (*l).padY : 0.0f;
}
;;SETTER
static fn Label_setPadFields(Label *l, f32 px, f32 py) {
    if (!l)
        return;
    (*l).padX = px;
    (*l).padY = py;
}
;;GETTER
static f32 Label_offXField(const Label *l)
{
    return l ? (*l).offsetX : 0.0f;
}
;;GETTER
static f32 Label_offYField(const Label *l)
{
    return l ? (*l).offsetY : 0.0f;
}
;;SETTER
static fn Label_setOffFields(Label *l, f32 x, f32 y) {
    if (!l)
        return;
    (*l).offsetX = x;
    (*l).offsetY = y;
}
;;GETTER
static u32 Label_colorField(const Label *l)
{
    return l ? (*l).colorRGBA : 0u;
}
;;SETTER
static fn Label_setColorField(Label *l, u32 rgba)
{
    if (l)
        (*l).colorRGBA = rgba;
}
;;GETTER
static bool Label_visibleField(const Label *l)
{
    return l ? (*l).visible : false;
}

;;SETTER
static fn Label_setVisibleField(Label *l, bool v) {
    if (l)
        (*l).visible = v;
}

;;GETTER
static Graphics *LabelAtlasEntry_graphics(const LabelAtlasEntry *e) {
    return e ? (*e).graphics : nullptr;
}
;;GETTER
static VideoArena *LabelAtlasEntry_arena(const LabelAtlasEntry *e)
{
    return e ? (*e).arena : nullptr;
}
;;GETTER
static const utf8 *LabelAtlasEntry_family(const LabelAtlasEntry *e)
{
    return e ? (*e).family : "";
}
;;GETTER
static f32 LabelAtlasEntry_pxHeight(const LabelAtlasEntry *e)
{
    return e ? (*e).pixelHeight : 0.0f;
}
;;GETTER
static bool LabelAtlasEntry_bold(const LabelAtlasEntry *e)
{
    return e ? (*e).bold : false;
}
;;GETTER
static TextAtlas *LabelAtlasEntry_atlas(const LabelAtlasEntry *e)
{
    return e ? (*e).atlas : nullptr;
}
;;SETTER
static fn LabelAtlasEntry_setFields(LabelAtlasEntry *e, Graphics *g, VideoArena *arena,
                                    const utf8 *family, f32 pxH, bool bold, TextAtlas *atlas) {
    if (!e)
        return;
    memset(e, 0, sizeof(LabelAtlasEntry));
    (*e).graphics = g;
    (*e).arena = arena;
    if (family && family[0] != '\0') {
        bytes n = 0u;
        while (family[n] != '\0' && n + 1u < LABEL_FAMILY_CAP) {
            (*e).family[n] = family[n];
            n = n + 1u;
        }
        (*e).family[n] = '\0';
    }
    (*e).pixelHeight = pxH;
    (*e).bold = bold;
    (*e).atlas = atlas;
}

/** ---------------------------------------------------------------- Internal font-atlas cache */

static f32 labelQuantizePx(f32 px) {
    f32 clamped = px < 4.0f ? 4.0f : (px > 256.0f ? 256.0f : px);
    return floorf(clamped * 2.0f + 0.5f) * 0.5f;
}

static bool labelFamilyEquals(const utf8 *a, const utf8 *b) {
    const utf8 *sa = a ? a : "";
    const utf8 *sb = b ? b : "";
    bytes i = 0u;
    while (i < LABEL_FAMILY_CAP) {
        if (sa[i] != sb[i])
            return false;
        if (sa[i] == '\0')
            return true;
        i = i + 1u;
    }
    return true;
}

static const TextAtlas *labelCacheGet(Graphics *g, VideoArena *arena,
                                      const utf8 *family, f32 pixelHeight, bool bold) {
    if (!g || !arena)
        return nullptr;
    f32 qh = labelQuantizePx(pixelHeight);
    for (u32 i = 0u; i < s_atlasCacheCount; i++) {
        const LabelAtlasEntry *e = &s_atlasCache[i];
        if (LabelAtlasEntry_graphics(e) == g &&
            LabelAtlasEntry_arena(e) == arena &&
            LabelAtlasEntry_bold(e) == bold &&
            LabelAtlasEntry_pxHeight(e) == qh &&
            labelFamilyEquals(LabelAtlasEntry_family(e), family)) {
            return LabelAtlasEntry_atlas(e);
        }
    }
    TextAtlas *created = TextAtlas(g, arena, family, qh, bold);
    if (!created)
        return nullptr;

    u32 slot = s_atlasCacheCount;
    if (slot >= LABEL_ATLAS_CACHE_CAP) {
        TextAtlas_destroy(LabelAtlasEntry_atlas(&s_atlasCache[0]));
        for (u32 i = 1u; i < LABEL_ATLAS_CACHE_CAP; i++) {
            s_atlasCache[i - 1u] = s_atlasCache[i];
        }
        slot = LABEL_ATLAS_CACHE_CAP - 1u;
    } else {
        s_atlasCacheCount = s_atlasCacheCount + 1u;
    }

    LabelAtlasEntry_setFields(&s_atlasCache[slot], g, arena, family, qh, bold, created);
    return created;
}

/**
 * Binds the font context
 * @param g             graphics
 * @param assetArena    the asset arena that it is used
 */
fn Label_bindFontContext(Graphics *g, VideoArena *assetArena) {
    if (!g || !assetArena)
        return;
    s_fontGraphics = g;
    s_fontArena = assetArena;
}

fn Label_unbindFontContext(Graphics *g, VideoArena *assetArena) {
    u32 write = 0u;
    for (u32 i = 0u; i < s_atlasCacheCount; i++) {
        const LabelAtlasEntry *e = &s_atlasCache[i];
        if (LabelAtlasEntry_graphics(e) == g || LabelAtlasEntry_arena(e) == assetArena) {
            TextAtlas_destroy(LabelAtlasEntry_atlas(e));
        } else {
            if (write != i)
                s_atlasCache[write] = s_atlasCache[i];
            write = write + 1u;
        }
    }
    s_atlasCacheCount = write;
    if (s_fontGraphics == g && s_fontArena == assetArena) {
        s_fontGraphics = nullptr;
        s_fontArena = nullptr;
    }
}

/** ---------------------------------------------------------------- Constructors & destructor */

static Label *Label_init(const TextAtlas *atlas, const utf8 *text, u32 colorRGBA) {
    Label *l = (Label*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Label));
    if (!l)
        return nullptr;
    memset(l, 0, sizeof(Label));
    Label_setExplicitAtlasField(l, atlas);
    Label_setTextField(l, text);
    Label_setFontFamilyField(l, nullptr);
    Label_setFontSizeField(l, LABEL_DEFAULT_FONT_SIZE);
    Label_setBoldField(l, false);
    Label_setSizeFields(l, SIZE_AUTO, SIZE_AUTO);
    Label_setPadFields(l, 0.0f, 0.0f);
    Label_setColorField(l, colorRGBA);
    Label_setVisibleField(l, true);
    return l;
}

Label *Label_0()
{
    return Label_init(nullptr, "", LABEL_DEFAULT_COLOR);
}
Label *Label_1(const utf8 *text)
{
    return Label_init(nullptr, text ? text : "", LABEL_DEFAULT_COLOR);
}
Label *Label_2(const utf8 *text, u32 colorRGBA)
{
    return Label_init(nullptr, text ? text : "", colorRGBA);
}
Label *Label_3(const TextAtlas *atlas, const utf8 *text, u32 colorRGBA) {
    return Label_init(atlas, text ? text : "", colorRGBA);
}

;;DECONSTRUCT
fn Label_destroy(Label *label) {
    if (label)
        MemoryArena_free(Darling_arena(), label);
}

/** ---------------------------------------------------------------- Setters & Queries */

fn Label_setText(Label *label, const utf8 *text)
{
    Label_setTextField(label, text ? text : "");
}

fn Label_setFontSize(Label *label, f32 size) {
    if (!label)
        return;
    Label_setFontSizeField(label, size > 4.0f ? size : 4.0f);
    Label_setExplicitAtlasField(label, nullptr);
}

fn Label_setFontFamily(Label *label, const utf8 *family) {
    if (!label)
        return;
    Label_setFontFamilyField(label, family);
    Label_setExplicitAtlasField(label, nullptr);
}

fn Label_setBold(Label *label, bool bold) {
    if (!label)
        return;
    Label_setBoldField(label, bold);
    Label_setExplicitAtlasField(label, nullptr);
}

fn Label_setFont(Label *label, const utf8 *family, f32 size, bool bold) {
    if (!label)
        return;
    Label_setFontFamilyField(label, family);
    Label_setFontSizeField(label, size > 4.0f ? size : 4.0f);
    Label_setBoldField(label, bold);
    Label_setExplicitAtlasField(label, nullptr);
}

fn Label_setSize(Label *label, f32 width, f32 height)
{
    Label_setSizeFields(label, width, height);
}

fn Label_setPadding(Label *label, f32 padX, f32 padY) {
    Label_setPadFields(label, padX > 0.0f ? padX : 0.0f, padY > 0.0f ? padY : 0.0f);
}

fn Label_setAtlas(Label *label, const TextAtlas *atlas)
{
    Label_setExplicitAtlasField(label, atlas);
}
fn Label_setColor(Label *label, u32 rgba)
{
    Label_setColorField(label, rgba);
}
fn Label_setOffset(Label *label, f32 x, f32 y)
{
    Label_setOffFields(label, x, y);
}
fn Label_setVisible(Label *label, bool visible)
{
    Label_setVisibleField(label, visible);
}

const utf8 *Label_text(const Label *label)
{
    return Label_textField(label);
}
f32 Label_fontSize(const Label *label)
{
    return Label_fontSizeField(label);
}
const utf8 *Label_fontFamily(const Label *label)
{
    return Label_fontFamilyField(label);
}
bool Label_isBold(const Label *label)
{
    return Label_boldField(label);
}
f32 Label_rawWidth(const Label *label)
{
    return Label_widthField(label);
}
f32 Label_rawHeight(const Label *label)
{
    return Label_heightField(label);
}
f32 Label_padX(const Label *label)
{
    return Label_padXField(label);
}
f32 Label_padY(const Label *label)
{
    return Label_padYField(label);
}
u32 Label_color(const Label *label)
{
    return Label_colorField(label);
}
f32 Label_offsetX(const Label *label)
{
    return Label_offXField(label);
}
f32 Label_offsetY(const Label *label)
{
    return Label_offYField(label);
}
bool Label_isVisible(const Label *label)
{
    return Label_visibleField(label);
}

const TextAtlas *Label_resolveAtlas(const Label *label, Graphics *g, VideoArena *assetArena, f32 scale) {
    if (!label)
        return nullptr;
    const TextAtlas *explicitAtlas = Label_explicitAtlasField(label);
    if (explicitAtlas)
        return explicitAtlas;
    Graphics *useG = g ? g : s_fontGraphics;
    VideoArena *useArena = assetArena ? assetArena : s_fontArena;
    f32 s = scale > 0.0f ? scale : 1.0f;
    return labelCacheGet(useG, useArena,
                         Label_fontFamilyField(label),
                         Label_fontSizeField(label) * s,
                         Label_boldField(label));
}

const TextAtlas *Label_atlas(const Label *label) {
    return Label_resolveAtlas(label, s_fontGraphics, s_fontArena, 1.0f);
}

fn Label_measure(const Label *label, f32 *outW, f32 *outH) {
    f32 tw = 0.0f;
    f32 th = 0.0f;
    if (label) {
        const utf8 *text = Label_textField(label);
        const TextAtlas *atlas = Label_atlas(label);
        if (atlas) {
            TextAtlas_measure(atlas, text, &tw, &th);
        } else if (text) {
            f32 sz = Label_fontSizeField(label);
            tw = (f32) strlen(text) * sz * 0.56f;
            th = sz * 1.25f;
        }
    }
    if (outW)
        *outW = tw;
    if (outH)
        *outH = th;
}

f32 Label_width(const Label *label) {
    if (!label)
        return 0.0f;
    f32 raw = Label_widthField(label);
    if (raw >= 0.0f)
        return raw;
    f32 tw = 0.0f;
    Label_measure(label, &tw, nullptr);
    return tw + Label_padXField(label) * 2.0f;
}

f32 Label_height(const Label *label) {
    if (!label)
        return 0.0f;
    f32 raw = Label_heightField(label);
    if (raw >= 0.0f)
        return raw;
    f32 th = 0.0f;
    Label_measure(label, nullptr, &th);
    return th + Label_padYField(label) * 2.0f;
}

/** ---------------------------------------------------------------- Render */

static Rect labelIntersectClip(Rect a, Rect b) {
    bool hasA = a.width > 0.0f && a.height > 0.0f;
    bool hasB = b.width > 0.0f && b.height > 0.0f;
    if (!hasA)
        return b;
    if (!hasB)
        return a;
    f32 x0 = a.x > b.x ? a.x : b.x;
    f32 y0 = a.y > b.y ? a.y : b.y;
    f32 x1 = (a.x + a.width) < (b.x + b.width) ? (a.x + a.width) : (b.x + b.width);
    f32 y1 = (a.y + a.height) < (b.y + b.height) ? (a.y + a.height) : (b.y + b.height);
    return Rect_4(x0, y0, x1 > x0 ? x1 - x0 : 0.0f, y1 > y0 ? y1 - y0 : 0.0f);
}

bool Label_pushScaled(const Label *label, TextBatch *batch, const TextAtlas *atlas,
                      f32 originX, f32 originY, f32 scale, Rect clip) {
    if (!label || !Label_visibleField(label))
        return true;
    const utf8 *text = Label_textField(label);
    if (!atlas || !text || text[0] == '\0' || !batch)
        return true;
    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;

    Rect useClip = clip;
    f32 rawW = Label_widthField(label);
    f32 rawH = Label_heightField(label);
    if (rawW >= 0.0f || rawH >= 0.0f) {
        f32 boxW = (rawW >= 0.0f ? rawW : Label_width(label)) * s;
        f32 boxH = (rawH >= 0.0f ? rawH : Label_height(label)) * s;
        Rect box = Rect_4((originX + Label_offXField(label)) * s,
                          (originY + Label_offYField(label)) * s,
                          boxW, boxH);
        useClip = labelIntersectClip(clip, box);
    }
    return TextBatch_pushText(batch, atlas, px, py, text, Label_colorField(label), useClip);
}

bool Label_push(const Label *label, TextBatch *batch,
                f32 originX, f32 originY, Rect clip) {
    return Label_pushScaled(label, batch, Label_atlas(label), originX, originY, 1.0f, clip);
}

bool Label_render(const Label *label, TextBatch *batch, Graphics *g, VideoArena *arena,
                  GraphicsImage *target, f32 originX, f32 originY, Rect clip) {
    if (!label || !Label_visibleField(label))
        return true;
    const TextAtlas *atlas = Label_resolveAtlas(label, g, arena, 1.0f);
    const utf8 *text = Label_textField(label);
    if (!atlas || !text || text[0] == '\0' || !batch)
        return true;
    TextBatch_reset(batch);
    if (!Label_pushScaled(label, batch, atlas, originX, originY, 1.0f, clip))
        return false;
    return TextBatch_render(batch, atlas, g, arena, target);
}
