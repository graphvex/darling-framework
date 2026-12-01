#ifndef DARLING_TEST_APP_DEMO_SHELL_H
#define DARLING_TEST_APP_DEMO_SHELL_H

/**
 * darling/test/app/demo_shell.h -- unified sidebar showcase shell for darling.
 * Owns shared glyph atlases, real disk-loaded _resources images, left
 * navigation sidebar inside a SplitPanel, native OsMenuBar, and 33 atomic
 * responsive showcase pages.
 */

#include "vex.h"
#include "collage.h"
#include "frame/frame.h"
#include "panel/panel.h"

enum {
    DEMO_WINDOW_W               = 1280,
    DEMO_WINDOW_H               = 760,
    DEMO_SIDEBAR_W              = 260,
    DEMO_PAGE_W                 = 1020,
    DEMO_PAGE_MIN_W             = 860,
    DEMO_PAGE_H                 = 760,
    DEMO_PAGE_LOCATION          = 0,
    DEMO_PAGE_ANCHORS           = 1,
    DEMO_PAGE_ROTATION          = 2,
    DEMO_PAGE_SCALE             = 3,
    DEMO_PAGE_PANELS            = 4,
    DEMO_PAGE_RADIUS            = 5,
    DEMO_PAGE_BORDERS           = 6,
    DEMO_PAGE_TRANSPARENCY      = 7,
    DEMO_PAGE_IMAGES            = 8,
    DEMO_PAGE_CLIPPING          = 9,
    DEMO_PAGE_SHADOWS           = 10,
    DEMO_PAGE_GRADIENTS_SVG     = 11,
    DEMO_PAGE_COMPOSITOR        = 12,
    DEMO_PAGE_FILTERS           = 13,
    DEMO_PAGE_SCROLL            = 14,
    DEMO_PAGE_LAYOUT            = 15,
    DEMO_PAGE_LIST              = 16,
    DEMO_PAGE_COLLAPSE_LIST     = 17,
    DEMO_PAGE_TABLE             = 18,
    DEMO_PAGE_SLIDER_PROGRESS   = 19,
    DEMO_PAGE_COMBOBOX          = 20,
    DEMO_PAGE_TEXT_INPUTS       = 21,
    DEMO_PAGE_TOGGLES_PICKERS   = 22,
    DEMO_PAGE_OVERLAYS_FEEDBACK = 23,
    DEMO_PAGE_KIT_CHARTS        = 24,
    DEMO_PAGE_DIALOGS           = 25,
    DEMO_PAGE_MENU_BAR          = 26,
    DEMO_PAGE_MARKDOWN          = 27,
    DEMO_PAGE_TEXT              = 28,
    DEMO_PAGE_EVENTS            = 29,
    DEMO_PAGE_WIDGETS           = 30,
    DEMO_PAGE_VIDEO             = 31,
    DEMO_PAGE_SCENE3D           = 32,
    DEMO_PAGE_ANIMATIONS        = 33,
    DEMO_PAGE_WINDOW_CHROME     = 34,
    DEMO_PAGE_COUNT             = 35
};

;;CLASSNAME("DemoTheme")

/**
 * Shared rendering handles, font atlases, and loaded disk photo textures
 * borrowed by every DarlingDemo showcase exhibit.
 *
 * Graphics *graphics        - active graphvex GPU context
 * ImageArena *assetArena    - persistent ImageArena for atlases and images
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
    ImageArena *assetArena;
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
fn DemoShell_setChromeBackdrop(DemoShell *shell, bool translucent);
u32 DemoShell_activePage(const DemoShell *shell);
u32 DemoShell_pageCount(const DemoShell *shell);
const DemoTheme *DemoShell_theme(const DemoShell *shell);
GraphicsImage DemoTheme_foxPortrait(const DemoTheme *theme);
GraphicsImage DemoTheme_foxForest(const DemoTheme *theme);
GraphicsImage DemoTheme_sunflower(const DemoTheme *theme);
Panel *DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index);
bool DemoShell_verifyAllPages(DemoShell *shell, Frame *frame);

#endif
