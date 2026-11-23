/**
 * darling/test/pages/scene3d/scene3d_page.c -- placeholder viewport for the
 * meld 3D world engine once MeldView emits completed SceneImage frames.
 */

#include "vex.h"
#include "pages/scene3d/scene3d_page.h"
#include "label/label.h"
#include "nio/darling_memory.h"

#include <string.h>

struct Scene3dPage {
    Panel *root;
};

;;DEFINITION
/** Placeholder demo viewport for the upcoming meld 3D world engine bridge. */

;;OVERVIEW
/**
 * CLASS: Scene3dPage (test/pages/scene3d/scene3d_page.c)
 * Renders a planned-subsystem viewport card describing the ScenePanel roadmap.
 */

;;GETTER
static Panel *scene3dGetRoot(const Scene3dPage *p)
{
    return p ? (*p).root : nullptr;
}
;;SETTER
static fn Scene3dPage_setRoot(Scene3dPage *p, Panel *root)
{
    if (p)
        (*p).root = root;
}

/** Builds the 3D / Meld placeholder page. */
;;CONSTRUCTOR
Scene3dPage *Scene3dPage_3(const DemoTheme *theme, f32 width, f32 height) {
    if (!theme)
        return nullptr;

    Scene3dPage *page = (Scene3dPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(Scene3dPage));
    if (!page)
        return nullptr;
    memset(page, 0, sizeof(Scene3dPage));

    Panel *root = Panel(width, height);
    if (!root) {
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }
    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(17u, 22u, 34u, 255u));
    Panel_setBorder(root, ColorRGBA_pack(44u, 58u, 86u, 255u), 1.0f);
    Panel_setTag(root, "page_scene3d");
    Scene3dPage_setRoot(page, root);

    Label *hdr = Label("3D / Meld World Engine (Planned)", ColorRGBA_pack(236u, 243u, 255u, 255u));
    Label *sub = Label("Placeholder slot -- waiting on meld world engine -> ScenePanel bridge",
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

    Panel *viewport = Panel(width - 48.0f, 340.0f);
    if (viewport) {
        Panel_setOffset(viewport, 24.0f, 108.0f);
        Panel_setRadius(viewport, 12.0f);
        Panel_setBackground(viewport, ColorRGBA_pack(12u, 16u, 26u, 255u));
        Panel_setBorder(viewport, 0x38BDF8FFu, 1.5f);
        Panel_setBadge(viewport, width - 74.0f, 22.0f, 6.0f, 0x38BDF8FFu, ColorRGBA_pack(255u, 255u, 255u, 90u));

        Label *l1 = Label("MeldView -> SceneImage -> collage SceneSource",
                          ColorRGBA_pack(125u, 211u, 252u, 255u));
        Label *l2 = Label("1. Port ScenePanel onto darling Panel + Panel_addImage",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l3 = Label("2. Render an offscreen 3D frame in meld over graphvex",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        Label *l4 = Label("3. Present inside this viewport with orbit camera events",
                          ColorRGBA_pack(214u, 228u, 248u, 255u));
        if (l1) { Label_setFont(l1, "Comic Sans MS", 18.0f, false); Label_setOffset(l1, 22.0f, 26.0f); Panel_addLabel(viewport, l1); }
        if (l2) { Label_setFont(l2, "Comic Sans MS", 14.0f, false); Label_setOffset(l2, 22.0f, 76.0f); Panel_addLabel(viewport, l2); }
        if (l3) { Label_setFont(l3, "Comic Sans MS", 14.0f, false); Label_setOffset(l3, 22.0f, 110.0f); Panel_addLabel(viewport, l3); }
        if (l4) { Label_setFont(l4, "Comic Sans MS", 14.0f, false); Label_setOffset(l4, 22.0f, 144.0f); Panel_addLabel(viewport, l4); }
        Panel_add(root, viewport);
    }

    return page;
}

;;DECONSTRUCT
fn Scene3dPage_destroy(Scene3dPage *page) {
    if (!page)
        return;
    Panel *root = scene3dGetRoot(page);
    if (root && !Panel_parent(root) && !Panel_isOwnedByFrame(root)) {
        Panel_destroy(root);
    }
    MemoryArena_free(Darling_arena(), page);
}

Panel *Scene3dPage_panel(const Scene3dPage *page) {
    return page ? scene3dGetRoot(page) : nullptr;
}
