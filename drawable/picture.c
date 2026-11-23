#include "vex.h"
#include "drawable/picture.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * Picture is a minimal borrowed-image widget owning one standalone Element.
 * A drawable Image may carry a CPU shadow or a completed GPU texture; Picture
 * never demands a readback just to display a filter result.
 * Native initial size, explicit stretching and ordinary Element paint are the
 * implemented scope, not the legacy crop/fit API. Parent attachment borrows the
 * wrapper's Element: teardown must destroy this wrapper before the parent's
 * tree. Destroy detaches first so the parent cannot d64-free the Element.
 * Image ownership never transfers. Retained lists may outlive the wrapper but
 * must not outlive the borrowed image. R3 still owns all rendering semantics.
 */

;;OVERVIEW
/**
 * CLASS: Picture (drawable/picture.c)
 * Fields: Element *graphics (owned standalone node with borrowed image).
 * Public: _0/_1 + chooser; destroy, graphics, image/setImage, setSize,
 * setLocation, width/height/location, toString/toStringStruct.
 * Private: format writes bounded cold strings. CPU/GPU drawable admission
 * rejects metadata-only Images. Setters validate finite geometry
 * then forward to Element. No input/focus or automatic filter capability.
 */

struct Picture {
    Element *graphics;
};

;;SETTER
static fn Picture_setGraphics(Picture *picture, Element *graphics)
{
    (*picture).graphics = graphics;
}

/** Creates a Picture that borrows an optional drawable RGBA8 image. */
Picture *Picture_1(const Image *image) {
    if (image && (!Image_isValid(image) || Image_format(image) != IMAGE_FORMAT_RGBA8 ||
                  !Image_isDrawable(image))) {
        THROW("Picture requires a valid borrowed drawable RGBA8 Image");
        return nullptr;
    }
    Picture *picture = (Picture*) MemoryArena_alloc(Darling_arena(), 0, sizeof *picture);
    if (!picture) {
        THROW("Picture allocation failed");
        return nullptr;
    }
    memset(picture, 0, sizeof *picture);
    ElementDesc desc = { 0 };
    desc.width = (f32) Image_width(image);
    desc.height = (f32) Image_height(image);
    Element *graphics = Element(&desc);
    if (!graphics) {
        MemoryArena_free(Darling_arena(), picture);
        THROW("Picture Element allocation failed");
        return nullptr;
    }
    Picture_setGraphics(picture, graphics);
    Element_setImage(graphics, image);
    return picture;
}

/** Creates an empty Picture with no borrowed image. */
Picture *Picture_0() {
    return Picture_1(nullptr);
}

/** Detaches and destroys the Element wrapper; the borrowed Image remains owned by its caller. */
fn Picture_destroy(Picture *picture) {
    if (!picture)
        return;
    Element *graphics = Picture_graphics(picture);
    Element_remove(graphics);
    Element_destroy(graphics);
    MemoryArena_free(Darling_arena(), picture);
}

/** Returns the owned Element, or nullptr for a null Picture. */
Element *Picture_graphics(const Picture *picture) {
    return picture ? (*picture).graphics : nullptr;
}

/** Returns the borrowed Image currently assigned to the Picture. */
const Image *Picture_image(const Picture *picture) {
    return Element_image(Picture_graphics(picture));
}

/** Replaces the borrowed drawable RGBA8 image after validating its metadata. */
fn Picture_setImage(Picture *picture, const Image *image) {
    if (!picture)
        return;
    if (image && (!Image_isValid(image) || Image_format(image) != IMAGE_FORMAT_RGBA8 ||
                  !Image_isDrawable(image))) {
        THROW("Picture requires a valid borrowed drawable RGBA8 Image");
        return;
    }
    Element_setImage(Picture_graphics(picture), image);
}

/** Sets finite, nonnegative display dimensions; invalid dimensions are rejected. */
fn Picture_setSize(Picture *picture, f32 width, f32 height) {
    if (!picture)
        return;
    if (!isfinite(width) || !isfinite(height) || width < 0 || height < 0) {
        THROW("Picture size must be finite and nonnegative");
        return;
    }
    Element_setSize(Picture_graphics(picture), width, height);
}

/** Sets the element offset when both coordinates are finite. */
fn Picture_setLocation(Picture *picture, f32 x, f32 y) {
    if (!picture)
        return;
    if (!isfinite(x) || !isfinite(y)) {
        THROW("Picture location must be finite");
        return;
    }
    Element_setOffset(Picture_graphics(picture), x, y);
}

/** Returns the displayed width, or the Element safe default for a null Picture. */
f32 Picture_width(const Picture *picture) {
    return Element_width(Picture_graphics(picture));
}
/** Returns the displayed height, or the Element safe default for a null Picture. */
f32 Picture_height(const Picture *picture) {
    return Element_height(Picture_graphics(picture));
}
/** Returns the event-bound origin of the Picture's Element. */
Point Picture_location(const Picture *picture) {
    Rect rect = Element_eventBound(Picture_graphics(picture), (Rect){0});
    return (Point){rect.x, rect.y};
}

static fn format(const Picture *picture, bool structure, utf8 *dest, bytes cap,
                   bool *outTruncated) {
    if (!dest && cap) {
        if (outTruncated)
            *outTruncated = true;
        THROW("Picture string destination is NULL");
        return;
    }
    i32 length;
    if (!picture)
        length = snprintf(dest, cap, "nullptr");
    else if (structure)
        length = snprintf(dest, cap, "Picture{graphics=Element(width=%g,height=%g)}",
                          (d64) Picture_width(picture), (d64) Picture_height(picture));
    else {
        const Image *image = Picture_image(picture);
        length = snprintf(dest, cap, "Picture(%gx%g,image=%ux%u)",
                          (d64) Picture_width(picture), (d64) Picture_height(picture),
                          Image_width(image), Image_height(image));
    }
    if (outTruncated)
        *outTruncated = length < 0 || (bytes) length >= cap;
}

/** Writes a bounded value summary and reports whether it was truncated. */
fn Picture_toString(const Picture *picture, utf8 *dest, bytes cap, bool *outTruncated) {
    format(picture, false, dest, cap, outTruncated);
}
/** Writes a bounded one-level field projection and reports truncation. */
fn Picture_toStringStruct(const Picture *picture, utf8 *dest, bytes cap, bool *outTruncated) {
    format(picture, true, dest, cap, outTruncated);
}
