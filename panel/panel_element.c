/**
 * panel/panel_element.c -- LeafPanel and ContentPanel element subclasses
 * inheriting Panel at offset 0.
 */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

_Static_assert(offsetof(LeafPanelData, base) == 0, "LeafPanel must inherit Panel at offset 0");
_Static_assert(offsetof(ContentPanelData, base) == 0, "ContentPanel must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: LeafPanel & ContentPanel (darling/panel/panel_element.c)
 * ============================================================================
 * Splits darling's panel hierarchy cleanly at the root:
 *   - LeafPanel    : embeds Panel at offset 0 with leafId and zero child array.
 *                    Refuses child additions so leaf widgets (Button, SvgPanel,
 *                    ScenePanel, etc.) stay lean and never recurse children.
 *   - ContentPanel : embeds Panel at offset 0 and owns the growable children[]
 *                    array used by all container panels (SplitPanel,
 *                    ScrollPanel, FlexPanel, GridPanel, LayeredPanel, etc.).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: LeafPanel, ContentPanel (panel/panel_element.c)
 * ============================================================================
 * Element hierarchy constructors, child-tree mutators, and class queries.
 *
 * --FIELDS-------------------------------
 * public   Panel    base                 embedded Panel at offset 0
 * private  u32      leafId               LeafPanel identity tag
 * private  Panel *children             ContentPanel owned child pointer array
 * private  i32      childCount/childCap  ContentPanel child count and capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   LeafPanel_0 / LeafPanel_2     allocates LeafPanel on Darling_arena
 * public   ContentPanel_0 / ContentPanel_2 allocates ContentPanel on Darling_arena
 * public   LeafPanel_initBase            in-place LeafPanel initializer
 * public   ContentPanel_initBase         in-place ContentPanel initializer
 *
 * --FUNCTIONS----------------------------
 * public   LeafPanel_destroy             destroys detached LeafPanel  public   ContentPanel_destroy          destroys detached ContentPanel  public   ContentPanel_add/remove       mounts or detaches child Panels
 * public   ContentPanel_clearChildren    destroys all mounted children
 * public   ContentPanel_reorderChild     reorders a mounted child in place
 * public   ContentPanel_destroyChildren  internal teardown for Panel_destroy
 *
 * --GETTERS------------------------------
 * public   Panel_class / isContent / isLeaf runtime class checks
 * public   LeafPanel_panel / leafId      base Panel and leaf identity
 * public   ContentPanel_panel            base Panel pointer
 * public   ContentPanel_childCount/child child count and indexed lookup
 *
 * --SETTERS------------------------------
 * public   LeafPanel_setLeafId           sets leaf identity tag
 * ============================================================================
 */

;;GETTER
static PanelClass Panel_classField(Panel p)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return PANEL_CLASS_LEAF;

    return (*_d).panelClass;
}

;;SETTER
static fn Panel_setClassField(Panel p, PanelClass cls)
{
    PanelData *_d = p.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).panelClass = cls;
}

;;GETTER
static Panel LeafPanel_baseMut(LeafPanel lp)
{
    LeafPanelData *_d = lp.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*_d).base;
    return out;
}

;;GETTER
static Panel LeafPanel_baseConst(LeafPanel lp)
{
    LeafPanelData *_d = lp.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*_d).base;
    return out;
}

;;GETTER
static u32 LeafPanel_leafIdField(LeafPanel lp)
{
    LeafPanelData *_d = lp.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).leafId;
}

;;SETTER
static fn LeafPanel_setLeafIdField(LeafPanel lp, u32 id)
{
    LeafPanelData *_d = lp.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).leafId = id;
}

;;GETTER
static Panel ContentPanel_baseMut(ContentPanel cp)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*_d).base;
    return out;
}

;;GETTER
static Panel ContentPanel_baseConst(ContentPanel cp)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    out.pointer = &(*_d).base;
    return out;
}

;;GETTER
static Panel *ContentPanel_childrenField(ContentPanel cp)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).children;
}

;;SETTER
static fn ContentPanel_setChildrenField(ContentPanel cp, Panel *kids)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).children = kids;
}

;;GETTER
static i32 ContentPanel_childCountField(ContentPanel cp)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return 0;

    return (*_d).childCount;
}

;;SETTER
static fn ContentPanel_setChildCountField(ContentPanel cp, i32 count)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).childCount = count;
}

;;GETTER
static i32 ContentPanel_childCapField(ContentPanel cp)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return 0;

    return (*_d).childCap;
}

;;SETTER
static fn ContentPanel_setChildCapField(ContentPanel cp, i32 cap)
{
    ContentPanelData *_d = cp.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).childCap = cap;
}

/**
 * Returns the PanelClass (PANEL_CLASS_CONTENT or PANEL_CLASS_LEAF) of panel.
 * @param panel target Panel  @return PanelClass discriminant
 */
PanelClass Panel_class(Panel panel)
{
    return Panel_classField(panel);
}

/**
 * Reports whether panel is a ContentPanel capable of holding child Panels.
 * @param panel target Panel  @return true when panel is a ContentPanel
 */
