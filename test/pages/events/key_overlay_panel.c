#include "vex.h"
#include "re/type/re_type.h"
#include "pages/events/key_overlay_panel_internal.h"
#include "nio/darling_memory.h"
#include "vexspoke/time/nanotime.h"
#include "dumb_window.h"

#include <math.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: KeyOverlayPanel
 * ============================================================================
 * Retained darling Panel widget implementing a live rising-bar key visualizer
 * over vexspoke's Key_addLiveEvent API. Each watched key renders a lit bottom
 * keycap with hit counter and spawns GPU-batched rising bars whose length and
 * inter-press gaps come directly from hardware press and release timestamps.
 * Thread-safe across raw HID interrupt delivery and Thread-0 Panel ticking,
 * with zero hot-path allocations and automatic idle parking at 0% CPU/GPU once
 * all rising bars exit the track.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: KeyOverlayPanel (darling/test/pages/events/key_overlay_panel.c)
 * ============================================================================
 * Inherited ContentPanel hosting a clipped rising-bar track, per-key bottom
 * keycaps, and a rolling 1-second KPS / Peak KPS / Total HUD header.
 *
 * --CONSTANTS----------------------------
 * private  const f32 KEY_OVERLAY_DEFAULT_W      default width (380)
 * private  const f32 KEY_OVERLAY_DEFAULT_H      default height (640)
 * private  const f32 KEY_OVERLAY_DEFAULT_SPEED  default upward bar speed (340 px/s)
 * private  const f32 KEY_OVERLAY_HUD_H          top HUD strip height (28)
 * private  const f32 KEY_OVERLAY_CAP_H          bottom keycap row height (56)
 *
 * --CONSTRUCTORS-------------------------
 * public   KeyOverlayPanel_0()                  default 380x640 overlay
 * public   KeyOverlayPanel_2(width, height)     sized overlay panel
 *
 * --FUNCTIONS----------------------------
 * public   KeyOverlayPanel_destroy(...)         tears down panel and live watchers
 * public   KeyOverlayPanel_addKey(...)          adds column and registers live key
 * public   KeyOverlayPanel_reset(...)           clears bars, KPS, and counters
 * private  keyOverlayOnLiveKey(...)             KeyLiveEvent callback (thread-safe)
 * private  keyOverlayLayoutCols(...)            computes track and keycap geometry
 * private  keyOverlaySyncVisuals(...)           updates bar quads, caps, and HUD
 * private  keyOverlayTickHook(...)              Thread-0 animation tick (parks idle)
 * private  keyOverlayLayoutHook(...)            layout hook re-fitting columns
 * private  keyOverlayCleanupHook(...)           unsubscribes live key watchers
 *
 * --GETTERS------------------------------
 * public   KeyOverlayPanel_panel(...)           returns base Panel at offset 0
 * public   KeyOverlayPanel_barSpeed(...)        upward bar speed in px/s
 * public   KeyOverlayPanel_keyCount(...)        configured column count
 * public   KeyOverlayPanel_kps(...)             rolling 1-second KPS
 * public   KeyOverlayPanel_peakKps(...)         peak 1-second KPS
 * public   KeyOverlayPanel_totalPresses(...)    total presses across all keys
 *
 * --SETTERS------------------------------
 * public   KeyOverlayPanel_setBarSpeed(...)     sets upward bar speed
 * ============================================================================
 */

static const f32 KEY_OVERLAY_DEFAULT_W = 380.0f;
static const f32 KEY_OVERLAY_DEFAULT_H = 640.0f;
static const f32 KEY_OVERLAY_DEFAULT_SPEED = 340.0f;
static const f32 KEY_OVERLAY_HUD_H = 28.0f;
static const f32 KEY_OVERLAY_CAP_H = 56.0f;
static const f32 KEY_OVERLAY_PAD = 10.0f;
static const f32 KEY_OVERLAY_GAP = 8.0f;
static const f32 KEY_OVERLAY_FADE_H = 44.0f;
static const u64 KEY_OVERLAY_ONE_SEC_NS = 1000000000ULL;

_Static_assert(offsetof(KeyOverlayPanel, base) == 0,
               "KeyOverlayPanel must inherit ContentPanel at offset 0");

