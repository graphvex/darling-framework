#include "vex.h"
#include "re/type/re_type.h"
#include "overlay/overlay_root_internal.h"
#include "nio/darling_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: OverlayRoot ============================================================================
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
Panel OverlayRoot_panel(OverlayRoot root)
{
    OverlayRootData *d = root.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = root.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
u32 OverlayRoot_count(OverlayRoot root)
{
    OverlayRootData *d = root.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).count;
}

;;SETTER
static fn OverlayRoot_setCountField(OverlayRoot root, u32 count)
{
    OverlayRootData *d = root.pointer;
    if (d && d != FREED)
        (*d).count = count;
}

;;GETTER
static OverlayEntry OverlayRoot_entryAt(OverlayRoot root, u32 index)
{
    OverlayRootData *d = root.pointer;
    OverlayEntry empty;
    memset(&empty, 0, sizeof(OverlayEntry));
    if (!d || d == FREED || index >= OVERLAY_MAX_ENTRIES)
        return empty;

    return (*d).entries[index];
}

;;SETTER
static fn OverlayRoot_setEntryAt(OverlayRoot root, u32 index, OverlayEntry entry)
{
    OverlayRootData *d = root.pointer;
    if (root.pointer && index < OVERLAY_MAX_ENTRIES)
        (*d).entries[index] = entry;
}

;;CONSTRUCTOR
OverlayRoot OverlayRoot_2(f32 width, f32 height)
{
    OverlayRootData *d = (OverlayRootData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(OverlayRootData));
    if (!d)
        return OverlayRoot_zero();

    memset(d, 0, sizeof(OverlayRootData));
    OverlayRoot root = OverlayRoot_zero();
    root.id = TYPE_BYTE_ARRAY;
    root.pointer = d;
    Panel base = OverlayRoot_panel(root);
    PanelHandler handler = { base, root.pointer, PANEL_KIND_OVERLAY };
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), width, height, handler)) {
        MemoryArena_free(Darling_arena(), root.pointer);
        return OverlayRoot_zero();
    }

    (Panel_setPointerEvents)(base, PANEL_POINTER_NONE);
    (Panel_setClipsChildren)(base, false);
    Panel_setTopMaximumLayer(base);
    return root;
}

;;CONSTRUCTOR
OverlayRoot OverlayRoot_0()
{
    return OverlayRoot_2(800.0f, 600.0f);
}

;;DECONSTRUCT
fn OverlayRoot_destroy(OverlayRoot *root)
{
    if (!root)
        return;

    OverlayRoot_clear(*root);
    Panel _dp = OverlayRoot_panel(*root);
    Panel_destroy(&_dp);
}