bool Panel_isContent(Panel panel)
{
    if (!panel.pointer)
        return false;

    return Panel_classField(panel) == PANEL_CLASS_CONTENT;
}

/**
 * Reports whether panel is a LeafPanel with no child Panel array.
 * @param panel target Panel  @return true when panel is a LeafPanel
 */
bool Panel_isLeaf(Panel panel)
{
    if (!panel.pointer)
        return false;

    return Panel_classField(panel) == PANEL_CLASS_LEAF;
}

/**
 * Initializes an embedded LeafPanel base in place with PANEL_CLASS_LEAF.
 * @param lp      target LeafPanel storage
 * @param width   initial authored width
 * @param height  initial authored height
 * @param handler typed PanelHandler discriminant
 * @return true on success
 */
bool LeafPanel_initBase(LeafPanel lp, f32 width, f32 height, PanelHandler handler)
{
    if (!lp.pointer)
        return false;

    memset(lp.pointer, 0, sizeof(LeafPanelData));
    Panel base = LeafPanel_baseMut(lp);
    if (!Panel_initBase(base, width, height, handler))
        return false;

    Panel_setClassField(base, PANEL_CLASS_LEAF);
    LeafPanel_setLeafIdField(lp, 0u);
    return true;
}

/**
 * Initializes an embedded ContentPanel base in place with PANEL_CLASS_CONTENT.
 * @param cp      target ContentPanel storage
 * @param width   initial authored width
 * @param height  initial authored height
 * @param handler typed PanelHandler discriminant
 * @return true on success
 */
bool ContentPanel_initBase(ContentPanel cp, f32 width, f32 height, PanelHandler handler)
{
    if (!cp.pointer)
        return false;

    memset(cp.pointer, 0, sizeof(ContentPanelData));
    Panel base = ContentPanel_baseMut(cp);
    if (!Panel_initBase(base, width, height, handler))
        return false;

    Panel_setClassField(base, PANEL_CLASS_CONTENT);
    ContentPanel_setChildrenField(cp, nullptr);
    ContentPanel_setChildCountField(cp, 0);
    ContentPanel_setChildCapField(cp, 0);
    return true;
}

static LeafPanel LeafPanel_init(f32 width, f32 height)
{
    LeafPanelData *_ld = (LeafPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(LeafPanelData));
    LeafPanel lp = LeafPanel_zero();
    lp.id = TYPE_BYTE_ARRAY;
    lp.pointer = _ld;
    if (!lp.pointer)
        return LeafPanel_zero();

    if (!LeafPanel_initBase(lp, width, height, PanelHandler_fromLeaf(lp))) {
        MemoryArena_free(Darling_arena(), lp.pointer);
        return LeafPanel_zero();
    }
    return lp;
}

;;CONSTRUCTOR
LeafPanel LeafPanel_0()
{
    return LeafPanel_init(0.0f, 0.0f);
}

;;CONSTRUCTOR
LeafPanel LeafPanel_2(f32 width, f32 height)
{
    return LeafPanel_init(width, height);
}

;;DECONSTRUCT
fn LeafPanel_destroy(LeafPanel *leaf)
{
    if (!leaf)
        return;

    Panel base = LeafPanel_baseMut(*leaf);
    if (!Panel_parent(base).pointer && !Panel_isOwnedByFrame(base))
        Panel_destroy(&base);
}

Panel LeafPanel_panel(LeafPanel leaf)
{
    return (Panel ) LeafPanel_baseConst(leaf);
}

u32 LeafPanel_leafId(LeafPanel leaf)
{
    return LeafPanel_leafIdField(leaf);
}

fn LeafPanel_setLeafId(LeafPanel leaf, u32 leafId)
{
    LeafPanel_setLeafIdField(leaf, leafId);
}

static ContentPanel ContentPanel_init(f32 width, f32 height)
{
    ContentPanelData *_cd = (ContentPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(ContentPanelData));
    ContentPanel cp = ContentPanel_zero();
    cp.id = TYPE_BYTE_ARRAY;
    cp.pointer = _cd;
    if (!cp.pointer)
        return ContentPanel_zero();

    if (!ContentPanel_initBase(cp, width, height, PanelHandler_fromContent(cp))) {
        MemoryArena_free(Darling_arena(), cp.pointer);
        return ContentPanel_zero();
    }
    return cp;
}

;;CONSTRUCTOR
ContentPanel ContentPanel_0()
{
    return ContentPanel_init(0.0f, 0.0f);
}

;;CONSTRUCTOR
ContentPanel ContentPanel_2(f32 width, f32 height)
{
    return ContentPanel_init(width, height);
}

;;DECONSTRUCT
fn ContentPanel_destroy(ContentPanel *content)
{
    if (!content)
        return;

    Panel base = ContentPanel_baseMut(*content);
    if (!Panel_parent(base).pointer && !Panel_isOwnedByFrame(base))
        Panel_destroy(&base);
}

Panel ContentPanel_panel(ContentPanel content)
{
    return (Panel ) ContentPanel_baseConst(content);
}