;;GETTER
static Panel koBaseMut(KeyOverlayPanel *ko)
{
    if (!ko)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    ContentPanelData *base = &(*ko).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Panel koBaseConst(const KeyOverlayPanel *ko)
{
    if (!ko)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    const ContentPanelData *base = &(*ko).base;
    out.pointer = (PanelData*) &(*base).base;
    return out;
}

;;GETTER
static Panel koTrackPanel(const KeyOverlayPanel *ko)
{
    if (!ko)
        return Panel_zero();

    return (*ko).trackPanel;
}

;;SETTER
static fn koSetTrackPanel(KeyOverlayPanel *ko, Panel track)
{
    if (!ko)
        return;

    (*ko).trackPanel = track;
}

;;GETTER
static Label koHudLabel(const KeyOverlayPanel *ko)
{
    if (!ko)
        return Label_zero();

    return (*ko).hudLabel;
}

;;SETTER
static fn koSetHudLabel(KeyOverlayPanel *ko, Label lbl)
{
    if (!ko)
        return;

    (*ko).hudLabel = lbl;
}

;;GETTER
static SpinLock *koLockPtr(KeyOverlayPanel *ko)
{
    if (!ko)
        return nullptr;

    return &(*ko).lock;
}

;;SETTER
static fn koInitLock(KeyOverlayPanel *ko)
{
    if (!ko)
        return;

    memset(koLockPtr(ko), 0, sizeof(SpinLock));
}

;;GETTER
static f32 koBarSpeedField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return KEY_OVERLAY_DEFAULT_SPEED;

    return (*ko).barSpeed;
}

;;SETTER
static fn koSetBarSpeedField(KeyOverlayPanel *ko, f32 speed)
{
    if (!ko)
        return;

    (*ko).barSpeed = speed;
}

;;GETTER
static u32 koColCountField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).colCount;
}

;;SETTER
static fn koSetColCountField(KeyOverlayPanel *ko, u32 n)
{
    if (!ko)
        return;

    (*ko).colCount = n;
}

;;GETTER
static u32 koTotalPressesField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).totalPresses;
}

;;SETTER
static fn koSetTotalPressesField(KeyOverlayPanel *ko, u32 n)
{
    if (!ko)
        return;

    (*ko).totalPresses = n;
}

;;GETTER
static u32 koCurrentKpsField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).currentKps;
}

;;SETTER
static fn koSetCurrentKpsField(KeyOverlayPanel *ko, u32 n)
{
    if (!ko)
        return;

    (*ko).currentKps = n;
}

;;GETTER
static u32 koPeakKpsField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).peakKps;
}

;;SETTER
static fn koSetPeakKpsField(KeyOverlayPanel *ko, u32 n)
{
    if (!ko)
        return;

    (*ko).peakKps = n;
}

;;GETTER
static u32 koKpsHeadField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).kpsHead;
}

;;SETTER
static fn koSetKpsHeadField(KeyOverlayPanel *ko, u32 head)
{
    if (!ko)
        return;

    (*ko).kpsHead = head;
}

;;GETTER
static u32 koKpsCountField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return (*ko).kpsCount;
}

;;SETTER
static fn koSetKpsCountField(KeyOverlayPanel *ko, u32 count)
{
    if (!ko)
        return;

    (*ko).kpsCount = count;
}

;;GETTER
static u64 koKpsTimeAt(const KeyOverlayPanel *ko, u32 idx)
{
    if (!ko || idx >= KEY_OVERLAY_KPS_RING)
        return 0ULL;

    return (*ko).kpsTimesNs[idx];
}

;;SETTER
static fn koSetKpsTimeAt(KeyOverlayPanel *ko, u32 idx, u64 ns)
{
    if (!ko || idx >= KEY_OVERLAY_KPS_RING)
        return;

    (*ko).kpsTimesNs[idx] = ns;
}

;;GETTER
static u64 koLastLatencyField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0ULL;

    return (*ko).lastLatencyNs;
}

;;SETTER
static fn koSetLastLatencyField(KeyOverlayPanel *ko, u64 ns)
{
    if (!ko)
        return;

    (*ko).lastLatencyNs = ns;
}

;;GETTER
static bool koLastFromRawHidField(const KeyOverlayPanel *ko)
{
    if (!ko)
        return false;

    return (*ko).lastFromRawHid;
}

;;SETTER
static fn koSetLastFromRawHidField(KeyOverlayPanel *ko, bool raw)
{
    if (!ko)
        return;

    (*ko).lastFromRawHid = raw;
}

;;SETTER
static fn koSetDirtyField(KeyOverlayPanel *ko, bool dirty)
{
    if (!ko)
        return;

    (*ko).dirty = dirty;
}

