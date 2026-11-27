/** darling/panel/video_panel.c -- video playback Panel inheriting Panel at offset 0. */

#define DARLING_PANEL_IMPL
#include "vex.h"
#include "panel/video_panel_internal.h"
#include "nio/darling_memory.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

_Static_assert(offsetof(VideoPanel, base) == 0, "VideoPanel must inherit Panel at offset 0");

#define VIDEO_PANEL_DEFAULT_W      640.0f
#define VIDEO_PANEL_DEFAULT_H      360.0f
#define VIDEO_PANEL_BAR_H          46.0f
#define VIDEO_PANEL_POOL_BYTES     (4u * 1024u * 1024u)
#define VIDEO_PANEL_CATCHUP_LIMIT  8u

;;INHERITS("Panel")
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: VideoPanel (graphvex/darling/panel/video_panel.c)
 * ============================================================================
 * Video playback widget inheriting Panel at offset 0. Runs a dedicated
 * real-time background decode thread backed by double-buffered MediaArenas
 * inside an isolated guard-paged MediaPool. The UI/Frame thread never blocks
 * on video decoding or seeking -- Panel_onTick acquires the latest decoded
 * frame non-blockingly via trylock and uploads it into a cached VideoArena
 * GraphicsImage while the background thread paces playback and coalesces seeks.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: VideoPanel (panel/video_panel.c)
 * ============================================================================
 * Retained media playback Panel with dedicated background decode thread.
 *
 * --CONSTANTS----------------------------
 * private  const f32   VIDEO_PANEL_DEFAULT_W      default width (640)
 * private  const f32   VIDEO_PANEL_DEFAULT_H      default height (360)
 * private  const f32   VIDEO_PANEL_BAR_H          transport control bar height
 * private  const bytes VIDEO_PANEL_POOL_BYTES     initial isolated MediaPool (32 MiB)
 * private  const u32   VIDEO_PANEL_CATCHUP_LIMIT  max sequential catchup frames
 *
 * --CONSTRUCTORS-------------------------
 * public   VideoPanel_0                           default 640x360 VideoPanel
 * public   VideoPanel_2                           sized VideoPanel(width, height)
 * public   VideoPanel_destroy                     destroys detached VideoPanel
 *
 * --FUNCTIONS----------------------------
 * public   VideoPanel_bindGraphics                binds Graphics and VideoArena
 * public   VideoPanel_openFile                    opens video file via AVFoundation
 * public   VideoPanel_openSynthetic               opens synthetic test stream
 * public   VideoPanel_play / pause / togglePlay   transport playback controls
 * public   VideoPanel_seekUs                      queues non-blocking coalesced seek
 * private  videoPanelDecodeLoop                   dedicated real-time decode thread
 * private  videoPanelCleanupHook                  stops thread and tears down resources
 * private  videoPanelTickHook                     acquires latest frame non-blockingly
 * private  videoPanelLayoutHook                   positions bar and video quad
 *
 * --GETTERS------------------------------
 * public   VideoPanel_panel                       returns base Panel pointer
 * public   VideoPanel_isPlaying                   returns active playback state
 * public   VideoPanel_progress                    returns progress in [0, 1]
 * public   VideoPanel_positionUs / durationUs     returns playback timestamps
 * public   VideoPanel_streamInfo                  returns VideoStreamInfo
 *
 * --SETTERS------------------------------
 * public   VideoPanel_setLoop                     toggles loop playback
 * public   VideoPanel_setRate                     sets speed multiplier
 * ============================================================================
 */

;;GETTER
static Panel *VideoPanel_baseMut(VideoPanel *vp)
{
    return vp ? &(*vp).base : nullptr;
}

;;GETTER
static const Panel *VideoPanel_baseConst(const VideoPanel *vp)
{
    return vp ? &(*vp).base : nullptr;
}

;;GETTER
static MediaPool *VideoPanel_poolField(const VideoPanel *vp)
{
    return vp ? (*vp).mediaPool : nullptr;
}

;;SETTER
static fn VideoPanel_setPoolField(VideoPanel *vp, MediaPool *p)
{
    if (vp)
        (*vp).mediaPool = p;
}

;;GETTER
static MediaArena *VideoPanel_arenaSlot(const VideoPanel *vp, u32 slot)
{
    return (vp && slot < 2u) ? (*vp).mediaArenas[slot] : nullptr;
}

;;SETTER
static fn VideoPanel_setArenaSlot(VideoPanel *vp, u32 slot, MediaArena *a)
{
    if (vp && slot < 2u)
        (*vp).mediaArenas[slot] = a;
}

;;GETTER
static VideoDecoder *VideoPanel_decoderField(const VideoPanel *vp)
{
    return vp ? (*vp).decoder : nullptr;
}

;;SETTER
static fn VideoPanel_setDecoderField(VideoPanel *vp, VideoDecoder *d)
{
    if (vp)
        (*vp).decoder = d;
}

;;GETTER
static VideoStreamInfo VideoPanel_infoField(const VideoPanel *vp)
{
    VideoStreamInfo empty;
    memset(&empty, 0, sizeof(VideoStreamInfo));
    return vp ? (*vp).info : empty;
}

;;SETTER
static fn VideoPanel_setInfoField(VideoPanel *vp, VideoStreamInfo info)
{
    if (vp)
        (*vp).info = info;
}

;;GETTER
static Graphics *VideoPanel_graphicsField(const VideoPanel *vp)
{
    return vp ? (*vp).graphics : nullptr;
}

;;SETTER
static fn VideoPanel_setGraphicsField(VideoPanel *vp, Graphics *g)
{
    if (vp)
        (*vp).graphics = g;
}

;;GETTER
static VideoArena *VideoPanel_videoArenaField(const VideoPanel *vp)
{
    return vp ? (*vp).videoArena : nullptr;
}

;;SETTER
static fn VideoPanel_setVideoArenaField(VideoPanel *vp, VideoArena *a)
{
    if (vp)
        (*vp).videoArena = a;
}

;;GETTER
static GraphicsImage VideoPanel_cachedImgField(const VideoPanel *vp)
{
    return vp ? (*vp).cachedImg : GraphicsImage();
}

;;SETTER
static fn VideoPanel_setCachedImgField(VideoPanel *vp, GraphicsImage img)
{
    if (vp)
        (*vp).cachedImg = img;
}

