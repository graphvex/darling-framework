/**
 * darling/test/darling_demo.c -- thin main() entry point for the unified
 * Darling Demo showcase (left sidebar navigation + active test page panel).
 * Pass --headless to run non-interactive verification across all 8 pages.
 */

#include "vex.h"
#include "frame/frame.h"
#include "app/demo_shell.h"

;;DEFINITION
/**
 * Entry point for the unified Darling Demo showcase hosting a left navigation
 * sidebar and eight interactive verification pages over collage and graphvex.
 */

;;OVERVIEW
/**
 * MODULE: DarlingDemo (test/darling_demo.c)
 * Parses --headless to run DemoShell_verifyAllPages non-interactively, or
 * launches the interactive Frame_run loop with DemoShell(frame).
 */

/** Thin entry point: constructs Frame + DemoShell and runs interactive or headless mode. */
i32 main(i32 argc, utf8 **argv) {
    bool headless = false;
    for (i32 i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == '-' && argv[i][2] == 'h')
            headless = true;
    }

    Frame *frame = headless
        ? Frame_headless(DEMO_WINDOW_W, DEMO_WINDOW_H)
        : Frame("Darling Demo (darling / collage / graphvex)", DEMO_WINDOW_W, DEMO_WINDOW_H);
    if (!frame)
        return 1;

    Frame_setScaleAgnostic(frame, true);
    Frame_setSize(frame, DEMO_WINDOW_W, DEMO_WINDOW_H);

    DemoShell *shell = DemoShell(frame);
    if (!shell) {
        Frame_destroy(frame);
        return 1;
    }

    bool ok = headless ? DemoShell_verifyAllPages(shell, frame) : Frame_run(frame);
    DemoShell_destroy(shell);
    Frame_destroy(frame);
    return ok ? 0 : 1;
}