;;GETTER
static KeyOverlayCol *koColAtMut(KeyOverlayPanel *ko, u32 idx)
{
    if (!ko || idx >= KEY_OVERLAY_MAX_KEYS)
        return nullptr;

    return &(*ko).cols[idx];
}

;;GETTER
static i32 colKeyCode(const KeyOverlayCol *c)
{
    if (!c)
        return -1;

    return (*c).keyCode;
}

;;GETTER
static u32 colColor(const KeyOverlayCol *c)
{
    if (!c)
        return 0x38BDF8FFu;

    return (*c).color;
}

;;GETTER
static u32 colPressCount(const KeyOverlayCol *c)
{
    if (!c)
        return 0u;

    return (*c).pressCount;
}

;;SETTER
static fn colSetPressCount(KeyOverlayCol *c, u32 count)
{
    if (!c)
        return;

    (*c).pressCount = count;
}

;;GETTER
static u32 colNextBarSlot(const KeyOverlayCol *c)
{
    if (!c)
        return 0u;

    return (*c).nextBarSlot;
}

;;SETTER
static fn colSetNextBarSlot(KeyOverlayCol *c, u32 slot)
{
    if (!c)
        return;

    (*c).nextBarSlot = slot;
}

;;GETTER
static i32 colActiveBarSlot(const KeyOverlayCol *c)
{
    if (!c)
        return -1;

    return (*c).activeBarSlot;
}

;;SETTER
static fn colSetActiveBarSlot(KeyOverlayCol *c, i32 slot)
{
    if (!c)
        return;

    (*c).activeBarSlot = slot;
}

;;GETTER
static bool colIsDown(const KeyOverlayCol *c)
{
    if (!c)
        return false;

    return (*c).down;
}

;;SETTER
static fn colSetDown(KeyOverlayCol *c, bool down)
{
    if (!c)
        return;

    (*c).down = down;
}

;;GETTER
static bool colIsSubscribed(const KeyOverlayCol *c)
{
    if (!c)
        return false;

    return (*c).subscribed;
}

;;SETTER
static fn colSetSubscribed(KeyOverlayCol *c, bool sub)
{
    if (!c)
        return;

    (*c).subscribed = sub;
}

;;GETTER
static Panel colCapPanel(const KeyOverlayCol *c)
{
    if (!c)
        return Panel_zero();

    return (*c).capPanel;
}

;;GETTER
static Label colNameLabel(const KeyOverlayCol *c)
{
    if (!c)
        return Label_zero();

    return (*c).nameLabel;
}

;;GETTER
static Label colCountLabel(const KeyOverlayCol *c)
{
    if (!c)
        return Label_zero();

    return (*c).countLabel;
}

;;GETTER
static Panel colBarPanelAt(const KeyOverlayCol *c, u32 idx)
{
    if (!c || idx >= KEY_OVERLAY_BARS_PER_COL)
        return Panel_zero();

    return (*c).barPanels[idx];
}

;;SETTER
static fn colSetBarPanelAt(KeyOverlayCol *c, u32 idx, Panel bar)
{
    if (!c || idx >= KEY_OVERLAY_BARS_PER_COL)
        return;

    (*c).barPanels[idx] = bar;
}

;;GETTER
static KeyOverlayBar colBarAt(const KeyOverlayCol *c, u32 idx)
{
    KeyOverlayBar empty;
    memset(&empty, 0, sizeof(KeyOverlayBar));
    if (!c || idx >= KEY_OVERLAY_BARS_PER_COL)
        return empty;

    return (*c).bars[idx];
}

;;SETTER
static fn colSetBarAt(KeyOverlayCol *c, u32 idx, KeyOverlayBar bar)
{
    if (!c || idx >= KEY_OVERLAY_BARS_PER_COL)
        return;

    (*c).bars[idx] = bar;
}

;;GETTER
static utf8 *colCaptionBuf(KeyOverlayCol *c)
{
    if (!c)
        return nullptr;

    return (*c).caption;
}

