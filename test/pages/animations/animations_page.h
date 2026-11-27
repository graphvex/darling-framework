#ifndef DARLING_TEST_PAGES_ANIMATIONS_ANIMATIONS_PAGE_H
#define DARLING_TEST_PAGES_ANIMATIONS_ANIMATIONS_PAGE_H

/**
 * darling/test/pages/animations/animations_page.h -- DarlingDemo exhibit
 * plugged into graphvex/ramon's background SimLoop, 7x3 Curve families,
 * multi-stop Keyframe Track, 2D Physics World, TimeCache backtracking,
 * and Darling's ElementMove controller.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "button/button.h"
#include "label/label.h"
#include "move/element_move.h"
#include "ramon.h"

enum {
    ANIM_PAGE_CURVE_COUNT = 7,
    ANIM_PAGE_BODY_COUNT  = 3
};

;;CLASSNAME("AnimationsPage")

/**
 * Interactive animations & physics exhibit backed by ramon's off-main-thread
 * SimLoop and Darling's ElementMove API.
 *
 * Panel *root                             - root exhibit Panel
 * SimLoop *simLoop                        - dedicated background 60 Hz thread
 * Panel *lanePucks[ANIM_PAGE_CURVE_COUNT] - 7 curve race pucks (Normal..Bounce)
 * Anim *laneAnims[ANIM_PAGE_CURVE_COUNT]  - 7 background-stepped Anim timelines
 * Panel *heroCard                         - Keyframe Track + spring target card
 * Track *heroTrack                        - 4-stop Keyframe Track with TimeCache
 * Anim *springScale                       - damped spring scale pop Anim
 * World *physWorld                        - 2D gravity + Bound collision World
 * Body *physBodies[ANIM_PAGE_BODY_COUNT]  - 3 dynamic bouncing balls
 * ElementMove *physMoves[ANIM_PAGE_BODY_COUNT] - ElementMove wrappers for balls
 * ElementMove *glideMove                  - ElementMove controller for glide card
 * Label *raceReadout                      - live race status label
 * Label *trackReadout                     - live keyframe & TimeCache readout
 * Label *physReadout                      - live 2D physics & ElementMove readout
 * Button *dirBtn                          - cycles In / Out / In-Out (merged)
 * Button *pauseBtn                        - Pause / Resume toggle
 * Button *loopBtn                         - Loop mode toggle
 * Button *pingPongBtn                     - PingPong mode toggle
 * CurveDir activeDir                      - current curve direction
 * bool paused                             - true when paused
 * bool looping                            - true when looping
 * bool pingPong                           - true when ping-ponging
 * bool glideRight                         - current ElementMove_move target side
 * utf8 raceBuf[160]                       - formatted race status string
 * utf8 trackBuf[160]                      - formatted track/cache status string
 * utf8 physBuf[160]                       - formatted physics/ElementMove string
 */
typedef struct AnimationsPage {
    Panel *root;
    SimLoop *simLoop;
    Panel *lanePucks[ANIM_PAGE_CURVE_COUNT];
    Anim *laneAnims[ANIM_PAGE_CURVE_COUNT];
    Panel *heroCard;
    Track *heroTrack;
    Anim *springScale;
    World *physWorld;
    Body *physBodies[ANIM_PAGE_BODY_COUNT];
    ElementMove *physMoves[ANIM_PAGE_BODY_COUNT];
    ElementMove *glideMove;
    Label *raceReadout;
    Label *trackReadout;
    Label *physReadout;
    Button *dirBtn;
    Button *pauseBtn;
    Button *loopBtn;
    Button *pingPongBtn;
    CurveDir activeDir;
    bool paused;
    bool looping;
    bool pingPong;
    bool glideRight;
    utf8 raceBuf[160];
    utf8 trackBuf[160];
    utf8 physBuf[160];
} AnimationsPage;

AnimationsPage *AnimationsPage_3(const DemoTheme *theme, f32 width, f32 height);
#define AnimationsPage(theme, w, h) AnimationsPage_3((theme), (w), (h))
fn AnimationsPage_destroy(AnimationsPage *page);

Panel *AnimationsPage_panel(const AnimationsPage *page);
SimLoop *AnimationsPage_simLoop(const AnimationsPage *page);
Anim *AnimationsPage_laneAnim(const AnimationsPage *page, u32 index);
Track *AnimationsPage_heroTrack(const AnimationsPage *page);
Anim *AnimationsPage_springScale(const AnimationsPage *page);
World *AnimationsPage_world(const AnimationsPage *page);
Body *AnimationsPage_body(const AnimationsPage *page, u32 index);
ElementMove *AnimationsPage_glideMove(const AnimationsPage *page);
fn AnimationsPage_replayAll(AnimationsPage *page);

#endif
