/** darling/label/label.c -- Swing-style Label widget backed by collage TextBatch + cached TextAtlas. */

#include "vex.h"
#include "re/type/re_type.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <string.h>

#define LABEL_ATLAS_CACHE_INIT_CAP 64u
#define LABEL_DEFAULT_COLOR        ColorRGBA_pack(226u, 236u, 255u, 255u)
#define LABEL_DEFAULT_HIGHLIGHT    ColorRGBA_pack(59u, 130u, 246u, 128u)

/**
 * Opaque Label backing storage.
 *
 * TextAtlas explicitAtlas - optional caller-supplied TextAtlas override
 * string text                    - borrowed UTF-8/ASCII display text
 * string fontFamily              - borrowed font family name
 * f32 fontSize                   - font height in Frame units
 * bool bold                      - true for bold weight
 * LabelWrap wrap                 - line wrap policy (NONE, WORD, CHAR)
 * f32 maxWidth                   - explicit wrap width (<= 0 falls back to rawWidth)
 * bool ligatures                 - true when typographic/programming ligatures are enabled
 * bool underline                 - true to draw underline beneath every line
 * utf8 mnemonic                  - mnemonic trigger character ('\0' when unset)
 * i32 mnemonicIndex              - resolved byte index for mnemonic underline (-1 if none)
 * bool highlightable             - true when pointer drag-selection is enabled
 * u32 highlightColorRGBA         - packed RGBA8 selection quad fill color
 * i32 selStart                   - selection anchor byte index
 * i32 selEnd                     - selection focus byte index
 * f32 width                      - explicit width or SIZE_AUTO
 * f32 height                     - explicit height or SIZE_AUTO
 * f32 padX                       - horizontal inner padding
 * f32 padY                       - vertical inner padding
 * f32 offsetX                    - X offset inside parent Panel f32 offsetY                    - Y offset inside parent Panel u32 colorRGBA                  - packed RGBA8 glyph fill color
 * bool visible                   - visibility flag
 * utf8 *ownedText                - reusable arena buffer for variadic Label_setText
 * bytes ownedCap                 - byte capacity of ownedText
 * PrintArg *reactiveArgs         - retained PrintArg template when bound to r* reactives
 * u64 *reactiveVersions          - last-synced version per reactive arg slot
 * bytes reactiveArgCount         - number of entries in reactiveArgs/reactiveVersions
 * bool hasReactive               - true when Label_setText captured at least one reactive
 */
struct LabelData {
    TextAtlas explicitAtlas;
    string text;
    string fontFamily;
    f32 fontSize;
    bool bold;
    LabelWrap wrap;
    f32 maxWidth;
    bool ligatures;
    bool underline;
    utf8 mnemonic;
    i32 mnemonicIndex;
    bool highlightable;
    u32 highlightColorRGBA;
    i32 selStart;
    i32 selEnd;
    f32 width;
    f32 height;
    f32 padX;
    f32 padY;
    f32 offsetX;
    f32 offsetY;
    u32 colorRGBA;
    bool visible;
    utf8 *ownedText;
    bytes ownedCap;
    PrintArg *reactiveArgs;
    u64 *reactiveVersions;
    bytes reactiveArgCount;
    bool hasReactive;
};

static Graphics s_fontGraphics = { 0, nullptr };
static ImageArena s_fontArena = { 0, nullptr };

static Graphics labelZeroGraphics()
{
    Graphics out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

static ImageArena labelZeroArena()
{
    ImageArena out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}

static TextAtlas labelZeroAtlas()
{
    TextAtlas out;
    out.id = 0;
    out.pointer = nullptr;
    return out;
}
static LabelAtlasEntry *s_atlasCache = nullptr;
static u32 s_atlasCacheCount = 0u;
static u32 s_atlasCacheCap = 0u;

;;DEFINITION
/**
 * Swing-style text Label widget backed by collage TextBatch and a cached
 * TextAtlas table with word/char/newline wrapping, ligatures, underlines,
 * mnemonics, and highlightable text selection.
 */

;;OVERVIEW
/**
 * CLASS: Label (label/label.c)
 * Owns typography, wrapping, ligature, underline, mnemonic, highlightable
 * selection, padding, color, and visibility state; borrows text and font
 * family strings. Resolves SIZE_AUTO via TextAtlas metrics across wrapped
 * lines and pushes selection quads, glyphs, and underline/mnemonic bars.
 */

;;LAYERS
/**
 * <underline and mnemonic bar>
 * <glyphs>
 * <selection highlight quads>
 */

/** ---------------------------------------------------------------- Internal accessors */

;;GETTER
static TextAtlas Label_explicitAtlasField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return labelZeroAtlas();

    return (*d).explicitAtlas;
}
;;SETTER
static fn Label_setExplicitAtlasField(Label l, TextAtlas a)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).explicitAtlas = a;
}
;;GETTER
static string Label_textField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).text;
}
;;SETTER
static fn Label_setTextField(Label l, string t)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).text = t;
}
;;GETTER
static string Label_fontFamilyField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).fontFamily;
}
;;SETTER
static fn Label_setFontFamilyField(Label l, string f)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).fontFamily = f;
}
;;GETTER
static f32 Label_fontSizeField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return LABEL_DEFAULT_FONT_SIZE;

    return (*d).fontSize;
}
;;SETTER
static fn Label_setFontSizeField(Label l, f32 sz)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).fontSize = sz;
}
;;GETTER
static bool Label_boldField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).bold;
}
;;SETTER
static fn Label_setBoldField(Label l, bool b)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).bold = b;
}
;;GETTER
static LabelWrap Label_wrapField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return LABEL_WRAP_NONE;

    return (*d).wrap;
}
;;SETTER
static fn Label_setWrapField(Label l, LabelWrap w)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).wrap = w;
}
;;GETTER
static f32 Label_maxWidthField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).maxWidth;
}
;;SETTER
static fn Label_setMaxWidthField(Label l, f32 w)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).maxWidth = w > 0.0f ? w : 0.0f;
}
;;GETTER
static bool Label_ligaturesField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).ligatures;
}
;;SETTER
static fn Label_setLigaturesField(Label l, bool v)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).ligatures = v;
}
;;GETTER
static bool Label_underlineField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).underline;
}
;;SETTER
static fn Label_setUnderlineField(Label l, bool v)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).underline = v;
}
;;GETTER
static utf8 Label_mnemonicField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return '\0';

    return (*d).mnemonic;
}
;;SETTER
static fn Label_setMnemonicField(Label l, utf8 ch)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).mnemonic = ch;
}
;;GETTER
static i32 Label_mnemonicIndexField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return -1;

    return (*d).mnemonicIndex;
}
;;SETTER
static fn Label_setMnemonicIndexField(Label l, i32 idx)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).mnemonicIndex = idx;
}
;;GETTER
static bool Label_highlightableField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).highlightable;
}
;;SETTER
static fn Label_setHighlightableField(Label l, bool v)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).highlightable = v;
}
;;GETTER
static u32 Label_highlightColorField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return LABEL_DEFAULT_HIGHLIGHT;

    return (*d).highlightColorRGBA;
}
;;SETTER
static fn Label_setHighlightColorField(Label l, u32 rgba)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).highlightColorRGBA = rgba;
}
;;GETTER
static i32 Label_selStartField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0;

    return (*d).selStart;
}
;;GETTER
static i32 Label_selEndField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0;

    return (*d).selEnd;
}
;;SETTER
static fn Label_setSelFields(Label l, i32 start, i32 end) {
    LabelData *d = l.pointer;
    if (!d || d == FREED)
    {
        return;
    }
        (*d).selStart = start;
    (*d).selEnd = end;
}
;;GETTER
static f32 Label_widthField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return SIZE_AUTO;

    return (*d).width;
}
;;GETTER
static f32 Label_heightField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return SIZE_AUTO;

    return (*d).height;
}
;;SETTER
static fn Label_setSizeFields(Label l, f32 w, f32 h) {
    LabelData *d = l.pointer;
    if (!d || d == FREED)
    {
        return;
    }
        (*d).width = w;
    (*d).height = h;
}
;;GETTER
static f32 Label_padXField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padX;
}
;;GETTER
static f32 Label_padYField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).padY;
}
;;SETTER
static fn Label_setPadFields(Label l, f32 px, f32 py) {
    LabelData *d = l.pointer;
    if (!d || d == FREED)
    {
        return;
    }
        (*d).padX = px;
    (*d).padY = py;
}
;;GETTER
static f32 Label_offXField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).offsetX;
}
;;GETTER
static f32 Label_offYField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).offsetY;
}
;;SETTER
static fn Label_setOffFields(Label l, f32 x, f32 y) {
    LabelData *d = l.pointer;
    if (!d || d == FREED)
    {
        return;
    }
        (*d).offsetX = x;
    (*d).offsetY = y;
}
;;GETTER
static u32 Label_colorField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).colorRGBA;
}
;;SETTER
static fn Label_setColorField(Label l, u32 rgba)
{
    LabelData *d = l.pointer;
    if (d && d != FREED)
        (*d).colorRGBA = rgba;
}
;;GETTER
static bool Label_visibleField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).visible;
}
;;SETTER
static fn Label_setVisibleField(Label l, bool v) {
    LabelData *d = l.pointer;
    if (!d || d == FREED)
    {
        return;
    }
            (*d).visible = v;
}
;;GETTER
static utf8 *Label_ownedTextField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).ownedText;
}
;;GETTER
static bytes Label_ownedCapField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).ownedCap;
}
;;SETTER
static fn Label_setOwnedTextFields(Label l, utf8 *buf, bytes cap)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).ownedText = buf;
    (*d).ownedCap = cap;
}
;;GETTER
static PrintArg *Label_reactiveArgsField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).reactiveArgs;
}
;;GETTER
static u64 *Label_reactiveVersionsField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).reactiveVersions;
}
;;GETTER
static bytes Label_reactiveArgCountField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).reactiveArgCount;
}
;;GETTER
static bool Label_hasReactiveField(Label l)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).hasReactive;
}
;;SETTER
static fn Label_setReactiveFields(Label l, PrintArg *args, u64 *vers, bytes count, bool active)
{
    LabelData *d = l.pointer;
    if (!d || d == FREED)
        return;

    (*d).reactiveArgs = args;
    (*d).reactiveVersions = vers;
    (*d).reactiveArgCount = count;
    (*d).hasReactive = active;
}

