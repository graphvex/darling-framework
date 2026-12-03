/** darling/panel/video_panel.c -- video playback Panel over datamosh VideoStream. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "re/type/re_type.h"
#include "frame/frame.h"
#include "panel/video_panel_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(offsetof(VideoPanelData, base) == 0, "VideoPanel must inherit Panel at offset 0");

#define VIDEO_PANEL_DEFAULT_W 640.0f
#define VIDEO_PANEL_DEFAULT_H 360.0f
#define VIDEO_PANEL_BAR_H     46.0f

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: VideoPanel (graphvex/darling/panel/video_panel.c)
 * ============================================================================
 * Retained video playback Panel inheriting Panel at offset 0. Delegates all
 * background decoding, real-time playback pacing, coalesced fast-forward
 * scrubbing, MediaPool fallback, and zero-copy IOSurface GraphicsBackingImage
 * management down to datamosh's VideoStream. VideoPanel owns strictly UI
 * transport controls and pins the newest universal Image pointer from its
 * VideoStream onto the base Panel for direct collage compositing.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: VideoPanel (panel/video_panel.c)
 * ============================================================================
 * Thin darling playback viewport wrapping datamosh VideoStream + chrome bar.
 *
 * --CONSTANTS----------------------------
 * private  const f32 VIDEO_PANEL_DEFAULT_W         default width (640)
 * private  const f32 VIDEO_PANEL_DEFAULT_H         default height (360)
 * private  const f32 VIDEO_PANEL_BAR_H             transport control bar height
 *
 * --FIELDS-------------------------------
 * public   Panel        base                       inherited Panel at offset 0
 * private  VideoStream stream                     owns datamosh VideoStream, 1:1
 * private  const Image *heldImage                  pinned VideoStream Image slot
 * private  u64          heldSeq                    monotonic frame sequence
 * private  Panel controlBar                 owns bottom transport bar
 * private  Button playPauseBtn               owns Play/Pause toggle button
 * private  Label timeLabel / infoLabel      owns timestamp & metadata labels
 * private  Panel progressTrack / Fill       owns interactive seek track
 *
 * --CONSTRUCTORS-------------------------
 * public   VideoPanel_0 / VideoPanel_2             allocates VideoPanel + VideoStream * --FUNCTIONS----------------------------
 * public   VideoPanel_destroy                      destroys detached VideoPanel public   VideoPanel_bindGraphics                 binds Graphics + fallback ImageArena public   VideoPanel_openFile / openSynthetic     opens media via VideoStream public   VideoPanel_play / pause / togglePlay    transport playback controls
 * public   VideoPanel_seekUs                       queues coalesced fast-forward scrub
 * private  videoPanelCleanupHook                   releases heldImage + destroys VideoStream private  videoPanelTickHook                      acquires newest Image non-blockingly
 * private  videoPanelLayoutHook                    positions bar and fitted Image quad
 *
 * --GETTERS------------------------------
 * public   VideoPanel_panel / stream               borrowed base Panel / VideoStream public   VideoPanel_isPlaying / isUsingBacking   playback and backing-path status
 * public   VideoPanel_progress / positionUs / dur  playback clock queries
 * public   VideoPanel_streamInfo                   cached VideoStreamInfo
 *
 * --SETTERS------------------------------
 * public   VideoPanel_setLoop / setRate            transport configuration
 * ============================================================================
 */

;;GETTER
static Panel VideoPanel_baseMut(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = vp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel VideoPanel_baseConst(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = vp.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static VideoStream VideoPanel_streamField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
    {
        VideoStream emptyS;
        emptyS.id = 0;
        emptyS.pointer = nullptr;
        return emptyS;
    }

    return (*d).stream;
}

;;SETTER
static fn VideoPanel_setStreamField(VideoPanel vp, VideoStream s)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).stream = s;
}

;;GETTER
static const Image *VideoPanel_heldImageField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).heldImage;
}

;;SETTER
static fn VideoPanel_setHeldImageField(VideoPanel vp, const Image *img)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).heldImage = img;
}

;;GETTER
static u64 VideoPanel_heldSeqField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).heldSeq;
}

;;SETTER
static fn VideoPanel_setHeldSeqField(VideoPanel vp, u64 seq)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).heldSeq = seq;
}

;;GETTER
static Panel VideoPanel_controlBarField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).controlBar;
}