;;SETTER
static fn colInitMeta(KeyOverlayCol *c, i32 keyCode, u32 color, string caption,
                      Panel cap, Label nameLbl, Label cntLbl)
{
    if (!c)
        return;

    (*c).keyCode = keyCode;
    (*c).color = color;
    (*c).pressCount = 0u;
    (*c).nextBarSlot = 0u;
    (*c).activeBarSlot = -1;
    (*c).down = false;
    (*c).subscribed = false;
    (*c).capPanel = cap;
    (*c).nameLabel = nameLbl;
    (*c).countLabel = cntLbl;
    utf8 *dst = colCaptionBuf(c);
    memset(dst, 0, 16u);
    if (caption) {
        u32 i = 0u;
        while (caption[i] != 0 && i < 15u) {
            dst[i] = caption[i];
            i = i + 1u;
        }
    }
}

static u32 colorWithAlpha(u32 rgba, f32 alphaScale)
{
    u32 r = (rgba >> 24u) & 0xFFu;
    u32 g = (rgba >> 16u) & 0xFFu;
    u32 b = (rgba >> 8u) & 0xFFu;
    u32 a = rgba & 0xFFu;
    f32 scaled = (f32) a * alphaScale;
    if (scaled < 0.0f)
        scaled = 0.0f;

    if (scaled > 255.0f)
        scaled = 255.0f;

    return ColorRGBA_pack(r, g, b, (u32) lround((d64) scaled));
}

;;GETTER
static i32 liveEvKeyCode(const KeyLiveEvent *ev)
{
    if (!ev)
        return -1;

    return (*ev).keyCode;
}

;;GETTER
static bool liveEvDown(const KeyLiveEvent *ev)
{
    if (!ev)
        return false;

    return (*ev).down;
}

;;GETTER
static bool liveEvFromRawHid(const KeyLiveEvent *ev)
{
    if (!ev)
        return false;

    return (*ev).fromRawHid;
}

;;GETTER
static u64 liveEvHardwareTimeNs(const KeyLiveEvent *ev)
{
    if (!ev)
        return 0ULL;

    return (*ev).hardwareTimeNs;
}

;;GETTER
static u64 liveEvQueueLatencyNs(const KeyLiveEvent *ev)
{
    if (!ev)
        return 0ULL;

    return (*ev).queueLatencyNs;
}

static fn keyOverlayOnLiveKey(const KeyLiveEvent *ev, any ud)
{
    KeyOverlayPanel *ko = (KeyOverlayPanel*) ud;
    if (!ko || !ev)
        return;

    i32 evKey = liveEvKeyCode(ev);
    bool evDown = liveEvDown(ev);
    u64 evHwNs = liveEvHardwareTimeNs(ev);
    u64 evLatNs = liveEvQueueLatencyNs(ev);
    bool evRaw = liveEvFromRawHid(ev);

    SpinLock *lk = koLockPtr(ko);
    SpinLock_lock(lk);

    u32 n = koColCountField(ko);
    for (u32 i = 0u; i < n; i++) {
        KeyOverlayCol *c = koColAtMut(ko, i);
        if (colKeyCode(c) != evKey)
            continue;

        if (evDown) {
            colSetDown(c, true);
            colSetPressCount(c, colPressCount(c) + 1u);
            u32 slot = colNextBarSlot(c);
            KeyOverlayBar bar;
            bar.startTimeNs = evHwNs;
            bar.endTimeNs = 0ULL;
            bar.active = true;
            memset(bar._pad, 0, sizeof(bar._pad));
            colSetBarAt(c, slot, bar);
            colSetActiveBarSlot(c, (i32) slot);
            colSetNextBarSlot(c, (slot + 1u) % KEY_OVERLAY_BARS_PER_COL);

            koSetTotalPressesField(ko, koTotalPressesField(ko) + 1u);
            u32 head = koKpsHeadField(ko);
            koSetKpsTimeAt(ko, head, evHwNs);
            koSetKpsHeadField(ko, (head + 1u) % KEY_OVERLAY_KPS_RING);
            u32 kcnt = koKpsCountField(ko);
            if (kcnt < KEY_OVERLAY_KPS_RING)
                koSetKpsCountField(ko, kcnt + 1u);
        } else {
            colSetDown(c, false);
            i32 activeSlot = colActiveBarSlot(c);
            if (activeSlot >= 0 && (u32) activeSlot < KEY_OVERLAY_BARS_PER_COL) {
                KeyOverlayBar bar = colBarAt(c, (u32) activeSlot);
                if (bar.active && bar.endTimeNs == 0ULL) {
                    bar.endTimeNs = evHwNs;
                    colSetBarAt(c, (u32) activeSlot, bar);
                }
            }
            colSetActiveBarSlot(c, -1);
        }

        koSetLastLatencyField(ko, evLatNs);
        koSetLastFromRawHidField(ko, evRaw);
        koSetDirtyField(ko, true);
        break;
    }

    SpinLock_unlock(lk);
}

