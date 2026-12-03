#include "vex.h"
#include "pages/video/video_page.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: VideoPage
 * ============================================================================
 * Interactive DarlingDemo exhibit showcasing VideoPanel backed by datamosh's
 * isolated MediaPool/MediaArena, VideoDecoder_synthetic (deterministic 180-frame
 * 6s demo stream), and VideoDecoder_avf file playback via FileDialog_open.
 * Includes Play/Pause, Loop, 0.5x/1.0x/2.0x speed presets, Seek 0%/50%,
 * interactive scrub Slider, and live codec/resolution/position telemetry.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: VideoPage (test/pages/video/video_page.c)
 * ============================================================================
 * Scrollable column hosting a live VideoPanel viewport, interactive seek
 * Slider, transport/speed/file toolbar, and stream telemetry readout.
 *
 * --CONSTRUCTORS-------------------------
 * public   VideoPage_3(...)         builds the VideoPanel exhibit
 *
 * --FUNCTIONS----------------------------
 * public   VideoPage_destroy(...)   frees page wrapper and unmounted root
 * public   VideoPage_panel(...)     returns root Panel  public   VideoPage_videoPanel     returns live VideoPanel widget
 * private  videoSyncReadout(...)    updates telemetry, slider, and buttons
 * private  onVideoPageTick(...)     syncs UI telemetry during playback
 * private  onVideoSeekChanged(...)  seeks stream from interactive Slider  private  onTogglePlay(...)        toggles playback state
 * private  onToggleLoop(...)        toggles stream looping
 * private  onRateHalf(...)          sets playback rate to 0.5x
 * private  onRateNormal(...)        sets playback rate to 1.0x
 * private  onRateDouble(...)        sets playback rate to 2.0x
 * private  onSeekStart(...)         seeks stream to 0%
 * private  onSeekHalf(...)          seeks stream to 50%
 * private  onOpenFile(...)          opens media file via FileDialog_open
 *
 * --GETTERS------------------------------
 * private  videoGetRoot(...)        borrows root Panel  private  videoGetPanel(...)       borrows live VideoPanel  private  videoGetSlider(...)      borrows seek Slider  private  videoGetPlayBtn(...)     borrows Play/Pause Button  private  videoGetLoopBtn(...)     borrows Loop Button  private  videoGetRateBtn(...)     borrows rate preset Button 0..2
 * private  videoGetReadout(...)     borrows telemetry Label  private  videoGetStatus(...)      borrows file status Label  private  videoGetLoop(...)        returns loop state flag
 * private  videoGetRate(...)        returns active playback rate
 * private  videoGetReadoutBuf(...)  borrows telemetry buffer
 * private  videoGetStatusBuf(...)   borrows status buffer
 * private  videoThemeGraphics(...)  borrows DemoTheme Graphics context
 * private  videoThemeArena(...)     borrows DemoTheme ImageArena  private  streamCodec(...)         returns codec name from VideoStreamInfo
 * private  streamWidth(...)         returns pixel width from VideoStreamInfo
 * private  streamHeight(...)        returns pixel height from VideoStreamInfo
 * private  streamFpsNum(...)        returns fps numerator from VideoStreamInfo
 * private  streamFpsDen(...)        returns fps denominator from VideoStreamInfo
 *
 * --SETTERS------------------------------
 * private  videoSetRoot(...)        stores root Panel  private  videoSetFlow(...)        stores flow FlexPanel  private  videoSetPanel(...)       stores VideoPanel  private  videoSetSlider(...)      stores seek Slider  private  videoSetPlayBtn(...)     stores Play/Pause Button  private  videoSetLoopBtn(...)     stores Loop Button  private  videoSetRateBtn(...)     stores rate preset Button 0..2
 * private  videoSetReadout(...)     stores telemetry Label  private  videoSetStatus(...)      stores file status Label  private  videoSetLoop(...)        stores loop state flag
 * private  videoSetRate(...)        stores active playback rate
 * ============================================================================
 */

;;GETTER
static Panel videoGetRoot(const VideoPage *p)
{
    if (!p)
        return Panel_zero();

    return (*p).root;
}