;;SETTER
static fn VideoPanel_setControlBarField(VideoPanel vp, Panel p)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).controlBar = p;
}

;;GETTER
static Button VideoPanel_playBtnField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Button_zero();

    return (*d).playPauseBtn;
}

;;SETTER
static fn VideoPanel_setPlayBtnField(VideoPanel vp, Button b)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).playPauseBtn = b;
}

;;GETTER
static Label VideoPanel_timeLabelField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).timeLabel;
}

;;SETTER
static fn VideoPanel_setTimeLabelField(VideoPanel vp, Label l)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).timeLabel = l;
}

;;GETTER
static Label VideoPanel_infoLabelField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).infoLabel;
}

;;SETTER
static fn VideoPanel_setInfoLabelField(VideoPanel vp, Label l)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).infoLabel = l;
}

;;GETTER
static Panel VideoPanel_progressTrackField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).progressTrack;
}

;;SETTER
static fn VideoPanel_setProgressTrackField(VideoPanel vp, Panel p)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).progressTrack = p;
}

;;GETTER
static Panel VideoPanel_progressFillField(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).progressFill;
}

;;SETTER
static fn VideoPanel_setProgressFillField(VideoPanel vp, Panel p)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    (*d).progressFill = p;
}

;;GETTER
static utf8 *VideoPanel_timeTextBuf(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).timeText;
}

;;GETTER
static utf8 *VideoPanel_infoTextBuf(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).infoText;
}

static f32 videoPanelBarHeight(f32 totalH)
{
    if (totalH <= 60.0f)
        return 0.0f;

    if (totalH < 120.0f)
        return totalH * 0.35f;

    return VIDEO_PANEL_BAR_H;
}

static fn videoPanelAttachFrameImage(VideoPanel vp, f32 panelW, f32 panelH)
{
    if (!vp.pointer)
        return;

    Panel base = VideoPanel_baseMut(vp);
    const Image *img = VideoPanel_heldImageField(vp);
    Panel_clearImages(base);
    if (!img || !Image_isValid(img))
        return;

    f32 barH = videoPanelBarHeight(panelH);
    f32 imgH = panelH - barH;
    if (imgH < 1.0f || panelW < 1.0f)
        return;

    Panel_addImageRefFitted(base, img, 0.0f, 0.0f,
                            panelW, imgH, IMAGE_FIT_CONTAIN, 1.0f, true);
}

static fn videoPanelReleaseHeld(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    Panel_clearImages(VideoPanel_baseMut(vp));
    const Image *held = VideoPanel_heldImageField(vp);
    VideoStream stream = VideoPanel_streamField(vp);
    if (held && stream.pointer)
        VideoStream_releaseImage(stream, held);

    VideoPanel_setHeldImageField(vp, nullptr);
    VideoPanel_setHeldSeqField(vp, 0u);
}

static bool videoPanelSwapFrame(VideoPanel vp)
{
    if (!vp.pointer)
        return false;

    VideoStream stream = VideoPanel_streamField(vp);
    if (!stream.pointer)
        return false;

    const Image *prevImg = VideoPanel_heldImageField(vp);
    u64 prevSeq = VideoPanel_heldSeqField(vp);
    u64 nextSeq = prevSeq;
    const Image *nextImg = prevImg
        ? VideoStream_trySwapImage(stream, prevImg, &nextSeq)
        : VideoStream_swapImage(stream, prevImg, &nextSeq);
    if (!nextImg)
        return false;

    if (nextImg == prevImg && nextSeq == prevSeq)
        return false;

    Panel base = VideoPanel_baseMut(vp);
    VideoPanel_setHeldImageField(vp, nextImg);
    VideoPanel_setHeldSeqField(vp, nextSeq);
    Rect rr = Panel_resolvedRect(base);
    f32 w = rr.width >= 1.0f ? rr.width : Panel_width(base);
    f32 h = rr.height >= 1.0f ? rr.height : Panel_height(base);
    videoPanelAttachFrameImage(vp, w, h);
    return true;
}