;;GETTER
static u32 VideoPanel_cachedWField(const VideoPanel *vp)
{
    return vp ? (*vp).cachedW : 0u;
}

;;GETTER
static u32 VideoPanel_cachedHField(const VideoPanel *vp)
{
    return vp ? (*vp).cachedH : 0u;
}

;;SETTER
static fn VideoPanel_setCachedSizeFields(VideoPanel *vp, u32 w, u32 h)
{
    if (vp) {
        (*vp).cachedW = w;
        (*vp).cachedH = h;
    }
}

;;GETTER
static Panel *VideoPanel_controlBarField(const VideoPanel *vp)
{
    return vp ? (*vp).controlBar : nullptr;
}

;;SETTER
static fn VideoPanel_setControlBarField(VideoPanel *vp, Panel *p)
{
    if (vp)
        (*vp).controlBar = p;
}

;;GETTER
static Button *VideoPanel_playBtnField(const VideoPanel *vp)
{
    return vp ? (*vp).playPauseBtn : nullptr;
}

;;SETTER
static fn VideoPanel_setPlayBtnField(VideoPanel *vp, Button *b)
{
    if (vp)
        (*vp).playPauseBtn = b;
}

;;GETTER
static Label *VideoPanel_timeLabelField(const VideoPanel *vp)
{
    return vp ? (*vp).timeLabel : nullptr;
}

;;SETTER
static fn VideoPanel_setTimeLabelField(VideoPanel *vp, Label *l)
{
    if (vp)
        (*vp).timeLabel = l;
}

;;GETTER
static Label *VideoPanel_infoLabelField(const VideoPanel *vp)
{
    return vp ? (*vp).infoLabel : nullptr;
}

;;SETTER
static fn VideoPanel_setInfoLabelField(VideoPanel *vp, Label *l)
{
    if (vp)
        (*vp).infoLabel = l;
}

;;GETTER
static Panel *VideoPanel_progressTrackField(const VideoPanel *vp)
{
    return vp ? (*vp).progressTrack : nullptr;
}

;;SETTER
static fn VideoPanel_setProgressTrackField(VideoPanel *vp, Panel *p)
{
    if (vp)
        (*vp).progressTrack = p;
}

;;GETTER
static Panel *VideoPanel_progressFillField(const VideoPanel *vp)
{
    return vp ? (*vp).progressFill : nullptr;
}

;;SETTER
static fn VideoPanel_setProgressFillField(VideoPanel *vp, Panel *p)
{
    if (vp)
        (*vp).progressFill = p;
}

;;GETTER
static pthread_t *VideoPanel_threadPtr(VideoPanel *vp)
{
    return &(*vp).decodeThread;
}

;;GETTER
static pthread_mutex_t *VideoPanel_lockPtr(VideoPanel *vp)
{
    return &(*vp).decodeLock;
}

;;GETTER
static pthread_cond_t *VideoPanel_condPtr(VideoPanel *vp)
{
    return &(*vp).decodeCond;
}

;;GETTER
static bool VideoPanel_threadRunningField(const VideoPanel *vp)
{
    return vp ? (*vp).threadRunning : false;
}

;;SETTER
static fn VideoPanel_setThreadRunningField(VideoPanel *vp, bool running)
{
    if (vp)
        (*vp).threadRunning = running;
}

;;GETTER
static bool VideoPanel_stopRequestedField(const VideoPanel *vp)
{
    return vp ? (*vp).stopRequested : true;
}

;;SETTER
static fn VideoPanel_setStopRequestedField(VideoPanel *vp, bool stop)
{
    if (vp)
        (*vp).stopRequested = stop;
}

;;GETTER
static bool VideoPanel_playingField(const VideoPanel *vp)
{
    return vp ? (*vp).playing : false;
}

;;SETTER
static fn VideoPanel_setPlayingField(VideoPanel *vp, bool playing)
{
    if (vp)
        (*vp).playing = playing;
}

;;GETTER
static bool VideoPanel_loopField(const VideoPanel *vp)
{
    return vp ? (*vp).loop : false;
}

;;SETTER
static fn VideoPanel_setLoopField(VideoPanel *vp, bool loop)
{
    if (vp)
        (*vp).loop = loop;
}

;;GETTER
static f32 VideoPanel_rateField(const VideoPanel *vp)
{
    return vp ? (*vp).rate : 1.0f;
}

;;SETTER
static fn VideoPanel_setRateField(VideoPanel *vp, f32 rate)
{
    if (vp)
        (*vp).rate = rate;
}

;;GETTER
static u64 VideoPanel_positionField(const VideoPanel *vp)
{
    return vp ? (*vp).positionUs : 0u;
}

;;SETTER
static fn VideoPanel_setPositionField(VideoPanel *vp, u64 posUs)
{
    if (vp)
        (*vp).positionUs = posUs;
}

;;GETTER
static u64 VideoPanel_durationField(const VideoPanel *vp)
{
    return vp ? (*vp).durationUs : 0u;
}

;;SETTER
static fn VideoPanel_setDurationField(VideoPanel *vp, u64 durUs)
{
    if (vp)
        (*vp).durationUs = durUs;
}

;;GETTER
static u64 VideoPanel_lastPtsField(const VideoPanel *vp)
{
    return vp ? (*vp).lastDecodedPtsUs : 0u;
}

;;SETTER
static fn VideoPanel_setLastPtsField(VideoPanel *vp, u64 ptsUs)
{
    if (vp)
        (*vp).lastDecodedPtsUs = ptsUs;
}

;;GETTER
static bool VideoPanel_hasPendingSeekField(const VideoPanel *vp)
{
    return vp ? (*vp).hasPendingSeek : false;
}

;;GETTER
static u64 VideoPanel_pendingSeekField(const VideoPanel *vp)
{
    return vp ? (*vp).pendingSeekUs : 0u;
}

;;SETTER
static fn VideoPanel_setPendingSeekField(VideoPanel *vp, bool pending, u64 targetUs)
{
    if (vp) {
        (*vp).hasPendingSeek = pending;
        (*vp).pendingSeekUs = targetUs;
    }
}

;;GETTER
static u32 VideoPanel_frontSlotField(const VideoPanel *vp)
{
    return vp ? (*vp).frontSlot : 0u;
}

;;SETTER
static fn VideoPanel_setFrontSlotField(VideoPanel *vp, u32 slot)
{
    if (vp)
        (*vp).frontSlot = slot & 1u;
}

