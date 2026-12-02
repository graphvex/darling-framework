#ifndef DARLING_PANEL_KEY_OVERLAY_PANEL_INTERNAL_H
#define DARLING_PANEL_KEY_OVERLAY_PANEL_INTERNAL_H

#include "pages/events/key_overlay_panel.h"
#include "panel/panel_element.h"
#include "label/label.h"
#include "re/atomic/atomic.h"

#define KEY_OVERLAY_MAX_KEYS     8u
#define KEY_OVERLAY_BARS_PER_COL 32u
#define KEY_OVERLAY_KPS_RING     128u

/**
 * Single rising-bar time span recorded from KeyLiveEvent hardware timestamps.
 *
 * u64  startTimeNs - physical press timestamp in NanoTime_now() nanos
 * u64  endTimeNs   - physical release timestamp (0 while key is still held)
 * bool active      - true when bar slot is live
 * u8   _pad[7]     - alignment padding
 */
typedef struct KeyOverlayBar {
    u64 startTimeNs;
    u64 endTimeNs;
    bool active;
    u8 _pad[7];
} KeyOverlayBar;

/**
 * Per-key column state and pre-allocated retained visual pool.
 *
 * i32           keyCode         - watched KEY_* code
 * u32           color           - RGBA bar and active keycap tint
 * u32           pressCount      - total presses for this key
 * u32           nextBarSlot     - ring-buffer write cursor (0..KEY_OVERLAY_BARS_PER_COL-1)
 * i32           activeBarSlot   - currently held bar slot index (-1 when released)
 * bool          down            - true while key is physically held
 * bool          subscribed      - true while registered with Key_addLiveEvent
 * u8            _pad[2]         - alignment padding
 * utf8          caption[16]     - short keycap label text
 * Panel        *capPanel        - bottom keycap visual panel
 * Label        *nameLabel       - keycap letter label
 * Label        *countLabel      - per-key press counter label
 * Panel        *barPanels[]     - pre-allocated rising-bar panels (zero hot allocs)
 * KeyOverlayBar bars[]          - hardware-timestamped bar time spans
 */
typedef struct KeyOverlayCol {
    i32 keyCode;
    u32 color;
    u32 pressCount;
    u32 nextBarSlot;
    i32 activeBarSlot;
    bool down;
    bool subscribed;
    u8 _pad[2];
    utf8 caption[16];
    Panel *capPanel;
    Label *nameLabel;
    Label *countLabel;
    Panel *barPanels[KEY_OVERLAY_BARS_PER_COL];
    KeyOverlayBar bars[KEY_OVERLAY_BARS_PER_COL];
} KeyOverlayCol;

/**
 * Retained live rising-bar key-overlay Panel owning a clipped rising-bar track,
 * bottom keycaps, and lock-protected ring buffers fed directly by KeyLiveEvent.
 *
 * ContentPanel  base            - inherited Panel root at offset 0
 * Panel        *trackPanel      - clipped rising-note lane container
 * Label        *hudLabel        - top KPS / MAX / TOTAL / source readout
 * SpinLock      lock            - protects cross-thread KeyLiveEvent writes
 * f32           barSpeed        - upward scroll speed in Frame units per second
 * u32           colCount        - active column count (0..KEY_OVERLAY_MAX_KEYS)
 * u32           totalPresses    - aggregate presses across all columns
 * u32           currentKps      - rolling 1-second keys per second
 * u32           peakKps         - peak observed 1-second KPS
 * u32           kpsHead         - write index into kpsTimesNs ring
 * u32           kpsCount        - populated slots in kpsTimesNs ring
 * u64           lastLatencyNs   - most recent KeyLiveEvent queueLatencyNs
 * bool          lastFromRawHid  - true if last live event came from kernel HID
 * bool          dirty           - true when visual state needs refresh
 * u8            _pad[6]         - alignment padding
 * u64           kpsTimesNs[]    - timestamps of recent presses for rolling 1s KPS
 * KeyOverlayCol cols[]          - configured key columns
 */
struct KeyOverlayPanel {
    ContentPanel base;
    Panel *trackPanel;
    Label *hudLabel;
    SpinLock lock;
    f32 barSpeed;
    u32 colCount;
    u32 totalPresses;
    u32 currentKps;
    u32 peakKps;
    u32 kpsHead;
    u32 kpsCount;
    u64 lastLatencyNs;
    bool lastFromRawHid;
    bool dirty;
    u8 _pad[6];
    u64 kpsTimesNs[KEY_OVERLAY_KPS_RING];
    KeyOverlayCol cols[KEY_OVERLAY_MAX_KEYS];
};

#endif