;;GETTER
static Graphics LabelAtlasEntry_graphics(const LabelAtlasEntry *e) {
    return e ? (*e).graphics : labelZeroGraphics();
}
;;GETTER
static ImageArena LabelAtlasEntry_arena(const LabelAtlasEntry *e)
{
    return e ? (*e).arena : labelZeroArena();
}
;;GETTER
static string LabelAtlasEntry_family(const LabelAtlasEntry *e)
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
static TextAtlas LabelAtlasEntry_atlas(const LabelAtlasEntry *e)
{
    return e ? (*e).atlas : labelZeroAtlas();
}
;;SETTER
static fn LabelAtlasEntry_setFields(LabelAtlasEntry *e, Graphics g, ImageArena arena,
                                    string family, f32 pxH, bool bold, TextAtlas atlas) {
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

static bool labelFamilyEquals(string a, string b) {
    string sa = a ? a : "";
    string sb = b ? b : "";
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

static LabelAtlasEntry *LabelAtlasCache_initEntries(u32 cap) {
    return (LabelAtlasEntry*) MemoryArena_alloc(Darling_arena(), 0, (bytes) cap * sizeof(LabelAtlasEntry));
}

static bool labelCacheGrow() {
    u32 nextCap = s_atlasCacheCap > 0u ? s_atlasCacheCap * 2u : LABEL_ATLAS_CACHE_INIT_CAP;
    LabelAtlasEntry *next = LabelAtlasCache_initEntries(nextCap);
    if (!next)
        return false;
    if (s_atlasCache && s_atlasCacheCount > 0u)
        memcpy(next, s_atlasCache, (bytes) s_atlasCacheCount * sizeof(LabelAtlasEntry));
    if (s_atlasCache)
        MemoryArena_free(Darling_arena(), s_atlasCache);
    s_atlasCache = next;
    s_atlasCacheCap = nextCap;
    return true;
}

static TextAtlas labelCacheGet(Graphics g, ImageArena arena,
                                      string family, f32 pixelHeight, bool bold) {
    if (!g.pointer || !arena.pointer)
        return labelZeroAtlas();
    f32 qh = labelQuantizePx(pixelHeight);
    for (u32 i = 0u; i < s_atlasCacheCount; i++) {
        const LabelAtlasEntry *e = &s_atlasCache[i];
        if (LabelAtlasEntry_graphics(e).pointer == g.pointer &&
            LabelAtlasEntry_arena(e).pointer == arena.pointer &&
            LabelAtlasEntry_bold(e) == bold &&
            LabelAtlasEntry_pxHeight(e) == qh &&
            labelFamilyEquals(LabelAtlasEntry_family(e), family)) {
            return LabelAtlasEntry_atlas(e);
        }
    }
    TextAtlas created = TextAtlas(g, arena, family, qh, bold);
    if (!created.pointer)
        return labelZeroAtlas();

    if (s_atlasCacheCount >= s_atlasCacheCap) {
        if (!labelCacheGrow()) {
            TextAtlas_destroy(&created);
            return labelZeroAtlas();
        }
    }

    u32 slot = s_atlasCacheCount;
    s_atlasCacheCount = s_atlasCacheCount + 1u;
    LabelAtlasEntry_setFields(&s_atlasCache[slot], g, arena, family, qh, bold, created);
    return created;
}

/**
 * Binds the font context used for automatic TextAtlas caching.
 * @param g          active Graphics context
 * @param assetArena ImageArena backing cached glyph atlases
 */
fn Label_bindFontContext(Graphics g, ImageArena assetArena) {
    if (!g.pointer || !assetArena.pointer)
        return;
    s_fontGraphics = g;
    s_fontArena = assetArena;
}

fn Label_unbindFontContext(Graphics g, ImageArena assetArena) {
    u32 write = 0u;
    for (u32 i = 0u; i < s_atlasCacheCount; i++) {
        const LabelAtlasEntry *e = &s_atlasCache[i];
        if (LabelAtlasEntry_graphics(e).pointer == g.pointer || LabelAtlasEntry_arena(e).pointer == assetArena.pointer) {
            TextAtlas ta = LabelAtlasEntry_atlas(e);
            TextAtlas_destroy(&ta);
        } else {
            if (write != i)
                s_atlasCache[write] = s_atlasCache[i];
            write = write + 1u;
        }
    }
    s_atlasCacheCount = write;
    if (s_atlasCacheCount == 0u && s_atlasCache != nullptr) {
        MemoryArena_free(Darling_arena(), s_atlasCache);
        s_atlasCache = nullptr;
        s_atlasCacheCap = 0u;
    }
    if (s_fontGraphics.pointer == g.pointer && s_fontArena.pointer == assetArena.pointer) {
        s_fontGraphics = labelZeroGraphics();
        s_fontArena = labelZeroArena();
    }
}

/** ---------------------------------------------------------------- Line wrapping & mnemonic helpers */

static utf8 labelToLower(utf8 ch) {
    if (ch >= 'A' && ch <= 'Z')
        return (utf8) (ch + ('a' - 'A'));
    return ch;
}

static i32 labelResolveMnemonic(Label label) {
    if (!label.pointer)
        return -1;
    i32 explicitIdx = Label_mnemonicIndexField(label);
    string text = Label_textField(label);
    if (!text)
        return -1;
    bytes len = strlen(text);
    if (explicitIdx >= 0 && (bytes) explicitIdx < len)
        return explicitIdx;
    utf8 target = Label_mnemonicField(label);
    if (target == '\0')
        return -1;
    utf8 lowerTarget = labelToLower(target);
    for (bytes i = 0u; i < len; i++) {
        if (labelToLower(text[i]) == lowerTarget)
            return (i32) i;
    }
    return -1;
}

static f32 labelEffectiveWrapLimit(Label label, f32 scale) {
    if (!label.pointer)
        return 0.0f;
    f32 mw = Label_maxWidthField(label);
    if (mw > 0.0f)
        return mw * scale;
    f32 rw = Label_widthField(label);
    if (rw > 0.0f) {
        f32 inner = rw - Label_padXField(label) * 2.0f;
        return inner > 0.0f ? inner * scale : 0.0f;
    }
    return 0.0f;
}

static f32 labelCharWidth(TextAtlas atlas, f32 fallbackFontPx, utf8 ch) {
    if (atlas.pointer)
        return TextAtlas_glyphAdvance(atlas, ch);
    u8 c = (u8) ch;
    return (c >= 32u && c <= 126u) ? fallbackFontPx * 0.56f : 0.0f;
}

/**
 * Splits text into wrapped LabelLineSpan records honoring explicit '\n' in all
 * modes plus LABEL_WRAP_WORD and LABEL_WRAP_CHAR when maxLinePx > 0.
 * @param text           source string
 * @param atlas          baked TextAtlas (optional; falls back to font metric estimate)
 * @param fallbackFontPx scaled font size used when atlas is nullptr
 * @param wrap           wrap mode (NONE, WORD, CHAR)
 * @param maxLinePx      maximum line width in atlas pixels (<= 0 disables auto-wrap)
 * @param outLines       output array of LabelLineSpan entries
 * @param maxLines       capacity of outLines
 * @return number of computed lines
 */
static bool labelComputeLinesEx(string text, TextAtlas atlas, f32 fallbackFontPx,
                                LabelWrap wrap, f32 maxLinePx,
                                LabelLineSpan *outLines, u32 maxLines, u32 *outCount)
{
    if (outCount)
        *outCount = 0u;

    if (!text || !outLines || maxLines == 0u)
        return true;

    bytes len = strlen(text);
    if (len == 0u) {
        outLines[0].start = 0u;
        outLines[0].end = 0u;
        outLines[0].width = 0.0f;
        if (outCount)
            *outCount = 1u;

        return true;
    }

    u32 count = 0u;
    bytes lineStart = 0u;
    bool finished = false;
    while (lineStart <= len && count < maxLines) {
        bytes i = lineStart;
        f32 lineW = 0.0f;
        i32 lastSpaceIdx = -1;
        f32 widthAtLastSpace = 0.0f;
        bool wrapped = false;

        while (i < len && text[i] != '\n') {
            utf8 ch = text[i];
            f32 cw = labelCharWidth(atlas, fallbackFontPx, ch);
            if (wrap != LABEL_WRAP_NONE && maxLinePx > 0.0f && i > lineStart && (lineW + cw) > maxLinePx) {
                if (wrap == LABEL_WRAP_WORD && lastSpaceIdx >= 0 && (bytes) lastSpaceIdx > lineStart) {
                    outLines[count].start = lineStart;
                    outLines[count].end = (bytes) lastSpaceIdx;
                    outLines[count].width = widthAtLastSpace;
                    count = count + 1u;
                    lineStart = (bytes) lastSpaceIdx + 1u;
                    while (lineStart < len && text[lineStart] == ' ')
                        lineStart = lineStart + 1u;

                    wrapped = true;
                    break;
                }
                outLines[count].start = lineStart;
                outLines[count].end = i;
                outLines[count].width = lineW;
                count = count + 1u;
                lineStart = i;
                wrapped = true;
                break;
            }
            if (ch == ' ' || ch == '\t') {
                lastSpaceIdx = (i32) i;
                widthAtLastSpace = lineW;
            }
            lineW += cw;
            i = i + 1u;
        }

        if (wrapped)
            continue;

        outLines[count].start = lineStart;
        outLines[count].end = i;
        outLines[count].width = lineW;
        count = count + 1u;

        if (i < len && text[i] == '\n') {
            lineStart = i + 1u;
        } else {
            finished = true;
            break;
        }
    }
    if (outCount)
        *outCount = count;

    return finished;
}

static LabelLineSpan *labelAcquireLines(string text, TextAtlas atlas, f32 fallbackFontPx,
                                        LabelWrap wrap, f32 maxLinePx,
                                        LabelLineSpan stackBuf[LABEL_MAX_LINES],
                                        u32 *outCount, bool *outHeap)
{
    if (outCount)
        *outCount = 0u;

    if (outHeap)
        *outHeap = false;

    u32 count = 0u;
    if (labelComputeLinesEx(text, atlas, fallbackFontPx, wrap, maxLinePx,
                            stackBuf, LABEL_MAX_LINES, &count)) {
        if (outCount)
            *outCount = count;

        return stackBuf;
    }

    u32 nlCount = 1u;
    if (text) {
        for (bytes i = 0u; text[i] != '\0'; i++) {
            if (text[i] == '\n')
                nlCount = nlCount + 1u;
        }
    }

    u32 cap = LABEL_MAX_LINES * 2u;
    while (cap < nlCount + 4u && cap < 65536u)
        cap = cap * 2u;

    while (cap <= 65536u) {
        LabelLineSpan *heapBuf = (LabelLineSpan*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) cap * sizeof(LabelLineSpan));
        if (!heapBuf)
            break;

        bool done = labelComputeLinesEx(text, atlas, fallbackFontPx, wrap, maxLinePx,
                                        heapBuf, cap, &count);
        if (done || cap >= 65536u) {
            if (outCount)
                *outCount = count;

            if (outHeap)
                *outHeap = true;

            return heapBuf;
        }
        MemoryArena_free(Darling_arena(), heapBuf);
        cap = cap * 2u;
    }

    if (outCount)
        *outCount = count;

    return stackBuf;
}

static fn labelReleaseLines(LabelLineSpan *lines, bool isHeap)
{
    if (isHeap && lines)
        MemoryArena_free(Darling_arena(), lines);
}

/** ---------------------------------------------------------------- Constructors & destructor */

static Label Label_init(TextAtlas atlas, string text, u32 colorRGBA) {
    LabelData *d = (LabelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(LabelData));
    if (!d)
        return Label_zero();

    memset(d, 0, sizeof(LabelData));
    Label l = Label_zero();
    l.id = TYPE_BYTE_ARRAY;
    l.pointer = d;
    Label_setExplicitAtlasField(l, atlas);
    Label_setTextField(l, text);
    Label_setFontFamilyField(l, nullptr);
    Label_setFontSizeField(l, LABEL_DEFAULT_FONT_SIZE);
    Label_setBoldField(l, false);
    Label_setWrapField(l, LABEL_WRAP_NONE);
    Label_setMaxWidthField(l, 0.0f);
    Label_setLigaturesField(l, false);
    Label_setUnderlineField(l, false);
    Label_setMnemonicField(l, '\0');
    Label_setMnemonicIndexField(l, -1);
    Label_setHighlightableField(l, false);
    Label_setHighlightColorField(l, LABEL_DEFAULT_HIGHLIGHT);
    Label_setSelFields(l, 0, 0);
    Label_setSizeFields(l, SIZE_AUTO, SIZE_AUTO);
    Label_setPadFields(l, 0.0f, 0.0f);
    Label_setColorField(l, colorRGBA);
    Label_setVisibleField(l, true);
    return l;
}

;;CONSTRUCTOR
Label Label_0()
{
    return Label_init(labelZeroAtlas(), "", LABEL_DEFAULT_COLOR);
}

;;CONSTRUCTOR
Label Label_1(string text)
{
    return Label_init(labelZeroAtlas(), text ? text : "", LABEL_DEFAULT_COLOR);
}

;;CONSTRUCTOR
Label Label_2(string text, u32 colorRGBA)
{
    return Label_init(labelZeroAtlas(), text ? text : "", colorRGBA);
}

;;CONSTRUCTOR
Label Label_3(TextAtlas atlas, string text, u32 colorRGBA) {
    return Label_init(atlas, text ? text : "", colorRGBA);
}

static fn labelClearReactive(Label label)
{
    if (!label.pointer)
        return;

    PrintArg *rArgs = Label_reactiveArgsField(label);
    u64 *rVers = Label_reactiveVersionsField(label);
    if (rArgs)
        MemoryArena_free(Darling_arena(), rArgs);
    if (rVers)
        MemoryArena_free(Darling_arena(), rVers);

    Label_setReactiveFields(label, nullptr, nullptr, 0u, false);
}

static fn labelFormatArgsIntoOwned(Label label, const PrintArg *args, bytes count)
{
    bytes len = Print_measureArgs(args, count);
    bytes need = len + 1u;
    utf8 *buf = Label_ownedTextField(label);
    bytes cap = Label_ownedCapField(label);
    if (!buf || cap < need) {
        bytes nextCap = cap > 0u ? cap : 64u;
        while (nextCap < need)
            nextCap *= 2u;
        utf8 *next = (utf8*) MemoryArena_realloc(Darling_arena(), buf, nextCap);
        if (!next)
            return;
        buf = next;
        cap = nextCap;
        Label_setOwnedTextFields(label, buf, cap);
    }
    Print_concatArgs(buf, cap, args, count);
    (Label_setText)(label, (string) buf);
}

;;DECONSTRUCT
fn Label_destroy(Label *label)
{
    if (!label)
        return;
    Label _h = *label;
    if (!_h.pointer)
        return;

    labelClearReactive(*label);
    utf8 *owned = Label_ownedTextField(*label);
    if (owned)
        MemoryArena_free(Darling_arena(), owned);

    (discard) Object_free(*label);
}

/** ---------------------------------------------------------------- Setters & Queries */

fn (Label_setText)(Label label, string text)
{
    Label_setTextField(label, text ? text : "");
    Label_setSelFields(label, 0, 0);
}

fn Label_setTextArgs(Label label, const PrintArg *args, bytes count)
{
    if (!label.pointer)
        return;

    labelClearReactive(label);
    if (!args || count == 0u) {
        (Label_setText)(label, "");
        return;
    }

    if (count == 1u && args[0].kind == PRINT_ARG_CSTR) {
        (Label_setText)(label, args[0].value.cstr);
        return;
    }

    if (count == 1u && args[0].kind == PRINT_ARG_NULL) {
        (Label_setText)(label, "");
        return;
    }

    bool foundReactive = false;
    for (bytes i = 0u; i < count; i++) {
        if (args[i].kind == PRINT_ARG_REACTIVE) {
            foundReactive = true;
            break;
        }
    }

    if (foundReactive) {
        PrintArg *rArgs = (PrintArg*) MemoryArena_alloc(Darling_arena(), 0, count * sizeof(PrintArg));
        u64 *rVers = (u64*) MemoryArena_alloc(Darling_arena(), 0, count * sizeof(u64));
        if (rArgs && rVers) {
            memcpy(rArgs, args, count * sizeof(PrintArg));
            for (bytes i = 0u; i < count; i++) {
                if (args[i].kind == PRINT_ARG_REACTIVE)
                    rVers[i] = RCell_version(args[i].value.reactive);
                else
                    rVers[i] = 0u;
            }
            Label_setReactiveFields(label, rArgs, rVers, count, true);
        } else {
            if (rArgs)
                MemoryArena_free(Darling_arena(), rArgs);
            if (rVers)
                MemoryArena_free(Darling_arena(), rVers);
        }
    }

    labelFormatArgsIntoOwned(label, args, count);
}

/**
 * Synchronizes a reactive-bound Label against all captured r* primitives.
 * Re-formats the Label text only when at least one reactive version advanced.
 * @param label target Label @return true when text was regenerated from updated reactive state
 */
bool Label_syncReactive(Label label)
{
    if (!label.pointer || !Label_hasReactiveField(label))
        return false;

    PrintArg *rArgs = Label_reactiveArgsField(label);
    u64 *rVers = Label_reactiveVersionsField(label);
    bytes count = Label_reactiveArgCountField(label);
    if (!rArgs || !rVers || count == 0u)
        return false;

    bool dirty = false;
    bool detached = false;
    for (bytes i = 0u; i < count; i++) {
        if (rArgs[i].kind != PRINT_ARG_REACTIVE)
            continue;
        const RCell *cell = rArgs[i].value.reactive;
        if (!cell || Memory_isFreed((any) cell) || (RCell_flags(cell) & REACTIVE_FLAG_FREED) != 0u) {
            detached = true;
            break;
        }
        u64 ver = RCell_version(cell);
        if (ver != rVers[i]) {
            rVers[i] = ver;
            dirty = true;
        }
    }
    if (detached) {
        labelClearReactive(label);
        return false;
    }
    if (!dirty)
        return false;

    labelFormatArgsIntoOwned(label, rArgs, count);
    return true;
}

fn Label_setFontSize(Label label, f32 size) {
    if (!label.pointer)
        return;
    Label_setFontSizeField(label, size > 4.0f ? size : 4.0f);
    Label_setExplicitAtlasField(label, labelZeroAtlas());
}

fn Label_setFontFamily(Label label, string family) {
    if (!label.pointer)
        return;
    Label_setFontFamilyField(label, family);
    Label_setExplicitAtlasField(label, labelZeroAtlas());
}

fn Label_setBold(Label label, bool bold) {
    if (!label.pointer)
        return;
    Label_setBoldField(label, bold);
    Label_setExplicitAtlasField(label, labelZeroAtlas());
}

fn Label_setFont(Label label, string family, f32 size, bool bold) {
    if (!label.pointer)
        return;
    Label_setFontFamilyField(label, family);
    Label_setFontSizeField(label, size > 4.0f ? size : 4.0f);
    Label_setBoldField(label, bold);
    Label_setExplicitAtlasField(label, labelZeroAtlas());
}

fn Label_setSize(Label label, f32 width, f32 height)
{
    Label_setSizeFields(label, width, height);
}

/**
 * Sets the maximum line width in Frame units for word or character wrapping.
 * Passing <= 0 clears the explicit wrap limit.
 * @param label    target Label @param maxWidth maximum line width in Frame units
 */
fn Label_setMaxWidth(Label label, f32 maxWidth)
{
    Label_setMaxWidthField(label, maxWidth);
}

/**
 * Sets the line-wrapping policy (NONE, WORD, or CHAR). Explicit '\n' characters
 * always start a new line regardless of wrap mode.
 * @param label target Label @param wrap  LABEL_WRAP_NONE, LABEL_WRAP_WORD, or LABEL_WRAP_CHAR
 */
fn Label_setWrap(Label label, LabelWrap wrap)
{
    Label_setWrapField(label, wrap);
}

/**
 * Enables or disables typographic and programming ligature shaping.
 * @param label   target Label @param enabled true to enable ligatures
 */
fn Label_setLigatures(Label label, bool enabled)
{
    Label_setLigaturesField(label, enabled);
}

/**
 * Enables or disables full-line underline rendering.
 * @param label   target Label @param enabled true to underline all rendered lines
 */
fn Label_setUnderline(Label label, bool enabled)
{
    Label_setUnderlineField(label, enabled);
}

/**
 * Sets a Swing-style mnemonic character (case-insensitive first match in text)
 * underlined to indicate keyboard shortcut access. Passing '\0' clears it.
 * @param label target Label @param ch    ASCII mnemonic character or '\0'
 */
fn Label_setMnemonic(Label label, utf8 ch) {
    if (!label.pointer)
        return;
    Label_setMnemonicField(label, ch);
    Label_setMnemonicIndexField(label, -1);
}

/**
 * Explicitly overrides the byte index of the underlined mnemonic character.
 * Passing < 0 clears the explicit index override.
 * @param label target Label @param index zero-based byte index into text, or -1
 */
fn Label_setMnemonicIndex(Label label, i32 index) {
    if (!label.pointer)
        return;
    Label_setMnemonicIndexField(label, index >= 0 ? index : -1);
}

/**
 * Enables or disables interactive pointer drag-selection on this Label.
 * @param label   target Label @param enabled true to allow drag-highlighting text
 */
fn Label_setHighlightable(Label label, bool enabled) {
    if (!label.pointer)
        return;
    Label_setHighlightableField(label, enabled);
    if (!enabled)
        Label_setSelFields(label, 0, 0);
}

/**
 * Sets the packed RGBA8 fill color for selection highlight quads.
 * @param label target Label @param rgba  packed RGBA8 highlight color
 */
fn Label_setHighlightColor(Label label, u32 rgba)
{
    Label_setHighlightColorField(label, rgba);
}

/**
 * Sets the active selection range in byte offsets (clamped to text length).
 * @param label target Label @param start anchor byte offset
 * @param end   focus byte offset
 */
fn Label_setSelection(Label label, i32 start, i32 end) {
    if (!label.pointer)
        return;
    string text = Label_textField(label);
    i32 maxLen = text ? (i32) strlen(text) : 0;
    if (start < 0)
        start = 0;
    if (start > maxLen)
        start = maxLen;
    if (end < 0)
        end = 0;
    if (end > maxLen)
        end = maxLen;
    Label_setSelFields(label, start, end);
}

fn Label_clearSelection(Label label)
{
    Label_setSelFields(label, 0, 0);
}

fn Label_setPadding(Label label, f32 padX, f32 padY) {
    Label_setPadFields(label, padX > 0.0f ? padX : 0.0f, padY > 0.0f ? padY : 0.0f);
}

fn Label_setAtlas(Label label, TextAtlas atlas)
{
    Label_setExplicitAtlasField(label, atlas);
}
fn Label_setColor(Label label, u32 rgba)
{
    Label_setColorField(label, rgba);
}
fn Label_setOffset(Label label, f32 x, f32 y)
{
    Label_setOffFields(label, x, y);
}
fn Label_setVisible(Label label, bool visible)
{
    Label_setVisibleField(label, visible);
}

string Label_text(Label label)
{
    if (label.pointer && Label_hasReactiveField(label))
        (discard) Label_syncReactive((Label ) label);

    return Label_textField(label);
}

bool Label_hasReactive(Label label)
{
    return Label_hasReactiveField(label);
}
f32 Label_fontSize(Label label)
{
    return Label_fontSizeField(label);
}
string Label_fontFamily(Label label)
{
    return Label_fontFamilyField(label);
}
bool Label_isBold(Label label)
{
    return Label_boldField(label);
}
LabelWrap Label_wrap(Label label)
{
    return Label_wrapField(label);
}
f32 Label_maxWidth(Label label)
{
    return Label_maxWidthField(label);
}
bool Label_hasLigatures(Label label)
{
    return Label_ligaturesField(label);
}
bool Label_isUnderlined(Label label)
{
    return Label_underlineField(label);
}
utf8 Label_mnemonic(Label label)
{
    return Label_mnemonicField(label);
}
i32 Label_mnemonicIndex(Label label)
{
    return labelResolveMnemonic(label);
}
bool Label_isHighlightable(Label label)
{
    return Label_highlightableField(label);
}
u32 Label_highlightColor(Label label)
{
    return Label_highlightColorField(label);
}
i32 Label_selectionStart(Label label)
{
    return Label_selStartField(label);
}
i32 Label_selectionEnd(Label label)
{
    return Label_selEndField(label);
}
f32 Label_rawWidth(Label label)
{
    return Label_widthField(label);
}
f32 Label_rawHeight(Label label)
{
    return Label_heightField(label);
}
f32 Label_padX(Label label)
{
    return Label_padXField(label);
}
f32 Label_padY(Label label)
{
    return Label_padYField(label);
}
u32 Label_color(Label label)
{
    return Label_colorField(label);
}
f32 Label_offsetX(Label label)
{
    return Label_offXField(label);
}
f32 Label_offsetY(Label label)
{
    return Label_offYField(label);
}
bool Label_isVisible(Label label)
{
    return Label_visibleField(label);
}

TextAtlas Label_resolveAtlas(Label label, Graphics g, ImageArena assetArena, f32 scale) {
    if (!label.pointer)
        return labelZeroAtlas();
    TextAtlas explicitAtlas = Label_explicitAtlasField(label);
    if (explicitAtlas.pointer)
        return explicitAtlas;
    Graphics useG = g.pointer ? g : s_fontGraphics;
    ImageArena useArena = assetArena.pointer ? assetArena : s_fontArena;
    f32 s = scale > 0.0f ? scale : 1.0f;
    return labelCacheGet(useG, useArena,
                         Label_fontFamilyField(label),
                         Label_fontSizeField(label) * s,
                         Label_boldField(label));
}

TextAtlas Label_atlas(Label label) {
    return Label_resolveAtlas(label, s_fontGraphics, s_fontArena, 1.0f);
}

/**
 * Maps a local pointer coordinate (relative to the Label's top-left offset in
 * its owning Panel) onto the nearest byte index in Label_text across wrapped lines.
 * @param label  target Label @param localX pointer X relative to Label's top-left in Frame units
 * @param localY pointer Y relative to Label's top-left in Frame units
 * @return byte index in [0, strlen(text)]
 */
/**
 * Classifies an ASCII character for word-boundary double-click selection:
 * 2 for word characters (alphanumeric or underscore), 1 for whitespace, 0 for punctuation.
 * @param ch character byte to classify
 * @return class bucket in {0, 1, 2}
 */
static i32 labelCharClass(utf8 ch) {
    if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
        (ch >= '0' && ch <= '9') || ch == '_') {
        return 2;
    }
    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
        return 1;
    return 0;
}