static fn videoPanelSyncControls(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    Button btn = VideoPanel_playBtnField(vp);
    if (btn.pointer) {
        bool playing = VideoPanel_isPlaying(vp);
        if (Button_isActive(btn) != playing) {
            Button_setText(btn, playing ? "Pause" : "Play");
            Button_setActive(btn, playing);
        }
    }

    Label tl = VideoPanel_timeLabelField(vp);
    utf8 *tbuf = VideoPanel_timeTextBuf(vp);
    if (tl.pointer && tbuf) {
        u64 posSec = VideoPanel_positionUs(vp) / 1000000ULL;
        u64 durSec = VideoPanel_durationUs(vp) / 1000000ULL;
        u32 pm = (u32) (posSec / 60ULL);
        u32 ps = (u32) (posSec % 60ULL);
        u32 dm = (u32) (durSec / 60ULL);
        u32 ds = (u32) (durSec % 60ULL);
        utf8 nextText[VIDEO_PANEL_TIME_BUF_CAP];
        snprintf(nextText, sizeof(nextText), "%02u:%02u / %02u:%02u", pm, ps, dm, ds);
        bool diff = false;
        for (u32 i = 0u; i < VIDEO_PANEL_TIME_BUF_CAP; i++) {
            if (tbuf[i] != nextText[i]) {
                diff = true;
                break;
            }
            if (nextText[i] == '\0')
                break;
        }
        if (diff) {
            snprintf(tbuf, VIDEO_PANEL_TIME_BUF_CAP, "%s", (string) nextText);
            Label_setText(tl, (string) tbuf);
        }
    }

    Panel track = VideoPanel_progressTrackField(vp);
    Panel fill = VideoPanel_progressFillField(vp);
    if (track.pointer && fill.pointer) {
        f32 tw = Panel_width(track);
        f32 prog = VideoPanel_progress(vp);
        Panel_setSize(fill, tw * prog, Panel_height(track));
    }
}

static fn videoPanelSyncStreamInfo(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    Label il = VideoPanel_infoLabelField(vp);
    utf8 *ibuf = VideoPanel_infoTextBuf(vp);
    if (!il.pointer || !ibuf)
        return;

    VideoStreamInfo info = VideoPanel_streamInfo(vp);
    if (info.width == 0u || info.height == 0u) {
        snprintf(ibuf, VIDEO_PANEL_INFO_BUF_CAP, "%s", "No media");
    } else {
        f32 fps = info.fpsDen > 0u ? ((f32) info.fpsNum / (f32) info.fpsDen) : 30.0f;
        string codec = info.codecName ? info.codecName : "raw";
        string pathTag = VideoPanel_isUsingBacking(vp) ? "zero-copy" : "media-pool";
        snprintf(ibuf, VIDEO_PANEL_INFO_BUF_CAP, "%ux%u @ %.1f fps [%s | %s]",
                 info.width, info.height, (d64) fps, codec, pathTag);
    }
    Label_setText(il, (string) ibuf);
}

static fn videoPanelCleanupHook(Panel panel, any ud)
{
    (discard) panel;
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = (VideoPanelData*) ud;
    if (!vp.pointer)
        return;

    videoPanelReleaseHeld(vp);
    VideoStream stream = VideoPanel_streamField(vp);
    if (stream.pointer) {
        VideoStream_destroy(&stream);
        VideoStream emptyS;
        emptyS.id = 0;
        emptyS.pointer = nullptr;
        VideoPanel_setStreamField(vp, emptyS);
    }
}

static fn videoPanelLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = (VideoPanelData*) ud;
    if (!vp.pointer || VideoPanel_baseConst(vp).pointer != panel.pointer)
        return;

    if (resolvedRect.width < 1.0f || resolvedRect.height < 1.0f)
        return;

    Panel bar = VideoPanel_controlBarField(vp);
    f32 barH = videoPanelBarHeight(resolvedRect.height);
    if (bar.pointer) {
        if (barH <= 0.0f) {
            Panel_setVisible(bar, false);
        } else {
            Panel_setVisible(bar, true);
            Panel_setSize(bar, resolvedRect.width, barH);
            Panel_setLocation(bar, 0.0f, resolvedRect.height - barH);

            Button btn = VideoPanel_playBtnField(vp);
            if (btn.pointer)
                Panel_setLocation(Button_panel(btn), 10.0f, (barH - 28.0f) * 0.5f);

            Label tl = VideoPanel_timeLabelField(vp);
            Label il = VideoPanel_infoLabelField(vp);
            if (tl.pointer)
                Label_setOffset(tl, 94.0f, 6.0f);

            if (il.pointer)
                Label_setOffset(il, 94.0f, 22.0f);

            Panel track = VideoPanel_progressTrackField(vp);
            Panel fill = VideoPanel_progressFillField(vp);
            if (track.pointer && fill.pointer) {
                f32 trackX = 248.0f;
                f32 trackW = resolvedRect.width - trackX - 14.0f;
                if (trackW < 36.0f) {
                    trackX = 200.0f;
                    trackW = resolvedRect.width - trackX - 10.0f;
                }
                if (trackW > 12.0f) {
                    Panel_setVisible(track, true);
                    Panel_setLocation(track, trackX, (barH - 8.0f) * 0.5f);
                    Panel_setSize(track, trackW, 8.0f);
                    Panel_setSize(fill, trackW * VideoPanel_progress(vp), 8.0f);
                } else {
                    Panel_setVisible(track, false);
                }
            }
        }
    }

    videoPanelAttachFrameImage(vp, resolvedRect.width, resolvedRect.height);
}

