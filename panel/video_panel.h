#ifndef DARLING_PANEL_VIDEO_PANEL_H
#define DARLING_PANEL_VIDEO_PANEL_H

/**
 * darling/panel/video_panel.h -- retained video playback Panel inheriting
 * Panel at offset 0 and delegating decode/threading/scrubbing to datamosh's
 * VideoStream, consuming universal Image currency (zero-copy GraphicsBackingImage
 * on hardware drivers or MediaPool/ImageArena GraphicsImage fallback).
 */

#include "vex.h"
#include "panel/panel.h"
#include "datamosh/datamosh.h"

;;CLASSNAME("VideoPanel")

typedef struct VideoPanel VideoPanel;

/**
 * Constructs a default-sized VideoPanel (640x360) inheriting Panel at offset 0.
 * @return owned VideoPanel pointer, or nullptr on allocation failure
 */
VideoPanel *VideoPanel_0();

/**
 * Constructs a VideoPanel of width x height inheriting Panel at offset 0.
 * @param width  initial panel width in Frame units
 * @param height initial panel height in Frame units
 * @return owned VideoPanel pointer, or nullptr on allocation failure
 */
VideoPanel *VideoPanel_2(f32 width, f32 height);
#define VideoPanel(...) CONSTRUCTOR_DISPATCH(VideoPanel, __VA_ARGS__)

/**
 * Destroys a detached VideoPanel and its owned datamosh VideoStream.
 * @param vp target VideoPanel
 */
fn VideoPanel_destroy(VideoPanel *vp);

/**
 * Returns the embedded base Panel pointer at offset 0.
 * @param vp target VideoPanel
 * @return base Panel pointer, or nullptr if vp is nullptr
 */
Panel *VideoPanel_panel(const VideoPanel *vp);

/**
 * Returns the owned datamosh VideoStream powering this VideoPanel.
 * @param vp target VideoPanel
 * @return borrowed VideoStream pointer, or nullptr
 */
VideoStream *VideoPanel_stream(const VideoPanel *vp);

/**
 * Binds a Graphics device and fallback ImageArena to the owned VideoStream.
 * @param vp    target VideoPanel
 * @param g     borrowed Graphics context
 * @param arena borrowed ImageArena for synthetic/software frame upload
 */
fn VideoPanel_bindGraphics(VideoPanel *vp, Graphics *g, ImageArena *arena);

/**
 * Opens a media file on disk using datamosh's native platform decoder.
 * @param vp   target VideoPanel
 * @param path filesystem path to media file
 * @return true when file opened and first frame decoded cleanly
 */
bool VideoPanel_openFile(VideoPanel *vp, string path);

/**
 * Opens a deterministic synthetic video stream via VideoStream_openSynthetic.
 * @param vp         target VideoPanel
 * @param width      frame width in pixels
 * @param height     frame height in pixels
 * @param fps        frames per second
 * @param frameCount total frames in synthetic stream
 * @return true when synthetic stream opened and first frame decoded cleanly
 */
bool VideoPanel_openSynthetic(VideoPanel *vp, u32 width, u32 height, u32 fps, u32 frameCount);

/**
 * Controls on-demand visibility parking for the underlying datamosh VideoStream.
 * When false, the decode thread parks at 0% CPU and 0% Media Engine while
 * advancing playback time virtually and keeping the latest frame pinned.
 * @param vp      target VideoPanel
 * @param visible true when visible on screen, false when hidden
 */
fn VideoPanel_setDemand(VideoPanel *vp, bool visible);

/**
 * Queries whether on-demand decoding is currently active for this VideoPanel.
 * @param vp target VideoPanel
 * @return true when visible demand is active
 */
bool VideoPanel_hasDemand(const VideoPanel *vp);

/**
 * Starts or resumes video playback.
 * @param vp target VideoPanel
 */
fn VideoPanel_play(VideoPanel *vp);

/**
 * Pauses video playback.
 * @param vp target VideoPanel
 */
fn VideoPanel_pause(VideoPanel *vp);

/**
 * Toggles between playing and paused playback states.
 * @param vp target VideoPanel
 */
fn VideoPanel_togglePlay(VideoPanel *vp);

/**
 * Queries whether video playback is currently active.
 * @param vp target VideoPanel
 * @return true while playing
 */
bool VideoPanel_isPlaying(const VideoPanel *vp);

/**
 * Queries whether the active stream is using zero-copy GraphicsBackingImage frames.
 * @param vp target VideoPanel
 * @return true when hardware zero-copy backing is active
 */
bool VideoPanel_isUsingBacking(const VideoPanel *vp);

/**
 * Enables or disables looping when playback reaches stream duration.
 * @param vp   target VideoPanel
 * @param loop true to wrap back to start at end of stream
 */
fn VideoPanel_setLoop(VideoPanel *vp, bool loop);

/**
 * Sets playback speed multiplier (clamped to [0.1, 8.0]).
 * @param vp   target VideoPanel
 * @param rate playback speed multiplier
 */
fn VideoPanel_setRate(VideoPanel *vp, f32 rate);

/**
 * Queues a non-blocking coalesced seek/scrub target in microseconds.
 * @param vp       target VideoPanel
 * @param targetUs target timestamp in microseconds
 * @return true on successful seek enqueue
 */
bool VideoPanel_seekUs(VideoPanel *vp, u64 targetUs);

/**
 * Returns normalized playback progress in [0.0, 1.0].
 * @param vp target VideoPanel
 * @return normalized playback fraction
 */
f32 VideoPanel_progress(const VideoPanel *vp);

/**
 * Returns current playback position in microseconds.
 * @param vp target VideoPanel
 * @return position in microseconds
 */
u64 VideoPanel_positionUs(const VideoPanel *vp);

/**
 * Returns total stream duration in microseconds.
 * @param vp target VideoPanel
 * @return duration in microseconds
 */
u64 VideoPanel_durationUs(const VideoPanel *vp);

/**
 * Returns container/codec metadata for the open stream.
 * @param vp target VideoPanel
 * @return VideoStreamInfo value (zeroed if no stream is open)
 */
VideoStreamInfo VideoPanel_streamInfo(const VideoPanel *vp);

#endif