bool OverlayRoot_pushRaw(OverlayRoot root, Panel content, bool modal,
                         bool dismissOnOutsideClick, u32 scrimRGBA,
                         OverlayDismissFn onDismiss, any userdata)
{
    if (!root.pointer || !content.pointer)
        return false;

    u32 count = OverlayRoot_count(root);
    if (count >= OVERLAY_MAX_ENTRIES)
        return false;

    for (u32 i = 0u; i < count; i++) {
        OverlayEntry existing = OverlayRoot_entryAt(root, i);
        if (existing.content.pointer == content.pointer)
            return true;
    }

    Panel base = OverlayRoot_panel(root);
    Panel scrim = Panel_zero();
    if (modal || (scrimRGBA & 0xFFu) != 0u) {
        scrim = Panel(Panel_width(base), Panel_height(base));
        if (!scrim.pointer)
            return false;

        (Panel_setBackground)(scrim, scrimRGBA);
        (Panel_setPointerEvents)(scrim, modal ? PANEL_POINTER_AUTO : PANEL_POINTER_NONE);
        Panel_setTopMaximumLayer(scrim);
        if (!(Panel_add)(base, scrim)) {
            Panel_destroy(&scrim);
            return false;
        }
    }

    Panel_setTopMaximumLayer(content);
    if (!(Panel_add)(base, content)) {
        if (scrim.pointer) {
            (Panel_remove)(base, scrim);
            Panel_destroy(&scrim);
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

bool OverlayRoot_removeRaw(OverlayRoot root, Panel content)
{
    if (!root.pointer || !content.pointer)
        return false;

    u32 count = OverlayRoot_count(root);
    Panel base = OverlayRoot_panel(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.content.pointer != content.pointer)
            continue;

        (Panel_remove)(base, content);
        if (entry.scrim.pointer) {
            (Panel_remove)(base, entry.scrim);
            Panel_destroy(&entry.scrim);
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

fn OverlayRoot_clear(OverlayRoot root)
{
    if (!root.pointer)
        return;

    while (OverlayRoot_count(root) > 0u) {
        u32 idx = OverlayRoot_count(root) - 1u;
        OverlayEntry entry = OverlayRoot_entryAt(root, idx);
        if (!entry.content.pointer)
            break;

        (discard) OverlayRoot_removeRaw(root, entry.content);
    }
}

bool OverlayRoot_hasModal(OverlayRoot root)
{
    if (!root.pointer)
        return false;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.modal)
            return true;
    }
    return false;
}

bool OverlayRoot_topDismissOnOutside(OverlayRoot root)
{
    if (!root.pointer)
        return false;

    u32 count = OverlayRoot_count(root);
    if (count == 0u)
        return false;

    OverlayEntry entry = OverlayRoot_entryAt(root, count - 1u);
    return entry.dismissOnOutsideClick;
}

fn OverlayRoot_dismissTop(OverlayRoot root)
{
    if (!root.pointer)
        return;

    u32 count = OverlayRoot_count(root);
    if (count == 0u)
        return;

    OverlayEntry top = OverlayRoot_entryAt(root, count - 1u);
    if (!top.dismissOnOutsideClick || !top.content.pointer)
        return;

    Panel content = top.content;
    OverlayDismissFn cb = top.onDismiss;
    any ud = top.userdata;
    (discard) OverlayRoot_removeRaw(root, content);
    if (cb)
        cb(root, content, ud);
}

fn OverlayRoot_setEntryOwner(OverlayRoot root, Panel content, Panel owner)
{
    if (!root.pointer || !content.pointer)
        return;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.content.pointer == content.pointer) {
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
static bool overlayOwnerIsVisibleInRoots(Panel owner, Panel const *roots, i32 rootCount)
{
    if (!owner.pointer || !roots || rootCount <= 0)
        return false;

    if (Memory_isFreed(owner.pointer) || Memory_arenaFor(owner.pointer) == nullptr)
        return false;

    Panel cur = owner;
    Panel top = owner;
    for (u32 depth = 0u; depth < 128u && cur.pointer != nullptr; depth++) {
        if (Memory_isFreed(cur.pointer) || Memory_arenaFor(cur.pointer) == nullptr)
            return false;

        if (!Panel_isVisible(cur))
            return false;

        top = cur;
        cur = Panel_parent(cur);
    }

    if (cur.pointer != nullptr)
        return false;

    for (i32 i = 0; i < rootCount; i++) {
        if (roots[i].pointer == top.pointer)
            return true;
    }

    return false;
}

bool OverlayRoot_pruneHiddenOwners(OverlayRoot root, Panel const *roots, i32 rootCount)
{
    if (!root.pointer)
        return false;

    bool pruned = false;
    u32 i = OverlayRoot_count(root);
    while (i > 0u) {
        i = i - 1u;
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (!entry.owner.pointer || !entry.content.pointer)
            continue;

        if (overlayOwnerIsVisibleInRoots(entry.owner, roots, rootCount))
            continue;

        Panel content = entry.content;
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

bool OverlayRoot_isScrimPanel(OverlayRoot root, Panel panel)
{
    if (!root.pointer || !panel.pointer)
        return false;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.scrim.pointer == panel.pointer)
            return true;
    }
    return false;
}

fn OverlayRoot_onResolveLayout(OverlayRoot root, Rect resolvedRect)
{
    if (!root.pointer)
        return;

    u32 count = OverlayRoot_count(root);
    for (u32 i = 0u; i < count; i++) {
        OverlayEntry entry = OverlayRoot_entryAt(root, i);
        if (entry.scrim.pointer) {
            (Panel_setSize)(entry.scrim, resolvedRect.width, resolvedRect.height);
            (Panel_setLocation)(entry.scrim, 0.0f, 0.0f);
        }
    }
}