/**
 * Mounts child into a ContentPanel's growable child list.
 * @param parent target ContentPanel  @param child  child Panel to mount
 * @return true on success, false on null/self/allocation failure
 */
bool ContentPanel_addPanel(ContentPanel parent, Panel child)
{
    if (!parent.pointer || !child.pointer)
        return false;

    Panel parentBase = ContentPanel_baseMut(parent);
    if (parentBase.pointer == child.pointer || !Panel_isContent(parentBase))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    i32 cap = ContentPanel_childCapField(parent);
    if (n == cap) {
        i32 nextCap = cap > 0 ? cap * 2 : 4;
        Panel *grown = (Panel*) MemoryArena_realloc(
            Darling_arena(), ContentPanel_childrenField(parent), (bytes) nextCap * sizeof(Panel));
        if (!grown)
            return false;

        ContentPanel_setChildrenField(parent, grown);
        ContentPanel_setChildCapField(parent, nextCap);
    }

    ContentPanel_childrenField(parent)[n] = child;
    ContentPanel_setChildCountField(parent, n + 1);
    ContentPanel_setParentLink(child, parentBase);
    return true;
}

/**
 * Detaches child from a ContentPanel without destroying it.
 * @param parent owning ContentPanel  @param child  child Panel to detach
 * @return true if child was found and detached
 */
bool ContentPanel_removePanel(ContentPanel parent, Panel child)
{
    if (!parent.pointer || !child.pointer || !Panel_isContent(ContentPanel_baseConst(parent)))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    Panel *kids = ContentPanel_childrenField(parent);
    for (i32 i = 0; i < n; i++) {
        if (kids[i].pointer == child.pointer) {
            for (i32 j = i; j < n - 1; j++)
                kids[j] = kids[j + 1];

            ContentPanel_setChildCountField(parent, n - 1);
            ContentPanel_setParentLink(child, Panel_zero());
            return true;
        }
    }
    return false;
}

/**
 * Destroys all mounted children of parent and resets childCount to 0.
 * @param parent target ContentPanel
 */
fn ContentPanel_clearChildren(ContentPanel parent)
{
    if (!parent.pointer || !Panel_isContent(ContentPanel_baseConst(parent)))
        return;

    i32 n = ContentPanel_childCountField(parent);
    Panel *kids = ContentPanel_childrenField(parent);
    for (i32 i = 0; i < n; i++) {
        ContentPanel_setParentLink(kids[i], Panel_zero());
        Panel_destroy(&kids[i]);
    }
    ContentPanel_setChildCountField(parent, 0);
}

/**
 * Destroys all children and frees the child pointer array during Panel_destroy.
 * @param cp target ContentPanel being torn down
 */
fn ContentPanel_destroyChildren(ContentPanel cp)
{
    if (!cp.pointer)
        return;

    i32 n = ContentPanel_childCountField(cp);
    Panel *kids = ContentPanel_childrenField(cp);
    for (i32 i = 0; i < n; i++) {
        ContentPanel_setParentLink(kids[i], Panel_zero());
        Panel_destroy(&kids[i]);
    }
    if (kids)
        MemoryArena_free(Darling_arena(), kids);

    ContentPanel_setChildrenField(cp, nullptr);
    ContentPanel_setChildCountField(cp, 0);
    ContentPanel_setChildCapField(cp, 0);
}

/**
 * Moves a mounted child to newIndex within parent's child list.
 * @param parent   owning ContentPanel  @param child    child Panel to move
 * @param newIndex clamped target index
 * @return true if child was found and reordered
 */
bool ContentPanel_reorderChild(ContentPanel parent, Panel child, i32 newIndex)
{
    if (!parent.pointer || !child.pointer || !Panel_isContent(ContentPanel_baseConst(parent)))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    if (n <= 0)
        return false;

    Panel *kids = ContentPanel_childrenField(parent);
    i32 cur = -1;
    for (i32 i = 0; i < n; i++) {
        if (kids[i].pointer == child.pointer) {
            cur = i;
            break;
        }
    }
    if (cur < 0)
        return false;

    if (newIndex < 0)
        newIndex = 0;

    if (newIndex >= n)
        newIndex = n - 1;

    if (cur == newIndex)
        return true;

    if (cur < newIndex) {
        for (i32 i = cur; i < newIndex; i++)
            kids[i] = kids[i + 1];
    } else {
        for (i32 i = cur; i > newIndex; i--)
            kids[i] = kids[i - 1];
    }
    kids[newIndex] = child;
    return true;
}

i32 ContentPanel_childCount(ContentPanel parent)
{
    if (!parent.pointer || !Panel_isContent(ContentPanel_baseConst(parent)))
        return 0;

    return ContentPanel_childCountField(parent);
}

Panel ContentPanel_child(ContentPanel parent, i32 index)
{
    if (!parent.pointer || !Panel_isContent(ContentPanel_baseConst(parent)))
        return Panel_zero();

    if (index < 0 || index >= ContentPanel_childCountField(parent))
        return Panel_zero();

    return ContentPanel_childrenField(parent)[index];
}
