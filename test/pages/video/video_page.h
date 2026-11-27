#ifndef DARLING_TEST_PAGES_VIDEO_PAGE_H
#define DARLING_TEST_PAGES_VIDEO_PAGE_H

/**
 * darling/test/pages/video/video_page.h -- showcase for VideoPanel backed by
 * datamosh MediaPool/MediaArena + VideoDecoder_avf / VideoDecoder_synthetic,
 * with Play/Pause, Loop, rate presets, interactive seek Slider, and non-blocking
 * background FileDialog so playback never pauses while choosing a file.
 */

#include "vex.h"
#include "app/demo_shell.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "panel/video_panel.h"
#include "input/slider.h"
#include "button/button.h"
#include "label/label.h"
#include "dialog/file_dialog.h"

#include <pthread.h>

;;CLASSNAME("VideoPage")

/**
 * State container for the VideoPanel exhibit.
 *
 * Panel *root                - scrollable root panel
 * FlexPanel *flow            - vertical page flow
 * VideoPanel *video          - live VideoPanel widget backed by datamosh
 * Slider *seekSlider         - interactive playback scrub Slider [0.0, 1.0]
 * Button *playBtn            - Play / Pause transport button
 * Button *loopBtn            - Loop toggle button
 * Button *rateBtns[3]        - speed multiplier preset buttons (0.5x, 1.0x, 2.0x)
 * Label *readout             - live stream codec, resolution, and position readout
 * Label *fileStatus          - active stream source / FileDialog status label
 * pthread_t pickerThread     - background thread running FileDialog_open
 * pthread_mutex_t pickerLock - guards async picker state and pendingPath
 * bool pickerRunning         - true while pickerThread is active and joinable
 * bool pickerDone            - true once pickerThread finished and awaits UI handoff
 * bool pickerAccepted        - true if user selected a file in the picker
 * bool loopEnabled           - tracked loop toggle state
 * f32 activeRate             - active playback rate multiplier
 * utf8 pendingPath[]         - path returned by background FileDialog_open
 * utf8 readoutBuf[]          - formatted stream telemetry buffer
 * utf8 statusBuf[]           - formatted source path / status buffer
 */
typedef struct VideoPage {
    Panel *root;
    FlexPanel *flow;
    VideoPanel *video;
    Slider *seekSlider;
    Button *playBtn;
    Button *loopBtn;
    Button *rateBtns[3];
    Label *readout;
    Label *fileStatus;
    pthread_t pickerThread;
    pthread_mutex_t pickerLock;
    bool pickerRunning;
    bool pickerDone;
    bool pickerAccepted;
    bool loopEnabled;
    f32 activeRate;
    utf8 pendingPath[512];
    utf8 readoutBuf[192];
    utf8 statusBuf[256];
} VideoPage;

VideoPage *VideoPage_3(const DemoTheme *theme, f32 width, f32 height);
#define VideoPage(theme, width, height) VideoPage_3((theme), (width), (height))
fn VideoPage_destroy(VideoPage *page);
Panel *VideoPage_panel(const VideoPage *page);
VideoPanel *VideoPage_videoPanel(const VideoPage *page);

#endif