static fn keyOverlayLayoutCols(KeyOverlayPanel *ko, f32 width, f32 height)
{
    if (!ko || width < 40.0f || height < 80.0f)
        return;

    f32 innerW = width - (KEY_OVERLAY_PAD * 2.0f);
    f32 trackY = KEY_OVERLAY_HUD_H;
    f32 trackH = height - KEY_OVERLAY_HUD_H - KEY_OVERLAY_CAP_H - KEY_OVERLAY_PAD - 6.0f;
    if (trackH < 24.0f)
        trackH = 24.0f;

    Panel track = koTrackPanel(ko);
    if (track.pointer) {
        Panel_setLocation(track, KEY_OVERLAY_PAD, trackY);
        Panel_setSize(track, innerW, trackH);
    }

    u32 n = koColCountField(ko);
    if (n == 0u)
        return;

    f32 totalGaps = (f32) (n > 1u ? (n - 1u) : 0u) * KEY_OVERLAY_GAP;
    f32 colW = (innerW - totalGaps) / (f32) n;
    if (colW < 24.0f)
        colW = 24.0f;

    f32 capY = trackY + trackH + 6.0f;
    for (u32 i = 0u; i < n; i++) {
        KeyOverlayCol *c = koColAtMut(ko, i);
        f32 colX = KEY_OVERLAY_PAD + (f32) i * (colW + KEY_OVERLAY_GAP);
        Panel cap = colCapPanel(c);
        if (cap.pointer) {
            Panel_setLocation(cap, colX, capY);
            Panel_setSize(cap, colW, KEY_OVERLAY_CAP_H);
        }
        Label nameLbl = colNameLabel(c);
        if (nameLbl.pointer)
            Label_setOffset(nameLbl, colW * 0.5f - 6.0f, 9.0f);

        Label cntLbl = colCountLabel(c);
        if (cntLbl.pointer)
            Label_setOffset(cntLbl, colW * 0.5f - 10.0f, 32.0f);
    }
}