;;GETTER
static MediaFrame VideoPanel_frontFrameField(const VideoPanel *vp)
{
    MediaFrame empty;
    memset(&empty, 0, sizeof(MediaFrame));
    return vp ? (*vp).frontFrame : empty;
}

;;SETTER
static fn VideoPanel_setFrontFrameField(VideoPanel *vp, MediaFrame frame)
{
    if (vp)
        (*vp).frontFrame = frame;
}

;;GETTER
static u64 VideoPanel_frontSeqField(const VideoPanel *vp)
{
    return vp ? (*vp).frontSeq : 0u;
}

;;SETTER
static fn VideoPanel_setFrontSeqField(VideoPanel *vp, u64 seq)
{
    if (vp)
        (*vp).frontSeq = seq;
}

;;GETTER
static u64 VideoPanel_uploadedSeqField(const VideoPanel *vp)
{
    return vp ? (*vp).uploadedSeq : 0u;
}

;;SETTER
static fn VideoPanel_setUploadedSeqField(VideoPanel *vp, u64 seq)
{
    if (vp)
        (*vp).uploadedSeq = seq;
}

;;GETTER
static bool VideoPanel_hasFrameField(const VideoPanel *vp)
{
    return vp ? (*vp).hasFrame : false;
}

;;SETTER
static fn VideoPanel_setHasFrameField(VideoPanel *vp, bool hasFrame)
{
    if (vp)
        (*vp).hasFrame = hasFrame;
}

;;GETTER
static utf8 *VideoPanel_timeTextBuf(VideoPanel *vp)
{
    return vp ? (*vp).timeText : nullptr;
}

;;GETTER
static utf8 *VideoPanel_infoTextBuf(VideoPanel *vp)
{
    return vp ? (*vp).infoText : nullptr;
}

;;GETTER
static u64 videoMonotonicUs()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64) ts.tv_sec * 1000000ULL + (u64) (ts.tv_nsec / 1000L);
}

;;GETTER
static long videoTimespecNsec(const struct timespec *ts)
{
    return (*ts).tv_nsec;
}

;;SETTER
static fn videoTimespecAddUs(struct timespec *ts, u64 addUs)
{
    u64 addNs = addUs * 1000ULL;
    (*ts).tv_sec += (time_t) (addNs / 1000000000ULL);
    (*ts).tv_nsec += (long) (addNs % 1000000000ULL);
    if (videoTimespecNsec(ts) >= 1000000000L) {
        (*ts).tv_sec += 1;
        (*ts).tv_nsec -= 1000000000L;
    }
}

static u64 videoFrameStepUs(VideoStreamInfo info)
{
    u64 step = 33333ULL;
    if (info.fpsNum > 0u && info.fpsDen > 0u)
        step = (1000000ULL * (u64) info.fpsDen) / (u64) info.fpsNum;
    if (step < 1000ULL)
        step = 1000ULL;
    return step;
}

static f32 videoPanelBarHeight(f32 totalH)
{
    if (totalH <= 60.0f)
        return 0.0f;

    if (totalH < 120.0f)
        return totalH * 0.35f;

    return VIDEO_PANEL_BAR_H;
}

static fn videoPanelAttachFrameImage(VideoPanel *vp, f32 panelW, f32 panelH)
{
    if (!vp)
        return;

    Panel *base = VideoPanel_baseMut(vp);
    GraphicsImage img = VideoPanel_cachedImgField(vp);
    Panel_clearImages(base);
    if (!GraphicsImage_isValid(&img))
        return;

    f32 barH = videoPanelBarHeight(panelH);
    f32 imgH = panelH - barH;
    if (imgH < 1.0f || panelW < 1.0f)
        return;

    Panel_addImageFitted(base, img, 0.0f, 0.0f,
                         panelW, imgH, IMAGE_FIT_CONTAIN, 1.0f, true);
}