/**
 * Expands a character offset into the enclosing word token bounds [outStart, outEnd)
 * for double-click selection.
 * @param label     target Label @param charIndex hit character index
 * @param outStart  receives inclusive start byte offset
 * @param outEnd    receives exclusive end byte offset
 */
fn Label_wordBounds(Label label, i32 charIndex, i32 *outStart, i32 *outEnd) {
    if (outStart)
        *outStart = 0;
    if (outEnd)
        *outEnd = 0;
    string text = Label_text(label);
    if (!text)
        return;
    i32 len = (i32) strlen(text);
    if (len <= 0)
        return;
    i32 idx = charIndex;
    if (idx < 0)
        idx = 0;
    if (idx >= len)
        idx = len - 1;
    if (idx > 0 && labelCharClass(text[idx]) != 2 && labelCharClass(text[idx - 1]) == 2)
        idx = idx - 1;
    i32 cls = labelCharClass(text[idx]);
    i32 s = idx;
    i32 e = idx + 1;
    while (s > 0 && labelCharClass(text[s - 1]) == cls && text[s - 1] != '\n')
        s = s - 1;
    while (e < len && labelCharClass(text[e]) == cls && text[e] != '\n')
        e = e + 1;
    if (outStart)
        *outStart = s;
    if (outEnd)
        *outEnd = e;
}

