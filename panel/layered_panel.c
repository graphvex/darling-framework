/** darling/panel/layered_panel.c -- z-ordered layer container inheriting Panel. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

#define LAYERED_DEFAULT_CAP 8u

_Static_assert(offsetof(LayeredPanel, base) == 0, "LayeredPanel must inherit Panel at offset 0");

;;INHERITS("Panel")
;;DEFINITION
/**
 * Overlapping z-ordered container inheriting Panel at offset 0. Child Panels
 * share the same coordinate space and render in ascending zIndex order so
 * higher layers draw on top and win topmost pointer hit-testing.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LayeredPanel (panel/layered_panel.c)
 * ============================================================================
 * Z-ordered stacking container for overlays, HUDs, modals, and composite views.
 *
 * --CONSTRUCTORS-------------------------
 * public   LayeredPanel(...)              0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   LayeredPanel_addLayer          adds a child Panel at an explicit zIndex
 * public   LayeredPanel_setLayerZ         updates a layer's zIndex and re-sorts
 * public   LayeredPanel_bringToFront      moves a layer above the current maximum z
 * public   LayeredPanel_sendToBack        moves a layer below the current minimum z
 * public   LayeredPanel_destroy           destroys detached LayeredPanel
 *
 * --GETTERS------------------------------
 * public   LayeredPanel_panel             returns base Panel pointer
 * public   LayeredPanel_layerCount        number of stacked layers
 * public   LayeredPanel_layerAt           layer Panel by sorted index
 * public   LayeredPanel_layerZ            zIndex of a mounted layer
 * ============================================================================
 */

;;LAYERS
/**
 * <layer N (highest zIndex)>
 * <layer ...>
 * <layer 0 (lowest zIndex)>
 * <panel>
 */

;;GETTER
static Panel *LayeredPanel_baseMut(LayeredPanel *lp)
{
    if (!lp)
        return nullptr;

    return (Panel*) &(*lp).base;
}

;;GETTER
static const Panel *LayeredPanel_baseConst(const LayeredPanel *lp)
{
    if (!lp)
        return nullptr;

    return (Panel*) &(*lp).base;
}

;;GETTER
static LayeredSlot *LayeredPanel_slotsField(const LayeredPanel *lp)
{
    if (!lp)
        return nullptr;

    return (*lp).slots;
}

;;SETTER
static fn LayeredPanel_setSlotsField(LayeredPanel *lp, LayeredSlot *s)
{
    if (!lp)
        return;

    (*lp).slots = s;
}

;;GETTER
static u32 LayeredPanel_countField(const LayeredPanel *lp)
{
    if (!lp)
        return 0u;

    return (*lp).count;
}

;;SETTER
static fn LayeredPanel_setCountField(LayeredPanel *lp, u32 n)
{
    if (!lp)
        return;

    (*lp).count = n;
}

;;GETTER
static u32 LayeredPanel_capField(const LayeredPanel *lp)
{
    if (!lp)
        return 0u;

    return (*lp).capacity;
}

;;SETTER
static fn LayeredPanel_setCapField(LayeredPanel *lp, u32 n)
{
    if (!lp)
        return;

    (*lp).capacity = n;
}

static bool layeredGrow(LayeredPanel *lp, u32 needed)
{
    u32 cap = LayeredPanel_capField(lp);
    if (needed <= cap)
        return true;

    u32 nextCap = cap > 0u ? cap * 2u : LAYERED_DEFAULT_CAP;
    while (nextCap < needed)
        nextCap *= 2u;

    LayeredSlot *grown = (LayeredSlot*) MemoryArena_realloc(
        Darling_arena(), LayeredPanel_slotsField(lp), (bytes) nextCap * sizeof(LayeredSlot));
    if (!grown)
        return false;

    LayeredPanel_setSlotsField(lp, grown);
    LayeredPanel_setCapField(lp, nextCap);
    return true;
}

static fn layeredSortSlots(LayeredPanel *lp)
{
    LayeredSlot *slots = LayeredPanel_slotsField(lp);
    u32 count = LayeredPanel_countField(lp);
    for (u32 i = 1u; i < count; i++) {
        LayeredSlot key = slots[i];
        u32 j = i;
        while (j > 0u && slots[j - 1u].zIndex > key.zIndex) {
            slots[j] = slots[j - 1u];
            j--;
        }
        slots[j] = key;
    }

    Panel *root = LayeredPanel_baseMut(lp);
    for (u32 i = 0u; i < count; i++) {
        Panel_setZ(slots[i].panel, slots[i].zIndex);
        (discard) Panel_reorderChild(root, slots[i].panel, (i32) i);
    }
}

/**
 * Releases the internal LayeredSlot array during Panel_destroy.
 * @param layered target LayeredPanel
 */
