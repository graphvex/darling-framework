#include "vex.h"
#include "pages/images/images_page.h"
#include "panel/grid_panel.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

enum {
    IMAGES_SCOPE_W = 264,
    IMAGES_SCOPE_H = 220,
    IMAGES_CARD_W  = 280,
    IMAGES_CARD_H  = 316,
    IMAGES_BLUR_R  = 8
};

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ImagesPage
 * ============================================================================
 * DarlingDemo exhibit showcasing real disk-loaded PNG/JPEG photography from
 * _resources/ (fox_portrait.png, fox_forest.png, sunflower.png) via ImageIO +
 * GPU textured-quad collage_image.metal with fit modes, analytic SDF rounded
 * clipping, opacity, and rotation, alongside live CompositorScope_render cards
 * and a multi-frame procedural AnimatedImage GIF sequence.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ImagesPage (test/pages/images/images_page.c)
 * ============================================================================
 * Scrollable column hosting Fit-Mode Gallery, SDF-Clipped Draggable Photo
 * Cards, three CompositorScope_render cards, and an Animated GIF Playback card.
 *
 * --CONSTRUCTORS-------------------------
 * public   ImagesPage_3(...)         builds the Images exhibit
 *
 * --FUNCTIONS----------------------------
 * public   ImagesPage_destroy(...)   frees animated image, page, unmounted root
 * public   ImagesPage_panel(...)     returns root Panel  public   ImagesPage_scopeImage     returns rendered scope image 0..2
 * public   ImagesPage_gifAnim        returns procedural AnimatedImage pointer
 *
 * --GETTERS------------------------------
 * private  imagesGetRoot             borrows root Panel  private  imagesGetScope            returns rendered scope GraphicsImage
 * private  imagesGetGifAnim          borrows AnimatedImage sequence
 * private  imagesGetGifBuf           borrows formatted GIF metadata buffer
 * private  imagesThemeGraphics       borrows DemoTheme Graphics device
 * private  imagesThemeArena          borrows DemoTheme ImageArena  private  imagesThemeTitle          borrows DemoTheme title TextAtlas 
 * --SETTERS------------------------------
 * private  ImagesPage_setRoot        stores root Panel  private  ImagesPage_setFlow        stores vertical FlexPanel  private  ImagesPage_setCard        stores scope CardPanel slot
 * private  ImagesPage_setScope       stores scope GraphicsImage slot
 * private  ImagesPage_setGifAnim     stores AnimatedImage pointer
 * ============================================================================
 */