static fn videoPanelSyncControls(VideoPanel *vp)
{
    if (!vp)
        return;

    Button *btn = VideoPanel_playBtnField(vp);
    if (btn) {
        bool playing = VideoPanel_isPlaying(vp);
        Button_setText(btn, playing ? "Pause" : "Play");
        Button_setActive(btn, playing);
    }

    Label *tl = VideoPanel_timeLabelField(vp);
    utf8 *tbuf = VideoPanel_timeTextBuf(vp);
    if (tl && tbuf) {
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

    Panel *track = VideoPanel_progressTrackField(vp);
    Panel *fill = VideoPanel_progressFillField(vp);
    if (track && fill) {
        f32 tw = Panel_width(track);
        f32 prog = VideoPanel_progress(vp);
        Panel_setSize(fill, tw * prog, Panel_height(track));
    }
}

static fn videoPanelSyncStreamInfo(VideoPanel *vp)
{
    if (!vp)
        return;

    Label *il = VideoPanel_infoLabelField(vp);
    utf8 *ibuf = VideoPanel_infoTextBuf(vp);
    if (!il || !ibuf)
        return;

    VideoStreamInfo info = VideoPanel_infoField(vp);
    if (info.width == 0u || info.height == 0u) {
        snprintf(ibuf, VIDEO_PANEL_INFO_BUF_CAP, "%s", "No media");
    } else {
        f32 fps = info.fpsDen > 0u ? ((f32) info.fpsNum / (f32) info.fpsDen) : 30.0f;
        string codec = info.codecName ? info.codecName : "raw";
        snprintf(ibuf, VIDEO_PANEL_INFO_BUF_CAP, "%ux%u @ %.1f fps [%s]",
                 info.width, info.height, (d64) fps, codec);
    }
    Label_setText(il, (string) ibuf);
}

static bool videoPanelEnsureMediaCapacity(VideoPanel *vp, MediaPixelFormat fmt,
                                          u32 width, u32 height)
{
    if (!vp)
        return false;

    bytes needFrame = MediaPixelFormat_frameBytes(fmt, width, height, nullptr);
    bytes wantCap = needFrame * 2u + 1024u * 1024u;
    if (wantCap < VIDEO_PANEL_POOL_BYTES)
        wantCap = VIDEO_PANEL_POOL_BYTES;

    MediaPool *pool = VideoPanel_poolField(vp);
    MediaArena *a0 = VideoPanel_arenaSlot(vp, 0u);
    MediaArena *a1 = VideoPanel_arenaSlot(vp, 1u);
    if (pool && a0 && a1 &&
        MediaArena_capacityBytes(a0) >= needFrame &&
        MediaArena_capacityBytes(a1) >= needFrame) {
        return true;
    }

    if (a0) {
        MediaArena_destroy(a0);
        VideoPanel_setArenaSlot(vp, 0u, nullptr);
    }
    if (a1) {
        MediaArena_destroy(a1);
        VideoPanel_setArenaSlot(vp, 1u, nullptr);
    }
    if (pool) {
        MediaPool_destroy(pool);
        VideoPanel_setPoolField(vp, nullptr);
    }

    MediaPool *nextPool = MediaPool(wantCap);
    if (!nextPool)
        return false;

    bytes halfCap = MediaPool_capacityBytes(nextPool) / 2u;
    MediaArena *nextA0 = MediaArena(nextPool, halfCap);
    MediaArena *nextA1 = MediaArena(nextPool, halfCap);
    if (!nextA0 || !nextA1) {
        MediaArena_destroy(nextA0);
        MediaArena_destroy(nextA1);
        MediaPool_destroy(nextPool);
        return false;
    }

    VideoPanel_setPoolField(vp, nextPool);
    VideoPanel_setArenaSlot(vp, 0u, nextA0);
    VideoPanel_setArenaSlot(vp, 1u, nextA1);
    return true;
}

static fn videoPanelReleaseCachedTexture(VideoPanel *vp)
{
    if (!vp)
        return;

    GraphicsImage cached = VideoPanel_cachedImgField(vp);
    VideoArena *arena = VideoPanel_videoArenaField(vp);
    if (GraphicsImage_isValid(&cached) && arena)
        VideoArena_free(arena, GraphicsImage_data(&cached));

    VideoPanel_setCachedImgField(vp, GraphicsImage());
    VideoPanel_setCachedSizeFields(vp, 0u, 0u);
    Panel_clearImages(VideoPanel_baseMut(vp));
}

static bool videoPanelUploadFrame(VideoPanel *vp, MediaFrame frame)
{
    if (!vp || !MediaFrame_isValid(&frame))
        return false;

    Graphics *g = VideoPanel_graphicsField(vp);
    VideoArena *arena = VideoPanel_videoArenaField(vp);
    if (!g || !arena)
        return true;

    Panel *base = VideoPanel_baseMut(vp);
    u32 fw = frame.width;
    u32 fh = frame.height;
    PixelFormat targetFmt = (frame.format == MEDIA_PIXEL_NV12)
        ? PIXEL_FORMAT_NV12
        : PIXEL_FORMAT_RGBA8_UNORM;

    GraphicsImage img = VideoPanel_cachedImgField(vp);
    if (!GraphicsImage_isValid(&img) ||
        VideoPanel_cachedWField(vp) != fw ||
        VideoPanel_cachedHField(vp) != fh ||
        GraphicsImage_format(&img) != targetFmt) {
        videoPanelReleaseCachedTexture(vp);
        img = GraphicsImage(g, arena, fw, fh, targetFmt);
        if (!GraphicsImage_isValid(&img))
            return false;

        VideoPanel_setCachedImgField(vp, img);
        VideoPanel_setCachedSizeFields(vp, fw, fh);
    }

    const VideoPool *pool = Graphics_pool(g);
    u8 *dst = (u8*) VideoMemory_map(pool, GraphicsImage_data(&img));
    if (targetFmt == PIXEL_FORMAT_NV12) {
        bytes copyBytes = GraphicsImage_byteSize(&img);
        if (frame.byteSize < copyBytes)
            copyBytes = frame.byteSize;
        if (dst)
            memcpy(dst, frame.data, copyBytes);
        else
            VideoMemory_write(pool, GraphicsImage_data(&img), frame.data, copyBytes);
    } else {
        u32 dstStride = GraphicsImage_strideBytes(&img);
        u32 srcStride = frame.strideBytes;
        bytes rowBytes = (bytes) fw * 4u;
        if (dst) {
            for (u32 y = 0u; y < fh; y++) {
                memcpy(dst + (bytes) y * (bytes) dstStride,
                       frame.data + (bytes) y * (bytes) srcStride,
                       rowBytes);
            }
        } else {
            vpointer dstAddr = GraphicsImage_data(&img);
            for (u32 y = 0u; y < fh; y++) {
                VideoMemory_write(pool,
                                  dstAddr + (u64) y * (u64) dstStride,
                                  frame.data + (bytes) y * (bytes) srcStride,
                                  rowBytes);
            }
        }
    }

    videoPanelAttachFrameImage(vp, Panel_width(base), Panel_height(base));
    return true;
}

static bool videoPanelPublishFrame(VideoPanel *vp, u32 backSlot, MediaFrame frame)
{
    if (!vp || !MediaFrame_isValid(&frame))
        return false;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    VideoPanel_setFrontSlotField(vp, backSlot);
    VideoPanel_setFrontFrameField(vp, frame);
    VideoPanel_setLastPtsField(vp, frame.ptsUs);
    VideoPanel_setHasFrameField(vp, true);
    VideoPanel_setFrontSeqField(vp, VideoPanel_frontSeqField(vp) + 1u);
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
    return true;
}

static any videoPanelDecodeLoop(any arg)
{
    VideoPanel *vp = (VideoPanel*) arg;
    if (!vp)
        return nullptr;

    u64 prevWallUs = videoMonotonicUs();
    for (;;) {
        pthread_mutex_lock(VideoPanel_lockPtr(vp));
        for (;;) {
            if (VideoPanel_stopRequestedField(vp)) {
                pthread_mutex_unlock(VideoPanel_lockPtr(vp));
                return nullptr;
            }
            bool hasWork = VideoPanel_hasPendingSeekField(vp) ||
                           (VideoPanel_playingField(vp) && VideoPanel_decoderField(vp) != nullptr);
            if (hasWork)
                break;

            pthread_cond_wait(VideoPanel_condPtr(vp), VideoPanel_lockPtr(vp));
            prevWallUs = videoMonotonicUs();
        }

        VideoDecoder *dec = VideoPanel_decoderField(vp);
        bool doSeek = VideoPanel_hasPendingSeekField(vp);
        u64 seekTarget = VideoPanel_pendingSeekField(vp);
        if (doSeek)
            VideoPanel_setPendingSeekField(vp, false, 0u);

        bool playing = VideoPanel_playingField(vp);
        bool loop = VideoPanel_loopField(vp);
        f32 rate = VideoPanel_rateField(vp);
        u64 durUs = VideoPanel_durationField(vp);
        u64 stepUs = videoFrameStepUs(VideoPanel_infoField(vp));
        u32 backSlot = 1u - VideoPanel_frontSlotField(vp);
        MediaArena *backArena = VideoPanel_arenaSlot(vp, backSlot);

        u64 nowUs = videoMonotonicUs();
        u64 wallDtUs = nowUs > prevWallUs ? (nowUs - prevWallUs) : 0u;
        prevWallUs = nowUs;
        if (wallDtUs > 250000ULL)
            wallDtUs = 250000ULL;

        u64 targetPosUs = VideoPanel_positionField(vp);
        if (doSeek) {
            targetPosUs = seekTarget;
            VideoPanel_setPositionField(vp, targetPosUs);
        } else if (playing && wallDtUs > 0u) {
            u64 scaled = (u64) ((d64) wallDtUs * (d64) rate + 0.5);
            if (scaled == 0u)
                scaled = 1u;
            targetPosUs += scaled;
            if (durUs > 0u && targetPosUs >= durUs) {
                if (loop) {
                    targetPosUs = targetPosUs % durUs;
                    doSeek = true;
                    seekTarget = targetPosUs;
                } else {
                    targetPosUs = durUs;
                    VideoPanel_setPlayingField(vp, false);
                    playing = false;
                }
            }
            VideoPanel_setPositionField(vp, targetPosUs);
        }

        u64 lastPts = VideoPanel_lastPtsField(vp);
        bool hasFrame = VideoPanel_hasFrameField(vp);
        pthread_mutex_unlock(VideoPanel_lockPtr(vp));

        if (!dec || !backArena)
            continue;

        if (doSeek) {
            if (VideoDecoder_seekUs(dec, seekTarget)) {
                MediaArena_reset(backArena);
                MediaFrame frame;
                memset(&frame, 0, sizeof(MediaFrame));
                if (VideoDecoder_readFrame(dec, backArena, &frame))
                    videoPanelPublishFrame(vp, backSlot, frame);
            }
            continue;
        }

        if (playing && (!hasFrame || targetPosUs >= lastPts + stepUs)) {
            u64 gap = targetPosUs > lastPts ? (targetPosUs - lastPts) : 0u;
            if (gap > stepUs * (u64) VIDEO_PANEL_CATCHUP_LIMIT) {
                if (VideoDecoder_seekUs(dec, targetPosUs)) {
                    MediaArena_reset(backArena);
                    MediaFrame frame;
                    memset(&frame, 0, sizeof(MediaFrame));
                    if (VideoDecoder_readFrame(dec, backArena, &frame))
                        videoPanelPublishFrame(vp, backSlot, frame);
                }
            } else {
                MediaFrame lastGood;
                memset(&lastGood, 0, sizeof(MediaFrame));
                bool gotGood = false;
                for (u32 step = 0u; step < VIDEO_PANEL_CATCHUP_LIMIT; step++) {
                    MediaArena_reset(backArena);
                    MediaFrame frame;
                    memset(&frame, 0, sizeof(MediaFrame));
                    if (!VideoDecoder_readFrame(dec, backArena, &frame)) {
                        if (loop && VideoDecoder_seekUs(dec, 0u)) {
                            pthread_mutex_lock(VideoPanel_lockPtr(vp));
                            VideoPanel_setPositionField(vp, 0u);
                            pthread_mutex_unlock(VideoPanel_lockPtr(vp));
                            MediaArena_reset(backArena);
                            if (VideoDecoder_readFrame(dec, backArena, &frame)) {
                                lastGood = frame;
                                gotGood = true;
                            }
                        } else {
                            pthread_mutex_lock(VideoPanel_lockPtr(vp));
                            VideoPanel_setPlayingField(vp, false);
                            pthread_mutex_unlock(VideoPanel_lockPtr(vp));
                        }
                        break;
                    }
                    lastGood = frame;
                    gotGood = true;
                    if (frame.ptsUs + stepUs > targetPosUs)
                        break;
                }
                if (gotGood)
                    videoPanelPublishFrame(vp, backSlot, lastGood);
            }
            continue;
        }

        pthread_mutex_lock(VideoPanel_lockPtr(vp));
        if (!VideoPanel_stopRequestedField(vp) &&
            !VideoPanel_hasPendingSeekField(vp) &&
            VideoPanel_playingField(vp)) {
            u64 waitUs = stepUs > 2000ULL ? (stepUs / 2ULL) : 1000ULL;
            if (waitUs > 8000ULL)
                waitUs = 8000ULL;
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            videoTimespecAddUs(&ts, waitUs);
            pthread_cond_timedwait(VideoPanel_condPtr(vp), VideoPanel_lockPtr(vp), &ts);
        }
        pthread_mutex_unlock(VideoPanel_lockPtr(vp));
    }
}

static fn videoPanelStopDecodeThread(VideoPanel *vp)
{
    if (!vp || !VideoPanel_threadRunningField(vp))
        return;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    VideoPanel_setStopRequestedField(vp, true);
    pthread_cond_broadcast(VideoPanel_condPtr(vp));
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));

    pthread_join(*VideoPanel_threadPtr(vp), nullptr);
    VideoPanel_setThreadRunningField(vp, false);
    VideoPanel_setStopRequestedField(vp, false);
}