fn LayeredPanel_onCleanup(LayeredPanel *layered)
{
    if (!layered)
        return;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    if (slots) {
        MemoryArena_free(Darling_arena(), slots);
        LayeredPanel_setSlotsField(layered, nullptr);
    }
    LayeredPanel_setCountField(layered, 0u);
    LayeredPanel_setCapField(layered, 0u);
}

static LayeredPanel *LayeredPanel_init(f32 width, f32 height)
{
    LayeredPanel *lp = (LayeredPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LayeredPanel));
    if (!lp)
        return nullptr;

    memset(lp, 0, sizeof(LayeredPanel));
    Panel *root = LayeredPanel_baseMut(lp);
    if (!ContentPanel_initBase((ContentPanel*) root, width, height, PanelHandler_fromLayered(lp))) {
        MemoryArena_free(Darling_arena(), lp);
        return nullptr;
    }

    Panel_setBackground(root, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setClipsChildren(root, true);
    return lp;
}

;;CONSTRUCTOR
LayeredPanel *LayeredPanel_0()
{
    return LayeredPanel_init(300.0f, 200.0f);
}

;;CONSTRUCTOR
LayeredPanel *LayeredPanel_2(f32 width, f32 height)
{
    return LayeredPanel_init(width, height);
}

;;DECONSTRUCT
fn LayeredPanel_destroy(LayeredPanel *layered)
{
    if (!layered)
        return;

    Panel *root = LayeredPanel_baseMut(layered);
    if (!Panel_parent(root) && !Panel_isOwnedByFrame(root))
        Panel_destroy(root);
}

Panel *LayeredPanel_panel(const LayeredPanel *layered)
{
    return (Panel*) LayeredPanel_baseConst(layered);
}

bool LayeredPanel_add(LayeredPanel *layered, Panel *layer)
{
    return LayeredPanel_addLayer(layered, layer, 0);
}

bool LayeredPanel_addLayer(LayeredPanel *layered, Panel *layer, i32 zIndex)
{
    if (!layered || !layer)
        return false;

    u32 count = LayeredPanel_countField(layered);
    if (!layeredGrow(layered, count + 1u))
        return false;

    if (!Panel_add(LayeredPanel_baseMut(layered), layer))
        return false;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    slots[count].panel = layer;
    slots[count].zIndex = zIndex;
    slots[count]._pad = 0u;
    LayeredPanel_setCountField(layered, count + 1u);
    layeredSortSlots(layered);
    return true;
}

bool LayeredPanel_remove(LayeredPanel *layered, Panel *layer)
{
    if (!layered || !layer)
        return false;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    u32 count = LayeredPanel_countField(layered);
    for (u32 i = 0u; i < count; i++) {
        if (slots[i].panel == layer) {
            for (u32 j = i; j + 1u < count; j++)
                slots[j] = slots[j + 1u];

            LayeredPanel_setCountField(layered, count - 1u);
            (discard) Panel_remove(LayeredPanel_baseMut(layered), layer);
            layeredSortSlots(layered);
            return true;
        }
    }
    return false;
}

bool LayeredPanel_setLayerZ(LayeredPanel *layered, Panel *layer, i32 zIndex)
{
    if (!layered || !layer)
        return false;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    u32 count = LayeredPanel_countField(layered);
    for (u32 i = 0u; i < count; i++) {
        if (slots[i].panel == layer) {
            slots[i].zIndex = zIndex;
            layeredSortSlots(layered);
            return true;
        }
    }

    return false;
}

bool LayeredPanel_bringToFront(LayeredPanel *layered, Panel *layer)
{
    if (!layered || !layer)
        return false;

    u32 count = LayeredPanel_countField(layered);
    if (count == 0u)
        return false;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    i32 maxZ = slots[count - 1u].zIndex;
    return LayeredPanel_setLayerZ(layered, layer, maxZ + 1);
}

bool LayeredPanel_sendToBack(LayeredPanel *layered, Panel *layer)
{
    if (!layered || !layer)
        return false;

    u32 count = LayeredPanel_countField(layered);
    if (count == 0u)
        return false;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    i32 minZ = slots[0].zIndex;
    return LayeredPanel_setLayerZ(layered, layer, minZ - 1);
}

u32 LayeredPanel_layerCount(const LayeredPanel *layered)
{
    return LayeredPanel_countField(layered);
}

Panel *LayeredPanel_layerAt(const LayeredPanel *layered, u32 index)
{
    if (!layered || index >= LayeredPanel_countField(layered))
        return nullptr;

    return LayeredPanel_slotsField(layered)[index].panel;
}

i32 LayeredPanel_layerZ(const LayeredPanel *layered, const Panel *layer)
{
    if (!layered || !layer)
        return 0;

    LayeredSlot *slots = LayeredPanel_slotsField(layered);
    u32 count = LayeredPanel_countField(layered);
    for (u32 i = 0u; i < count; i++) {
        if (slots[i].panel == layer)
            return slots[i].zIndex;
    }

    return 0;
}