static fn videoPanelOnFrameReady([[maybe_unused]] any ud)
{
    Frame_wake();
}

static bool videoPanelTickHook(Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = (VideoPanelData*) ud;
    if (!vp.pointer || VideoPanel_baseConst(vp).pointer != panel.pointer)
        return false;

    if (!Panel_isVisible(panel)) {
        VideoPanel_setDemand(vp, false);
        return false;
    }

    if (!VideoPanel_hasDemand(vp))
        VideoPanel_setDemand(vp, true);

    bool changed = videoPanelSwapFrame(vp);
    if (changed)
        videoPanelSyncControls(vp);

    return changed;
}

static fn videoPanelOnPlayButton(Button btn, any ud)
{
    (discard) btn;
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = (VideoPanelData*) ud;
    if (!vp.pointer)
        return;

    VideoPanel_togglePlay(vp);
}

static fn videoPanelOnTrackPressed(Panel track, f32 localX, f32 localY, any ud)
{
    (discard) localY;
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = (VideoPanelData*) ud;
    if (!vp.pointer || !track.pointer)
        return;

    f32 w = Panel_width(track);
    if (w <= 1.0f)
        return;

    f32 frac = localX / w;
    if (frac < 0.0f)
        frac = 0.0f;

    if (frac > 1.0f)
        frac = 1.0f;

    u64 dur = VideoPanel_durationUs(vp);
    if (dur > 0u) {
        u64 target = (u64) (frac * (f32) dur);
        VideoPanel_seekUs(vp, target);
    }
}

static bool videoPanelBuildControls(VideoPanel vp, f32 width, f32 height)
{
    Panel base = VideoPanel_baseMut(vp);
    f32 barH = videoPanelBarHeight(height);
    if (barH <= 0.0f)
        barH = VIDEO_PANEL_BAR_H;

    Panel bar = Panel(width, barH);
    if (!bar.pointer)
        return false;

    Panel_setLocation(bar, 0.0f, height > barH ? (height - barH) : 0.0f);
    Panel_setBackground(bar, ColorRGBA_pack(12u, 16u, 25u, 240u));
    Panel_setBorder(bar, ColorRGBA_pack(45u, 60u, 88u, 255u), 1.0f);
    Panel_setRadius(bar, 0.0f);

    Button playBtn = Button("Play", 74.0f, 28.0f);
    if (!playBtn.pointer) {
        Panel_destroy(&bar);
        return false;
    }
    Panel_setLocation(Button_panel(playBtn), 10.0f, (barH - 28.0f) * 0.5f);
    Button_setFont(playBtn, "Helvetica Neue", 12.0f, true);
    Button_setColors(playBtn,
                     ColorRGBA_pack(30u, 58u, 96u, 255u),
                     ColorRGBA_pack(46u, 88u, 142u, 255u),
                     ColorRGBA_pack(22u, 44u, 74u, 255u));
    Button_onClick(playBtn, videoPanelOnPlayButton, vp.pointer);

    Label timeLbl = Label("00:00 / 00:00", ColorRGBA_pack(226u, 236u, 252u, 255u));
    Label infoLbl = Label("No media", ColorRGBA_pack(134u, 166u, 206u, 255u));
    if (!timeLbl.pointer || !infoLbl.pointer) {
        Label_destroy(&timeLbl);
        Label_destroy(&infoLbl);
        Panel_destroy(&bar);
        return false;
    }
    Label_setFont(timeLbl, "Menlo", 11.0f, false);
    Label_setOffset(timeLbl, 94.0f, 6.0f);
    Label_setFont(infoLbl, "Helvetica Neue", 11.0f, false);
    Label_setOffset(infoLbl, 94.0f, 22.0f);

    f32 trackW = width > 262.0f ? (width - 262.0f) : 48.0f;
    Panel track = Panel(trackW, 8.0f);
    Panel fill = Panel(0.0f, 8.0f);
    if (!track.pointer || !fill.pointer) {
        Panel_destroy(&fill);
        Panel_destroy(&track);
        Label_destroy(&timeLbl);
        Label_destroy(&infoLbl);
        Panel_destroy(&bar);
        return false;
    }

    Panel_setLocation(track, 248.0f, (barH - 8.0f) * 0.5f);
    Panel_setRadius(track, 4.0f);
    Panel_setBackground(track, ColorRGBA_pack(30u, 41u, 59u, 255u));
    Panel_setRadius(fill, 4.0f);
    Panel_setBackground(fill, ColorRGBA_pack(56u, 189u, 248u, 255u));
    Panel_setPointerEvents(fill, PANEL_POINTER_NONE);
    Panel_add(track, fill);

    MouseAdapter ma = MouseAdapter_0();
    MouseAdapter_setMousePressed(&ma, videoPanelOnTrackPressed);
    MouseAdapter_setUserdata(&ma, vp.pointer);
    MouseEvent_bindAdapter(track, ma);

    if (!Panel_add(bar, Button_panel(playBtn)) ||
        !Panel_addLabel(bar, timeLbl) ||
        !Panel_addLabel(bar, infoLbl) ||
        !Panel_add(bar, track) ||
        !Panel_add(base, bar)) {
        Panel_destroy(&bar);
        return false;
    }

    VideoPanel_setControlBarField(vp, bar);
    VideoPanel_setPlayBtnField(vp, playBtn);
    VideoPanel_setTimeLabelField(vp, timeLbl);
    VideoPanel_setInfoLabelField(vp, infoLbl);
    VideoPanel_setProgressTrackField(vp, track);
    VideoPanel_setProgressFillField(vp, fill);
    return true;
}

