/** darling/button/switch.c -- animated pill Switch inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "button/switch_internal.h"
#include "nio/darling_memory.h"
#include "input/key.h"

#include <math.h>
#include <string.h>

#define SWITCH_TRACK_WIDTH   44.0f
#define SWITCH_TRACK_HEIGHT  24.0f
#define SWITCH_THUMB_SIZE    18.0f
#define SWITCH_THUMB_INSET   3.0f
#define SWITCH_GAP           10.0f
#define SWITCH_PAD_X         4.0f
#define SWITCH_PAD_Y         4.0f
#define SWITCH_ANIM_SPEED    12.0f

_Static_assert(offsetof(SwitchData, base) == 0, "Switch must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * Pill Switch toggle widget inheriting Panel at offset 0. Pairs a rounded
 * pill track and sliding circular thumb animated via Panel_onTick with an
 * optional caption Label, supporting click and Space/Enter keyboard toggling.
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Switch (button/switch.c)
 * ============================================================================
 * Boolean switch control over Panel + pill track + animated thumb + Label.
 *
 * --CONSTANTS----------------------------
 * private  SWITCH_TRACK_WIDTH      pill track width (44.0)
 * private  SWITCH_TRACK_HEIGHT     pill track height (24.0)
 * private  SWITCH_THUMB_SIZE       circular thumb diameter (18.0)
 * private  SWITCH_THUMB_INSET      thumb inset from track edges (3.0)
 * private  SWITCH_GAP              spacing between track and label (10.0)
 * private  SWITCH_PAD_X            horizontal padding (4.0)
 * private  SWITCH_PAD_Y            vertical padding (4.0)
 * private  SWITCH_ANIM_SPEED       thumb animation speed in 1/sec (12.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base              embedded host Panel at offset 0
 * private  Panel track            owns pill track Panel, 1:1
 * private  Panel thumb            owns circular thumb Panel, 1:1
 * private  Label label            owns caption Label, 1:1
 * private  f32 rawWidth            requested width or SIZE_AUTO
 * private  f32 rawHeight           requested height or SIZE_AUTO
 * private  bool on                 logical on/off toggle state
 * private  f32 animPos             animated thumb fraction in [0.0, 1.0]
 * private  SwitchChangeFn onChangeCb  change callback
 * private  any onChangeUd          change callback userdata
 *
 * --CONSTRUCTORS-------------------------
 * public   Switch(...)             0/1/3-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Switch_destroy          destroys detached Switch  public   Switch_toggle           toggles state and starts thumb animation
 *
 * --GETTERS------------------------------
 * public   Switch_panel            returns base Panel pointer
 * public   Switch_track            returns pill track Panel  public   Switch_thumb            returns sliding thumb Panel  public   Switch_label            returns caption Label  public   Switch_isOn             returns current boolean state
 * public   Switch_text             returns caption text
 *
 * --SETTERS------------------------------
 * public   Switch_setOn            sets boolean state immediately
 * public   Switch_setText          updates caption text and geometry
 * public   Switch_onChange         registers change callback
 * ============================================================================
 */

;;GETTER
static Panel Switch_baseMut(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    ContentPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

;;GETTER
static Panel Switch_trackField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    return (*_d).track;
}

;;SETTER
static fn Switch_setTrackField(Switch sw, Panel track)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).track = track;
}

;;GETTER
static Panel Switch_thumbField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    return (*_d).thumb;
}

;;SETTER
static fn Switch_setThumbField(Switch sw, Panel thumb)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).thumb = thumb;
}

;;GETTER
static Label Switch_labelField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return Label_zero();

    return (*_d).label;
}

;;SETTER
static fn Switch_setLabelField(Switch sw, Label label)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).label = label;
}

;;GETTER
static f32 Switch_rawWidthField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawWidth;
}

;;GETTER
static f32 Switch_rawHeightField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return SIZE_AUTO;

    return (*_d).rawHeight;
}

;;SETTER
static fn Switch_setRawSizeFields(Switch sw, f32 width, f32 height)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).rawWidth = width;
    (*_d).rawHeight = height;
}

;;GETTER
static bool Switch_onField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).on;
}

;;SETTER
static fn Switch_setOnField(Switch sw, bool on)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).on = on;
}

