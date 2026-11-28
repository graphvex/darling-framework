/**
 * panel/panel_element.c -- LeafPanel and ContentPanel element subclasses
 * inheriting Panel at offset 0.
 */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/panel_element.h"
#include "nio/darling_memory.h"

#include <string.h>

_Static_assert(offsetof(LeafPanel, base) == 0, "LeafPanel must inherit Panel at offset 0");
_Static_assert(offsetof(ContentPanel, base) == 0, "ContentPanel must inherit Panel at offset 0");

;;INHERITS("Panel")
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
 * private  Panel  **children             ContentPanel owned child pointer array
 * private  i32      childCount/childCap  ContentPanel child count and capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   LeafPanel_0 / LeafPanel_2     allocates LeafPanel on Darling_arena
 * public   ContentPanel_0 / ContentPanel_2 allocates ContentPanel on Darling_arena
 * public   LeafPanel_initBase            in-place LeafPanel initializer
 * public   ContentPanel_initBase         in-place ContentPanel initializer
 *
 * --FUNCTIONS----------------------------
 * public   LeafPanel_destroy             destroys detached LeafPanel
 * public   ContentPanel_destroy          destroys detached ContentPanel
 * public   ContentPanel_add/remove       mounts or detaches child Panels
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
static PanelClass Panel_classField(const Panel *p)
{
    if (!p)
        return PANEL_CLASS_LEAF;

    return (*p).panelClass;
}

;;SETTER
static fn Panel_setClassField(Panel *p, PanelClass cls)
{
    if (!p)
        return;

    (*p).panelClass = cls;
}

;;GETTER
static Panel *LeafPanel_baseMut(LeafPanel *lp)
{
    if (!lp)
        return nullptr;

    return &(*lp).base;
}

;;GETTER
static const Panel *LeafPanel_baseConst(const LeafPanel *lp)
{
    if (!lp)
        return nullptr;

    return &(*lp).base;
}

;;GETTER
static u32 LeafPanel_leafIdField(const LeafPanel *lp)
{
    if (!lp)
        return 0u;

    return (*lp).leafId;
}

;;SETTER
static fn LeafPanel_setLeafIdField(LeafPanel *lp, u32 id)
{
    if (!lp)
        return;

    (*lp).leafId = id;
}

;;GETTER
static Panel *ContentPanel_baseMut(ContentPanel *cp)
{
    if (!cp)
        return nullptr;

    return &(*cp).base;
}

;;GETTER
static const Panel *ContentPanel_baseConst(const ContentPanel *cp)
{
    if (!cp)
        return nullptr;

    return &(*cp).base;
}

;;GETTER
static Panel **ContentPanel_childrenField(const ContentPanel *cp)
{
    if (!cp)
        return nullptr;

    return (*cp).children;
}

;;SETTER
static fn ContentPanel_setChildrenField(ContentPanel *cp, Panel **kids)
{
    if (!cp)
        return;

    (*cp).children = kids;
}

;;GETTER
static i32 ContentPanel_childCountField(const ContentPanel *cp)
{
    if (!cp)
        return 0;

    return (*cp).childCount;
}

;;SETTER
static fn ContentPanel_setChildCountField(ContentPanel *cp, i32 count)
{
    if (!cp)
        return;

    (*cp).childCount = count;
}

;;GETTER
static i32 ContentPanel_childCapField(const ContentPanel *cp)
{
    if (!cp)
        return 0;

    return (*cp).childCap;
}

;;SETTER
static fn ContentPanel_setChildCapField(ContentPanel *cp, i32 cap)
{
    if (!cp)
        return;

    (*cp).childCap = cap;
}

/**
 * Returns the PanelClass (PANEL_CLASS_CONTENT or PANEL_CLASS_LEAF) of panel.
 * @param panel target Panel
 * @return PanelClass discriminant
 */
PanelClass Panel_class(const Panel *panel)
{
    return Panel_classField(panel);
}

