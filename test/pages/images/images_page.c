/**
 * darling/test/pages/images/images_page.c -- renders Backdrop, Foreground, and
 * Element compositor filter scopes into three draggable CardPanel image slots.
 */

#include "vex.h"
#include "pages/images/images_page.h"
#include "panel/card_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

enum {
    IMAGES_SCOPE_W = 264,
    IMAGES_SCOPE_H = 220,
    IMAGES_CARD_W  = 280,
    IMAGES_CARD_H  = 316,
    IMAGES_BLUR_R  = 8
};

struct ImagesPage {
    Panel *root;
    CardPanel *cards[3];
    GraphicsImage scopes[3];
};

;;DEFINITION
/** Showcases Backdrop, Foreground, and Element compositor blur scopes in CardPanels. */

;;OVERVIEW
/**
 * CLASS: ImagesPage (test/pages/images/images_page.c)
 * Renders three offscreen CompositorScope_render targets onto draggable CardPanels.
 */

;;GETTER
static Panel *imagesGetRoot(const ImagesPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn ImagesPage_setRoot(ImagesPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}
;;GETTER
static CardPanel *imagesGetCard(const ImagesPage *p, u32 idx)
{
    return p ? (*p).cards[idx] : nullptr;
}
;;SETTER
static fn ImagesPage_setCard(ImagesPage *p, u32 idx, CardPanel *card)
{
    if (p)
        (*p).cards[idx] = card;
}
;;GETTER
static GraphicsImage imagesGetScope(const ImagesPage *p, u32 idx)
{
    return (*p).scopes[idx];
}
;;SETTER
static fn ImagesPage_setScope(ImagesPage *p, u32 idx, GraphicsImage img)
{
    if (p)
        (*p).scopes[idx] = img;
}
;;GETTER
static Graphics *imagesThemeGraphics(const DemoTheme *t)
{
    return t ? (*t).graphics : nullptr;
}
;;GETTER
static VideoArena *imagesThemeArena(const DemoTheme *t)
{
    return t ? (*t).assetArena : nullptr;
}
;;GETTER
static TextAtlas *imagesThemeTitle(const DemoTheme *t)
{
    return t ? (*t).titleAtlas : nullptr;
}

/** Writes one RGBA pixel into a UMA-mapped GraphicsImage. */
static fn putImagePixel(const VideoPool *pool, const GraphicsImage *img, u32 x, u32 y, u32 rgba) {
    if (!GraphicsImage_isValid(img) || x >= GraphicsImage_width(img) || y >= GraphicsImage_height(img))
        return;
    u8 *base = (u8*) VideoMemory_map(pool, GraphicsImage_data(img));
    if (!base)
        return;
    u8 *px = base + (bytes) y * (bytes) GraphicsImage_strideBytes(img) + (bytes) x * 4u;
    px[0] = ColorRGBA_red(rgba);
    px[1] = ColorRGBA_green(rgba);
    px[2] = ColorRGBA_blue(rgba);
    px[3] = ColorRGBA_alpha(rgba);
}

/** Fills an entire GraphicsImage with a solid color. */
static fn fillImageSolid(const VideoPool *pool, const GraphicsImage *img, u32 rgba) {
    u32 w = GraphicsImage_width(img);
    u32 h = GraphicsImage_height(img);
    for (u32 y = 0u; y < h; y++) {
        for (u32 x = 0u; x < w; x++) {
            putImagePixel(pool, img, x, y, rgba);
        }
    }
}

/** Fills a colorful gradient + checker pattern for GPU filter testing. */
static fn fillImagePattern(const VideoPool *pool, const GraphicsImage *img) {
    u32 w = GraphicsImage_width(img);
    u32 h = GraphicsImage_height(img);
    for (u32 y = 0u; y < h; y++) {
        for (u32 x = 0u; x < w; x++) {
            u8 r = (u8) ((x * 255u) / (w > 1u ? w - 1u : 1u));
            u8 g = (u8) ((y * 255u) / (h > 1u ? h - 1u : 1u));
            u8 b = ((x / 14u + y / 14u) % 2u) ? 210u : 45u;
            putImagePixel(pool, img, x, y, ColorRGBA_pack(r, g, b, 255u));
        }
    }
}

/** Fills a dark slate checkerboard backdrop. */
static fn fillImageChecker(const VideoPool *pool, const GraphicsImage *img) {
    u32 w = GraphicsImage_width(img);
    u32 h = GraphicsImage_height(img);
    u32 light = ColorRGBA_pack(39u, 45u, 61u, 255u);
    u32 dark  = ColorRGBA_pack(27u, 33u, 47u, 255u);
    for (u32 y = 0u; y < h; y++) {
        for (u32 x = 0u; x < w; x++) {
            putImagePixel(pool, img, x, y, ((x / 12u + y / 12u) % 2u) ? light : dark);
        }
    }
}

/** Renders Backdrop (0), Foreground (1), or Element (2) scope via collage. */
static bool renderScopeCard(Graphics *g, VideoArena *arena, const TextAtlas *titleAtlas,
                            u32 which, GraphicsImage *outImage) {
    const VideoPool *pool = Graphics_pool(g);
    GraphicsImage baseline = Graphics_createImage(
        g, arena, IMAGES_SCOPE_W, IMAGES_SCOPE_H, PIXEL_FORMAT_RGBA8_UNORM);
    GraphicsImage decoration = Graphics_createImage(
        g, arena, 212u, 132u, PIXEL_FORMAT_RGBA8_UNORM);
    if (!GraphicsImage_isValid(&baseline) || !GraphicsImage_isValid(&decoration))
        return false;

    if (which == 0u) {
        fillImagePattern(pool, &baseline);
    } else {
        fillImageChecker(pool, &baseline);
    }

    u32 decColor = which == 0u ? ColorRGBA_pack(225u, 239u, 255u, 80u)
                 : which == 1u ? ColorRGBA_pack(69u, 93u, 141u, 255u)
                               : ColorRGBA_pack(138u, 76u, 119u, 255u);
    fillImageSolid(pool, &decoration, decColor);

    GraphicsImage content = { 0 };
    if (which == 0u) {
        content = Graphics_createImage(g, arena, 140u, 40u, PIXEL_FORMAT_RGBA8_UNORM);
        if (!GraphicsImage_isValid(&content))
            return false;
        fillImageSolid(pool, &content, COLOR_CLEAR_RGBA);
        if (titleAtlas) {
            TextBatch *tb = TextBatch(16u);
            if (!tb)
                return false;
            f32 tw = 0.0f;
            f32 th = 0.0f;
            TextAtlas_measure(titleAtlas, "Glass", &tw, &th);
            f32 gx = tw < 140.0f ? (140.0f - tw) * 0.5f : 2.0f;
            f32 gy = th < 40.0f ? (40.0f - th) * 0.5f : 2.0f;
            bool ok = TextBatch_pushText(tb, titleAtlas, gx, gy, "Glass",
                                         ColorRGBA_pack(12u, 37u, 65u, 255u), Rect_0()) &&
                      TextBatch_render(tb, titleAtlas, g, arena, &content) &&
                      Graphics_submit(g);
            TextBatch_destroy(tb);
            if (!ok)
                return false;
        }
    } else {
        content = Graphics_createImage(g, arena, 212u, 96u, PIXEL_FORMAT_RGBA8_UNORM);
        if (!GraphicsImage_isValid(&content))
            return false;
        fillImagePattern(pool, &content);
    }

    CompositorScopeKind scope = which == 0u ? COMPOSITOR_SCOPE_BACKDROP
                              : which == 1u ? COMPOSITOR_SCOPE_FOREGROUND
                                            : COMPOSITOR_SCOPE_ELEMENT;
    return CompositorScope_render(
        g, arena, scope,
        &baseline,
        &decoration, 26, 46,
        &content, which ? 26 : 62, which ? 64 : 92,
        IMAGES_BLUR_R,
        outImage);
}

/** Builds the Images & GPU Filter Scopes showcase page. */
;;CONSTRUCTOR
ImagesPage *ImagesPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    ImagesPage *page = (ImagesPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ImagesPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(ImagesPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_images");
    ImagesPage_setRoot(page, root);

    Label *hdr = Label("Images & GPU Scopes", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("Live collage CompositorScope_render surfaces mounted inside CardPanels",
                       ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (hdr) {
        Label_setFont(hdr, "Comic Sans MS", 24.0f, true);
        Label_setOffset(hdr, 24.0f, 18.0f);
        Panel_addLabel(root, hdr);
    }
    if (sub) {
        Label_setFont(sub, "Comic Sans MS", 14.0f, false);
        Label_setOffset(sub, 24.0f, 52.0f);
        Panel_addLabel(root, sub);
    }

    static const utf8 *titles[3]  = { "Backdrop Blur", "Foreground Blur", "Element Blur" };
    static const utf8 *details[3] = { "Blurs pixels behind card", "Blurs child clipped", "Blurs whole surface" };
    static const u32 accents[3]   = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu };

    Graphics *g = imagesThemeGraphics(theme);
    VideoArena *arena = imagesThemeArena(theme);

    for (u32 i = 0u; i < 3u; i++) {
        GraphicsImage scopeImg = { 0 };
        if (!renderScopeCard(g, arena, imagesThemeTitle(theme), i, &scopeImg)) {
            ImagesPage_destroy(page);
            return nullptr;
        }
        CardPanel *card = CardPanel(titles[i], details[i], (f32) IMAGES_CARD_W, (f32) IMAGES_CARD_H);
        if (!card) {
            ImagesPage_destroy(page);
            return nullptr;
        }
        CardPanel_setAccent(card, accents[i]);
        CardPanel_setBodyImage(card, scopeImg, 8, 86);
        Panel_setOffset(CardPanel_panel(card), 24.0f + (f32) i * 302.0f, 108.0f);
        Panel_setDraggable(CardPanel_panel(card), true);
        Panel_add(root, CardPanel_panel(card));
        ImagesPage_setCard(page, i, card);
        ImagesPage_setScope(page, i, scopeImg);
    }

    Label *note = Label("Tip: Drag any card above to test clipped GPU image blits in real time.",
                        ColorRGBA_pack(148u, 174u, 214u, 255u));
    if (note) {
        Label_setFont(note, "Comic Sans MS", 14.0f, false);
        Label_setOffset(note, 24.0f, 456.0f);
        Panel_addLabel(root, note);
    }

    return page;
}

;;DECONSTRUCT
fn ImagesPage_destroy(ImagesPage *page) {
    if (!page)
        return;
    for (u32 i = 0u; i < 3u; i++) {
        CardPanel_destroy(imagesGetCard(page, i));
    }
    Panel *root = imagesGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *ImagesPage_panel(const ImagesPage *page) {
    return page ? imagesGetRoot(page) : nullptr;
}

GraphicsImage ImagesPage_scopeImage(const ImagesPage *page, u32 index) {
    GraphicsImage empty = { 0 };
    return (page && index < 3u) ? imagesGetScope(page, index) : empty;
}
