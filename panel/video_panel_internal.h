#ifndef DARLING_PANEL_VIDEO_PANEL_INTERNAL_H
#define DARLING_PANEL_VIDEO_PANEL_INTERNAL_H

/**
 * darling/panel/video_panel_internal.h -- internal VideoPanel layout inheriting
 * Panel at offset 0 and owning isolated datamosh MediaPool, double-buffered
 * MediaArenas, VideoDecoder, and a dedicated background decode thread so the
 * window/Frame thread never stalls waiting on video decoding or seeking.
 */

#include "vex.h"
#include "panel/panel_internal.h"
#include "panel/video_panel.h"

#include <pthread.h>

#define VIDEO_PANEL_TIME_BUF_CAP 64u
#define VIDEO_PANEL_INFO_BUF_CAP 128u

/**
 * VideoPanel storage inheriting Panel at offset 0.
 *
 * Panel base                 - embedded base Panel at offset 0
 * MediaPool *mediaPool       - owned standalone guard-paged media memory pool
 * MediaArena *mediaArenas[2] - owned double-buffered frame arenas inside mediaPool
 * VideoDecoder *decoder      - owned active video decoder (AVF or synthetic)
 * VideoStreamInfo info       - cached stream metadata
 * Graphics *graphics         - borrowed Graphics device for texture upload
 * VideoArena *videoArena     - borrowed VideoArena backing cachedImg
 * GraphicsImage cachedImg    - cached uploaded RGBA8 GraphicsImage
 * u32 cachedW                - cached texture pixel width
 * u32 cachedH                - cached texture pixel height
 * Panel *controlBar          - owned child bottom transport control strip
 * Button *playPauseBtn       - owned Play/Pause toggle button inside controlBar
 * Label *timeLabel           - owned elapsed/duration timestamp Label
 * Label *infoLabel           - owned codec/resolution/fps Label
 * Panel *progressTrack       - owned interactive seek bar track
 * Panel *progressFill        - owned seek bar fill indicator
 * pthread_t decodeThread     - dedicated real-time background video decode thread
 * pthread_mutex_t decodeLock - guards shared playback clock, seek, and front frame
 * pthread_cond_t decodeCond  - wakes background decode thread on play/seek/stop
 * bool threadRunning         - true while decodeThread is spawned and joinable
 * bool stopRequested         - true when tearing down decodeThread
 * bool decoderBusy           - true while background thread owns decoder calls
 * bool playing               - true while background playback clock advances
 * bool loop                  - true to wrap to 0 at end of stream
 * f32 rate                   - playback speed multiplier (default 1.0)
 * u64 positionUs             - real-time playback clock in microseconds
 * u64 durationUs             - active stream duration in microseconds
 * u64 lastDecodedPtsUs       - PTS of most recently published front frame
 * bool hasPendingSeek        - true when UI coalesced a seek request
 * u64 pendingSeekUs          - latest coalesced seek target in microseconds
 * u32 frontSlot              - arena slot index (0 or 1) holding latest frame
 * MediaFrame frontFrame      - latest decoded frame ready for instant UI acquire
 * u64 frontSeq               - monotonically increasing published frame counter
 * u64 uploadedSeq            - last frontSeq uploaded into cachedImg on UI thread
 * bool hasFrame              - true once at least one frame has decoded
 * utf8 timeText[]            - formatted timestamp text buffer
 * utf8 infoText[]            - formatted stream metadata text buffer
 */
struct VideoPanel {
    Panel base;
    MediaPool *mediaPool;
    MediaArena *mediaArenas[2];
    VideoDecoder *decoder;
    VideoStreamInfo info;
    Graphics *graphics;
    VideoArena *videoArena;
    GraphicsImage cachedImg;
    u32 cachedW;
    u32 cachedH;
    Panel *controlBar;
    Button *playPauseBtn;
    Label *timeLabel;
    Label *infoLabel;
    Panel *progressTrack;
    Panel *progressFill;
    pthread_t decodeThread;
    pthread_mutex_t decodeLock;
    pthread_cond_t decodeCond;
    bool threadRunning;
    bool stopRequested;
    bool decoderBusy;
    bool playing;
    bool loop;
    f32 rate;
    u64 positionUs;
    u64 durationUs;
    u64 lastDecodedPtsUs;
    bool hasPendingSeek;
    u64 pendingSeekUs;
    u32 frontSlot;
    MediaFrame frontFrame;
    u64 frontSeq;
    u64 uploadedSeq;
    bool hasFrame;
    utf8 timeText[VIDEO_PANEL_TIME_BUF_CAP];
    utf8 infoText[VIDEO_PANEL_INFO_BUF_CAP];
};

#endif