/**
 * Expands a character offset into the enclosing hard-newline ('\n'-delimited)
 * line bounds [outStart, outEnd) for triple-click selection.
 * @param label     target Label @param charIndex hit character index
 * @param outStart  receives inclusive line start byte offset
 * @param outEnd    receives exclusive line end byte offset
 */
fn Label_lineBounds(Label label, i32 charIndex, i32 *outStart, i32 *outEnd) {
    if (outStart)
        *outStart = 0;
    if (outEnd)
        *outEnd = 0;
    string text = Label_text(label);
    if (!text)
        return;
    i32 len = (i32) strlen(text);
    if (len <= 0)
        return;
    i32 idx = charIndex;
    if (idx < 0)
        idx = 0;
    if (idx > len)
        idx = len;
    if (idx == len && idx > 0)
        idx = idx - 1;
    i32 s = idx;
    while (s > 0 && text[s - 1] != '\n')
        s = s - 1;
    i32 e = idx;
    while (e < len && text[e] != '\n')
        e = e + 1;
    if (outStart)
        *outStart = s;
    if (outEnd)
        *outEnd = e;
}

i32 Label_hitIndex(Label label, f32 localX, f32 localY) {
    if (!label.pointer)
        return 0;
    string text = Label_textField(label);
    if (!text || text[0] == '\0')
        return 0;
    TextAtlas atlas = Label_atlas(label);
    f32 lh = atlas.pointer ? TextAtlas_lineHeight(atlas) : (Label_fontSizeField(label) * 1.25f);
    if (lh <= 0.0f)
        lh = Label_fontSizeField(label) * 1.25f;

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, 1.0f);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label),
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    if (lineCount == 0u) {
        labelReleaseLines(lines, heapLines);
        return 0;
    }

    f32 relX = localX - Label_padXField(label);
    f32 relY = localY - Label_padYField(label);
    i32 lineIdx = relY <= 0.0f ? 0 : (i32) floorf(relY / lh);
    if (lineIdx < 0)
        lineIdx = 0;

    if ((u32) lineIdx >= lineCount)
        lineIdx = (i32) (lineCount - 1u);

    LabelLineSpan span = lines[lineIdx];
    labelReleaseLines(lines, heapLines);
    if (atlas.pointer)
        return (i32) TextAtlas_hitIndex(atlas, text, span.start, span.end, relX);
    f32 cw = Label_fontSizeField(label) * 0.56f;
    if (relX <= 0.0f || cw <= 0.0f)
        return (i32) span.start;
    bytes off = (bytes) floorf(relX / cw + 0.5f);
    bytes idx = span.start + off;
    if (idx > span.end)
        idx = span.end;
    return (i32) idx;
}

