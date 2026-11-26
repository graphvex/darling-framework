#ifndef DARLING_TEST_EDGE_EXHAUST_H
#define DARLING_TEST_EDGE_EXHAUST_H

/**
 * darling/test/edge_exhaust.h -- runtime (2 + e)^k combinatorial exhaustion,
 * CVE-class memory/concurrency probes, and poison-value verification suite.
 */

#include "vex.h"
#include "frame/frame.h"

/**
 * Runs the full (2 + e)^k exhaustion suite across transforms (2^6 + pairwise),
 * all new widgets, SVG/Markdown parsers, dialogs/menus, and re CVE memory/race
 * invariants.
 *
 * @param frame active headless or GUI Frame
 * @param seed  deterministic PRNG seed for Tier 4 chaos vectors
 * @return true when every invariant and oracle passes
 */
bool EdgeExhaust_runAll(Frame *frame, u64 seed);

#endif