;;GETTER
static f32 Switch_animPosField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return 0.0f;

    return (*_d).animPos;
}

;;SETTER
static fn Switch_setAnimPosField(Switch sw, f32 animPos)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).animPos = animPos;
}

;;GETTER
static SwitchChangeFn Switch_onChangeFnField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onChangeCb;
}

;;GETTER
static any Switch_onChangeUdField(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).onChangeUd;
}

;;SETTER
static fn Switch_setOnChangeFields(Switch sw, SwitchChangeFn cb, any userdata)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).onChangeCb = cb;
    (*_d).onChangeUd = userdata;
}

static u32 switchLerpRGBA(u32 a, u32 b, f32 t)
{
    if (t <= 0.0f)
        return a;

    if (t >= 1.0f)
        return b;

    u32 ar = (a >> 24u) & 0xFFu;
    u32 ag = (a >> 16u) & 0xFFu;
    u32 ab = (a >> 8u) & 0xFFu;
    u32 aa = a & 0xFFu;

    u32 br = (b >> 24u) & 0xFFu;
    u32 bg = (b >> 16u) & 0xFFu;
    u32 bb = (b >> 8u) & 0xFFu;
    u32 ba = b & 0xFFu;

    u8 rr = (u8) ((f32) ar + ((f32) br - (f32) ar) * t + 0.5f);
    u8 rg = (u8) ((f32) ag + ((f32) bg - (f32) ag) * t + 0.5f);
    u8 rb = (u8) ((f32) ab + ((f32) bb - (f32) ab) * t + 0.5f);
    u8 ra = (u8) ((f32) aa + ((f32) ba - (f32) aa) * t + 0.5f);
    return ColorRGBA_pack(rr, rg, rb, ra);
}