static bool keyOverlaySyncVisuals(KeyOverlayPanel *ko)
{
    if (!ko)
        return false;

    Panel track = koTrackPanel(ko);
    if (!track.pointer)
        return false;

    f32 trackW = Panel_width(track);
    f32 trackH = Panel_height(track);
    if (trackW < 10.0f || trackH < 10.0f)
        return false;

    u64 nowNs = NanoTime_now();
    f32 speed = koBarSpeedField(ko);
    if (!isfinite(speed) || speed < 20.0f)
        speed = KEY_OVERLAY_DEFAULT_SPEED;

    SpinLock *lk = koLockPtr(ko);
    SpinLock_lock(lk);

    u32 n = koColCountField(ko);
    u32 kpsCount = koKpsCountField(ko);
    u32 kpsNow = 0u;
    for (u32 i = 0u; i < kpsCount; i++) {
        u64 ts = koKpsTimeAt(ko, i);
        if (ts > 0ULL && nowNs >= ts && (nowNs - ts) <= KEY_OVERLAY_ONE_SEC_NS)
            kpsNow = kpsNow + 1u;
    }
    koSetCurrentKpsField(ko, kpsNow);
    if (kpsNow > koPeakKpsField(ko))
        koSetPeakKpsField(ko, kpsNow);

    u32 total = koTotalPressesField(ko);
    u32 peak = koPeakKpsField(ko);
    bool fromRaw = koLastFromRawHidField(ko);
    u64 latUs = koLastLatencyField(ko) / 1000ULL;

    f32 totalGaps = (f32) (n > 1u ? (n - 1u) : 0u) * KEY_OVERLAY_GAP;
    f32 colW = n > 0u ? ((trackW - totalGaps) / (f32) n) : trackW;
    if (colW < 12.0f)
        colW = 12.0f;

    bool anyActive = false;

    for (u32 i = 0u; i < n; i++) {
        KeyOverlayCol *c = koColAtMut(ko, i);
        bool down = colIsDown(c);
        u32 colTint = colColor(c);
        u32 hits = colPressCount(c);
        f32 colX = (f32) i * (colW + KEY_OVERLAY_GAP);

        if (down)
            anyActive = true;

        Panel cap = colCapPanel(c);
        if (cap.pointer) {
            if (down) {
                Panel_setBackground(cap, colorWithAlpha(colTint, 0.92f));
                Panel_setBorder(cap, ColorRGBA_pack(255u, 255u, 255u, 235u), 1.8f);
            } else {
                Panel_setBackground(cap, ColorRGBA_pack(18u, 24u, 39u, 235u));
                Panel_setBorder(cap, colorWithAlpha(colTint, 0.55f), 1.2f);
            }
        }

        Label nameLbl = colNameLabel(c);
        if (nameLbl.pointer) {
            u32 txtCol = down
                ? ColorRGBA_pack(11u, 15u, 26u, 255u)
                : ColorRGBA_pack(226u, 232u, 240u, 255u);
            Label_setColor(nameLbl, txtCol);
        }

        Label cntLbl = colCountLabel(c);
        if (cntLbl.pointer) {
            Label_setText(cntLbl, hits);
            u32 cntCol = down
                ? ColorRGBA_pack(15u, 23u, 42u, 220u)
                : ColorRGBA_pack(148u, 163u, 184u, 230u);
            Label_setColor(cntLbl, cntCol);
        }

        for (u32 b = 0u; b < KEY_OVERLAY_BARS_PER_COL; b++) {
            KeyOverlayBar bar = colBarAt(c, b);
            Panel barPanel = colBarPanelAt(c, b);
            if (!barPanel.pointer)
                continue;

            if (!bar.active || bar.startTimeNs == 0ULL) {
                Panel_setVisible(barPanel, false);
                continue;
            }

            u64 topAgeNs = (nowNs >= bar.startTimeNs) ? (nowNs - bar.startTimeNs) : 0ULL;
            u64 botAgeNs = 0ULL;
            if (bar.endTimeNs > 0ULL && nowNs >= bar.endTimeNs)
                botAgeNs = nowNs - bar.endTimeNs;

            f32 topY = trackH - ((f32) topAgeNs * 1e-9f) * speed;
            f32 botY = trackH - ((f32) botAgeNs * 1e-9f) * speed;

            if (botY <= 0.0f) {
                bar.active = false;
                colSetBarAt(c, b, bar);
                Panel_setVisible(barPanel, false);
                continue;
            }

            anyActive = true;
            if (topY < 0.0f)
                topY = 0.0f;

            if (botY > trackH)
                botY = trackH;

            f32 h = botY - topY;
            if (h < 4.0f)
                h = 4.0f;

            f32 fade = 1.0f;
            if (botY < KEY_OVERLAY_FADE_H)
                fade = botY / KEY_OVERLAY_FADE_H;

            if (fade < 0.15f)
                fade = 0.15f;

            Panel_setLocation(barPanel, colX + 3.0f, topY);
            Panel_setSize(barPanel, colW - 6.0f, h);
            Panel_setBackground(barPanel, colorWithAlpha(colTint, 0.88f * fade));
            Panel_setVisible(barPanel, true);
        }
    }

    koSetDirtyField(ko, false);
    SpinLock_unlock(lk);

    Label hud = koHudLabel(ko);
    if (hud.pointer) {
        string src = fromRaw ? "RAW HID" : "HW-TS";
        Label_setText(hud, "KPS ", kpsNow, " | MAX ", peak,
                      " | TOTAL ", total, " | ", src, " ", latUs, "us");
    }

    return anyActive || (kpsNow > 0u);
}

static fn keyOverlayLayoutHook(Panel panel, Rect resolvedRect, any ud)
{
    KeyOverlayPanel *ko = (KeyOverlayPanel*) ud;
    if (!ko || koBaseConst(ko).pointer != panel.pointer)
        return;

    keyOverlayLayoutCols(ko, resolvedRect.width, resolvedRect.height);
    (discard) keyOverlaySyncVisuals(ko);
}

static bool keyOverlayTickHook(Panel panel, [[maybe_unused]] f32 dtSeconds, any ud)
{
    KeyOverlayPanel *ko = (KeyOverlayPanel*) ud;
    if (!ko || koBaseConst(ko).pointer != panel.pointer)
        return false;

    if (!Panel_isVisible(panel))
        return false;

    return keyOverlaySyncVisuals(ko);
}

