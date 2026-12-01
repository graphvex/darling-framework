#ifndef DARLING_TEST_PAGES_WINDOW_CHROME_PAGE_H
#define DARLING_TEST_PAGES_WINDOW_CHROME_PAGE_H

/**
 * darling/test/pages/window_chrome/window_chrome_page.h -- live Frame chrome
 * transform showcase (Default, Naked, Blurry, Borderless, Blurry Borderless,
 * Transparent) plus zero-radius, zero-border default Darling elements.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "frame/frame.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"

;;CLASSNAME("WindowChromePage")

/**
 * State container for the Window Chrome & Default Elements exhibit.
 *
 * Panel *root          - scrollable root panel
 * FlexPanel *flow      - vertical page flow
 * Frame *hostFrame     - borrowed host Frame transformed by chrome buttons
 * any shellOwner       - borrowed DemoShell pointer for backdrop alpha sync
 * Label *statusLabel   - live chrome mode and layer stack readout
 * Panel *defaultStage  - flat zero-radius zero-border element showcase
 * Panel *modeCard      - window transform control strip
 * Panel *stackCard     - 4-layer composition stack readout card
 * Button *modeBtns[6]  - chrome transform buttons
 * u32 activeMode       - active window chrome mode index (0..5)
 * utf8 statusBuf[192]  - formatted status readout buffer
 */
typedef struct WindowChromePage {
    Panel *root;
    FlexPanel *flow;
    Frame *hostFrame;
    any shellOwner;
    Label *statusLabel;
    Panel *defaultStage;
    Panel *modeCard;
    Panel *stackCard;
    Button *modeBtns[7];
    u32 activeMode;
    utf8 statusBuf[192];
} WindowChromePage;

WindowChromePage *WindowChromePage_3(const DemoTheme *theme, f32 width, f32 height);
#define WindowChromePage(theme, w, h) WindowChromePage_3((theme), (w), (h))
fn WindowChromePage_destroy(WindowChromePage *page);
fn WindowChromePage_bindFrame(WindowChromePage *page, Frame *frame, any shellOwner);
fn WindowChromePage_applyMode(WindowChromePage *page, u32 mode);
Panel *WindowChromePage_panel(const WindowChromePage *page);

#endif