;;SETTER
static fn videoSetRoot(VideoPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}

;;SETTER
static fn videoSetFlow(VideoPage *p, FlexPanel flow)
{
    if (p)
        (*p).flow = flow;
}

;;GETTER
static VideoPanel videoGetPanel(const VideoPage *p)
{
    if (!p)
        return VideoPanel_zero();

    return (*p).video;
}

;;SETTER
static fn videoSetPanel(VideoPage *p, VideoPanel vp)
{
    if (p)
        (*p).video = vp;
}

;;GETTER
static Slider videoGetSlider(const VideoPage *p)
{
    if (!p)
        return Slider_zero();

    return (*p).seekSlider;
}

;;SETTER
static fn videoSetSlider(VideoPage *p, Slider s)
{
    if (p)
        (*p).seekSlider = s;
}

;;GETTER
static Button videoGetPlayBtn(const VideoPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).playBtn;
}

;;SETTER
static fn videoSetPlayBtn(VideoPage *p, Button b)
{
    if (p)
        (*p).playBtn = b;
}

;;GETTER
static Button videoGetLoopBtn(const VideoPage *p)
{
    if (!p)
        return Button_zero();

    return (*p).loopBtn;
}

;;SETTER
static fn videoSetLoopBtn(VideoPage *p, Button b)
{
    if (p)
        (*p).loopBtn = b;
}

;;GETTER
static Button videoGetRateBtn(const VideoPage *p, u32 idx)
{
    if (!p || idx >= 3u)
        return Button_zero();

    return (*p).rateBtns[idx];
}

;;SETTER
static fn videoSetRateBtn(VideoPage *p, u32 idx, Button b)
{
    if (p && idx < 3u)
        (*p).rateBtns[idx] = b;
}

;;GETTER
static Label videoGetReadout(const VideoPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).readout;
}

;;SETTER
static fn videoSetReadout(VideoPage *p, Label l)
{
    if (p)
        (*p).readout = l;
}

;;GETTER
static Label videoGetStatus(const VideoPage *p)
{
    if (!p)
        return Label_zero();

    return (*p).fileStatus;
}

;;SETTER
static fn videoSetStatus(VideoPage *p, Label l)
{
    if (p)
        (*p).fileStatus = l;
}

;;GETTER
static bool videoGetLoop(const VideoPage *p)
{
    if (!p)
        return false;

    return (*p).loopEnabled;
}

;;SETTER
static fn videoSetLoop(VideoPage *p, bool loop)
{
    if (p)
        (*p).loopEnabled = loop;
}

;;GETTER
static f32 videoGetRate(const VideoPage *p)
{
    if (!p)
        return 1.0f;

    return (*p).activeRate;
}

;;SETTER
static fn videoSetRate(VideoPage *p, f32 rate)
{
    if (p)
        (*p).activeRate = rate;
}

;;GETTER
static utf8 *videoGetReadoutBuf(VideoPage *p)
{
    if (!p)
        return nullptr;

    return (*p).readoutBuf;
}

;;GETTER
static utf8 *videoGetStatusBuf(VideoPage *p)
{
    if (!p)
        return nullptr;

    return (*p).statusBuf;
}

;;GETTER
static NativeFileDialog videoGetPicker(const VideoPage *p)
{
    if (!p)
        return NativeFileDialog_zero();

    return (*p).picker;
}

;;SETTER
static fn videoSetPicker(VideoPage *p, NativeFileDialog picker)
{
    if (p)
        (*p).picker = picker;
}

;;GETTER
static Graphics videoThemeGraphics(const DemoTheme *t)
{
    if (!t)
    {
        Graphics _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).graphics;
}

;;GETTER
static ImageArena videoThemeArena(const DemoTheme *t)
{
    if (!t)
    {
        ImageArena _z;
        _z.id = 0;
        _z.pointer = nullptr;
        return _z;
    }

    return (*t).assetArena;
}

;;GETTER
static string streamCodec(const VideoStreamInfo *info)
{
    if (!info || !(*info).codecName)
        return "none";

    return (*info).codecName;
}

