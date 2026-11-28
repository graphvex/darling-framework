#ifndef DARLING_PANEL_VIDEO_PANEL_INTERNAL_H
#define DARLING_PANEL_VIDEO_PANEL_INTERNAL_H

/**
 * darling/panel/video_panel_internal.h -- internal VideoPanel layout inheriting
 * Panel at offset 0 and composing datamosh's VideoStream plus transport chrome.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "panel/video_panel.h"

#define VIDEO_PANEL_TIME_BUF_CAP 64u
#define VIDEO_PANEL_INFO_BUF_CAP 128u

/**
 * VideoPanel storage inheriting Panel at offset 0.
 *
 * Panel base              - embedded base Panel at offset 0
 * VideoStream *stream     - owned datamosh background decode/scrub VideoStream
 * const Image *heldImage  - pinned universal Image pointer from VideoStream
 * u64 heldSeq             - monotonic frame sequence of heldImage
 * Panel *controlBar       - owned child bottom transport control strip
 * Button *playPauseBtn    - owned Play/Pause toggle button inside controlBar
 * Label *timeLabel        - owned elapsed/duration timestamp Label
 * Label *infoLabel        - owned codec/resolution/fps Label
 * Panel *progressTrack    - owned interactive seek bar track
 * Panel *progressFill     - owned seek bar fill indicator
 * utf8 timeText[]         - formatted timestamp text buffer
 * utf8 infoText[]         - formatted stream metadata text buffer
 */
struct VideoPanel {
    ContentPanel base;
    VideoStream *stream;
    const Image *heldImage;
    u64 heldSeq;
    Panel *controlBar;
    Button *playPauseBtn;
    Label *timeLabel;
    Label *infoLabel;
    Panel *progressTrack;
    Panel *progressFill;
    utf8 timeText[VIDEO_PANEL_TIME_BUF_CAP];
    utf8 infoText[VIDEO_PANEL_INFO_BUF_CAP];
};

#endif