static fn switchSyncVisual(Switch sw)
{
    Panel p = Switch_baseMut(sw);
    Panel track = Switch_trackField(sw);
    Panel thumb = Switch_thumbField(sw);
    if (!p.pointer || !track.pointer || !thumb.pointer)
        return;

    f32 t = Switch_animPosField(sw);
    if (t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    f32 travel = SWITCH_TRACK_WIDTH - SWITCH_THUMB_SIZE - SWITCH_THUMB_INSET * 2.0f;
    f32 tx = SWITCH_THUMB_INSET + t * travel;
    Panel_setLocation(thumb, tx, SWITCH_THUMB_INSET);

    u32 offBg = ColorRGBA_pack(40u, 49u, 68u, 255u);
    u32 onBg = ColorRGBA_pack(37u, 99u, 235u, 255u);
    Panel_setBackground(track, switchLerpRGBA(offBg, onBg, t));

    bool hovered = Panel_isHovered(p);
    u32 border = Switch_onField(sw)
        ? ColorRGBA_pack(96u, 165u, 250u, 255u)
        : (hovered ? ColorRGBA_pack(120u, 178u, 255u, 255u) : ColorRGBA_pack(72u, 92u, 130u, 255u));
    Panel_setBorder(track, border, 1.5f);
}

static fn switchSyncLayout(Switch sw, f32 height)
{
    Panel track = Switch_trackField(sw);
    Label lbl = Switch_labelField(sw);
    f32 h = height > SWITCH_TRACK_HEIGHT ? height : SWITCH_TRACK_HEIGHT;
    f32 trackX = SWITCH_PAD_X * 0.5f;
    f32 trackY = (h - SWITCH_TRACK_HEIGHT) * 0.5f;

    if (track.pointer)
        Panel_setLocation(track, trackX, trackY);

    if (lbl.pointer) {
        string text = Label_text(lbl);
        bool hasText = text && text[0] != '\0';
        Label_setVisible(lbl, hasText);
        if (hasText) {
            f32 lh = Label_height(lbl);
            f32 lx = trackX + SWITCH_TRACK_WIDTH + SWITCH_GAP;
            f32 ly = (h - lh) * 0.5f;
            Label_setOffset(lbl, lx, ly);
        }
    }
}

static fn switchSyncGeometry(Switch sw)
{
    Panel p = Switch_baseMut(sw);
    Label lbl = Switch_labelField(sw);
    if (!p.pointer)
        return;

    f32 lw = 0.0f;
    f32 lh = 0.0f;
    if (lbl.pointer) {
        string text = Label_text(lbl);
        if (text && text[0] != '\0') {
            lw = Label_width(lbl);
            lh = Label_height(lbl);
        }
    }

    f32 autoW = SWITCH_PAD_X + SWITCH_TRACK_WIDTH + (lw > 0.0f ? SWITCH_GAP + lw : 0.0f);
    f32 autoH = (lh > SWITCH_TRACK_HEIGHT ? lh : SWITCH_TRACK_HEIGHT) + SWITCH_PAD_Y;
    f32 rw = Switch_rawWidthField(sw);
    f32 rh = Switch_rawHeightField(sw);
    f32 pw = rw >= 0.0f ? rw : autoW;
    f32 ph = rh >= 0.0f ? rh : autoH;

    Panel_setSize(p, pw, ph);
    switchSyncLayout(sw, ph);
}

static bool switchOnTick([[maybe_unused]] Panel panel, f32 dtSeconds, any ud)
{
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = (SwitchData*) ud;
    if (!sw.pointer || dtSeconds <= 0.0f || !isfinite(dtSeconds))
        return false;

    f32 target = Switch_onField(sw) ? 1.0f : 0.0f;
    f32 cur = Switch_animPosField(sw);
    f32 diff = target - cur;
    if (fabsf(diff) <= 0.001f) {
        if (cur != target) {
            Switch_setAnimPosField(sw, target);
            switchSyncVisual(sw);
            return true;
        }
        return false;
    }

    f32 step = dtSeconds * SWITCH_ANIM_SPEED;
    if (step > 1.0f)
        step = 1.0f;

    f32 next = cur + diff * step;
    if (fabsf(target - next) <= 0.005f)
        next = target;

    Switch_setAnimPosField(sw, next);
    switchSyncVisual(sw);
    return next != target;
}

static fn switchOnHover([[maybe_unused]] Panel panel, [[maybe_unused]] bool hovered, any ud)
{
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = (SwitchData*) ud;
    switchSyncVisual(sw);
}

static fn switchOnRelease(Panel panel, f32 lx, f32 ly, any ud)
{
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = (SwitchData*) ud;
    if (!sw.pointer || !panel.pointer)
        return;

    f32 w = Panel_width(panel);
    f32 h = Panel_height(panel);
    bool inside = lx >= 0.0f && ly >= 0.0f && lx <= w && ly <= h;
    if (inside && Panel_isEnabled(panel))
        Switch_toggle(sw);
}

static bool switchOnKey(Panel panel, i32 keyCode, [[maybe_unused]] u32 modifiers,
                        bool isRepeat, any ud)
{
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = (SwitchData*) ud;
    if (!sw.pointer || !panel.pointer || isRepeat || !Panel_isEnabled(panel))
        return false;

    if (keyCode == KEY_SPACE || keyCode == KEY_ENTER) {
        Switch_toggle(sw);
        return true;
    }

    return false;
}

static fn switchOnLayout([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = (SwitchData*) ud;
    if (!sw.pointer || resolvedRect.height <= 0.0f)
        return;

    switchSyncLayout(sw, resolvedRect.height);
}

static Switch Switch_init(string label, f32 width, f32 height)
{
    SwitchData *d = (SwitchData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SwitchData));
    if (!d)
        return Switch_zero();

    memset(d, 0, sizeof(SwitchData));
    Switch sw = Switch_zero();
    sw.id = TYPE_BYTE_ARRAY;
    sw.pointer = d;
    Panel p = Switch_baseMut(sw);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), 0.0f, 0.0f, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), sw.pointer);
        return Switch_zero();
    }

    Panel track = Panel(SWITCH_TRACK_WIDTH, SWITCH_TRACK_HEIGHT);
    Panel thumb = Panel(SWITCH_THUMB_SIZE, SWITCH_THUMB_SIZE);
    Label lbl = Label(label ? label : "", ColorRGBA_pack(226u, 236u, 255u, 255u));
    if (!track.pointer || !thumb.pointer || !lbl.pointer) {
        Label_destroy(&lbl);
        Panel_destroy(&thumb);
        Panel_destroy(&track);
        Panel_destroy(&p);
        return Switch_zero();
    }

    Panel_setRadius(track, SWITCH_TRACK_HEIGHT * 0.5f);
    Panel_setPointerEvents(track, PANEL_POINTER_NONE);

    Panel_setRadius(thumb, SWITCH_THUMB_SIZE * 0.5f);
    Panel_setBackground(thumb, ColorRGBA_pack(248u, 250u, 252u, 255u));
    Panel_setShadow(thumb, 0.0f, 1.0f, 3.0f, ColorRGBA_pack(0u, 0u, 0u, 90u));
    Panel_setPointerEvents(thumb, PANEL_POINTER_NONE);

    if (!Panel_add(track, thumb) || !Panel_add(p, track) || !Panel_addLabel(p, lbl)) {
        if (!Panel_parent(thumb).pointer)
            Panel_destroy(&thumb);
        if (!Panel_parent(track).pointer)
            Panel_destroy(&track);
        Label_destroy(&lbl);
        Panel_destroy(&p);
        return Switch_zero();
    }

    Panel_setBackground(p, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFocusable(p, true);

    Switch_setTrackField(sw, track);
    Switch_setThumbField(sw, thumb);
    Switch_setLabelField(sw, lbl);
    Switch_setRawSizeFields(sw, width, height);
    Switch_setOnField(sw, false);
    Switch_setAnimPosField(sw, 0.0f);

    Panel_onHover(p, switchOnHover, sw.pointer);
    Panel_onRelease(p, switchOnRelease, sw.pointer);
    Panel_onTick(p, switchOnTick, sw.pointer);
    Panel_setOnKey(p, switchOnKey, sw.pointer);
    Panel_setOnLayout(p, switchOnLayout, sw.pointer);

    switchSyncGeometry(sw);
    switchSyncVisual(sw);
    return sw;
}

