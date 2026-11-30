#include "vex.h"
#include "overlay/overlay_root_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: OverlayRoot
 * ============================================================================
 * Top-level window overlay container owned by Frame that escapes all content
 * ScrollPanel and clip boundaries for dropdowns, menus, tooltips, and modals.
 * Embeds Panel at offset 0 (PANEL_KIND_OVERLAY) and manages a LIFO stack of
 * overlay entries with optional modal blocking and outside-click dismissal.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: OverlayRoot (overlay/overlay_root.c)
 * ============================================================================
 * Top-level overlay layer managing stacked popups, menus, and modal scrims.
 *
 * --FIELDS-------------------------------
 * private  Panel base             embedded host Panel (offset 0)
 * private  OverlayEntry entries[] LIFO stack of mounted overlay entries
 * private  u32 count              active entry count
 *
 * --CONSTRUCTORS-------------------------
 * public   OverlayRoot_0()        default empty overlay root
 * public   OverlayRoot_2(w, h)    sized overlay root
 *
 * --FUNCTIONS----------------------------
 * public   OverlayRoot_destroy    destroys overlay root and scrims
 * public   OverlayRoot_pushRaw    mounts an overlay entry with optional scrim
 * public   OverlayRoot_removeRaw  unmounts an overlay entry by content pointer
 * public   OverlayRoot_clear      removes all mounted entries
 * public   OverlayRoot_dismissTop pops top dismissible entry and fires hook
 * public   OverlayRoot_onResolveLayout resizes scrims to match Frame bounds
 *
 * --GETTERS------------------------------
 * public   OverlayRoot_panel      returns base Panel pointer
 * public   OverlayRoot_count      active entry count
 * public   OverlayRoot_hasModal   true if any mounted entry is modal
 * public   OverlayRoot_topDismissOnOutside true if top entry dismisses outside
 * public   OverlayRoot_isScrimPanel true if panel is an internal scrim
 * ============================================================================
 */

;;GETTER
Panel *OverlayRoot_panel(const OverlayRoot *root)
{
    if (!root)
        return nullptr;

    return (Panel*) &(*root).base;
}

;;GETTER
u32 OverlayRoot_count(const OverlayRoot *root)
{
    if (!root)
        return 0u;

    return (*root).count;
}

;;SETTER
static fn OverlayRoot_setCountField(OverlayRoot *root, u32 count)
{
    if (root)
        (*root).count = count;
}

;;GETTER
static OverlayEntry OverlayRoot_entryAt(const OverlayRoot *root, u32 index)
{
    OverlayEntry empty;
    memset(&empty, 0, sizeof(OverlayEntry));
    if (!root || index >= OVERLAY_MAX_ENTRIES)
        return empty;

    return (*root).entries[index];
}

;;SETTER
static fn OverlayRoot_setEntryAt(OverlayRoot *root, u32 index, OverlayEntry entry)
{
    if (root && index < OVERLAY_MAX_ENTRIES)
        (*root).entries[index] = entry;
}

;;CONSTRUCTOR
OverlayRoot *OverlayRoot_2(f32 width, f32 height)
{
    OverlayRoot *root = (OverlayRoot*) MemoryArena_alloc(Darling_arena(), 0, sizeof(OverlayRoot));
    if (!root)
        return nullptr;

    memset(root, 0, sizeof(OverlayRoot));
    Panel *base = OverlayRoot_panel(root);
    PanelHandler handler = { base, root, PANEL_KIND_OVERLAY };
    if (!ContentPanel_initBase((ContentPanel*) base, width, height, handler)) {
        MemoryArena_free(Darling_arena(), root);
        return nullptr;
    }

    (Panel_setPointerEvents)(base, PANEL_POINTER_NONE);
    (Panel_setClipsChildren)(base, false);
    Panel_setTopMaximumLayer(base);
    return root;
}

;;CONSTRUCTOR
OverlayRoot *OverlayRoot_0()
{
    return OverlayRoot_2(800.0f, 600.0f);
}

;;DECONSTRUCT
fn OverlayRoot_destroy(OverlayRoot *root)
{
    if (!root)
        return;

    OverlayRoot_clear(root);
    Panel_destroy(OverlayRoot_panel(root));
}

bool OverlayRoot_pushRaw(OverlayRoot *root, Panel *content, bool modal,
                         bool dismissOnOutsideClick, u32 scrimRGBA,
                         OverlayDismissFn onDismiss, any userdata)
{
    if (!root || !content)
        return false;

    u32 count = OverlayRoot_count(root);
    if (count >= OVERLAY_MAX_ENTRIES)
        return false;

    for (u32 i = 0u; i < count; i++) {
        OverlayEntry existing = OverlayRoot_entryAt(root, i);
        if (existing.content == content)
            return true;
    }

    Panel *base = OverlayRoot_panel(root);
    Panel *scrim = nullptr;
    if (modal || (scrimRGBA & 0xFFu) != 0u) {
        scrim = Panel(Panel_width(base), Panel_height(base));
        if (!scrim)
            return false;

        (Panel_setBackground)(scrim, scrimRGBA);
        (Panel_setPointerEvents)(scrim, modal ? PANEL_POINTER_AUTO : PANEL_POINTER_NONE);
        Panel_setTopMaximumLayer(scrim);
        if (!(Panel_add)(base, scrim)) {
            Panel_destroy(scrim);
            return false;
        }
    }

    Panel_setTopMaximumLayer(content);
    if (!(Panel_add)(base, content)) {
        if (scrim) {
            (Panel_remove)(base, scrim);
            Panel_destroy(scrim);
        }
        return false;
    }

    OverlayEntry entry;
    memset(&entry, 0, sizeof(OverlayEntry));
    entry.scrim = scrim;
    entry.content = content;
    entry.modal = modal;
    entry.dismissOnOutsideClick = dismissOnOutsideClick;
    entry.scrimRGBA = scrimRGBA;
    entry.onDismiss = onDismiss;
    entry.userdata = userdata;
    OverlayRoot_setEntryAt(root, count, entry);
    OverlayRoot_setCountField(root, count + 1u);
    return true;
}

