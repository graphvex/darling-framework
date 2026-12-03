/**
 * darling/test/darling_demo.c -- thin main() entry point for the unified
 * Darling Demo showcase (left sidebar navigation + active test page panel).
 * Pass --headless to run non-interactive verification across all 28 pages
 * and the (2 + e)^k exhaustion suite, optionally with --edge-seed <u64>.
 */

#include "vex.h"
#include "re/nio/mem.h"
#include "frame/frame.h"
#include "app/demo_shell.h"
#include "edge_exhaust.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DarlingDemo
 * ============================================================================
 * Thin composition-root entry point for the unified Darling Demo showcase
 * hosting the left navigation sidebar, 28 atomic single-focus exhibits, and
 * the headless (2 + e)^k exhaustion verification harness.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DarlingDemo (test/darling_demo.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   main(...)                   parses CLI flags and runs Frame loop
 * private  parseSeedU64(...)           parses decimal u64 --edge-seed value
 * ============================================================================
 */

static u64 parseSeedU64(string text)
{
    if (!text)
        return 20261126ull;

    u64 val = 0ull;
    for (u32 i = 0u; text[i] != '\0'; i++) {
        utf8 c = text[i];
        if (c < '0' || c > '9')
            break;
        val = val * 10ull + (u64) (c - '0');
    }
    return val > 0ull ? val : 20261126ull;
}

/** Thin entry point: installs crash handler, constructs Frame + DemoShell, and runs mode. */
i32 main(i32 argc, utf8 **argv) {
    Memory_installCrashHandler();
    bool headless = false;
    u64 edgeSeed = 20261126ull;
    for (i32 i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == '-' && argv[i][2] == 'h')
            headless = true;
        else if (argv[i][0] == '-' && argv[i][1] == '-' && argv[i][2] == 'e' && i + 1 < argc) {
            edgeSeed = parseSeedU64(argv[i + 1]);
            i = i + 1;
        }
    }

    Frame frame = Frame("Darling Demo (darling / collage / graphvex)", DEMO_WINDOW_W, DEMO_WINDOW_H);
    if (!frame.pointer)
        return 1;

    Frame_setScaleAgnostic(frame, true);
    Frame_setHDR(frame, FRAME_HDR_AUTO);
    Frame_setSize(frame, DEMO_WINDOW_W, DEMO_WINDOW_H);

    DemoShell *shell = DemoShell(frame);
    if (!shell) {
        Frame_destroy(&frame);
        return 1;
    }

    bool ok = true;
    if (headless) {
        ok = DemoShell_verifyAllPages(shell, frame);
        DemoShell_destroy(shell);
        shell = nullptr;
        Frame_removePanels(frame);
        if (ok)
            ok = EdgeExhaust_runAll(frame, edgeSeed);
    } else {
        ok = Frame_run(frame);
    }
    DemoShell_destroy(shell);
    Frame_destroy(&frame);
    return ok ? 0 : 1;
}