fn Label_measure(Label label, f32 *outW, f32 *outH) {
    f32 tw = 0.0f;
    f32 th = 0.0f;
    if (label.pointer) {
        string text = Label_textField(label);
        TextAtlas atlas = Label_atlas(label);
        f32 lh = atlas.pointer ? TextAtlas_lineHeight(atlas) : (Label_fontSizeField(label) * 1.25f);
        if (text) {
            LabelLineSpan stackLines[LABEL_MAX_LINES];
            f32 wrapLimit = labelEffectiveWrapLimit(label, 1.0f);
            u32 lineCount = 0u;
            bool heapLines = false;
            LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label),
                                                     Label_wrapField(label), wrapLimit,
                                                     stackLines, &lineCount, &heapLines);
            for (u32 i = 0u; i < lineCount; i++) {
                if (lines[i].width > tw)
                    tw = lines[i].width;
            }
            th = (f32) (lineCount > 0u ? lineCount : 1u) * lh;
            labelReleaseLines(lines, heapLines);
        }
    }
    if (outW)
        *outW = tw;
    if (outH)
        *outH = th;
}

f32 Label_width(Label label) {
    if (!label.pointer)
        return 0.0f;
    f32 raw = Label_widthField(label);
    if (raw >= 0.0f)
        return raw;
    f32 tw = 0.0f;
    Label_measure(label, &tw, nullptr);
    return tw + Label_padXField(label) * 2.0f;
}