;;GETTER
static u32 streamWidth(const VideoStreamInfo *info)
{
    if (!info)
        return 0u;

    return (*info).width;
}

;;GETTER
static u32 streamHeight(const VideoStreamInfo *info)
{
    if (!info)
        return 0u;

    return (*info).height;
}

;;GETTER
static u32 streamFpsNum(const VideoStreamInfo *info)
{
    if (!info)
        return 0u;

    return (*info).fpsNum;
}

;;GETTER
static u32 streamFpsDen(const VideoStreamInfo *info)
{
    if (!info)
        return 0u;

    return (*info).fpsDen;
}

static fn videoSyncReadout(VideoPage *page)
{
    if (!page)
        return;

    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    bool playing = VideoPanel_isPlaying(vp);
    bool loop = videoGetLoop(page);
    f32 rate = videoGetRate(page);

    Button playBtn = videoGetPlayBtn(page);
    if (playBtn.pointer && Button_isActive(playBtn) != playing) {
        Button_setText(playBtn, playing ? "Pause" : "Play");
        Button_setActive(playBtn, playing);
    }

    Button loopBtn = videoGetLoopBtn(page);
    if (loopBtn.pointer && Button_isActive(loopBtn) != loop) {
        Button_setText(loopBtn, loop ? "Loop: ON" : "Loop: OFF");
        Button_setActive(loopBtn, loop);
    }

    static const f32 rates[3] = { 0.5f, 1.0f, 2.0f };
    for (u32 i = 0u; i < 3u; i++) {
        Button rb = videoGetRateBtn(page, i);
        if (rb.pointer) {
            f32 diff = rate - rates[i];
            if (diff < 0.0f)
                diff = -diff;

            Button_setActive(rb, diff < 0.05f);
        }
    }

    f32 prog = VideoPanel_progress(vp);
    Slider sl = videoGetSlider(page);
    if (sl.pointer) {
        f32 pDiff = prog - Slider_value(sl);
        if (pDiff < 0.0f)
            pDiff = -pDiff;

        if (pDiff > 0.0005f)
            Slider_setValue(sl, prog);
    }

    Label ro = videoGetReadout(page);
    utf8 *buf = videoGetReadoutBuf(page);
    if (ro.pointer && buf) {
        VideoStreamInfo info = VideoPanel_streamInfo(vp);
        u32 w = streamWidth(&info);
        u32 h = streamHeight(&info);
        u32 fnum = streamFpsNum(&info);
        u32 fden = streamFpsDen(&info);
        f32 fps = fden > 0u ? ((f32) fnum / (f32) fden) : 0.0f;
        u64 posUs = VideoPanel_positionUs(vp);
        u64 durUs = VideoPanel_durationUs(vp);
        d64 posSec = (d64) posUs / 1000000.0;
        d64 durSec = (d64) durUs / 1000000.0;
        utf8 nextBuf[192];
        snprintf(nextBuf, sizeof(nextBuf),
                 "Codec: %s | %ux%u @ %.1f fps | Pos: %.2fs / %.2fs (%.0f%%) | %.1fx",
                 streamCodec(&info), w, h, (d64) fps, posSec, durSec,
                 (d64) (prog * 100.0f), (d64) rate);
        bool diff = false;
        for (u32 i = 0u; i < 192u; i++) {
            if (buf[i] != nextBuf[i]) {
                diff = true;
                break;
            }
            if (nextBuf[i] == '\0')
                break;
        }
        if (diff) {
            snprintf(buf, 192u, "%s", (string) nextBuf);
            Label_setText(ro, (string) buf);
        }
    }
}

static fn videoSetStatusMessage(VideoPage *page, string msg)
{
    if (!page)
        return;

    Label st = videoGetStatus(page);
    utf8 *sbuf = videoGetStatusBuf(page);
    if (st.pointer && sbuf) {
        snprintf(sbuf, 256u, "%s", msg ? msg : "");
        Label_setText(st, (string) sbuf);
    }
}