static bool videoPanelStartDecodeThread(VideoPanel *vp)
{
    if (!vp || VideoPanel_threadRunningField(vp))
        return true;

    VideoPanel_setStopRequestedField(vp, false);
    if (pthread_create(VideoPanel_threadPtr(vp), nullptr, videoPanelDecodeLoop, vp) != 0)
        return false;

    VideoPanel_setThreadRunningField(vp, true);
    return true;
}

static fn videoPanelCleanupHook(Panel *panel, any ud)
{
    (discard) panel;
    VideoPanel *vp = (VideoPanel*) ud;
    if (!vp)
        return;

    videoPanelStopDecodeThread(vp);

    VideoDecoder *dec = VideoPanel_decoderField(vp);
    if (dec) {
        VideoDecoder_destroy(dec);
        VideoPanel_setDecoderField(vp, nullptr);
    }

    videoPanelReleaseCachedTexture(vp);

    for (u32 s = 0u; s < 2u; s++) {
        MediaArena *arena = VideoPanel_arenaSlot(vp, s);
        if (arena) {
            MediaArena_destroy(arena);
            VideoPanel_setArenaSlot(vp, s, nullptr);
        }
    }

    MediaPool *pool = VideoPanel_poolField(vp);
    if (pool) {
        MediaPool_destroy(pool);
        VideoPanel_setPoolField(vp, nullptr);
    }

    pthread_cond_destroy(VideoPanel_condPtr(vp));
    pthread_mutex_destroy(VideoPanel_lockPtr(vp));

    VideoPanel_setGraphicsField(vp, nullptr);
    VideoPanel_setVideoArenaField(vp, nullptr);
    VideoPanel_setHasFrameField(vp, false);
    VideoPanel_setPlayingField(vp, false);
}

