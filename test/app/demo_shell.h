#ifndef DARLING_TEST_APP_DEMO_SHELL_H
#define DARLING_TEST_APP_DEMO_SHELL_H

/**
 * darling/test/app/demo_shell.h -- unified sidebar showcase shell for darling.
 * Owns shared glyph atlases, left navigation sidebar, and the active page viewport.
 */

#include "vex.h"
#include "collage.h"
#include "frame/frame.h"
#include "panel/panel.h"

enum {
    DEMO_WINDOW_W   = 1200,
    DEMO_WINDOW_H   = 680,
    DEMO_SIDEBAR_W  = 220,
    DEMO_PAGE_W     = 932,
    DEMO_PAGE_H     = 648,
    DEMO_PAGE_COUNT = 8
};

;;CLASSNAME("DemoTheme")

typedef struct DemoTheme {
    Graphics *graphics;
    VideoArena *assetArena;
    TextAtlas *titleAtlas;
    TextAtlas *bodyAtlas;
    TextAtlas *smallAtlas;
    TextAtlas *monoAtlas;
} DemoTheme;

;;CLASSNAME("DemoShell")

typedef struct DemoShell DemoShell;

/**
 * Click callback payload binding a sidebar navigation button to a page index.
 *
 * Fields:
 *   shell     : owning DemoShell instance
 *   pageIndex : zero-based page index activated on click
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
Panel *DemoShell_sidebarButtonPanel(const DemoShell *shell, u32 index);
bool DemoShell_verifyAllPages(DemoShell *shell, Frame *frame);

#endif
