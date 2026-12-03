#include "vex.h"
#include "pages/animations/animations_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: AnimationsPage
 * ============================================================================
 * DarlingDemo showcase plugged into graphvex/ramon and Darling's ElementMove  API. All 7x3 curve evaluation, multi-stop Keyframe Track stepping, 2D
 * gravity/Bound/Body physics, and TimeCache snapshot recording run on ramon's
 * dedicated background SimLoop thread while Darling reads snapshots on paint.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: AnimationsPage (test/pages/animations/animations_page.c)
 * ============================================================================
 * Plain Panel layout (zero FlexPanel) displaying:
 * 1) 7 Curve families (Normal..Bounce) with live In / Out / In-Out toggle
 * 2) 4-stop Keyframe Track + TimeCache backtracking + spring scale pop
 * 3) 2D Physics World (GravityField + Bound collisions + sleep + rewind) and
 *    Darling ElementMove_move / ElementMove_moveSpring / ElementMove_attachBody
 *
 * --CONSTRUCTORS-------------------------
 * public   AnimationsPage_3(...)       builds the showcase page
 *
 * --FUNCTIONS----------------------------
 * public   AnimationsPage_destroy(...) stops SimLoop and frees all resources
 * public   AnimationsPage_panel(...)   returns root Panel  public   AnimationsPage_simLoop(...) returns owned background SimLoop  public   AnimationsPage_laneAnim(...) returns Anim for curve lane 0..6
 * public   AnimationsPage_heroTrack(...) returns Keyframe Track  public   AnimationsPage_springScale(...) returns damped spring scale Anim  public   AnimationsPage_world(...)   returns 2D physics World  public   AnimationsPage_body(...)    returns dynamic Body by index
 * public   AnimationsPage_glideMove(...) returns ElementMove glide controller
 * public   AnimationsPage_replayAll(...) restarts lanes, track, and physics
 * ============================================================================
 */

;;GETTER
static Panel apGetRoot(const AnimationsPage *p)
{
    return p ? (*p).root : Panel_zero();
}