static bool onVideoPageTick([[maybe_unused]] Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    if (!page)
        return false;

    NativeFileDialog picker = videoGetPicker(page);
    bool accepted = false;
    utf8 chosenPath[RE_FILE_DIALOG_PATH_CAP];
    memset(chosenPath, 0, sizeof(chosenPath));

    if (picker.pointer && NativeFileDialog_pollResult(picker, &accepted, chosenPath, sizeof(chosenPath))) {
        VideoPanel vp = videoGetPanel(page);
        if (!accepted) {
            videoSetStatusMessage(page, "File dialog dismissed -- keeping active video stream");
        } else if (vp.pointer && VideoPanel_openFile(vp, (string) chosenPath)) {
            utf8 msg[256];
            snprintf(msg, sizeof(msg), "Loaded file: %s", (string) chosenPath);
            videoSetStatusMessage(page, (string) msg);
            VideoPanel_play(vp);
        } else {
            utf8 msg[256];
            snprintf(msg, sizeof(msg), "Could not decode file: %s", (string) chosenPath);
            videoSetStatusMessage(page, (string) msg);
        }
    }

    videoSyncReadout(page);
    return picker.pointer ? NativeFileDialog_isPending(picker) : false;
}

static fn onVideoSeekChanged([[maybe_unused]] Slider s, f32 value, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    u64 dur = VideoPanel_durationUs(vp);
    if (dur > 0u) {
        f32 clamped = value;
        if (clamped < 0.0f)
            clamped = 0.0f;
        if (clamped > 1.0f)
            clamped = 1.0f;

        u64 target = (u64) ((d64) clamped * (d64) dur);
        VideoPanel_seekUs(vp, target);
    }
    videoSyncReadout(page);
}

static fn onTogglePlay([[maybe_unused]] Button btn, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    VideoPanel_togglePlay(vp);
    videoSyncReadout(page);
}

static fn onToggleLoop([[maybe_unused]] Button btn, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    bool next = !videoGetLoop(page);
    videoSetLoop(page, next);
    VideoPanel_setLoop(vp, next);
    videoSyncReadout(page);
}

static fn applyPlaybackRate(VideoPage *page, f32 rate)
{
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    videoSetRate(page, rate);
    VideoPanel_setRate(vp, rate);
    videoSyncReadout(page);
}

static fn onRateHalf([[maybe_unused]] Button btn, any ud)
{
    applyPlaybackRate((VideoPage*) ud, 0.5f);
}

static fn onRateNormal([[maybe_unused]] Button btn, any ud)
{
    applyPlaybackRate((VideoPage*) ud, 1.0f);
}

static fn onRateDouble([[maybe_unused]] Button btn, any ud)
{
    applyPlaybackRate((VideoPage*) ud, 2.0f);
}

static fn onSeekStart([[maybe_unused]] Button btn, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    VideoPanel_seekUs(vp, 0u);
    videoSyncReadout(page);
}

static fn onSeekHalf([[maybe_unused]] Button btn, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    VideoPanel vp = videoGetPanel(page);
    if (!vp.pointer)
        return;

    u64 dur = VideoPanel_durationUs(vp);
    VideoPanel_seekUs(vp, dur / 2u);
    videoSyncReadout(page);
}

static fn onOpenFile([[maybe_unused]] Button btn, any ud)
{
    VideoPage *page = (VideoPage*) ud;
    if (!page || !videoGetPanel(page).pointer)
        return;

    NativeFileDialog picker = videoGetPicker(page);
    if (!picker.pointer)
        return;

    if (NativeFileDialog_isPending(picker))
        return;

    if (NativeFileDialog_showAsync(picker))
        videoSetStatusMessage(page, "Choosing video file (playback continues)...");
    else
        videoSetStatusMessage(page, "Failed to queue file picker on re IoThread");
}

static Button makeVideoBtn(string label, ButtonClickFn cb, any ud)
{
    Button b = Button(label, SIZE_AUTO, 34.0f);
    if (!b.pointer)
        return Button_zero();

    Button_setFont(b, "Menlo", 13.0f, true);
    Button_onClick(b, cb, ud);
    return b;
}