;;CONSTRUCTOR
Switch Switch_0()
{
    return Switch_init("", SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Switch Switch_1(string label)
{
    return Switch_init(label, SIZE_AUTO, SIZE_AUTO);
}

;;CONSTRUCTOR
Switch Switch_3(string label, f32 width, f32 height)
{
    return Switch_init(label, width, height);
}

;;DECONSTRUCT
fn Switch_destroy(Switch *sw)
{
    if (!sw)
        return;

    Panel p = Switch_panel(*sw);
    if (p.pointer && !Panel_parent(p).pointer && !Panel_isOwnedByFrame(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Switch_panel(Switch sw)
{
    SwitchData *_d = sw.pointer;
    if (!_d || _d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = TYPE_BYTE_ARRAY;
    ContentPanelData *base = &(*_d).base;
    out.pointer = &(*base).base;
    return out;
}

Panel Switch_track(Switch sw)
{
    return Switch_trackField(sw);
}

Panel Switch_thumb(Switch sw)
{
    return Switch_thumbField(sw);
}

Label Switch_label(Switch sw)
{
    return Switch_labelField(sw);
}

fn Switch_setOn(Switch sw, bool on)
{
    if (!sw.pointer)
        return;

    Switch_setOnField(sw, on);
    Switch_setAnimPosField(sw, on ? 1.0f : 0.0f);
    switchSyncVisual(sw);
}

bool Switch_isOn(Switch sw)
{
    return Switch_onField(sw);
}

fn Switch_toggle(Switch sw)
{
    if (!sw.pointer)
        return;

    bool next = !Switch_onField(sw);
    Switch_setOnField(sw, next);
    switchSyncVisual(sw);

    SwitchChangeFn cb = Switch_onChangeFnField(sw);
    if (cb)
        cb(sw, next, Switch_onChangeUdField(sw));
}

fn (Switch_setText)(Switch sw, string label)
{
    if (!sw.pointer)
        return;

    Label_setText(Switch_labelField(sw), label ? label : "");
    switchSyncGeometry(sw);
}

fn Switch_setTextArgs(Switch sw, const PrintArg *args, bytes count)
{
    if (!sw.pointer)
        return;

    Label_setTextArgs(Switch_labelField(sw), args, count);
    switchSyncGeometry(sw);
}

string Switch_text(Switch sw)
{
    Label lbl = Switch_labelField(sw);
    if (!lbl.pointer)
        return "";

    return Label_text(lbl);
}

fn Switch_onChange(Switch sw, SwitchChangeFn callback, any userdata)
{
    Switch_setOnChangeFields(sw, callback, userdata);
}