f32 Label_height(Label label) {
    if (!label.pointer)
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

static Rect labelEffectiveClip(Label label, f32 originX, f32 originY, f32 scale, Rect clip) {
    f32 rawW = Label_widthField(label);
    f32 rawH = Label_heightField(label);
    if (rawW >= 0.0f || rawH >= 0.0f) {
        f32 boxW = (rawW >= 0.0f ? rawW : Label_width(label)) * scale;
        f32 boxH = (rawH >= 0.0f ? rawH : Label_height(label)) * scale;
        Rect box = Rect_4((originX + Label_offXField(label)) * scale,
                          (originY + Label_offYField(label)) * scale,
                          boxW, boxH);
        return labelIntersectClip(clip, box);
    }
    return clip;
}

/**
 * Pushes selection highlight quads for a highlightable Label into rectBatch
 * behind the rendered glyphs.
 * @param label     target Label @param rectBatch destination RectBatch @param atlas     scaled TextAtlas matching scale
 * @param originX   parent Panel X in Frame units
 * @param originY   parent Panel Y in Frame units
 * @param scale     backing pixel scale
 * @param clip      clip rectangle in target pixels
 * @return true on success, false on RectBatch push failure
 */
static u32 labelScaleColorAlpha(u32 rgba, f32 opacity) {
    if (opacity >= 0.999f)
        return rgba;
    if (opacity <= 0.0f)
        return rgba & 0xFFFFFF00u;
    u32 a = (u32) ((f32) ColorRGBA_alpha(rgba) * opacity + 0.5f);
    if (a > 255u)
        a = 255u;
    return (rgba & 0xFFFFFF00u) | a;
}

bool Label_pushHighlightsMatrix(Label label, RectBatch rectBatch, TextAtlas atlas,
                                f32 originX, f32 originY, f32 scale, f32 opacity,
                                const f32 h[9], Rect clip) {
    if (!label.pointer || !rectBatch.pointer || !atlas.pointer || !Label_visibleField(label) || !Label_highlightableField(label))
        return true;
    if (opacity <= 0.0f)
        return true;
    i32 s0 = Label_selStartField(label);
    i32 s1 = Label_selEndField(label);
    if (s0 == s1)
        return true;
    bytes selLo = (bytes) (s0 < s1 ? s0 : s1);
    bytes selHi = (bytes) (s0 < s1 ? s1 : s0);

    string text = Label_textField(label);
    if (!text || text[0] == '\0')
        return true;
    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;
    Rect useClip = labelEffectiveClip(label, originX, originY, s, clip);
    f32 lh = TextAtlas_lineHeight(atlas);

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, s);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label) * s,
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    u32 hlColor = labelScaleColorAlpha(Label_highlightColorField(label), opacity);
    CornerRadius cr = CornerRadius(3.0f * s);
    bool hasClipY = !h && useClip.height > 0.0f;
    bool ok = true;
    for (u32 i = 0u; i < lineCount; i++) {
        f32 ly = py + (f32) i * lh;
        if (hasClipY && (ly + lh < useClip.y || ly > useClip.y + useClip.height))
            continue;

        bytes lo = selLo > lines[i].start ? selLo : lines[i].start;
        bytes hi = selHi < lines[i].end ? selHi : lines[i].end;
        if (hi <= lo)
            continue;

        f32 x0 = px + TextAtlas_measureRange(atlas, text, lines[i].start, lo);
        f32 x1 = px + TextAtlas_measureRange(atlas, text, lines[i].start, hi);
        if (x1 <= x0)
            continue;

        Rect hr = Rect_4(x0, ly, x1 - x0, lh);
        bool pushed = h
            ? RectBatch_pushRectMatrix(rectBatch, hr, cr, hlColor, nullptr, 0u,
                                       0.0f, 0.0f, 0.0f, 0.0f, h, useClip)
            : RectBatch_pushRect(rectBatch, hr, cr, hlColor, 0u, 0.0f, useClip);
        if (!pushed) {
            ok = false;
            break;
        }
    }
    labelReleaseLines(lines, heapLines);
    return ok;
}