;;CONSTRUCTOR
VideoPanel VideoPanel_2(f32 width, f32 height)
{
    f32 safeW = (isfinite(width) && width >= 1.0f) ? width : VIDEO_PANEL_DEFAULT_W;
    f32 safeH = (isfinite(height) && height >= 1.0f) ? height : VIDEO_PANEL_DEFAULT_H;

    VideoPanelData *d = (VideoPanelData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(VideoPanelData));
    if (!d)
        return VideoPanel_zero();

    memset(d, 0, sizeof(VideoPanelData));
    VideoPanel vp = VideoPanel_zero();
    vp.id = TYPE_BYTE_ARRAY;
    vp.pointer = d;
    Panel base = VideoPanel_baseMut(vp);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), safeW, safeH, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), vp.pointer);
        return VideoPanel_zero();
    }

    Panel_setBackground(base, ColorRGBA_pack(10u, 14u, 22u, 255u));
    Panel_setBorder(base, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.5f);
    Panel_setRadius(base, 10.0f);
    Panel_setClipsChildren(base, true);

    VideoStream stream = VideoStream();
    if (!stream.pointer) {
        Panel_destroy(&base);
        return VideoPanel_zero();
    }
    VideoStream_setOnFrameReady(stream, videoPanelOnFrameReady, nullptr);
    VideoPanel_setStreamField(vp, stream);

    if (!videoPanelBuildControls(vp, safeW, safeH)) {
        VideoStream_destroy(&stream);
        VideoStream emptyS;
        emptyS.id = 0;
        emptyS.pointer = nullptr;
        VideoPanel_setStreamField(vp, emptyS);
        Panel_destroy(&base);
        return VideoPanel_zero();
    }

    Panel_setOnCleanup(base, videoPanelCleanupHook, vp.pointer);
    Panel_setOnLayout(base, videoPanelLayoutHook, vp.pointer);
    Panel_onTick(base, videoPanelTickHook, vp.pointer);
    videoPanelSyncControls(vp);
    videoPanelSyncStreamInfo(vp);
    return vp;
}

;;CONSTRUCTOR
VideoPanel VideoPanel_0()
{
    return VideoPanel_2(VIDEO_PANEL_DEFAULT_W, VIDEO_PANEL_DEFAULT_H);
}