;;CONSTRUCTOR
VideoPage *VideoPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    VideoPage *page = (VideoPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(VideoPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(VideoPage));
    NativeFileDialog picker = NativeFileDialog(RE_FILE_DIALOG_OPEN, "Open Video");
    if (picker.pointer)
        NativeFileDialog_setFilterExt(picker, "mov,mp4,m4v,3gp");
    videoSetPicker(page, picker);
    videoSetLoop(page, true);
    videoSetRate(page, 1.0f);

    f32 innerW = width - 32.0f;
    f32 playerW = innerW - 16.0f;
    f32 playerH = playerW * (9.0f / 16.0f) + 46.0f;
    if (playerH < 520.0f)
        playerH = 520.0f;
    if (playerH > 760.0f)
        playerH = 760.0f;

    f32 minPageH = playerH + 356.0f;
    f32 pageH = height > minPageH ? height : minPageH;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(11u, 15u, 24u, 255u));
    Panel_setTag(root, "page_video");
    videoSetRoot(page, root);
    videoSetFlow(page, flow);

    Panel flowPanel = FlexPanel_panel(flow);
    Panel_setRadius(flowPanel, 0.0f);
    Panel_setBackground(flowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flowPanel, true);
    FlexPanel_setPadding(flow, 16.0f, 16.0f);
    FlexPanel_setGap(flow, 14.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flowPanel);

    Panel hdr = Panel(innerW, 60.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("VideoPanel -- Isolated MediaPool & Decoder Seam",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("NV12 background decode loop + AVFoundation playback + out-of-process file picker",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 26.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 34.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel stageCard = Panel(innerW, playerH + 16.0f);
    if (stageCard.pointer) {
        Panel_setRadius(stageCard, 6.0f);
        Panel_setBackground(stageCard, ColorRGBA_pack(8u, 11u, 18u, 255u));
        Panel_setBorder(stageCard, ColorRGBA_pack(48u, 68u, 104u, 255u), 1.0f);

        VideoPanel vp = VideoPanel(playerW, playerH);
        if (vp.pointer) {
            Panel vpPanel = VideoPanel_panel(vp);
            Panel_setStickiness(vpPanel, true, true, false, false);
            Panel_setPaddingEdges(vpPanel, 0.0f, 8.0f, 0.0f, 8.0f);
            Panel_setLocation(vpPanel, 0.0f, 8.0f);
            VideoPanel_bindGraphics(vp, videoThemeGraphics(theme), videoThemeArena(theme));
            (discard) VideoPanel_openSynthetic(vp, 320u, 180u, 30u, 180u);
            VideoPanel_setLoop(vp, true);
            VideoPanel_setRate(vp, 1.0f);
            Panel_add(stageCard, vpPanel);
            videoSetPanel(page, vp);
        }
        FlexPanel_add(flow, stageCard);
    }

    Panel ctrlCard = Panel(innerW, 214.0f);
    if (ctrlCard.pointer) {
        Panel_setRadius(ctrlCard, 6.0f);
        Panel_setBackground(ctrlCard, ColorRGBA_pack(18u, 25u, 40u, 255u));
        Panel_setBorder(ctrlCard, ColorRGBA_pack(44u, 62u, 96u, 255u), 1.5f);

        Label seekLbl = Label("Seek:", ColorRGBA_pack(190u, 215u, 250u, 255u));
        if (seekLbl.pointer) {
            Label_setFont(seekLbl, "Menlo", 14.0f, true);
            Label_setOffset(seekLbl, 16.0f, 16.0f);
            Panel_addLabel(ctrlCard, seekLbl);
        }

        Slider seek = Slider(innerW - 104.0f, 18.0f);
        if (seek.pointer) {
            Panel seekPanel = Slider_panel(seek);
            Panel_setStickiness(seekPanel, true, true, false, false);
            Panel_setPaddingEdges(seekPanel, 0.0f, 16.0f, 0.0f, 82.0f);
            Panel_setLocation(seekPanel, 0.0f, 16.0f);
            Panel_setRadius(seekPanel, 9.0f);
            Slider_setRange(seek, 0.0f, 1.0f);
            Slider_setShowHandle(seek, true);
            Panel handle = Slider_handle(seek);
            if (handle.pointer)
                Panel_setRadius(handle, 9.0f);

            Slider_setValue(seek, 0.0f);
            Slider_onChange(seek, onVideoSeekChanged, page);
            Panel_add(ctrlCard, seekPanel);
            videoSetSlider(page, seek);
        }

        FlexPanel row1 = FlexPanel(FLEX_ROW, innerW - 32.0f, 36.0f);
        if (row1.pointer) {
            Panel rowPanel = FlexPanel_panel(row1);
            Panel_setLocation(rowPanel, 16.0f, 48.0f);
            Panel_setBackground(rowPanel, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row1, 10.0f);
            FlexPanel_setAlign(row1, FLEX_CENTER);

            Button bPlay = makeVideoBtn("Play", onTogglePlay, page);
            Button bLoop = makeVideoBtn("Loop: ON", onToggleLoop, page);
            Button bR0 = makeVideoBtn("0.5x", onRateHalf, page);
            Button bR1 = makeVideoBtn("1.0x", onRateNormal, page);
            Button bR2 = makeVideoBtn("2.0x", onRateDouble, page);

            videoSetPlayBtn(page, bPlay);
            videoSetLoopBtn(page, bLoop);
            videoSetRateBtn(page, 0u, bR0);
            videoSetRateBtn(page, 1u, bR1);
            videoSetRateBtn(page, 2u, bR2);

            if (bPlay.pointer)
                FlexPanel_add(row1, bPlay);
            if (bLoop.pointer)
                FlexPanel_add(row1, bLoop);
            if (bR0.pointer)
                FlexPanel_add(row1, bR0);
            if (bR1.pointer)
                FlexPanel_add(row1, bR1);
            if (bR2.pointer)
                FlexPanel_add(row1, bR2);

            Panel_add(ctrlCard, rowPanel);
        }

        FlexPanel row2 = FlexPanel(FLEX_ROW, innerW - 32.0f, 36.0f);
        if (row2.pointer) {
            Panel row2Panel = FlexPanel_panel(row2);
            Panel_setLocation(row2Panel, 16.0f, 92.0f);
            Panel_setBackground(row2Panel, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(row2, 10.0f);
            FlexPanel_setAlign(row2, FLEX_CENTER);

            Button bS0 = makeVideoBtn("Seek 0%", onSeekStart, page);
            Button bS5 = makeVideoBtn("Seek 50%", onSeekHalf, page);
            Button bOpen = makeVideoBtn("Open Video File...", onOpenFile, page);

            if (bS0.pointer)
                FlexPanel_add(row2, bS0);
            if (bS5.pointer)
                FlexPanel_add(row2, bS5);
            if (bOpen.pointer)
                FlexPanel_add(row2, bOpen);

            Panel_add(ctrlCard, row2Panel);
        }

        Label ro = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        if (ro.pointer) {
            Label_setFont(ro, "Menlo", 14.0f, false);
            Label_setOffset(ro, 16.0f, 144.0f);
            Panel_addLabel(ctrlCard, ro);
            videoSetReadout(page, ro);
        }

        Label st = Label("", ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (st.pointer) {
            Label_setFont(st, "Menlo", 13.0f, false);
            Label_setOffset(st, 16.0f, 174.0f);
            Panel_addLabel(ctrlCard, st);
            videoSetStatus(page, st);
        }

        Panel_onTick(ctrlCard, onVideoPageTick, page);
        FlexPanel_add(flow, ctrlCard);
    }

    videoSetStatusMessage(page, "Source: Synthetic 320x180 @ 30fps (180 frames / 6.0s deterministic stream)");
    videoSyncReadout(page);
    return page;
}

;;DECONSTRUCT
fn VideoPage_destroy(VideoPage *page)
{
    if (!page)
        return;

    NativeFileDialog picker = videoGetPicker(page);
    if (picker.pointer) {
        NativeFileDialog_destroy(&picker);
        videoSetPicker(page, NativeFileDialog_zero());
    }

    Panel root = videoGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel VideoPage_panel(const VideoPage *page)
{
    return videoGetRoot(page);
}

VideoPanel VideoPage_videoPanel(const VideoPage *page)
{
    return videoGetPanel(page);
}