bool OverlayRoot_removeRaw(OverlayRoot *root, Panel *content)
{
    if (!root || !content)
        return false;

    u32 count = OverlayRoot_count(root);
    Panel *base = OverlayRoot_panel(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.content != content)
            continue;

        (Panel_remove)(base, content);
        if (entry.scrim) {
            (Panel_remove)(base, entry.scrim);
            Panel_destroy(entry.scrim);
        }
        for (u32 j = i; j + 1u < count; j++) {
            OverlayEntry next = OverlayRoot_entryAt(root, j + 1u);
            OverlayRoot_setEntryAt(root, j, next);
        }
        OverlayEntry empty;
        memset(&empty, 0, sizeof(OverlayEntry));
        OverlayRoot_setEntryAt(root, count - 1u, empty);
        OverlayRoot_setCountField(root, count - 1u);
        return true;
    }
    return false;
}

fn OverlayRoot_clear(OverlayRoot *root)
{
    if (!root)
        return;

    while (OverlayRoot_count(root) > 0u) {
        u32 idx = OverlayRoot_count(root) - 1u;
        OverlayEntry entry = OverlayRoot_entryAt(root, idx);
        if (!entry.content)
            break;

        (discard) OverlayRoot_removeRaw(root, entry.content);
    }
}

bool OverlayRoot_hasModal(const OverlayRoot *root)
{
    if (!root)
        return false;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.modal)
            return true;
    }
    return false;
}

bool OverlayRoot_topDismissOnOutside(const OverlayRoot *root)
{
    if (!root)
        return false;

    u32 count = OverlayRoot_count(root);
    if (count == 0u)
        return false;

    OverlayEntry entry = OverlayRoot_entryAt(root, count - 1u);
    return entry.dismissOnOutsideClick;
}

fn OverlayRoot_dismissTop(OverlayRoot *root)
{
    if (!root)
        return;

    u32 count = OverlayRoot_count(root);
    if (count == 0u)
        return;

    OverlayEntry top = OverlayRoot_entryAt(root, count - 1u);
    if (!top.dismissOnOutsideClick || !top.content)
        return;

    Panel *content = top.content;
    OverlayDismissFn cb = top.onDismiss;
    any ud = top.userdata;
    (discard) OverlayRoot_removeRaw(root, content);
    if (cb)
        cb(root, content, ud);
}

fn OverlayRoot_setEntryOwner(OverlayRoot *root, Panel *content, Panel *owner)
{
    if (!root || !content)
        return;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.content == content) {
            entry.owner = owner;
            OverlayRoot_setEntryAt(root, i, entry);
            return;
        }
    }
}

/**
 * Checks whether an overlay's owning panel is still live, visible along its
 * entire ancestor chain, and rooted under one of the Frame's active root panels.
 * @param owner     owning anchor panel
 * @param roots     Frame root panel array
 * @param rootCount number of active Frame root panels
 * @return true if owner is live, visible, and mounted in roots
 */
static bool overlayOwnerIsVisibleInRoots(const Panel *owner, Panel *const *roots, i32 rootCount)
{
    if (!owner || !roots || rootCount <= 0)
        return false;

    if (Memory_isFreed((any) owner) || Memory_arenaFor((any) owner) == nullptr)
        return false;

    const Panel *cur = owner;
    const Panel *top = owner;
    for (u32 depth = 0u; depth < 128u && cur != nullptr; depth++) {
        if (Memory_isFreed((any) cur) || Memory_arenaFor((any) cur) == nullptr)
            return false;

        if (!Panel_isVisible(cur))
            return false;

        top = cur;
        cur = Panel_parent(cur);
    }

    if (cur != nullptr)
        return false;

    for (i32 i = 0; i < rootCount; i++) {
        if (roots[i] == top)
            return true;
    }

    return false;
}

bool OverlayRoot_pruneHiddenOwners(OverlayRoot *root, Panel *const *roots, i32 rootCount)
{
    if (!root)
        return false;

    bool pruned = false;
    u32 i = OverlayRoot_count(root);
    while (i > 0u) {
        i = i - 1u;
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (!entry.owner || !entry.content)
            continue;

        if (overlayOwnerIsVisibleInRoots(entry.owner, roots, rootCount))
            continue;

        Panel *content = entry.content;
        OverlayDismissFn cb = entry.onDismiss;
        any ud = entry.userdata;
        if (OverlayRoot_removeRaw(root, content)) {
            pruned = true;
            if (cb)
                cb(root, content, ud);
        }
        if (i > OverlayRoot_count(root))
            i = OverlayRoot_count(root);
    }

    return pruned;
}

bool OverlayRoot_isScrimPanel(const OverlayRoot *root, const Panel *panel)
{
    if (!root || !panel)
        return false;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.scrim == panel)
            return true;
    }
    return false;
}

fn OverlayRoot_onResolveLayout(OverlayRoot *root, Rect resolvedRect)
{
    if (!root)
        return;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.scrim) {
            (Panel_setSize)(entry.scrim, resolvedRect.width, resolvedRect.height);
            (Panel_setLocation)(entry.scrim, 0.0f, 0.0f);
        }
    }
}