;;DECONSTRUCT
fn VideoPanel_destroy(VideoPanel *vp)
{
    if (!vp)
        return;

    Panel base = VideoPanel_baseMut(*vp);
    if (Panel_parent(base).pointer || Panel_isOwnedByFrame(base)) {
        THROW("VideoPanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    Panel_destroy(&base);
}

;;GETTER
Panel VideoPanel_panel(VideoPanel vp)
{
    return (Panel ) VideoPanel_baseConst(vp);
}

;;GETTER
VideoStream VideoPanel_stream(VideoPanel vp)
{
    return VideoPanel_streamField(vp);
}

fn VideoPanel_bindGraphics(VideoPanel vp, Graphics g, ImageArena arena)
{
    if (!vp.pointer)
        return;

    videoPanelReleaseHeld(vp);
    VideoStream_bindGraphics(VideoPanel_streamField(vp), g, arena);
    (discard) videoPanelSwapFrame(vp);
    videoPanelSyncStreamInfo(vp);
}

bool VideoPanel_openFile(VideoPanel vp, string path)
{
    if (!vp.pointer || !path || path[0] == '\0')
        return false;

    videoPanelReleaseHeld(vp);
    bool ok = VideoStream_openFile(VideoPanel_streamField(vp), path);
    if (ok)
        (discard) videoPanelSwapFrame(vp);

    videoPanelSyncStreamInfo(vp);
    videoPanelSyncControls(vp);
    return ok;
}

bool VideoPanel_openSynthetic(VideoPanel vp, u32 width, u32 height, u32 fps, u32 frameCount)
{
    if (!vp.pointer || width == 0u || height == 0u || frameCount == 0u)
        return false;

    videoPanelReleaseHeld(vp);
    bool ok = VideoStream_openSynthetic(VideoPanel_streamField(vp), width, height, fps, frameCount);
    if (ok)
        (discard) videoPanelSwapFrame(vp);

    videoPanelSyncStreamInfo(vp);
    videoPanelSyncControls(vp);
    return ok;
}

fn VideoPanel_setDemand(VideoPanel vp, bool visible)
{
    if (!vp.pointer)
        return;

    VideoStream_setDemand(VideoPanel_streamField(vp), visible);
}

;;GETTER
bool VideoPanel_hasDemand(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return false;

    return VideoStream_hasDemand(VideoPanel_streamField(vp));
}

fn VideoPanel_play(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    VideoStream_play(VideoPanel_streamField(vp));
    videoPanelSyncControls(vp);
}

fn VideoPanel_pause(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    VideoStream_pause(VideoPanel_streamField(vp));
    videoPanelSyncControls(vp);
}

fn VideoPanel_togglePlay(VideoPanel vp)
{
    if (!vp.pointer)
        return;

    VideoStream_togglePlay(VideoPanel_streamField(vp));
    videoPanelSyncControls(vp);
}

;;GETTER
bool VideoPanel_isPlaying(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return false;

    return VideoStream_isPlaying(VideoPanel_streamField(vp));
}

;;GETTER
bool VideoPanel_isUsingBacking(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return false;

    return VideoStream_isUsingBacking(VideoPanel_streamField(vp));
}

;;SETTER
fn VideoPanel_setLoop(VideoPanel vp, bool loop)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    VideoStream_setLoop(VideoPanel_streamField(vp), loop);
}

;;SETTER
fn VideoPanel_setRate(VideoPanel vp, f32 rate)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return;

    VideoStream_setRate(VideoPanel_streamField(vp), rate);
}

bool VideoPanel_seekUs(VideoPanel vp, u64 targetUs)
{
    if (!vp.pointer)
        return false;

    bool ok = VideoStream_seekUs(VideoPanel_streamField(vp), targetUs);
    videoPanelSyncControls(vp);
    return ok;
}

;;GETTER
f32 VideoPanel_progress(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return VideoStream_progress(VideoPanel_streamField(vp));
}

;;GETTER
u64 VideoPanel_positionUs(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return 0u;

    return VideoStream_positionUs(VideoPanel_streamField(vp));
}

;;GETTER
u64 VideoPanel_durationUs(VideoPanel vp)
{
    VideoPanelData *d = vp.pointer;
    if (!d || d == FREED)
        return 0u;

    return VideoStream_durationUs(VideoPanel_streamField(vp));
}

;;GETTER
VideoStreamInfo VideoPanel_streamInfo(VideoPanel vp)
{
    return VideoStream_streamInfo(VideoPanel_streamField(vp));
}