static fn videoPanelLayoutHook(Panel *panel, Rect resolvedRect, any ud)
{
    VideoPanel *vp = (VideoPanel*) ud;
    if (!vp || VideoPanel_baseConst(vp) != panel)
        return;

    if (resolvedRect.width < 1.0f || resolvedRect.height < 1.0f)
        return;

    Panel *bar = VideoPanel_controlBarField(vp);
    f32 barH = videoPanelBarHeight(resolvedRect.height);
    if (bar) {
        if (barH <= 0.0f) {
            Panel_setVisible(bar, false);
        } else {
            Panel_setVisible(bar, true);
            Panel_setSize(bar, resolvedRect.width, barH);
            Panel_setOffset(bar, 0.0f, resolvedRect.height - barH);

            Button *btn = VideoPanel_playBtnField(vp);
            if (btn)
                Panel_setOffset(Button_panel(btn), 10.0f, (barH - 28.0f) * 0.5f);

            Label *tl = VideoPanel_timeLabelField(vp);
            Label *il = VideoPanel_infoLabelField(vp);
            if (tl)
                Label_setOffset(tl, 94.0f, 6.0f);
            if (il)
                Label_setOffset(il, 94.0f, 22.0f);

            Panel *track = VideoPanel_progressTrackField(vp);
            Panel *fill = VideoPanel_progressFillField(vp);
            if (track && fill) {
                f32 trackX = 248.0f;
                f32 trackW = resolvedRect.width - trackX - 14.0f;
                if (trackW < 36.0f) {
                    trackX = 200.0f;
                    trackW = resolvedRect.width - trackX - 10.0f;
                }
                if (trackW > 12.0f) {
                    Panel_setVisible(track, true);
                    Panel_setOffset(track, trackX, (barH - 8.0f) * 0.5f);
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

static bool videoPanelTickHook(Panel *panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    VideoPanel *vp = (VideoPanel*) ud;
    if (!vp || VideoPanel_baseConst(vp) != panel)
        return false;

    bool active = false;
    if (pthread_mutex_trylock(VideoPanel_lockPtr(vp)) == 0) {
        u64 seq = VideoPanel_frontSeqField(vp);
        active = VideoPanel_playingField(vp) || VideoPanel_hasPendingSeekField(vp);
        if (seq != VideoPanel_uploadedSeqField(vp) && VideoPanel_hasFrameField(vp)) {
            MediaFrame latest = VideoPanel_frontFrameField(vp);
            if (videoPanelUploadFrame(vp, latest))
                VideoPanel_setUploadedSeqField(vp, seq);
        }
        pthread_mutex_unlock(VideoPanel_lockPtr(vp));
    } else {
        active = true;
    }

    videoPanelSyncControls(vp);
    return active;
}

static fn videoPanelOnPlayButton(Button *btn, any ud)
{
    (discard) btn;
    VideoPanel *vp = (VideoPanel*) ud;
    if (!vp)
        return;

    VideoPanel_togglePlay(vp);
}

static fn videoPanelOnTrackPressed(Panel *track, f32 localX, f32 localY, any ud)
{
    (discard) localY;
    VideoPanel *vp = (VideoPanel*) ud;
    if (!vp || !track)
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

static bool videoPanelBuildControls(VideoPanel *vp, f32 width, f32 height)
{
    Panel *base = VideoPanel_baseMut(vp);
    f32 barH = videoPanelBarHeight(height);
    if (barH <= 0.0f)
        barH = VIDEO_PANEL_BAR_H;

    Panel *bar = Panel(width, barH);
    if (!bar)
        return false;

    Panel_setOffset(bar, 0.0f, height > barH ? (height - barH) : 0.0f);
    Panel_setBackground(bar, ColorRGBA_pack(12u, 16u, 25u, 240u));
    Panel_setBorder(bar, ColorRGBA_pack(45u, 60u, 88u, 255u), 1.0f);
    Panel_setRadius(bar, 0.0f);

    Button *playBtn = Button("Play", 74.0f, 28.0f);
    if (!playBtn) {
        Panel_destroy(bar);
        return false;
    }
    Panel_setOffset(Button_panel(playBtn), 10.0f, (barH - 28.0f) * 0.5f);
    Button_setFont(playBtn, "Helvetica Neue", 12.0f, true);
    Button_setColors(playBtn,
                     ColorRGBA_pack(30u, 58u, 96u, 255u),
                     ColorRGBA_pack(46u, 88u, 142u, 255u),
                     ColorRGBA_pack(22u, 44u, 74u, 255u));
    Button_onClick(playBtn, videoPanelOnPlayButton, vp);

    Label *timeLbl = Label("00:00 / 00:00", ColorRGBA_pack(226u, 236u, 252u, 255u));
    Label *infoLbl = Label("No media", ColorRGBA_pack(134u, 166u, 206u, 255u));
    if (!timeLbl || !infoLbl) {
        Label_destroy(timeLbl);
        Label_destroy(infoLbl);
        Panel_destroy(bar);
        return false;
    }
    Label_setFont(timeLbl, "Menlo", 11.0f, false);
    Label_setOffset(timeLbl, 94.0f, 6.0f);
    Label_setFont(infoLbl, "Helvetica Neue", 11.0f, false);
    Label_setOffset(infoLbl, 94.0f, 22.0f);

    f32 trackW = width > 262.0f ? (width - 262.0f) : 48.0f;
    Panel *track = Panel(trackW, 8.0f);
    Panel *fill = Panel(0.0f, 8.0f);
    if (!track || !fill) {
        Panel_destroy(fill);
        Panel_destroy(track);
        Label_destroy(timeLbl);
        Label_destroy(infoLbl);
        Panel_destroy(bar);
        return false;
    }

    Panel_setOffset(track, 248.0f, (barH - 8.0f) * 0.5f);
    Panel_setRadius(track, 4.0f);
    Panel_setBackground(track, ColorRGBA_pack(30u, 41u, 59u, 255u));
    Panel_setRadius(fill, 4.0f);
    Panel_setBackground(fill, ColorRGBA_pack(56u, 189u, 248u, 255u));
    Panel_setPointerEvents(fill, PANEL_POINTER_NONE);
    Panel_add(track, fill);

    MouseAdapter ma = MouseAdapter_0();
    MouseAdapter_setMousePressed(&ma, videoPanelOnTrackPressed);
    MouseAdapter_setUserdata(&ma, vp);
    MouseEvent_bindAdapter(track, ma);

    if (!Panel_add(bar, Button_panel(playBtn)) ||
        !Panel_addLabel(bar, timeLbl) ||
        !Panel_addLabel(bar, infoLbl) ||
        !Panel_add(bar, track) ||
        !Panel_add(base, bar)) {
        Panel_destroy(bar);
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
VideoPanel *VideoPanel_2(f32 width, f32 height)
{
    f32 safeW = (isfinite(width) && width >= 1.0f) ? width : VIDEO_PANEL_DEFAULT_W;
    f32 safeH = (isfinite(height) && height >= 1.0f) ? height : VIDEO_PANEL_DEFAULT_H;

    VideoPanel *vp = (VideoPanel*) MemoryArena_alloc(Darling_arena(), 0, sizeof(VideoPanel));
    if (!vp)
        return nullptr;

    memset(vp, 0, sizeof(VideoPanel));
    Panel *base = VideoPanel_baseMut(vp);
    if (!Panel_initBase(base, safeW, safeH, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), vp);
        return nullptr;
    }

    Panel_setBackground(base, ColorRGBA_pack(10u, 14u, 22u, 255u));
    Panel_setBorder(base, ColorRGBA_pack(51u, 65u, 85u, 255u), 1.5f);
    Panel_setRadius(base, 10.0f);
    Panel_setClipsChildren(base, true);

    MediaPool *pool = MediaPool(VIDEO_PANEL_POOL_BYTES);
    bytes halfCap = pool ? (MediaPool_capacityBytes(pool) / 2u) : 0u;
    MediaArena *a0 = pool ? MediaArena(pool, halfCap) : nullptr;
    MediaArena *a1 = pool ? MediaArena(pool, halfCap) : nullptr;
    if (!pool || !a0 || !a1) {
        MediaArena_destroy(a0);
        MediaArena_destroy(a1);
        MediaPool_destroy(pool);
        Panel_destroy(base);
        return nullptr;
    }

    pthread_mutex_init(VideoPanel_lockPtr(vp), nullptr);
    pthread_cond_init(VideoPanel_condPtr(vp), nullptr);
    VideoPanel_setPoolField(vp, pool);
    VideoPanel_setArenaSlot(vp, 0u, a0);
    VideoPanel_setArenaSlot(vp, 1u, a1);
    VideoPanel_setRateField(vp, 1.0f);
    VideoPanel_setLoopField(vp, true);

    if (!videoPanelBuildControls(vp, safeW, safeH)) {
        pthread_cond_destroy(VideoPanel_condPtr(vp));
        pthread_mutex_destroy(VideoPanel_lockPtr(vp));
        MediaArena_destroy(a0);
        MediaArena_destroy(a1);
        MediaPool_destroy(pool);
        Panel_destroy(base);
        return nullptr;
    }

    Panel_setOnCleanup(base, videoPanelCleanupHook, vp);
    Panel_setOnLayout(base, videoPanelLayoutHook, vp);
    Panel_onTick(base, videoPanelTickHook, vp);
    videoPanelSyncControls(vp);
    videoPanelSyncStreamInfo(vp);
    return vp;
}

;;CONSTRUCTOR
VideoPanel *VideoPanel_0()
{
    return VideoPanel_2(VIDEO_PANEL_DEFAULT_W, VIDEO_PANEL_DEFAULT_H);
}

;;DECONSTRUCT
fn VideoPanel_destroy(VideoPanel *vp)
{
    if (!vp)
        return;

    Panel *base = VideoPanel_baseMut(vp);
    if (Panel_parent(base) || Panel_isOwnedByFrame(base)) {
        THROW("VideoPanel_destroy: panel is still attached to parent or Frame");
        return;
    }

    Panel_destroy(base);
}

;;GETTER
Panel *VideoPanel_panel(const VideoPanel *vp)
{
    return (Panel*) VideoPanel_baseConst(vp);
}

fn VideoPanel_bindGraphics(VideoPanel *vp, Graphics *g, VideoArena *arena)
{
    if (!vp)
        return;

    if (VideoPanel_graphicsField(vp) != g || VideoPanel_videoArenaField(vp) != arena)
        videoPanelReleaseCachedTexture(vp);

    VideoPanel_setGraphicsField(vp, g);
    VideoPanel_setVideoArenaField(vp, arena);

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    if (g && arena && VideoPanel_hasFrameField(vp)) {
        MediaFrame latest = VideoPanel_frontFrameField(vp);
        if (videoPanelUploadFrame(vp, latest))
            VideoPanel_setUploadedSeqField(vp, VideoPanel_frontSeqField(vp));
    }
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
}

static bool videoPanelInstallDecoder(VideoPanel *vp, VideoDecoder *nextDec)
{
    if (!vp || !nextDec)
        return false;

    videoPanelStopDecodeThread(vp);

    VideoStreamInfo info = VideoDecoder_streamInfo(nextDec);
    if (!videoPanelEnsureMediaCapacity(vp, info.format, info.width, info.height)) {
        VideoDecoder_destroy(nextDec);
        return false;
    }

    VideoDecoder *prev = VideoPanel_decoderField(vp);
    if (prev)
        VideoDecoder_destroy(prev);

    VideoPanel_setDecoderField(vp, nextDec);
    VideoPanel_setInfoField(vp, info);
    VideoPanel_setPositionField(vp, 0u);
    VideoPanel_setDurationField(vp, info.durationUs);
    VideoPanel_setLastPtsField(vp, 0u);
    VideoPanel_setPendingSeekField(vp, false, 0u);
    VideoPanel_setHasFrameField(vp, false);
    VideoPanel_setPlayingField(vp, false);
    VideoPanel_setFrontSlotField(vp, 0u);
    VideoPanel_setFrontSeqField(vp, 0u);
    VideoPanel_setUploadedSeqField(vp, 0u);

    MediaArena *a0 = VideoPanel_arenaSlot(vp, 0u);
    MediaArena_reset(a0);
    MediaFrame firstFrame;
    memset(&firstFrame, 0, sizeof(MediaFrame));
    if (!VideoDecoder_readFrame(nextDec, a0, &firstFrame)) {
        VideoDecoder_destroy(nextDec);
        VideoPanel_setDecoderField(vp, nullptr);
        memset(&info, 0, sizeof(VideoStreamInfo));
        VideoPanel_setInfoField(vp, info);
        VideoPanel_setDurationField(vp, 0u);
        videoPanelSyncStreamInfo(vp);
        videoPanelSyncControls(vp);
        return false;
    }

    VideoPanel_setFrontFrameField(vp, firstFrame);
    VideoPanel_setLastPtsField(vp, firstFrame.ptsUs);
    VideoPanel_setHasFrameField(vp, true);
    VideoPanel_setFrontSeqField(vp, 1u);
    if (videoPanelUploadFrame(vp, firstFrame))
        VideoPanel_setUploadedSeqField(vp, 1u);

    (discard) videoPanelStartDecodeThread(vp);
    videoPanelSyncStreamInfo(vp);
    videoPanelSyncControls(vp);
    return true;
}

bool VideoPanel_openFile(VideoPanel *vp, string path)
{
    if (!vp || !path || path[0] == '\0')
        return false;

    VideoDecoder *dec = VideoDecoder_avf(path);
    if (!dec)
        return false;

    return videoPanelInstallDecoder(vp, dec);
}

bool VideoPanel_openSynthetic(VideoPanel *vp, u32 width, u32 height, u32 fps, u32 frameCount)
{
    if (!vp || width == 0u || height == 0u || frameCount == 0u)
        return false;

    VideoDecoder *dec = VideoDecoder_synthetic(width, height, fps, frameCount);
    if (!dec)
        return false;

    return videoPanelInstallDecoder(vp, dec);
}

fn VideoPanel_play(VideoPanel *vp)
{
    if (!vp)
        return;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    if (VideoPanel_decoderField(vp)) {
        u64 dur = VideoPanel_durationField(vp);
        if (dur > 0u && VideoPanel_positionField(vp) >= dur) {
            VideoPanel_setPositionField(vp, 0u);
            VideoPanel_setPendingSeekField(vp, true, 0u);
        }
        VideoPanel_setPlayingField(vp, true);
        pthread_cond_signal(VideoPanel_condPtr(vp));
    }
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
    videoPanelSyncControls(vp);
}

fn VideoPanel_pause(VideoPanel *vp)
{
    if (!vp)
        return;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    VideoPanel_setPlayingField(vp, false);
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
    videoPanelSyncControls(vp);
}

fn VideoPanel_togglePlay(VideoPanel *vp)
{
    if (!vp)
        return;

    if (VideoPanel_isPlaying(vp))
        VideoPanel_pause(vp);
    else
        VideoPanel_play(vp);
}

;;GETTER
bool VideoPanel_isPlaying(const VideoPanel *vp)
{
    if (!vp)
        return false;

    VideoPanel *mut = (VideoPanel*) vp;
    pthread_mutex_lock(VideoPanel_lockPtr(mut));
    bool p = VideoPanel_playingField(mut);
    pthread_mutex_unlock(VideoPanel_lockPtr(mut));
    return p;
}

;;SETTER
fn VideoPanel_setLoop(VideoPanel *vp, bool loop)
{
    if (!vp)
        return;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    VideoPanel_setLoopField(vp, loop);
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
}

;;SETTER
fn VideoPanel_setRate(VideoPanel *vp, f32 rate)
{
    if (!vp || !isfinite(rate))
        return;

    f32 clamped = rate;
    if (clamped < 0.1f)
        clamped = 0.1f;
    if (clamped > 8.0f)
        clamped = 8.0f;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    VideoPanel_setRateField(vp, clamped);
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));
}

bool VideoPanel_seekUs(VideoPanel *vp, u64 targetUs)
{
    if (!vp)
        return false;

    pthread_mutex_lock(VideoPanel_lockPtr(vp));
    if (!VideoPanel_decoderField(vp)) {
        pthread_mutex_unlock(VideoPanel_lockPtr(vp));
        return false;
    }

    u64 dur = VideoPanel_durationField(vp);
    u64 clamped = targetUs;
    if (dur > 0u && clamped > dur)
        clamped = dur;

    VideoPanel_setPositionField(vp, clamped);
    VideoPanel_setPendingSeekField(vp, true, clamped);
    pthread_cond_signal(VideoPanel_condPtr(vp));
    pthread_mutex_unlock(VideoPanel_lockPtr(vp));

    videoPanelSyncControls(vp);
    return true;
}

f32 VideoPanel_progress(const VideoPanel *vp)
{
    if (!vp)
        return 0.0f;

    u64 dur = VideoPanel_durationUs(vp);
    if (dur == 0u)
        return 0.0f;

    u64 pos = VideoPanel_positionUs(vp);
    if (pos >= dur)
        return 1.0f;

    return (f32) ((d64) pos / (d64) dur);
}

;;GETTER
u64 VideoPanel_positionUs(const VideoPanel *vp)
{
    if (!vp)
        return 0u;

    VideoPanel *mut = (VideoPanel*) vp;
    pthread_mutex_lock(VideoPanel_lockPtr(mut));
    u64 pos = VideoPanel_positionField(mut);
    pthread_mutex_unlock(VideoPanel_lockPtr(mut));
    return pos;
}

;;GETTER
u64 VideoPanel_durationUs(const VideoPanel *vp)
{
    return VideoPanel_durationField(vp);
}

;;GETTER
VideoStreamInfo VideoPanel_streamInfo(const VideoPanel *vp)
{
    return VideoPanel_infoField(vp);
}