/**
 * Reports whether panel is a ContentPanel capable of holding child Panels.
 * @param panel target Panel
 * @return true when panel is a ContentPanel
 */
bool Panel_isContent(const Panel *panel)
{
    if (!panel)
        return false;

    return Panel_classField(panel) == PANEL_CLASS_CONTENT;
}

/**
 * Reports whether panel is a LeafPanel with no child Panel array.
 * @param panel target Panel
 * @return true when panel is a LeafPanel
 */
bool Panel_isLeaf(const Panel *panel)
{
    if (!panel)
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
bool LeafPanel_initBase(LeafPanel *lp, f32 width, f32 height, PanelHandler handler)
{
    if (!lp)
        return false;

    memset(lp, 0, sizeof(LeafPanel));
    Panel *base = LeafPanel_baseMut(lp);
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
bool ContentPanel_initBase(ContentPanel *cp, f32 width, f32 height, PanelHandler handler)
{
    if (!cp)
        return false;

    memset(cp, 0, sizeof(ContentPanel));
    Panel *base = ContentPanel_baseMut(cp);
    if (!Panel_initBase(base, width, height, handler))
        return false;

    Panel_setClassField(base, PANEL_CLASS_CONTENT);
    ContentPanel_setChildrenField(cp, nullptr);
    ContentPanel_setChildCountField(cp, 0);
    ContentPanel_setChildCapField(cp, 0);
    return true;
}

static LeafPanel *LeafPanel_init(f32 width, f32 height)
{
    LeafPanel *lp = (LeafPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(LeafPanel));
    if (!lp)
        return nullptr;

    if (!LeafPanel_initBase(lp, width, height, PanelHandler_fromLeaf(lp))) {
        MemoryArena_free(Darling_arena(), lp);
        return nullptr;
    }
    return lp;
}

;;CONSTRUCTOR
LeafPanel *LeafPanel_0()
{
    return LeafPanel_init(0.0f, 0.0f);
}

;;CONSTRUCTOR
LeafPanel *LeafPanel_2(f32 width, f32 height)
{
    return LeafPanel_init(width, height);
}

;;DECONSTRUCT
fn LeafPanel_destroy(LeafPanel *leaf)
{
    if (!leaf)
        return;

    Panel *base = LeafPanel_baseMut(leaf);
    if (!Panel_parent(base) && !Panel_isOwnedByFrame(base))
        Panel_destroy(base);
}

Panel *LeafPanel_panel(const LeafPanel *leaf)
{
    return (Panel*) LeafPanel_baseConst(leaf);
}

u32 LeafPanel_leafId(const LeafPanel *leaf)
{
    return LeafPanel_leafIdField(leaf);
}

fn LeafPanel_setLeafId(LeafPanel *leaf, u32 leafId)
{
    LeafPanel_setLeafIdField(leaf, leafId);
}

static ContentPanel *ContentPanel_init(f32 width, f32 height)
{
    ContentPanel *cp = (ContentPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(ContentPanel));
    if (!cp)
        return nullptr;

    if (!ContentPanel_initBase(cp, width, height, PanelHandler_fromContent(cp))) {
        MemoryArena_free(Darling_arena(), cp);
        return nullptr;
    }
    return cp;
}

;;CONSTRUCTOR
ContentPanel *ContentPanel_0()
{
    return ContentPanel_init(0.0f, 0.0f);
}

;;CONSTRUCTOR
ContentPanel *ContentPanel_2(f32 width, f32 height)
{
    return ContentPanel_init(width, height);
}

;;DECONSTRUCT
fn ContentPanel_destroy(ContentPanel *content)
{
    if (!content)
        return;

    Panel *base = ContentPanel_baseMut(content);
    if (!Panel_parent(base) && !Panel_isOwnedByFrame(base))
        Panel_destroy(base);
}

Panel *ContentPanel_panel(const ContentPanel *content)
{
    return (Panel*) ContentPanel_baseConst(content);
}

/**
 * Mounts child into a ContentPanel's growable child list.
 * @param parent target ContentPanel
 * @param child  child Panel to mount
 * @return true on success, false on null/self/allocation failure
 */
bool ContentPanel_addPanel(ContentPanel *parent, Panel *child)
{
    if (!parent || !child)
        return false;

    Panel *parentBase = ContentPanel_baseMut(parent);
    if (parentBase == child || !Panel_isContent(parentBase))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    i32 cap = ContentPanel_childCapField(parent);
    if (n == cap) {
        i32 nextCap = cap > 0 ? cap * 2 : 4;
        Panel **grown = (Panel**) MemoryArena_realloc(
            Darling_arena(), ContentPanel_childrenField(parent), (bytes) nextCap * sizeof(Panel*));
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
 * @param parent owning ContentPanel
 * @param child  child Panel to detach
 * @return true if child was found and detached
 */
bool ContentPanel_removePanel(ContentPanel *parent, Panel *child)
{
    if (!parent || !child || !Panel_isContent(ContentPanel_baseConst(parent)))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    Panel **kids = ContentPanel_childrenField(parent);
    for (i32 i = 0; i < n; i++) {
        if (kids[i] == child) {
            for (i32 j = i; j < n - 1; j++)
                kids[j] = kids[j + 1];

            ContentPanel_setChildCountField(parent, n - 1);
            ContentPanel_setParentLink(child, nullptr);
            return true;
        }
    }
    return false;
}

/**
 * Destroys all mounted children of parent and resets childCount to 0.
 * @param parent target ContentPanel
 */
fn ContentPanel_clearChildren(ContentPanel *parent)
{
    if (!parent || !Panel_isContent(ContentPanel_baseConst(parent)))
        return;

    i32 n = ContentPanel_childCountField(parent);
    Panel **kids = ContentPanel_childrenField(parent);
    for (i32 i = 0; i < n; i++) {
        ContentPanel_setParentLink(kids[i], nullptr);
        Panel_destroy(kids[i]);
    }
    ContentPanel_setChildCountField(parent, 0);
}

/**
 * Destroys all children and frees the child pointer array during Panel_destroy.
 * @param cp target ContentPanel being torn down
 */
fn ContentPanel_destroyChildren(ContentPanel *cp)
{
    if (!cp)
        return;

    i32 n = ContentPanel_childCountField(cp);
    Panel **kids = ContentPanel_childrenField(cp);
    for (i32 i = 0; i < n; i++) {
        ContentPanel_setParentLink(kids[i], nullptr);
        Panel_destroy(kids[i]);
    }
    if (kids)
        MemoryArena_free(Darling_arena(), kids);

    ContentPanel_setChildrenField(cp, nullptr);
    ContentPanel_setChildCountField(cp, 0);
    ContentPanel_setChildCapField(cp, 0);
}

/**
 * Moves a mounted child to newIndex within parent's child list.
 * @param parent   owning ContentPanel
 * @param child    child Panel to move
 * @param newIndex clamped target index
 * @return true if child was found and reordered
 */
bool ContentPanel_reorderChild(ContentPanel *parent, Panel *child, i32 newIndex)
{
    if (!parent || !child || !Panel_isContent(ContentPanel_baseConst(parent)))
        return false;

    i32 n = ContentPanel_childCountField(parent);
    if (n <= 0)
        return false;

    Panel **kids = ContentPanel_childrenField(parent);
    i32 cur = -1;
    for (i32 i = 0; i < n; i++) {
        if (kids[i] == child) {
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

i32 ContentPanel_childCount(const ContentPanel *parent)
{
    if (!parent || !Panel_isContent(ContentPanel_baseConst(parent)))
        return 0;

    return ContentPanel_childCountField(parent);
}

Panel *ContentPanel_child(const ContentPanel *parent, i32 index)
{
    if (!parent || !Panel_isContent(ContentPanel_baseConst(parent)))
        return nullptr;

    if (index < 0 || index >= ContentPanel_childCountField(parent))
        return nullptr;

    return ContentPanel_childrenField(parent)[index];
}