static fn keyOverlayCleanupHook(Panel panel, any ud)
{
    (discard) panel;
    KeyOverlayPanel *ko = (KeyOverlayPanel*) ud;
    if (!ko)
        return;

    u32 n = koColCountField(ko);
    for (u32 i = 0u; i < n; i++) {
        KeyOverlayCol *c = koColAtMut(ko, i);
        if (colIsSubscribed(c)) {
            (discard) Key_removeLiveEvent(colKeyCode(c), keyOverlayOnLiveKey, ko);
            colSetSubscribed(c, false);
        }
    }
#if defined(VEX_PLATFORM_APPLE)
    macOSWindow_syncLiveKeyHid();
#endif
}

;;CONSTRUCTOR
KeyOverlayPanel *KeyOverlayPanel_2(f32 width, f32 height)
{
    f32 safeW = (isfinite(width) && width >= 80.0f) ? width : KEY_OVERLAY_DEFAULT_W;
    f32 safeH = (isfinite(height) && height >= 120.0f) ? height : KEY_OVERLAY_DEFAULT_H;

    KeyOverlayPanel *ko = (KeyOverlayPanel*) MemoryArena_alloc(
        Darling_arena(), TYPE_BYTE_ARRAY, sizeof(KeyOverlayPanel));
    if (!ko)
        return nullptr;

    memset(ko, 0, sizeof(KeyOverlayPanel));
    Panel base = koBaseMut(ko);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(base), safeW, safeH,
                               PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), ko);
        return nullptr;
    }

    koInitLock(ko);
    koSetBarSpeedField(ko, KEY_OVERLAY_DEFAULT_SPEED);
    koSetDirtyField(ko, true);

    Panel_setBackground(base, ColorRGBA_pack(9u, 13u, 22u, 245u));
    Panel_setBorder(base, ColorRGBA_pack(51u, 65u, 85u, 210u), 1.2f);
    Panel_setRadius(base, 12.0f);
    Panel_setClipsChildren(base, true);

    Label hud = Label("KPS 0 | MAX 0 | TOTAL 0 | HW-TS 0us",
                       ColorRGBA_pack(148u, 163u, 184u, 240u));
    if (hud.pointer) {
        Label_setFont(hud, "Menlo", 11.0f, false);
        Label_setOffset(hud, 12.0f, 8.0f);
        Panel_addLabel(base, hud);
        koSetHudLabel(ko, hud);
    }

    Panel track = Panel(safeW - KEY_OVERLAY_PAD * 2.0f,
                         safeH - KEY_OVERLAY_HUD_H - KEY_OVERLAY_CAP_H - KEY_OVERLAY_PAD - 6.0f);
    if (track.pointer) {
        Panel_setLocation(track, KEY_OVERLAY_PAD, KEY_OVERLAY_HUD_H);
        Panel_setBackground(track, ColorRGBA_pack(5u, 8u, 15u, 235u));
        Panel_setBorder(track, ColorRGBA_pack(30u, 41u, 59u, 180u), 1.0f);
        Panel_setRadius(track, 8.0f);
        Panel_setClipsChildren(track, true);
        (discard) Panel_add(base, track);
        koSetTrackPanel(ko, track);
    }

    Panel_setOnCleanup(base, keyOverlayCleanupHook, ko);
    Panel_setOnLayout(base, keyOverlayLayoutHook, ko);
    Panel_onTick(base, keyOverlayTickHook, ko);
    return ko;
}

;;CONSTRUCTOR
KeyOverlayPanel *KeyOverlayPanel_0()
{
    return KeyOverlayPanel_2(KEY_OVERLAY_DEFAULT_W, KEY_OVERLAY_DEFAULT_H);
}

;;DECONSTRUCT
fn KeyOverlayPanel_destroy(KeyOverlayPanel *ko)
{
    if (!ko)
        return;

    Panel _kp = koBaseMut(ko);
    Panel_destroy(&_kp);
}

;;GETTER
Panel KeyOverlayPanel_panel(const KeyOverlayPanel *ko)
{
    if (!ko)
        return Panel_zero();

    return (Panel ) koBaseConst(ko);
}