bool Label_pushHighlightsScaledOpacity(Label label, RectBatch rectBatch, TextAtlas atlas,
                                       f32 originX, f32 originY, f32 scale, f32 opacity, Rect clip)
{
    return Label_pushHighlightsMatrix(label, rectBatch, atlas, originX, originY, scale, opacity, nullptr, clip);
}

bool Label_pushHighlightsScaled(Label label, RectBatch rectBatch, TextAtlas atlas,
                                f32 originX, f32 originY, f32 scale, Rect clip) {
    return Label_pushHighlightsScaledOpacity(label, rectBatch, atlas, originX, originY, scale, 1.0f, clip);
}

bool Label_pushDecorationsMatrix(Label label, RectBatch rectBatch, TextAtlas atlas,
                                 f32 originX, f32 originY, f32 scale, f32 opacity,
                                 const f32 h[9], Rect clip) {
    if (!label.pointer || !rectBatch.pointer || !atlas.pointer || !Label_visibleField(label))
        return true;
    if (opacity <= 0.0f)
        return true;
    bool underlined = Label_underlineField(label);
    i32 mnIdx = labelResolveMnemonic(label);
    if (!underlined && mnIdx < 0)
        return true;

    string text = Label_textField(label);
    if (!text || text[0] == '\0')
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;
    Rect useClip = labelEffectiveClip(label, originX, originY, s, clip);
    f32 lh = TextAtlas_lineHeight(atlas);
    f32 asc = TextAtlas_ascent(atlas);
    f32 desc = TextAtlas_descent(atlas);
    f32 barOffY = asc + (desc * 0.35f > 2.0f * s ? desc * 0.35f : 2.0f * s);
    f32 barThick = Label_fontSizeField(label) * 0.07f * s;
    if (barThick < 1.5f)
        barThick = 1.5f;

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, s);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label) * s,
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    u32 color = labelScaleColorAlpha(Label_colorField(label), opacity);
    CornerRadius flat = CornerRadius(0.0f);
    bool hasClipY = !h && useClip.height > 0.0f;
    bool ok = true;

    for (u32 i = 0u; i < lineCount; i++) {
        f32 lineY = py + (f32) i * lh + barOffY;
        if (hasClipY && (lineY + barThick < useClip.y || py + (f32) i * lh > useClip.y + useClip.height))
            continue;

        if (underlined && lines[i].width > 0.0f) {
            Rect ur = Rect_4(px, lineY, lines[i].width, barThick);
            bool pushed = h
                ? RectBatch_pushRectMatrix(rectBatch, ur, flat, color, nullptr, 0u,
                                           0.0f, 0.0f, 0.0f, 0.0f, h, useClip)
                : RectBatch_pushRect(rectBatch, ur, flat, color, 0u, 0.0f, useClip);
            if (!pushed) {
                ok = false;
                break;
            }
        }
        if (!underlined && mnIdx >= 0 &&
            (bytes) mnIdx >= lines[i].start && (bytes) mnIdx < lines[i].end) {
            f32 mx = px + TextAtlas_measureRange(atlas, text, lines[i].start, (bytes) mnIdx);
            f32 mw = TextAtlas_glyphAdvance(atlas, text[mnIdx]);
            if (mw > 0.0f) {
                Rect mr = Rect_4(mx, lineY, mw, barThick);
                bool pushed = h
                    ? RectBatch_pushRectMatrix(rectBatch, mr, flat, color, nullptr, 0u,
                                               0.0f, 0.0f, 0.0f, 0.0f, h, useClip)
                    : RectBatch_pushRect(rectBatch, mr, flat, color, 0u, 0.0f, useClip);
                if (!pushed) {
                    ok = false;
                    break;
                }
            }
        }
    }
    labelReleaseLines(lines, heapLines);
    return ok;
}

bool Label_pushDecorationsScaledOpacity(Label label, RectBatch rectBatch, TextAtlas atlas,
                                        f32 originX, f32 originY, f32 scale, f32 opacity, Rect clip)
{
    return Label_pushDecorationsMatrix(label, rectBatch, atlas, originX, originY, scale, opacity, nullptr, clip);
}

bool Label_pushDecorationsScaled(Label label, RectBatch rectBatch, TextAtlas atlas,
                                 f32 originX, f32 originY, f32 scale, Rect clip) {
    return Label_pushDecorationsScaledOpacity(label, rectBatch, atlas, originX, originY, scale, 1.0f, clip);
}

bool Label_pushScaledTransform(Label label, TextBatch batch, TextAtlas atlas,
                               f32 originX, f32 originY, f32 scale, f32 opacity,
                               f32 rotXRad, f32 rotYRad, f32 rotZRad,
                               f32 perspective, f32 pivotX, f32 pivotY, Rect clip)
{
    if (!label.pointer || !Label_visibleField(label) || opacity <= 0.0f)
        return true;

    string text = Label_textField(label);
    if (!atlas.pointer || !text || text[0] == '\0' || !batch.pointer)
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;
    Rect useClip = labelEffectiveClip(label, originX, originY, s, clip);
    f32 lh = TextAtlas_lineHeight(atlas);

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, s);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label) * s,
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    bool lig = Label_ligaturesField(label);
    u32 color = labelScaleColorAlpha(Label_colorField(label), opacity);
    bool noRot = (rotXRad == 0.0f && rotYRad == 0.0f && rotZRad == 0.0f);
    bool hasClipY = noRot && useClip.height > 0.0f;
    bool ok = true;
    for (u32 i = 0u; i < lineCount; i++) {
        if (lines[i].end <= lines[i].start)
            continue;

        f32 ly = py + (f32) i * lh;
        if (hasClipY && (ly + lh < useClip.y || ly > useClip.y + useClip.height))
            continue;

        if (!TextBatch_pushTextRangeTransform(batch, (TextAtlas ) atlas, px, ly,
                                              text, lines[i].start, lines[i].end,
                                              lig, color, rotXRad, rotYRad, rotZRad,
                                              perspective, pivotX, pivotY, useClip)) {
            ok = false;
            break;
        }
    }
    labelReleaseLines(lines, heapLines);
    return ok;
}