;;GETTER
static Panel imagesGetRoot(const ImagesPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn ImagesPage_setRoot(ImagesPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn ImagesPage_setFlow(ImagesPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;SETTER
static fn ImagesPage_setCard(ImagesPage *p, u32 idx, CardPanel card)
{
    if (p && idx < 3u)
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
    if (p && idx < 3u)
        (*p).scopes[idx] = img;
}

;;GETTER
static AnimatedImage imagesGetGifAnim(const ImagesPage *p)
{
    if (!p)
    {
        AnimatedImage _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*p).gifAnim;
}

;;SETTER
static fn ImagesPage_setGifAnim(ImagesPage *p, AnimatedImage anim)
{
    if (p)
        (*p).gifAnim = anim;
}

;;GETTER
static utf8 *imagesGetGifBuf(ImagesPage *p)
{
    if (!p)
        return nullptr;

    return (*p).gifInfoBuf;
}

;;GETTER
static Graphics imagesThemeGraphics(const DemoTheme *t)
{
    if (!t)
    {
        Graphics _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).graphics;
}

;;GETTER
static ImageArena imagesThemeArena(const DemoTheme *t)
{
    if (!t)
    {
        ImageArena _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).assetArena;
}

;;GETTER
static TextAtlas imagesThemeTitle(const DemoTheme *t)
{
    if (!t)
    {
        TextAtlas _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).titleAtlas;
}

static fn putImagePixel(ImagePool pool, const GraphicsImage *img, u32 x, u32 y, u32 rgba)
{
    if (!GraphicsImage_isValid(img) || x >= GraphicsImage_width(img) || y >= GraphicsImage_height(img))
        return;

    u8 *base = (u8*) ImageMemory_map(pool, GraphicsImage_data(img));
    if (!base)
        return;

    u8 *px = base + (bytes) y * (bytes) GraphicsImage_strideBytes(img) + (bytes) x * 4u;
    px[0] = ColorRGBA_red(rgba);
    px[1] = ColorRGBA_green(rgba);
    px[2] = ColorRGBA_blue(rgba);
    px[3] = ColorRGBA_alpha(rgba);
}

static fn fillImageSolid(ImagePool pool, const GraphicsImage *img, u32 rgba)
{
    u32 w = GraphicsImage_width(img);
    u32 h = GraphicsImage_height(img);
    for (u32 y = 0u; y < h; y++) {
        for (u32 x = 0u; x < w; x++)
            putImagePixel(pool, img, x, y, rgba);
    }
}

static fn fillImagePattern(ImagePool pool, const GraphicsImage *img)
{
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

static fn fillImageChecker(ImagePool pool, const GraphicsImage *img)
{
    u32 w = GraphicsImage_width(img);
    u32 h = GraphicsImage_height(img);
    u32 light = ColorRGBA_pack(39u, 45u, 61u, 255u);
    u32 dark = ColorRGBA_pack(27u, 33u, 47u, 255u);
    for (u32 y = 0u; y < h; y++) {
        for (u32 x = 0u; x < w; x++)
            putImagePixel(pool, img, x, y, ((x / 12u + y / 12u) % 2u) ? light : dark);
    }
}

static bool renderScopeCard(Graphics g, ImageArena arena, TextAtlas titleAtlas,
                            u32 which, GraphicsImage *outImage)
{
    ImagePool pool = Graphics_pool(g);
    GraphicsImage baseline = GraphicsImage(
        g, arena, IMAGES_SCOPE_W, IMAGES_SCOPE_H, PIXEL_FORMAT_RGBA8_UNORM);
    GraphicsImage decoration = GraphicsImage(
        g, arena, 212u, 132u, PIXEL_FORMAT_RGBA8_UNORM);
    if (!GraphicsImage_isValid(&baseline) || !GraphicsImage_isValid(&decoration))
        return false;

    if (which == 0u)
        fillImagePattern(pool, &baseline);
    else
        fillImageChecker(pool, &baseline);

    u32 decColor = which == 0u ? ColorRGBA_pack(225u, 239u, 255u, 80u)
                 : which == 1u ? ColorRGBA_pack(69u, 93u, 141u, 255u)
                               : ColorRGBA_pack(138u, 76u, 119u, 255u);
    fillImageSolid(pool, &decoration, decColor);

    GraphicsImage content = GraphicsImage();
    if (which == 0u) {
        f32 tw = 0.0f;
        f32 th = 0.0f;
        if (titleAtlas.pointer)
            TextAtlas_measure(titleAtlas, "Glass", &tw, &th);

        u32 cw = tw > 0.0f ? (u32) (tw + 28.0f) : 140u;
        u32 ch = th > 0.0f ? (u32) (th + 16.0f) : 56u;
        if (cw > 200u)
            cw = 200u;

        if (ch > 120u)
            ch = 120u;

        content = GraphicsImage(g, arena, cw, ch, PIXEL_FORMAT_RGBA8_UNORM);
        if (!GraphicsImage_isValid(&content))
            return false;

        fillImageSolid(pool, &content, COLOR_CLEAR_RGBA);
        if (titleAtlas.pointer) {
            TextBatch tb = TextBatch(16u);
            if (!tb.pointer)
                return false;

            f32 gx = (f32) cw > tw ? ((f32) cw - tw) * 0.5f : 2.0f;
            f32 gy = (f32) ch > th ? ((f32) ch - th) * 0.5f : 2.0f;
            bool ok = TextBatch_pushText(tb, titleAtlas, gx, gy, "Glass",
                                         ColorRGBA_pack(12u, 37u, 65u, 255u), Rect_0()) &&
                      TextBatch_render(tb, titleAtlas, g, arena, GraphicsImage_image(&content)) &&
                      Graphics_submit(g);
            TextBatch_destroy(&tb);
            if (!ok)
                return false;
        }
    } else {
        content = GraphicsImage(g, arena, 212u, 96u, PIXEL_FORMAT_RGBA8_UNORM);
        if (!GraphicsImage_isValid(&content))
            return false;

        fillImagePattern(pool, &content);
    }

    CompositorScopeKind scope = which == 0u ? COMPOSITOR_SCOPE_BACKDROP
                              : which == 1u ? COMPOSITOR_SCOPE_FOREGROUND
                                            : COMPOSITOR_SCOPE_ELEMENT;
    i32 contentX = which ? 26 : (26 + (212 - (i32) GraphicsImage_width(&content)) / 2);
    i32 contentY = which ? 64 : (46 + (132 - (i32) GraphicsImage_height(&content)) / 2);
    return CompositorScope_render(
        g, arena, scope,
        &baseline,
        &decoration, 26, 46,
        &content, contentX, contentY,
        IMAGES_BLUR_R,
        outImage);
}

;;CONSTRUCTOR
ImagesPage *ImagesPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    ImagesPage *page = (ImagesPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ImagesPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(ImagesPage));

    f32 pageH = height > 1840.0f ? height : 1840.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_images");
    ImagesPage_setRoot(page, root);
    ImagesPage_setFlow(page, flow);

    Panel flowPanel = FlexPanel_panel(flow);
    Panel_setRadius(flowPanel, 0.0f);
    Panel_setBackground(flowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flowPanel, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flowPanel);

    f32 innerW = width - 48.0f;
    GraphicsImage foxP = DemoTheme_foxPortrait(theme);
    GraphicsImage foxF = DemoTheme_foxForest(theme);
    GraphicsImage sun = DemoTheme_sunflower(theme);

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Images -- Disk Photography, Fit Modes, SDF Clip & Animated GIF",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Loaded from _resources/ via ImageIO + Metal quad pass, CompositorScope cards, and AnimatedImage",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 17.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel fitSec = Panel(innerW, 716.0f);
    if (fitSec.pointer) {
        Panel_setRadius(fitSec, 6.0f);
        Panel_setBackground(fitSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(fitSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label ft = Label("12 ImageFitModes on fox_forest.png (3 scaling + 9 native 1:1 aligned anchors)",
                          ColorRGBA_pack(56u, 189u, 248u, 255u));
        if (ft.pointer) {
            Label_setFont(ft, "Menlo", 16.0f, true);
            Label_setOffset(ft, 18.0f, 14.0f);
            Panel_addLabel(fitSec, ft);
        }

        GridPanel fg = GridPanel(4u, innerW - 36.0f, 650.0f);
        if (fg.pointer) {
            Panel fgPanel = GridPanel_panel(fg);
            Panel_setStickiness(fgPanel, true, true, false, false);
            Panel_setPaddingEdges(fgPanel, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(fgPanel, 0.0f, 48.0f);
            Panel_setBackground(fgPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
            GridPanel_setGap(fg, 14.0f, 14.0f);

            static string fitNames[12] = {
                "ZOOM_FILL (Cover)", "ZOOM_FIT (Contain)", "ZOOM_SCALE (Stretch)", "TOP_LEFT (1:1)",
                "TOP (1:1)", "TOP_RIGHT (1:1)", "LEFT (1:1)", "CENTER (1:1)",
                "RIGHT (1:1)", "BOTTOM_LEFT (1:1)", "BOTTOM (1:1)", "BOTTOM_RIGHT (1:1)"
            };
            static const ImageFitMode fitModes[12] = {
                IMAGE_FIT_ZOOM_FILL, IMAGE_FIT_ZOOM_FIT, IMAGE_FIT_ZOOM_SCALE, IMAGE_FIT_TOP_LEFT,
                IMAGE_FIT_TOP, IMAGE_FIT_TOP_RIGHT, IMAGE_FIT_LEFT, IMAGE_FIT_CENTER,
                IMAGE_FIT_RIGHT, IMAGE_FIT_BOTTOM_LEFT, IMAGE_FIT_BOTTOM, IMAGE_FIT_BOTTOM_RIGHT
            };
            static const u32 fitCols[12] = {
                0x34D399FFu, 0x38BDF8FFu, 0xFBBF24FFu, 0xF472B6FFu,
                0x60A5FAFFu, 0xA78BFAFFu, 0xFB923CFFu, 0x2DD4BFFFu,
                0x34D399FFu, 0x38BDF8FFu, 0xFBBF24FFu, 0xF472B6FFu
            };

            for (u32 i = 0u; i < 12u; i++) {
                Panel card = Panel(210.0f, 198.0f);
                if (!card.pointer)
                    continue;

                Panel_setRadius(card, 6.0f);
                Panel_setBackground(card, ColorRGBA_pack(12u, 16u, 28u, 255u));
                Panel_setBorder(card, fitCols[i], 1.5f);

                Panel box = Panel(186.0f, 142.0f);
                if (box.pointer) {
                    Panel_setStickiness(box, true, true, false, false);
                    Panel_setPaddingEdges(box, 0.0f, 12.0f, 0.0f, 12.0f);
                    Panel_setLocation(box, 0.0f, 12.0f);
                    Panel_setRadius(box, 5.0f);
                    Panel_setBackground(box, ColorRGBA_pack(8u, 12u, 20u, 255u));
                    if (GraphicsImage_isValid(&foxF)) {
                        Panel_addImageFitted(box, foxF, 0.0f, 0.0f, 0.0f, 0.0f,
                                             fitModes[i], 1.0f, true);
                    }
                    Panel_add(card, box);
                }

                Label fl = Label(fitNames[i], ColorRGBA_pack(236u, 243u, 255u, 255u));
                if (fl.pointer) {
                    Label_setFont(fl, "Menlo", 14.0f, true);
                    Label_setOffset(fl, 14.0f, 166.0f);
                    Panel_addLabel(card, fl);
                }
                GridPanel_add(fg, card);
            }
            Panel_add(fitSec, fgPanel);
        }
        FlexPanel_add(flow, fitSec);
    }

    Panel sdfSec = Panel(innerW, 276.0f);
    if (sdfSec.pointer) {
        Panel_setRadius(sdfSec, 6.0f);
        Panel_setBackground(sdfSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(sdfSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label st = Label("Draggable Photo Cards -- Circular Avatar, Leaf Clip, Opacity 50%, Rotated Sunflower",
                          ColorRGBA_pack(250u, 204u, 21u, 255u));
        if (st.pointer) {
            Label_setFont(st, "Menlo", 16.0f, true);
            Label_setOffset(st, 18.0f, 14.0f);
            Panel_addLabel(sdfSec, st);
        }

        Panel avatar = Panel(176.0f, 176.0f);
        if (avatar.pointer) {
            Panel_setLocation(avatar, 32.0f, 58.0f);
            Panel_setRadius(avatar, 999.0f);
            Panel_setBorder(avatar, 0x38BDF8FFu, 3.0f);
            Panel_setShadow(avatar, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 160u));
            Panel_setDraggable(avatar, true);
            if (GraphicsImage_isValid(&foxP)) {
                Panel_addImageFitted(avatar, foxP, 0.0f, 0.0f, 176.0f, 176.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }
            Panel_add(sdfSec, avatar);
        }

        Panel leaf = Panel(206.0f, 176.0f);
        if (leaf.pointer) {
            Panel_setLocation(leaf, 242.0f, 58.0f);
            Panel_setCornerRadii(leaf, 64.0f, 8.0f, 64.0f, 8.0f);
            Panel_setBorder(leaf, 0x34D399FFu, 2.5f);
            Panel_setShadow(leaf, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 160u));
            Panel_setDraggable(leaf, true);
            if (GraphicsImage_isValid(&foxF)) {
                Panel_addImageFitted(leaf, foxF, 0.0f, 0.0f, 206.0f, 176.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }
            Panel_add(sdfSec, leaf);
        }

        Panel ghost = Panel(196.0f, 176.0f);
        if (ghost.pointer) {
            Panel_setLocation(ghost, 480.0f, 58.0f);
            Panel_setRadius(ghost, 22.0f);
            Panel_setBackground(ghost, ColorRGBA_pack(12u, 18u, 32u, 255u));
            Panel_setBorder(ghost, 0xF472B6FFu, 2.0f);
            Panel_setDraggable(ghost, true);
            if (GraphicsImage_isValid(&foxP)) {
                Panel_addImageFitted(ghost, foxP, 0.0f, 0.0f, 196.0f, 176.0f,
                                     IMAGE_FIT_COVER, 0.45f, true);
            }
            Label gl = Label("Opacity 45%", ColorRGBA_pack(255u, 255u, 255u, 255u));
            if (gl.pointer) {
                Label_setFont(gl, "Helvetica Neue", 16.0f, true);
                Label_setOffset(gl, 46.0f, 76.0f);
                Panel_addLabel(ghost, gl);
            }
            Panel_add(sdfSec, ghost);
        }

        Panel rotPhoto = Panel(200.0f, 162.0f);
        if (rotPhoto.pointer) {
            Panel_setLocation(rotPhoto, 710.0f, 64.0f);
            Panel_setPivot(rotPhoto, PART_CENTER);
            Panel_setRotation(rotPhoto, -6.0f);
            Panel_setRadius(rotPhoto, 18.0f);
            Panel_setBorder(rotPhoto, 0xFBBF24FFu, 2.5f);
            Panel_setShadow(rotPhoto, 0.0f, 12.0f, 24.0f, ColorRGBA_pack(0u, 0u, 0u, 170u));
            Panel_setDraggable(rotPhoto, true);
            if (GraphicsImage_isValid(&sun)) {
                Panel_addImageFitted(rotPhoto, sun, 0.0f, 0.0f, 200.0f, 162.0f,
                                     IMAGE_FIT_COVER, 1.0f, true);
            }
            Panel_add(sdfSec, rotPhoto);
        }
        FlexPanel_add(flow, sdfSec);
    }

    Panel scopeSec = Panel(innerW, 386.0f);
    if (scopeSec.pointer) {
        Panel_setRadius(scopeSec, 6.0f);
        Panel_setBackground(scopeSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(scopeSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label sct = Label("Offscreen CompositorScope_render Blits (Backdrop / Foreground / Element Blur)",
                           ColorRGBA_pack(167u, 139u, 250u, 255u));
        if (sct.pointer) {
            Label_setFont(sct, "Menlo", 16.0f, true);
            Label_setOffset(sct, 18.0f, 14.0f);
            Panel_addLabel(scopeSec, sct);
        }

        static string titles[3] = { "Backdrop Blur", "Foreground Blur", "Element Blur" };
        static string details[3] = { "Blurs pixels behind card", "Blurs child clipped", "Blurs whole surface" };
        static const u32 accents[3] = { 0x60A5FAFFu, 0x34D399FFu, 0xF472B6FFu };
        Graphics g = imagesThemeGraphics(theme);
        ImageArena arena = imagesThemeArena(theme);

        for (u32 i = 0u; i < 3u; i++) {
            GraphicsImage scopeImg;
            memset(&scopeImg, 0, sizeof(GraphicsImage));
            if (!renderScopeCard(g, arena, imagesThemeTitle(theme), i, &scopeImg)) {
                ImagesPage_destroy(page);
                return nullptr;
            }
            CardPanel card = CardPanel(titles[i], details[i], (f32) IMAGES_CARD_W, (f32) IMAGES_CARD_H);
            if (!card.pointer) {
                ImagesPage_destroy(page);
                return nullptr;
            }
            Panel cardPanel = CardPanel_panel(card);
            CardPanel_setAccent(card, accents[i]);
            CardPanel_setBodyImage(card, scopeImg, 8, 86);
            Panel_setLocation(cardPanel, 20.0f + (f32) i * 302.0f, 52.0f);
            Panel_setDraggable(cardPanel, true);
            Panel_add(scopeSec, cardPanel);
            ImagesPage_setCard(page, i, card);
            ImagesPage_setScope(page, i, scopeImg);
        }
        FlexPanel_add(flow, scopeSec);
    }

    Panel gifSec = Panel(innerW, 248.0f);
    if (gifSec.pointer) {
        Panel_setRadius(gifSec, 6.0f);
        Panel_setBackground(gifSec, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(gifSec, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.0f);

        Label gt = Label("Animated GIF Sequence -- Multi-Frame Playback (Panel_addAnimatedImage)",
                          ColorRGBA_pack(52u, 211u, 153u, 255u));
        if (gt.pointer) {
            Label_setFont(gt, "Menlo", 16.0f, true);
            Label_setOffset(gt, 18.0f, 14.0f);
            Panel_addLabel(gifSec, gt);
        }

        AnimatedImage anim = Compositor_proceduralAnimatedImage(
            imagesThemeGraphics(theme), imagesThemeArena(theme), 160u, 110u, 24u);
        ImagesPage_setGifAnim(page, anim);

        Panel gifBox = Panel(220.0f, 148.0f);
        if (gifBox.pointer) {
            Panel_setLocation(gifBox, 20.0f, 56.0f);
            Panel_setRadius(gifBox, 6.0f);
            Panel_setBackground(gifBox, ColorRGBA_pack(10u, 14u, 24u, 255u));
            Panel_setBorder(gifBox, 0x34D399FFu, 2.0f);
            Panel_setShadow(gifBox, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 155u));
            Panel_setDraggable(gifBox, true);
            if (anim.pointer) {
                Panel_addAnimatedImage(gifBox, anim, 0.0f, 0.0f, 220.0f, 148.0f,
                                       IMAGE_FIT_COVER, 1.0f, true);
            }
            Panel_add(gifSec, gifBox);
        }

        Panel gifLeaf = Panel(200.0f, 148.0f);
        if (gifLeaf.pointer) {
            Panel_setLocation(gifLeaf, 264.0f, 56.0f);
            Panel_setCornerRadii(gifLeaf, 44.0f, 8.0f, 44.0f, 8.0f);
            Panel_setBackground(gifLeaf, ColorRGBA_pack(10u, 14u, 24u, 255u));
            Panel_setBorder(gifLeaf, 0x38BDF8FFu, 2.0f);
            Panel_setShadow(gifLeaf, 0.0f, 10.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 155u));
            Panel_setDraggable(gifLeaf, true);
            if (anim.pointer) {
                Panel_addAnimatedImage(gifLeaf, anim, 0.0f, 0.0f, 200.0f, 148.0f,
                                       IMAGE_FIT_COVER, 1.0f, true);
            }
            Panel_add(gifSec, gifLeaf);
        }

        Label gTitle = Label("Procedural 24-Frame GIF Loop",
                              ColorRGBA_pack(236u, 243u, 255u, 255u));
        if (gTitle.pointer) {
            Label_setFont(gTitle, "Helvetica Neue", 18.0f, true);
            Label_setOffset(gTitle, 492.0f, 66.0f);
            Panel_addLabel(gifSec, gTitle);
        }

        utf8 *gbuf = imagesGetGifBuf(page);
        if (gbuf) {
            if (anim.pointer) {
                snprintf(gbuf, 128u, "%ux%u px | %u frames | %u ms/frame",
                         AnimatedImage_width(anim),
                         AnimatedImage_height(anim),
                         AnimatedImage_frameCount(anim),
                         AnimatedImage_frameDelayMs(anim, 0u));
            } else {
                snprintf(gbuf, 128u, "%s", "AnimatedImage unavailable");
            }
            Label gInfo = Label(gbuf, ColorRGBA_pack(94u, 234u, 212u, 255u));
            if (gInfo.pointer) {
                Label_setFont(gInfo, "Menlo", 14.0f, false);
                Label_setOffset(gInfo, 492.0f, 100.0f);
                Panel_addLabel(gifSec, gInfo);
            }
        }

        Label gNote = Label("Driven by Panel_tickTree with analytic SDF rounded & leaf corner clipping",
                             ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (gNote.pointer) {
            Label_setFont(gNote, "Helvetica Neue", 14.0f, false);
            Label_setWrap(gNote, LABEL_WRAP_WORD);
            Label_setMaxWidth(gNote, innerW - 510.0f);
            Label_setOffset(gNote, 492.0f, 132.0f);
            Panel_addLabel(gifSec, gNote);
        }

        FlexPanel_add(flow, gifSec);
    }

    return page;
}

;;DECONSTRUCT
fn ImagesPage_destroy(ImagesPage *page)
{
    if (!page)
        return;

    Panel root = imagesGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    AnimatedImage _ai = imagesGetGifAnim(page);
    AnimatedImage_destroy(&_ai);
    MemoryArena_free(Darling_arena(), page);
}

Panel ImagesPage_panel(const ImagesPage *page)
{
    return imagesGetRoot(page);
}

GraphicsImage ImagesPage_scopeImage(const ImagesPage *page, u32 index)
{
    GraphicsImage empty;
    memset(&empty, 0, sizeof(GraphicsImage));
    return (page && index < 3u) ? imagesGetScope(page, index) : empty;
}

AnimatedImage ImagesPage_gifAnim(const ImagesPage *page)
{
    return imagesGetGifAnim(page);
}
