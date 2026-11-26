#ifndef DARLING_TEST_APP_DEMO_SHELL_H
#define DARLING_TEST_APP_DEMO_SHELL_H

/**
 * darling/test/app/demo_shell.h -- unified sidebar showcase shell for darling.
 * Owns shared glyph atlases, real disk-loaded _resources images, left
 * navigation sidebar inside a LayoutPanel, and 16 responsive showcase pages.
 */

#include "vex.h"
#include "collage.h"
#include "frame/frame.h"
#include "panel/panel.h"

enum {
    DEMO_WINDOW_W   = 1280,
    DEMO_WINDOW_H   = 760,
    DEMO_SIDEBAR_W  = 260,
    DEMO_PAGE_W     = 1020,
    DEMO_PAGE_MIN_W = 860,
    DEMO_PAGE_H     = 760,
    DEMO_PAGE_COUNT = 17
};

;;CLASSNAME("DemoTheme")

/**
 * Shared rendering handles, font atlases, and loaded disk photo textures
 * borrowed by every DarlingDemo showcase exhibit.
 *
 * Graphics *graphics        - active graphvex GPU context
 * VideoArena *assetArena    - persistent VideoArena for atlases and images
 * TextAtlas *titleAtlas     - display heading atlas
 * TextAtlas *bodyAtlas      - body copy atlas
 * TextAtlas *smallAtlas     - caption / metadata atlas
 * TextAtlas *monoAtlas      - monospace technical readout atlas
 * GraphicsImage foxPortrait - real-life close-up red fox photo from _resources
 * GraphicsImage foxForest   - real-life misty pine forest fox photo from _resources
 * GraphicsImage sunflower   - high-res sunflower photo from _resources
 */
typedef struct DemoTheme {
    Graphics *graphics;
    VideoArena *assetArena;
    TextAtlas *titleAtlas;
    TextAtlas *bodyAtlas;
    TextAtlas *smallAtlas;
    TextAtlas *monoAtlas;
    GraphicsImage foxPortrait;
    GraphicsImage foxForest;
    GraphicsImage sunflower;
} DemoTheme;

;;CLASSNAME("DemoShell")

typedef struct DemoShell DemoShell;

/**
 * Click callback payload binding a sidebar navigation button to a page index.
 *
 * DemoShell *shell - owning DemoShell instance
 * u32 pageIndex    - zero-based page index activated on click
 */
typedef struct SidebarBinding {
    DemoShell *shell;
    u32 pageIndex;
} SidebarBinding;

DemoShell *DemoShell_1(Frame *frame);
#define DemoShell(frame) DemoShell_1((frame))
fn DemoShell_destroy(DemoShell *shell);

fn DemoShell_selectPage(DemoShell *shell, u32 index);
u32 DemoShell_activePage(const DemoShell *shell);
u32 DemoShell_pageCount(const DemoShell *shell);
const DemoTheme *DemoShell_theme(const DemoShell *shell);
GraphicsImage DemoTheme_foxPortrait(const DemoTheme *theme);
GraphicsImage DemoTheme_foxForest(const DemoTheme *theme);
GraphicsImage DemoTheme_sunflower(const DemoTheme *theme);
Panel *DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index);
bool DemoShell_verifyAllPages(DemoShell *shell, Frame *frame);

#endif