bool KeyOverlayPanel_addKey(KeyOverlayPanel *ko, i32 keyCode, string label, u32 color)
{
    if (!ko || keyCode < 0 || keyCode >= 512)
        return false;

    u32 idx = koColCountField(ko);
    if (idx >= KEY_OVERLAY_MAX_KEYS)
        return false;

    Panel base = koBaseMut(ko);
    Panel track = koTrackPanel(ko);
    if (!base.pointer || !track.pointer)
        return false;

    string capText = (label && label[0] != 0) ? label : Key_name(keyCode);
    Panel cap = Panel(56.0f, KEY_OVERLAY_CAP_H);
    if (!cap.pointer)
        return false;

    Panel_setBackground(cap, ColorRGBA_pack(18u, 24u, 39u, 235u));
    Panel_setBorder(cap, colorWithAlpha(color, 0.55f), 1.2f);
    Panel_setRadius(cap, 8.0f);

    Label nameLbl = Label(capText, ColorRGBA_pack(226u, 232u, 240u, 255u));
    if (nameLbl.pointer) {
        Label_setFont(nameLbl, "Menlo", 15.0f, true);
        Label_setOffset(nameLbl, 20.0f, 9.0f);
        Panel_addLabel(cap, nameLbl);
    }

    Label cntLbl = Label("0", ColorRGBA_pack(148u, 163u, 184u, 230u));
    if (cntLbl.pointer) {
        Label_setFont(cntLbl, "Menlo", 11.0f, false);
        Label_setOffset(cntLbl, 20.0f, 32.0f);
        Panel_addLabel(cap, cntLbl);
    }

    (discard) Panel_add(base, cap);

    KeyOverlayCol *c = koColAtMut(ko, idx);
    colInitMeta(c, keyCode, color, capText, cap, nameLbl, cntLbl);

    for (u32 b = 0u; b < KEY_OVERLAY_BARS_PER_COL; b++) {
        Panel barPanel = Panel(36.0f, 12.0f);
        if (barPanel.pointer) {
            Panel_setBackground(barPanel, colorWithAlpha(color, 0.85f));
            Panel_setRadius(barPanel, 4.0f);
            Panel_setVisible(barPanel, false);
            (discard) Panel_add(track, barPanel);
            colSetBarPanelAt(c, b, barPanel);
        }
    }

    if (Key_addLiveEvent(keyCode, keyOverlayOnLiveKey, ko)) {
        colSetSubscribed(c, true);
#if defined(VEX_PLATFORM_APPLE)
        macOSWindow_syncLiveKeyHid();
#endif
    }

    koSetColCountField(ko, idx + 1u);
    keyOverlayLayoutCols(ko, Panel_width(base), Panel_height(base));
    (discard) keyOverlaySyncVisuals(ko);
    return true;
}

;;SETTER
fn KeyOverlayPanel_setBarSpeed(KeyOverlayPanel *ko, f32 pxPerSecond)
{
    if (!ko || !isfinite(pxPerSecond) || pxPerSecond < 20.0f)
        return;

    koSetBarSpeedField(ko, pxPerSecond);
}

;;GETTER
f32 KeyOverlayPanel_barSpeed(const KeyOverlayPanel *ko)
{
    if (!ko)
        return KEY_OVERLAY_DEFAULT_SPEED;

    return koBarSpeedField(ko);
}

fn KeyOverlayPanel_reset(KeyOverlayPanel *ko)
{
    if (!ko)
        return;

    SpinLock *lk = koLockPtr(ko);
    SpinLock_lock(lk);

    koSetTotalPressesField(ko, 0u);
    koSetCurrentKpsField(ko, 0u);
    koSetPeakKpsField(ko, 0u);
    koSetKpsHeadField(ko, 0u);
    koSetKpsCountField(ko, 0u);
    koSetLastLatencyField(ko, 0ULL);

    u32 n = koColCountField(ko);
    for (u32 i = 0u; i < n; i++) {
        KeyOverlayCol *c = koColAtMut(ko, i);
        colSetPressCount(c, 0u);
        colSetNextBarSlot(c, 0u);
        colSetActiveBarSlot(c, -1);
        colSetDown(c, false);
        for (u32 b = 0u; b < KEY_OVERLAY_BARS_PER_COL; b++) {
            KeyOverlayBar empty;
            memset(&empty, 0, sizeof(KeyOverlayBar));
            colSetBarAt(c, b, empty);
        }
    }
    koSetDirtyField(ko, true);
    SpinLock_unlock(lk);

    (discard) keyOverlaySyncVisuals(ko);
}

;;GETTER
u32 KeyOverlayPanel_keyCount(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return koColCountField(ko);
}

;;GETTER
u32 KeyOverlayPanel_kps(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return koCurrentKpsField(ko);
}

;;GETTER
u32 KeyOverlayPanel_peakKps(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return koPeakKpsField(ko);
}

;;GETTER
u32 KeyOverlayPanel_totalPresses(const KeyOverlayPanel *ko)
{
    if (!ko)
        return 0u;

    return koTotalPressesField(ko);
}