;;SETTER
static fn apSetRoot(AnimationsPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;GETTER
static SimLoop apGetLoop(const AnimationsPage *p)
{
    if (p)
    {
        return (*p).simLoop;
    }
    SimLoop _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetLoop(AnimationsPage *p, SimLoop loop)
{
    if (p)
        (*p).simLoop = loop;
}

;;GETTER
static Panel apGetPuck(const AnimationsPage *p, u32 idx)
{
    return (p && idx < ANIM_PAGE_CURVE_COUNT) ? (*p).lanePucks[idx] : Panel_zero();
}

;;SETTER
static fn apSetPuck(AnimationsPage *p, u32 idx, Panel puck)
{
    if (p && idx < ANIM_PAGE_CURVE_COUNT)
        (*p).lanePucks[idx] = puck;
}

;;GETTER
static Anim apGetLaneAnim(const AnimationsPage *p, u32 idx)
{
    if ((p && idx < ANIM_PAGE_CURVE_COUNT))
    {
        return (*p).laneAnims[idx];
    }
    Anim _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetLaneAnim(AnimationsPage *p, u32 idx, Anim anim)
{
    if (p && idx < ANIM_PAGE_CURVE_COUNT)
        (*p).laneAnims[idx] = anim;
}

;;GETTER
static Panel apGetHeroCard(const AnimationsPage *p)
{
    return p ? (*p).heroCard : Panel_zero();
}

;;SETTER
static fn apSetHeroCard(AnimationsPage *p, Panel card)
{
    if (p)
        (*p).heroCard = card;
}

;;GETTER
static Track apGetHeroTrack(const AnimationsPage *p)
{
    if (p)
    {
        return (*p).heroTrack;
    }
    Track _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetHeroTrack(AnimationsPage *p, Track tr)
{
    if (p)
        (*p).heroTrack = tr;
}

;;GETTER
static Anim apGetSpringScale(const AnimationsPage *p)
{
    if (p)
    {
        return (*p).springScale;
    }
    Anim _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetSpringScale(AnimationsPage *p, Anim sp)
{
    if (p)
        (*p).springScale = sp;
}

;;GETTER
static World apGetWorld(const AnimationsPage *p)
{
    if (p)
    {
        return (*p).physWorld;
    }
    World _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetWorld(AnimationsPage *p, World w)
{
    if (p)
        (*p).physWorld = w;
}

;;GETTER
static Body apGetBody(const AnimationsPage *p, u32 idx)
{
    if ((p && idx < ANIM_PAGE_BODY_COUNT))
    {
        return (*p).physBodies[idx];
    }
    Body _z;
    _z.id = 0;
    _z.pointer = nullptr;
    return _z;
}

;;SETTER
static fn apSetBody(AnimationsPage *p, u32 idx, Body b)
{
    if (p && idx < ANIM_PAGE_BODY_COUNT)
        (*p).physBodies[idx] = b;
}

;;GETTER
static ElementMove apGetPhysMove(const AnimationsPage *p, u32 idx)
{
    return (p && idx < ANIM_PAGE_BODY_COUNT) ? (*p).physMoves[idx] : ElementMove_zero();
}

;;SETTER
static fn apSetPhysMove(AnimationsPage *p, u32 idx, ElementMove em)
{
    if (p && idx < ANIM_PAGE_BODY_COUNT)
        (*p).physMoves[idx] = em;
}

;;GETTER
static ElementMove apGetGlideMove(const AnimationsPage *p)
{
    return p ? (*p).glideMove : ElementMove_zero();
}

;;SETTER
static fn apSetGlideMove(AnimationsPage *p, ElementMove em)
{
    if (p)
        (*p).glideMove = em;
}

;;GETTER
static Label apGetRaceReadout(const AnimationsPage *p)
{
    return p ? (*p).raceReadout : Label_zero();
}

;;SETTER
static fn apSetRaceReadout(AnimationsPage *p, Label ro)
{
    if (p)
        (*p).raceReadout = ro;
}

;;GETTER
static Label apGetTrackReadout(const AnimationsPage *p)
{
    return p ? (*p).trackReadout : Label_zero();
}

;;SETTER
static fn apSetTrackReadout(AnimationsPage *p, Label ro)
{
    if (p)
        (*p).trackReadout = ro;
}

;;GETTER
static Label apGetPhysReadout(const AnimationsPage *p)
{
    return p ? (*p).physReadout : Label_zero();
}

;;SETTER
static fn apSetPhysReadout(AnimationsPage *p, Label ro)
{
    if (p)
        (*p).physReadout = ro;
}

;;GETTER
static Button apGetDirBtn(const AnimationsPage *p)
{
    return p ? (*p).dirBtn : Button_zero();
}

;;GETTER
static Button apGetPauseBtn(const AnimationsPage *p)
{
    return p ? (*p).pauseBtn : Button_zero();
}

;;GETTER
static Button apGetLoopBtn(const AnimationsPage *p)
{
    return p ? (*p).loopBtn : Button_zero();
}

;;GETTER
static Button apGetPingPongBtn(const AnimationsPage *p)
{
    return p ? (*p).pingPongBtn : Button_zero();
}

;;SETTER
static fn apSetControls(AnimationsPage *p, Button dirBtn, Button pauseBtn,
                        Button loopBtn, Button ppBtn)
{
    if (!p)
        return;

    (*p).dirBtn = dirBtn;
    (*p).pauseBtn = pauseBtn;
    (*p).loopBtn = loopBtn;
    (*p).pingPongBtn = ppBtn;
}

;;GETTER
static CurveDir apGetDir(const AnimationsPage *p)
{
    return p ? (*p).activeDir : CURVE_IN_OUT;
}

;;SETTER
static fn apSetDir(AnimationsPage *p, CurveDir dir)
{
    if (p)
        (*p).activeDir = dir;
}

;;GETTER
static bool apGetPaused(const AnimationsPage *p)
{
    return p ? (*p).paused : false;
}

;;SETTER
static fn apSetPaused(AnimationsPage *p, bool paused)
{
    if (p)
        (*p).paused = paused;
}

;;GETTER
static bool apGetLooping(const AnimationsPage *p)
{
    return p ? (*p).looping : false;
}

;;SETTER
static fn apSetLooping(AnimationsPage *p, bool looping)
{
    if (p)
        (*p).looping = looping;
}

;;GETTER
static bool apGetPingPong(const AnimationsPage *p)
{
    return p ? (*p).pingPong : false;
}

;;SETTER
static fn apSetPingPong(AnimationsPage *p, bool pp)
{
    if (p)
        (*p).pingPong = pp;
}

;;GETTER
static bool apGetGlideRight(const AnimationsPage *p)
{
    return p ? (*p).glideRight : false;
}

;;SETTER
static fn apSetGlideRight(AnimationsPage *p, bool r)
{
    if (p)
        (*p).glideRight = r;
}

;;GETTER
static utf8 *apGetRaceBuf(AnimationsPage *p)
{
    return p ? (*p).raceBuf : nullptr;
}

;;GETTER
static utf8 *apGetTrackBuf(AnimationsPage *p)
{
    return p ? (*p).trackBuf : nullptr;
}

;;GETTER
static utf8 *apGetPhysBuf(AnimationsPage *p)
{
    return p ? (*p).physBuf : nullptr;
}

;;GETTER
static f32 snapVal(const TrackSnapshot *s)
{
    return s ? (*s).value : 0.0f;
}

;;GETTER
static f32 snapVel(const TrackSnapshot *s)
{
    return s ? (*s).velocity : 0.0f;
}

;;GETTER
static u32 snapColor(const TrackSnapshot *s)
{
    return s ? (*s).colorRGBA : 0u;
}

;;GETTER
static f32 snapTime(const TrackSnapshot *s)
{
    return s ? (*s).timeSec : 0.0f;
}

;;GETTER
static AnimState snapState(const TrackSnapshot *s)
{
    return s ? (*s).state : ANIM_STATE_IDLE;
}

static bool syncFromSnapshots(AnimationsPage *page)
{
    if (!page)
        return false;

    bool anyActive = false;
    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        Panel puck = apGetPuck(page, i);
        if (a.pointer && puck.pointer) {
            Panel_setLocation(puck, Anim_value(a), 5.0f);
            if (Anim_isRunning(a))
                anyActive = true;
        }
    }

    Track tr = apGetHeroTrack(page);
    Panel card = apGetHeroCard(page);
    Anim sp = apGetSpringScale(page);
    if (tr.pointer && card.pointer) {
        TrackSnapshot ts = Track_readSnapshot(tr);
        Panel_setLocation(card, snapVal(&ts), 112.0f);
        Panel_setBackground(card, snapColor(&ts));
        if (snapState(&ts) == ANIM_STATE_RUNNING)
            anyActive = true;

        Label tro = apGetTrackReadout(page);
        utf8 *tbuf = apGetTrackBuf(page);
        if (tro.pointer && tbuf) {
            snprintf(tbuf, 160u,
                     "t=%.2fs  x=%.0f  vel=%.0f px/s  cached=%u ticks [%llu..%llu]",
                     (d64) snapTime(&ts),
                     (d64) snapVal(&ts),
                     (d64) snapVel(&ts),
                     Track_cachedCount(tr),
                     (unsigned long long) Track_oldestCachedTick(tr),
                     (unsigned long long) Track_newestCachedTick(tr));
            Label_setText(tro, tbuf);
        }
    }
    if (sp.pointer && card.pointer) {
        f32 sc = Anim_value(sp);
        Panel_setScale(card, sc, sc);
        if (Anim_isRunning(sp))
            anyActive = true;
    }

    for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++) {
        ElementMove em = apGetPhysMove(page, i);
        if (em.pointer && ElementMove_sync(em))
            anyActive = true;
    }

    ElementMove gm = apGetGlideMove(page);
    if (gm.pointer && ElementMove_sync(gm))
        anyActive = true;

    World w = apGetWorld(page);
    Label pro = apGetPhysReadout(page);
    utf8 *pbuf = apGetPhysBuf(page);
    if (w.pointer && pro.pointer && pbuf) {
        snprintf(pbuf, 160u,
                 "World bodies=%u  awake=%u  cached=%u ticks [%llu..%llu]",
                 World_bodyCount(w),
                 World_awakeCount(w),
                 World_cachedCount(w),
                 (unsigned long long) World_oldestCachedTick(w),
                 (unsigned long long) World_newestCachedTick(w));
        Label_setText(pro, pbuf);
    }

    Label rro = apGetRaceReadout(page);
    utf8 *rbuf = apGetRaceBuf(page);
    Anim lead = apGetLaneAnim(page, 0u);
    SimLoop loop = apGetLoop(page);
    if (rro.pointer && rbuf && lead.pointer && loop.pointer) {
        string stTag = "IDLE";
        AnimState st = Anim_state(lead);
        if (st == ANIM_STATE_RUNNING || anyActive)
            stTag = "RUNNING (bg thread)";
        else if (st == ANIM_STATE_PAUSED)
            stTag = "PAUSED";
        else if (st == ANIM_STATE_FINISHED)
            stTag = "SETTLED (0% CPU)";

        snprintf(rbuf, 160u,
                 "Dir: %s  |  %s  |  tick=%llu  |  t=%.2f",
                 Curve_dirName(apGetDir(page)),
                 stTag,
                 (unsigned long long) SimLoop_tick(loop),
                 (d64) Anim_progress(lead));
        Label_setText(rro, rbuf);
    }

    return anyActive;
}

static bool onPageTick([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    return syncFromSnapshots(page);
}

static fn onDirCycle([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    CurveDir next = (CurveDir) (((u32) apGetDir(page) + 1u) % 3u);
    apSetDir(page, next);
    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        if (a.pointer) {
            Anim_setCurve(a, (CurveKind) i, next);
            Anim_restart(a);
        }
    }

    Button db = apGetDirBtn(page);
    if (db.pointer) {
        if (next == CURVE_IN)
            Button_setText(db, "Dir: In");
        else if (next == CURVE_OUT)
            Button_setText(db, "Dir: Out");
        else
            Button_setText(db, "Dir: In-Out");
    }
    (discard) syncFromSnapshots(page);
}

static fn onReplayClick([[maybe_unused]] Button b, any ud)
{
    AnimationsPage_replayAll((AnimationsPage*) ud);
}

static fn onPauseToggle([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    bool nextPaused = !apGetPaused(page);
    apSetPaused(page, nextPaused);
    SimLoop_setPaused(apGetLoop(page), nextPaused);
    Button pb = apGetPauseBtn(page);
    if (pb.pointer)
        Button_setText(pb, nextPaused ? "Resume" : "Pause");
    (discard) syncFromSnapshots(page);
}

static fn onReverseClick([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    apSetPaused(page, false);
    SimLoop_setPaused(apGetLoop(page), false);
    Button pb = apGetPauseBtn(page);
    if (pb.pointer)
        Button_setText(pb, "Pause");

    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        if (a.pointer)
            Anim_reverse(a);
    }
    (discard) syncFromSnapshots(page);
}

static fn onLoopToggle([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    bool nextLoop = !apGetLooping(page);
    apSetLooping(page, nextLoop);
    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        if (a.pointer)
            Anim_setLoop(a, nextLoop);
    }
    Track tr = apGetHeroTrack(page);
    if (tr.pointer)
        Track_setLoop(tr, nextLoop);

    Button lb = apGetLoopBtn(page);
    if (lb.pointer)
        Button_setText(lb, nextLoop ? "Loop: ON" : "Loop: OFF");
    (discard) syncFromSnapshots(page);
}

static fn onPingPongToggle([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    bool nextPp = !apGetPingPong(page);
    apSetPingPong(page, nextPp);
    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        if (a.pointer)
            Anim_setPingPong(a, nextPp);
    }
    Track tr = apGetHeroTrack(page);
    if (tr.pointer)
        Track_setPingPong(tr, nextPp);

    Button ppb = apGetPingPongBtn(page);
    if (ppb.pointer)
        Button_setText(ppb, nextPp ? "PingPong: ON" : "PingPong: OFF");
    (discard) syncFromSnapshots(page);
}

static fn onBacktrackStep([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    Track tr = apGetHeroTrack(page);
    if (!tr.pointer || Track_cachedCount(tr) == 0u)
        return;

    u64 newest = Track_newestCachedTick(tr);
    u64 oldest = Track_oldestCachedTick(tr);
    u64 mid = oldest + (newest - oldest) / 2u;
    (discard) Track_backtrack(tr, mid);
    (discard) syncFromSnapshots(page);
}

static fn onBacktrackStart([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    Track tr = apGetHeroTrack(page);
    if (!tr.pointer || Track_cachedCount(tr) == 0u)
        return;

    (discard) Track_backtrack(tr, Track_oldestCachedTick(tr));
    (discard) syncFromSnapshots(page);
}

static fn onTrackResume([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    Track tr = apGetHeroTrack(page);
    if (!tr.pointer)
        return;

    Track_resume(tr);
    (discard) syncFromSnapshots(page);
}

static fn onSpringPopClick([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    Anim sp = apGetSpringScale(page);
    if (!sp.pointer)
        return;

    Anim_setRange(sp, 0.78f, 1.0f);
    Anim_restart(sp);
}

static fn onImpulseToss([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    World w = apGetWorld(page);
    if (!page || !w.pointer)
        return;

    static const f32 vx[ANIM_PAGE_BODY_COUNT] = { 260.0f, -210.0f, 150.0f };
    static const f32 vy[ANIM_PAGE_BODY_COUNT] = { -460.0f, -520.0f, -410.0f };
    for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++) {
        Body bd = apGetBody(page, i);
        if (bd.pointer)
            Body_applyImpulse(bd, vec3f(vx[i], vy[i], 0.0f));
    }
    World_wakeAll(w);
    (discard) syncFromSnapshots(page);
}

static fn onPhysicsRewind([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    World w = apGetWorld(page);
    if (!page || !w.pointer || World_cachedCount(w) == 0u)
        return;

    u64 oldest = World_oldestCachedTick(w);
    (discard) World_backtrack(w, oldest);
    World_wakeAll(w);
    (discard) syncFromSnapshots(page);
}

static fn onElementGlide([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    ElementMove gm = apGetGlideMove(page);
    if (!page || !gm.pointer)
        return;

    bool nextRight = !apGetGlideRight(page);
    apSetGlideRight(page, nextRight);
    f32 targetX = nextRight ? 540.0f : 24.0f;
    u32 targetCol = nextRight ? 0x0D9488FFu : 0x3B82F6FFu;
    ElementMove_move(gm, targetX, 240.0f, 0.75f, CURVE_BACK, CURVE_IN_OUT);
    ElementMove_color(gm, targetCol, 0.75f, CURVE_SINE, CURVE_IN_OUT);
    (discard) syncFromSnapshots(page);
}

static fn onElementSpring([[maybe_unused]] Button b, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    ElementMove gm = apGetGlideMove(page);
    if (!page || !gm.pointer)
        return;

    bool nextRight = !apGetGlideRight(page);
    apSetGlideRight(page, nextRight);
    f32 targetX = nextRight ? 540.0f : 24.0f;
    ElementMove_moveSpring(gm, targetX, 240.0f, 220.0f, 13.0f);
    (discard) syncFromSnapshots(page);
}

static Button makeAnimBtn(string label, f32 x, f32 y, f32 w, ButtonClickFn cb, any ud)
{
    Button b = Button(label, w, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Panel_setLocation(b, x, y);
    Button_setFont(b, "Menlo", 13.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;GETTER
static f32 apRectWidth(const Rect *r)
{
    if (!r)
        return 0.0f;

    return (*r).width;
}

;;GETTER
static f32 apRectHeight(const Rect *r)
{
    if (!r)
        return 0.0f;

    return (*r).height;
}

/**
 * Syncs 2D physics world bounds when the arena panel resizes.
 * @param p  arena panel
 * @param r  resolved arena rectangle
 * @param ud AnimationsPage instance
 */
static fn onPhysArenaLayout([[maybe_unused]] Panel p, Rect r, any ud)
{
    AnimationsPage *page = (AnimationsPage*) ud;
    if (!page)
        return;

    World w = apGetWorld(page);
    if (!w.pointer)
        return;

    f32 rw = apRectWidth(&r);
    f32 rh = apRectHeight(&r);
    if (rw > 40.0f && rh > 40.0f)
        World_setBounds2D(w, 0.0f, 0.0f, rw, rh);
}

;;CONSTRUCTOR
AnimationsPage *AnimationsPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    AnimationsPage *page = (AnimationsPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(AnimationsPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(AnimationsPage));
    apSetDir(page, CURVE_IN_OUT);

    SimLoop simLoop = SimLoop(60.0f);
    f32 pageH = height > 1240.0f ? height : 1240.0f;
    Panel root = Panel(width, pageH);
    if (!root.pointer || !simLoop.pointer) {
        Panel_destroy(&root);
        SimLoop_destroy(&simLoop);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    apSetRoot(page, root);
    apSetLoop(page, simLoop);

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_animations");

    f32 padX = 24.0f;
    f32 innerW = width - padX * 2.0f;

    Panel hdr = Panel(innerW, 68.0f);
    if (hdr.pointer) {
        Panel_setStickiness(hdr, true, true, false, false);
        Panel_setPaddingEdges(hdr, 0.0f, padX, 0.0f, padX);
        Panel_setLocation(hdr, 0.0f, 18.0f);
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Animations & Physics (ramon + ElementMove)", ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("7x3 Curves, Keyframe Track, 2D World + Gravity + Bounds, TimeCache backtrack on SimLoop",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 26.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 36.0f);
            Panel_addLabel(hdr, s);
        }
        Panel_add(root, hdr);
    }

    Panel raceCard = Panel(innerW, 424.0f);
    if (raceCard.pointer) {
        Panel_setStickiness(raceCard, true, true, false, false);
        Panel_setPaddingEdges(raceCard, 0.0f, padX, 0.0f, padX);
        Panel_setLocation(raceCard, 0.0f, 96.0f);
        Panel_setRadius(raceCard, 6.0f);
        Panel_setBackground(raceCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(raceCard, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        Button dirBtn = makeAnimBtn("Dir: In-Out", 16.0f, 14.0f, 126.0f, onDirCycle, page);
        Button replayBtn = makeAnimBtn("Replay", 150.0f, 14.0f, 92.0f, onReplayClick, page);
        Button pauseBtn = makeAnimBtn("Pause", 250.0f, 14.0f, 92.0f, onPauseToggle, page);
        Button revBtn = makeAnimBtn("Reverse", 350.0f, 14.0f, 98.0f, onReverseClick, page);
        Button loopBtn = makeAnimBtn("Loop: OFF", 456.0f, 14.0f, 118.0f, onLoopToggle, page);
        Button ppBtn = makeAnimBtn("PingPong: OFF", 582.0f, 14.0f, 146.0f, onPingPongToggle, page);
        apSetControls(page, dirBtn, pauseBtn, loopBtn, ppBtn);

        if (dirBtn.pointer)
            Panel_add(raceCard, dirBtn);
        if (replayBtn.pointer)
            Panel_add(raceCard, replayBtn);
        if (pauseBtn.pointer)
            Panel_add(raceCard, pauseBtn);
        if (revBtn.pointer)
            Panel_add(raceCard, revBtn);
        if (loopBtn.pointer)
            Panel_add(raceCard, loopBtn);
        if (ppBtn.pointer)
            Panel_add(raceCard, ppBtn);

        Label raceRo = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (raceRo.pointer) {
            Label_setFont(raceRo, "Menlo", 14.0f, false);
            Label_setOffset(raceRo, 18.0f, 58.0f);
            Panel_addLabel(raceCard, raceRo);
            apSetRaceReadout(page, raceRo);
        }

        static const u32 laneColors[ANIM_PAGE_CURVE_COUNT] = {
            0x94A3B8FFu,
            0x38BDF8FFu,
            0x60A5FAFFu,
            0xA78BFAFFu,
            0xF472B6FFu,
            0xFB923CFFu,
            0x34D399FFu
        };

        f32 railX = 140.0f;
        f32 railW = innerW - railX - 24.0f;
        f32 puckW = 54.0f;
        f32 startX = 6.0f;
        f32 endX = railW - puckW - 6.0f;

        for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
            f32 rowY = 88.0f + (f32) i * 45.0f;

            Label ln = Label(Curve_kindName((CurveKind) i), ColorRGBA_pack(226u, 234u, 248u, 255u));
            if (ln.pointer) {
                Label_setFont(ln, "Menlo", 13.0f, true);
                Label_setOffset(ln, 18.0f, rowY + 9.0f);
                Panel_addLabel(raceCard, ln);
            }

            Panel rail = Panel(railW, 34.0f);
            if (!rail.pointer)
                continue;

            Panel_setStickiness(rail, true, true, false, false);
            Panel_setPaddingEdges(rail, 0.0f, 24.0f, 0.0f, railX);
            Panel_setLocation(rail, 0.0f, rowY);
            Panel_setRadius(rail, 17.0f);
            Panel_setBackground(rail, ColorRGBA_pack(12u, 17u, 28u, 255u));
            Panel_setBorder(rail, ColorRGBA_pack(40u, 54u, 82u, 255u), 1.0f);

            Panel puck = Panel(puckW, 24.0f);
            if (puck.pointer) {
                Panel_setLocation(puck, startX, 5.0f);
                Panel_setRadius(puck, 6.0f);
                Panel_setBackground(puck, laneColors[i]);
                Panel_add(rail, puck);
                apSetPuck(page, i, puck);

                Anim anim = Anim(startX, endX, 1.40f, (CurveKind) i, CURVE_IN_OUT);
                if (anim.pointer) {
                    (discard) Anim_attach(anim, simLoop);
                    Anim_start(anim);
                    apSetLaneAnim(page, i, anim);
                }
            }

            Panel_add(raceCard, rail);
        }

        Panel_add(root, raceCard);
    }

    Panel trackStage = Panel(innerW, 300.0f);
    if (trackStage.pointer) {
        Panel_setStickiness(trackStage, true, true, false, false);
        Panel_setPaddingEdges(trackStage, 0.0f, padX, 0.0f, padX);
        Panel_setLocation(trackStage, 0.0f, 536.0f);
        Panel_setRadius(trackStage, 6.0f);
        Panel_setBackground(trackStage, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(trackStage, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        Label mt = Label("4-Stop Keyframe Track + TimeCache Backtrack + Spring Pop",
                          ColorRGBA_pack(240u, 246u, 255u, 255u));
        if (mt.pointer) {
            Label_setFont(mt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(mt, 18.0f, 14.0f);
            Panel_addLabel(trackStage, mt);
        }

        Button btMid = makeAnimBtn("Backtrack Mid", 18.0f, 44.0f, 144.0f, onBacktrackStep, page);
        Button btStart = makeAnimBtn("Backtrack Start", 170.0f, 44.0f, 154.0f, onBacktrackStart, page);
        Button resBtn = makeAnimBtn("Resume Track", 332.0f, 44.0f, 134.0f, onTrackResume, page);
        Button popBtn = makeAnimBtn("Spring Pop", 474.0f, 44.0f, 122.0f, onSpringPopClick, page);
        if (btMid.pointer)
            Panel_add(trackStage, btMid);
        if (btStart.pointer)
            Panel_add(trackStage, btStart);
        if (resBtn.pointer)
            Panel_add(trackStage, resBtn);
        if (popBtn.pointer)
            Panel_add(trackStage, popBtn);

        Label trackRo = Label("", ColorRGBA_pack(167u, 139u, 250u, 255u));
        if (trackRo.pointer) {
            Label_setFont(trackRo, "Menlo", 13.0f, false);
            Label_setOffset(trackRo, 18.0f, 86.0f);
            Panel_addLabel(trackStage, trackRo);
            apSetTrackReadout(page, trackRo);
        }

        Panel card = Panel(250.0f, 142.0f);
        if (card.pointer) {
            f32 cardStartX = 24.0f;
            f32 cardEndX = innerW - 284.0f;
            if (cardEndX < cardStartX + 120.0f)
                cardEndX = cardStartX + 120.0f;
            f32 cardMidX = cardStartX + (cardEndX - cardStartX) * 0.55f;

            Panel_setLocation(card, cardStartX, 112.0f);
            Panel_setPivot(card, PART_CENTER);
            Panel_setRadius(card, 6.0f);
            Panel_setBackground(card, 0x1E3A8AFFu);
            Panel_setBorder(card, ColorRGBA_pack(96u, 165u, 250u, 255u), 2.0f);
            Panel_setShadow(card, 0.0f, 12.0f, 22.0f, ColorRGBA_pack(0u, 0u, 0u, 150u));

            Label ct = Label("Keyframe + Cache", ColorRGBA_pack(240u, 246u, 255u, 255u));
            Label cs = Label("Steps on ramon SimLoop thread", ColorRGBA_pack(191u, 219u, 254u, 255u));
            if (ct.pointer) {
                Label_setFont(ct, "Helvetica Neue", 18.0f, true);
                Label_setOffset(ct, 18.0f, 24.0f);
                Panel_addLabel(card, ct);
            }
            if (cs.pointer) {
                Label_setFont(cs, "Menlo", 12.0f, false);
                Label_setOffset(cs, 18.0f, 58.0f);
                Panel_addLabel(card, cs);
            }

            Panel_add(trackStage, card);
            apSetHeroCard(page, card);

            Track tr = Track();
            if (tr.pointer) {
                (discard) Track_addKeyframe(tr, 0.0f, cardStartX, 0x1E3A8AFFu, CURVE_EXPONENTIAL, CURVE_OUT);
                (discard) Track_addKeyframe(tr, 0.65f, cardMidX, 0x7C3AEDFFu, CURVE_BACK, CURVE_IN_OUT);
                (discard) Track_addKeyframe(tr, 1.35f, cardEndX, 0x0F766EFFu, CURVE_BOUNCE, CURVE_OUT);
                (discard) Track_addKeyframe(tr, 2.00f, cardStartX + 80.0f, 0x0369A1FFu, CURVE_SINE, CURVE_IN_OUT);
                (discard) Track_enableCache(tr, 240u);
                (discard) Track_attach(tr, simLoop);
                Track_start(tr);
                apSetHeroTrack(page, tr);
            }

            Anim sp = Anim(1.0f, 1.0f, 0.60f, CURVE_ELASTIC, CURVE_OUT);
            if (sp.pointer) {
                Anim_setSpring(sp, 240.0f, 12.0f);
                (discard) Anim_attach(sp, simLoop);
                apSetSpringScale(page, sp);
            }
        }

        Panel_add(root, trackStage);
    }

    Panel physCard = Panel(innerW, 366.0f);
    if (physCard.pointer) {
        Panel_setStickiness(physCard, true, true, false, false);
        Panel_setPaddingEdges(physCard, 0.0f, padX, 0.0f, padX);
        Panel_setLocation(physCard, 0.0f, 852.0f);
        Panel_setRadius(physCard, 6.0f);
        Panel_setBackground(physCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(physCard, ColorRGBA_pack(56u, 78u, 118u, 255u), 1.5f);

        Label pt = Label("2D Physics World (Gravity + Bounds) & Darling ElementMove",
                          ColorRGBA_pack(240u, 246u, 255u, 255u));
        if (pt.pointer) {
            Label_setFont(pt, "Helvetica Neue", 17.0f, true);
            Label_setOffset(pt, 18.0f, 14.0f);
            Panel_addLabel(physCard, pt);
        }

        Button tossBtn = makeAnimBtn("Impulse Toss", 18.0f, 44.0f, 134.0f, onImpulseToss, page);
        Button rwBtn = makeAnimBtn("Rewind Physics", 160.0f, 44.0f, 150.0f, onPhysicsRewind, page);
        Button glideBtn = makeAnimBtn("ElementMove Glide", 318.0f, 44.0f, 174.0f, onElementGlide, page);
        Button sprBtn = makeAnimBtn("ElementMove Spring", 500.0f, 44.0f, 182.0f, onElementSpring, page);
        if (tossBtn.pointer)
            Panel_add(physCard, tossBtn);
        if (rwBtn.pointer)
            Panel_add(physCard, rwBtn);
        if (glideBtn.pointer)
            Panel_add(physCard, glideBtn);
        if (sprBtn.pointer)
            Panel_add(physCard, sprBtn);

        Label physRo = Label("", ColorRGBA_pack(56u, 189u, 248u, 255u));
        if (physRo.pointer) {
            Label_setFont(physRo, "Menlo", 13.0f, false);
            Label_setOffset(physRo, 18.0f, 86.0f);
            Panel_addLabel(physCard, physRo);
            apSetPhysReadout(page, physRo);
        }

        f32 boxW = innerW - 36.0f;
        f32 boxH = 122.0f;
        Panel arena = Panel(boxW, boxH);
        if (arena.pointer) {
            Panel_setStickiness(arena, true, true, false, false);
            Panel_setPaddingEdges(arena, 0.0f, 18.0f, 0.0f, 18.0f);
            Panel_setLocation(arena, 0.0f, 110.0f);
            Panel_setOnLayout(arena, onPhysArenaLayout, page);
            Panel_setRadius(arena, 5.0f);
            Panel_setBackground(arena, ColorRGBA_pack(12u, 17u, 28u, 255u));
            Panel_setBorder(arena, ColorRGBA_pack(40u, 54u, 82u, 255u), 1.0f);

            World w = World();
            if (w.pointer) {
                (discard) World_addField(w, GravityField_uniform(vec3f(0.0f, 680.0f, 0.0f)));
                (discard) World_addField(w, GravityField_drag(0.18f));
                World_setBounds2D(w, 0.0f, 0.0f, boxW, boxH);
                (discard) World_enableCache(w, 240u);
                (discard) World_attach(w, simLoop);
                apSetWorld(page, w);

                static const f32 initX[ANIM_PAGE_BODY_COUNT] = { 120.0f, 340.0f, 560.0f };
                static const f32 initVx[ANIM_PAGE_BODY_COUNT] = { 180.0f, -140.0f, -210.0f };
                static const u32 ballCol[ANIM_PAGE_BODY_COUNT] = {
                    0x38BDF8FFu, 0xF472B6FFu, 0x34D399FFu
                };

                for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++) {
                    f32 r = 20.0f;
                    Panel ball = Panel(r * 2.0f, r * 2.0f);
                    Body bd = Body_dynamic(vec3f(initX[i], 28.0f, 0.0f), 1.0f, Bound_circle(r));
                    if (ball.pointer && bd.pointer) {
                        Panel_setRadius(ball, r);
                        Panel_setBackground(ball, ballCol[i]);
                        Panel_setBorder(ball, ColorRGBA_pack(240u, 246u, 255u, 220u), 1.5f);
                        Panel_add(arena, ball);

                        Body_setRestitution(bd, 0.72f);
                        Body_setVelocity(bd, vec3f(initVx[i], -80.0f, 0.0f));
                        (discard) World_addBody(w, bd);
                        apSetBody(page, i, bd);

                        ElementMove em = ElementMove(ball, simLoop);
                        if (em.pointer) {
                            ElementMove_attachBody(em, bd);
                            apSetPhysMove(page, i, em);
                        }
                    }
                }
            }

            Panel_add(physCard, arena);
        }

        Panel glidePill = Panel(220.0f, 54.0f);
        if (glidePill.pointer) {
            Panel_setLocation(glidePill, 24.0f, 240.0f);
            Panel_setRadius(glidePill, 6.0f);
            Panel_setBackground(glidePill, 0x3B82F6FFu);
            Panel_setBorder(glidePill, ColorRGBA_pack(191u, 219u, 254u, 255u), 1.5f);

            Label gl = Label("ElementMove_move()", ColorRGBA_pack(240u, 246u, 255u, 255u));
            if (gl.pointer) {
                Label_setFont(gl, "Menlo", 14.0f, true);
                Label_setOffset(gl, 24.0f, 18.0f);
                Panel_addLabel(glidePill, gl);
            }
            Panel_add(physCard, glidePill);

            ElementMove gm = ElementMove(glidePill, simLoop);
            apSetGlideMove(page, gm);
        }

        Panel_add(root, physCard);
    }

    (discard) SimLoop_start(simLoop);
    Panel_onTick(root, onPageTick, page);
    (discard) syncFromSnapshots(page);
    return page;
}

;;DECONSTRUCT
fn AnimationsPage_destroy(AnimationsPage *page)
{
    if (!page)
        return;

    SimLoop loop = apGetLoop(page);
    if (loop.pointer)
        SimLoop_stop(loop);

    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++)
    {
        Anim _a = apGetLaneAnim(page, i);
        Anim_destroy(&_a);
    }

    Track _tr = apGetHeroTrack(page);
    Track_destroy(&_tr);
    Anim _sa = apGetSpringScale(page);
    Anim_destroy(&_sa);

    for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++)
    {
        ElementMove _pm = apGetPhysMove(page, i);
        ElementMove_destroy(&_pm);
    }
    ElementMove _gm = apGetGlideMove(page);
    ElementMove_destroy(&_gm);

    World _w = apGetWorld(page);
    World_destroy(&_w);
    for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++)
    {
        Body _b = apGetBody(page, i);
        Body_destroy(&_b);
    }

    SimLoop_destroy(&loop);

    Panel root = apGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel AnimationsPage_panel(const AnimationsPage *page)
{
    return apGetRoot(page);
}

SimLoop AnimationsPage_simLoop(const AnimationsPage *page)
{
    return apGetLoop(page);
}

Anim AnimationsPage_laneAnim(const AnimationsPage *page, u32 index)
{
    return apGetLaneAnim(page, index);
}

Track AnimationsPage_heroTrack(const AnimationsPage *page)
{
    return apGetHeroTrack(page);
}

Anim AnimationsPage_springScale(const AnimationsPage *page)
{
    return apGetSpringScale(page);
}

World AnimationsPage_world(const AnimationsPage *page)
{
    return apGetWorld(page);
}

Body AnimationsPage_body(const AnimationsPage *page, u32 index)
{
    return apGetBody(page, index);
}

ElementMove AnimationsPage_glideMove(const AnimationsPage *page)
{
    return apGetGlideMove(page);
}

fn AnimationsPage_replayAll(AnimationsPage *page)
{
    if (!page)
        return;

    apSetPaused(page, false);
    SimLoop_setPaused(apGetLoop(page), false);
    Button pb = apGetPauseBtn(page);
    if (pb.pointer)
        Button_setText(pb, "Pause");

    for (u32 i = 0u; i < ANIM_PAGE_CURVE_COUNT; i++) {
        Anim a = apGetLaneAnim(page, i);
        if (a.pointer)
            Anim_restart(a);
    }
    Track tr = apGetHeroTrack(page);
    if (tr.pointer)
        Track_restart(tr);

    World w = apGetWorld(page);
    if (w.pointer) {
        static const f32 initX[ANIM_PAGE_BODY_COUNT] = { 120.0f, 340.0f, 560.0f };
        static const f32 initVx[ANIM_PAGE_BODY_COUNT] = { 180.0f, -140.0f, -210.0f };
        for (u32 i = 0u; i < ANIM_PAGE_BODY_COUNT; i++) {
            Body bd = apGetBody(page, i);
            if (bd.pointer) {
                Body_setPosition(bd, vec3f(initX[i], 28.0f, 0.0f));
                Body_setVelocity(bd, vec3f(initVx[i], -80.0f, 0.0f));
            }
        }
        World_wakeAll(w);
    }

    (discard) syncFromSnapshots(page);
}