bool Label_pushScaledMatrix(Label label, TextBatch batch, TextAtlas atlas,
                            f32 originX, f32 originY, f32 scale, f32 opacity,
                            const f32 h[9], Rect clip)
{
    if (!label.pointer || !Label_visibleField(label) || opacity <= 0.0f)
        return true;

    string text = Label_textField(label);
    if (!atlas.pointer || !text || text[0] == '\0' || !batch.pointer)
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;
    Rect useClip = labelEffectiveClip(label, originX, originY, s, clip);
    f32 lh = TextAtlas_lineHeight(atlas);

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, s);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, Label_fontSizeField(label) * s,
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    bool lig = Label_ligaturesField(label);
    u32 color = labelScaleColorAlpha(Label_colorField(label), opacity);
    bool hasClipY = !h && useClip.height > 0.0f;
    bool ok = true;
    for (u32 i = 0u; i < lineCount; i++) {
        if (lines[i].end <= lines[i].start)
            continue;

        f32 ly = py + (f32) i * lh;
        if (hasClipY && (ly + lh < useClip.y || ly > useClip.y + useClip.height))
            continue;

        if (!TextBatch_pushTextRangeMatrix(batch, (TextAtlas ) atlas, px, ly,
                                            text, lines[i].start, lines[i].end,
                                            lig, color, h, useClip)) {
            ok = false;
            break;
        }
    }
    labelReleaseLines(lines, heapLines);
    return ok;
}

bool Label_pushScaledRotated(Label label, TextBatch batch, TextAtlas atlas,
                             f32 originX, f32 originY, f32 scale,
                             f32 rotationRad, f32 pivotX, f32 pivotY, Rect clip)
{
    return Label_pushScaledTransform(label, batch, atlas, originX, originY, scale, 1.0f,
                                     0.0f, 0.0f, rotationRad, 0.0f, pivotX, pivotY, clip);
}

bool Label_pushScaled(Label label, TextBatch batch, TextAtlas atlas,
                      f32 originX, f32 originY, f32 scale, Rect clip)
{
    return Label_pushScaledRotated(label, batch, atlas, originX, originY, scale,
                                   0.0f, 0.0f, 0.0f, clip);
}

bool Label_push(Label label, TextBatch batch,
                f32 originX, f32 originY, Rect clip) {
    return Label_pushScaled(label, batch, Label_atlas(label), originX, originY, 1.0f, clip);
}

/**
 * Pushes wireframe debug boxes for a Label: outer bounding box (amber) plus
 * per-character glyph stamp rectangles (magenta) across every wrapped line.
 * @param label     target Label @param rectBatch destination RectBatch @param atlas     scaled TextAtlas matching scale
 * @param originX   parent Panel X in Label scale units
 * @param originY   parent Panel Y in Label scale units
 * @param scale     effective pixel scale
 * @param h         optional 3x3 pixel homography for transformed parents
 * @param clip      clip rectangle in target pixels
 * @return true on success
 */
bool Label_pushWireframe(Label label, RectBatch rectBatch, TextAtlas atlas,
                         f32 originX, f32 originY, f32 scale, const f32 h[9], Rect clip)
{
    if (!label.pointer || !rectBatch.pointer || !Label_visibleField(label))
        return true;

    f32 s = scale > 0.0f ? scale : 1.0f;
    f32 boxX = (originX + Label_offXField(label)) * s;
    f32 boxY = (originY + Label_offYField(label)) * s;
    f32 boxW = Label_width(label) * s;
    f32 boxH = Label_height(label) * s;
    CornerRadius flat = CornerRadius(0.0f);
    f32 stroke = s > 1.0f ? s : 1.0f;

    if (boxW > 0.0f && boxH > 0.0f) {
        Rect outer = Rect_4(boxX, boxY, boxW, boxH);
        u32 boxColor = ColorRGBA_pack(250u, 204u, 21u, 220u);
        bool ok = h
            ? RectBatch_pushRectMatrix(rectBatch, outer, flat, 0u, nullptr, boxColor,
                                       stroke, stroke, stroke, stroke, h, clip)
            : RectBatch_pushRect(rectBatch, outer, flat, 0u, boxColor, stroke, clip);
        if (!ok)
            return false;
    }

    string text = Label_textField(label);
    if (!text || text[0] == '\0')
        return true;

    f32 px = (originX + Label_offXField(label) + Label_padXField(label)) * s;
    f32 py = (originY + Label_offYField(label) + Label_padYField(label)) * s;
    f32 fallbackPx = Label_fontSizeField(label) * s;
    f32 lh = atlas.pointer ? TextAtlas_lineHeight(atlas) : (fallbackPx * 1.25f);
    if (lh <= 0.0f)
        lh = fallbackPx * 1.25f;

    LabelLineSpan stackLines[LABEL_MAX_LINES];
    f32 wrapLimit = labelEffectiveWrapLimit(label, s);
    u32 lineCount = 0u;
    bool heapLines = false;
    LabelLineSpan *lines = labelAcquireLines(text, atlas, fallbackPx,
                                             Label_wrapField(label), wrapLimit,
                                             stackLines, &lineCount, &heapLines);
    u32 glyphColor = ColorRGBA_pack(244u, 114u, 182u, 185u);
    f32 gStroke = 1.0f;
    bool ok = true;
    for (u32 i = 0u; i < lineCount && ok; i++) {
        f32 ly = py + (f32) i * lh;
        for (bytes b = lines[i].start; b < lines[i].end; b++) {
            f32 gx = px + (atlas.pointer
                ? TextAtlas_measureRange(atlas, text, lines[i].start, b)
                : ((f32) (b - lines[i].start) * fallbackPx * 0.56f));
            f32 gw = labelCharWidth(atlas, fallbackPx, text[b]);
            if (gw <= 0.0f)
                continue;

            Rect gr = Rect_4(gx, ly, gw, lh);
            bool gOk = h
                ? RectBatch_pushRectMatrix(rectBatch, gr, flat, 0u, nullptr, glyphColor,
                                           gStroke, gStroke, gStroke, gStroke, h, clip)
                : RectBatch_pushRect(rectBatch, gr, flat, 0u, glyphColor, gStroke, clip);
            if (!gOk) {
                ok = false;
                break;
            }
        }
    }
    labelReleaseLines(lines, heapLines);
    return ok;
}

bool Label_render(Label label, TextBatch batch, Graphics g, ImageArena arena,
                  Image *target, f32 originX, f32 originY, Rect clip) {
    if (!label.pointer || !Label_visibleField(label))
        return true;
    TextAtlas atlas = Label_resolveAtlas(label, g, arena, 1.0f);
    string text = Label_textField(label);
    if (!atlas.pointer || !text || text[0] == '\0' || !batch.pointer)
        return true;
    TextBatch_reset(batch);
    if (!Label_pushScaled(label, batch, atlas, originX, originY, 1.0f, clip))
        return false;
    return TextBatch_render(batch, atlas, g, arena, target);
}
