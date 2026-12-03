/** darling/kit/stat_card.c -- KPI StatCard widget inheriting Panel at offset 0. */

#include "vex.h"
#include "re/type/re_type.h"
#include "kit/stat_card_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <string.h>

#define STAT_DEFAULT_WIDTH  240.0f
#define STAT_DEFAULT_HEIGHT 116.0f
#define STAT_PAD_X          16.0f
#define STAT_PAD_Y          14.0f

_Static_assert(offsetof(StatCardData, base) == 0, "StatCard must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: StatCard (graphvex/darling/kit/stat_card.c)
 * ============================================================================
 * Dashboard KPI metric card inheriting Panel at offset 0. Displays a muted
 * title, prominent bold value, tinted positive/negative delta pill, and an
 * optional right-aligned sparkline/Plot child slot, styled from Theme tokens.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: StatCard (kit/stat_card.c)
 * ============================================================================
 * KPI StatCard with owned text buffers, delta pill, and optional sparkline.
 *
 * --CONSTANTS----------------------------
 * private  STAT_DEFAULT_WIDTH  default width (240.0)
 * private  STAT_DEFAULT_HEIGHT default height (116.0)
 * private  STAT_PAD_X          horizontal inner inset (16.0)
 * private  STAT_PAD_Y          vertical inner inset (14.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Label titleLabel   owned title Label private  Label valueLabel   owned large value Label private  Panel deltaPill    owned delta pill Panel private  Label deltaLabel   owned delta Label inside deltaPill
 * private  Panel sparkline    optional mounted sparkline Panel private  utf8 title[]        owned title string buffer
 * private  utf8 value[]        owned value string buffer
 * private  utf8 delta[]        owned delta string buffer
 * private  bool positive       positive trend flag
 *
 * --CONSTRUCTORS-------------------------
 * public   StatCard(...)       4/6-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   StatCard_destroy    destroys detached StatCard private  statCopyText        copies bounded text into owned buffer
 * private  statSyncVisual      updates colors and delta pill badge styling
 * private  statSyncLayout      positions labels, delta pill, and sparkline
 * private  statLayoutHook      Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   StatCard_panel      returns base Panel pointer
 * public   StatCard_title      returns owned title string
 * public   StatCard_value      returns owned value string
 * public   StatCard_delta      returns owned delta string
 * public   StatCard_isPositive returns positive trend flag
 *
 * --SETTERS------------------------------
 * public   StatCard_setTitle     updates title text
 * public   StatCard_setValue     updates value text
 * public   StatCard_setDelta     updates delta text and trend sign
 * public   StatCard_setSparkline mounts or replaces sparkline child Panel ============================================================================
 */

;;GETTER
static Panel StatCard_baseMut(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sc.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel StatCard_baseConst(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = sc.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Label StatCard_titleLabelField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn StatCard_setTitleLabelField(StatCard sc, Label l)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).titleLabel = l;
}

;;GETTER
static Label StatCard_valueLabelField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).valueLabel;
}

;;SETTER
static fn StatCard_setValueLabelField(StatCard sc, Label l)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).valueLabel = l;
}

;;GETTER
static Panel StatCard_deltaPillField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).deltaPill;
}

;;SETTER
static fn StatCard_setDeltaPillField(StatCard sc, Panel p)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).deltaPill = p;
}

;;GETTER
static Label StatCard_deltaLabelField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).deltaLabel;
}

;;SETTER
static fn StatCard_setDeltaLabelField(StatCard sc, Label l)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).deltaLabel = l;
}

;;GETTER
static Panel StatCard_sparklineField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).sparkline;
}

;;SETTER
static fn StatCard_setSparklineField(StatCard sc, Panel s)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).sparkline = s;
}

;;GETTER
static string StatCard_titlePtr(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;GETTER
static utf8 *StatCard_titleBuf(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).title;
}

;;GETTER
static string StatCard_valuePtr(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).value;
}

;;GETTER
static utf8 *StatCard_valueBuf(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).value;
}

;;GETTER
static string StatCard_deltaPtr(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).delta;
}

;;GETTER
static utf8 *StatCard_deltaBuf(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).delta;
}

;;GETTER
static bool StatCard_positiveField(StatCard sc)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).positive;
}

;;SETTER
static fn StatCard_setPositiveField(StatCard sc, bool v)
{
    StatCardData *d = sc.pointer;
    if (!d || d == FREED)
        return;

    (*d).positive = v;
}

static fn statCopyText(utf8 *dst, string src)
{
    if (!dst)
        return;

    if (!src) {
        dst[0] = '\0';
        return;
    }

    bytes n = strlen(src);
    if (n >= STAT_CARD_TEXT_CAP)
        n = STAT_CARD_TEXT_CAP - 1u;

    if (n > 0u)
        memcpy(dst, src, n);

    dst[n] = '\0';
}

static fn statSyncVisual(StatCard sc)
{
    Panel p = StatCard_baseMut(sc);
    Label tl = StatCard_titleLabelField(sc);
    Label vl = StatCard_valueLabelField(sc);
    Panel dp = StatCard_deltaPillField(sc);
    Label dl = StatCard_deltaLabelField(sc);
    if (!p.pointer || !tl.pointer || !vl.pointer || !dp.pointer || !dl.pointer)
        return;

    (Panel_setBackground)(p, Theme_color(THEME_COLOR_SURFACE));
    (Panel_setBorder)(p, Theme_color(THEME_COLOR_BORDER), 1.0f);
    (Panel_setRadius)(p, 10.0f);

    Label_setColor(tl, Theme_color(THEME_COLOR_TEXT_MUTED));
    Label_setColor(vl, Theme_color(THEME_COLOR_TEXT));

    bool pos = StatCard_positiveField(sc);
    u32 accent = pos ? Theme_color(THEME_COLOR_SUCCESS) : Theme_color(THEME_COLOR_DANGER);
    u32 pillBg = (accent & 0xFFFFFF00u) | 0x28u;
    (Panel_setBackground)(dp, pillBg);
    (Panel_setBorder)(dp, accent, 1.0f);
    Label_setColor(dl, accent);

    string dStr = StatCard_deltaPtr(sc);
    (Panel_setVisible)(dp, dStr[0] != '\0');
}

static fn statSyncLayout(StatCard sc, f32 w, f32 h)
{
    Label tl = StatCard_titleLabelField(sc);
    Label vl = StatCard_valueLabelField(sc);
    Panel dp = StatCard_deltaPillField(sc);
    Label dl = StatCard_deltaLabelField(sc);
    Panel spark = StatCard_sparklineField(sc);
    if (!tl.pointer || !vl.pointer || !dp.pointer || !dl.pointer)
        return;

    f32 useW = w > 40.0f ? w : STAT_DEFAULT_WIDTH;
    f32 useH = h > 40.0f ? h : STAT_DEFAULT_HEIGHT;
    f32 leftMaxW = useW - STAT_PAD_X * 2.0f;
    if (spark.pointer)
        leftMaxW = useW * 0.54f - STAT_PAD_X;

    if (leftMaxW < 60.0f)
        leftMaxW = 60.0f;

    Label_setMaxWidth(tl, leftMaxW);
    Label_setOffset(tl, STAT_PAD_X, STAT_PAD_Y);

    f32 th = 0.0f;
    Label_measure(tl, nullptr, &th);
    f32 valY = STAT_PAD_Y + th + 6.0f;
    Label_setMaxWidth(vl, leftMaxW);
    Label_setOffset(vl, STAT_PAD_X, valY);

    f32 dw = 0.0f;
    f32 dh = 0.0f;
    Label_measure(dl, &dw, &dh);
    f32 pillW = dw + 14.0f;
    f32 pillH = dh + 6.0f;
    if (pillH < 20.0f)
        pillH = 20.0f;

    (Panel_setSize)(dp, pillW, pillH);
    (Panel_setRadius)(dp, pillH * 0.5f);
    (Panel_setLocation)(dp, STAT_PAD_X, useH - STAT_PAD_Y - pillH);
    Label_setOffset(dl, (pillW - dw) * 0.5f, (pillH - dh) * 0.5f);

    if (spark.pointer) {
        f32 sx = useW * 0.56f;
        f32 sy = STAT_PAD_Y + 6.0f;
        f32 sw = useW - sx - STAT_PAD_X;
        f32 sh = useH - sy - STAT_PAD_Y;
        if (sw < 24.0f)
            sw = 24.0f;

        if (sh < 24.0f)
            sh = 24.0f;

        (Panel_setLocation)(spark, sx, sy);
        (Panel_setSize)(spark, sw, sh);
    }
}

static fn statLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    StatCard sc = StatCard_zero();
    sc.id = TYPE_BYTE_ARRAY;
    sc.pointer = (StatCardData*) ud;
    if (!sc.pointer || resolvedRect.width <= 0.0f || resolvedRect.height <= 0.0f)
        return;

    statSyncLayout(sc, resolvedRect.width, resolvedRect.height);
}

;;CONSTRUCTOR
StatCard StatCard_6(string title, string value, string delta, bool positive,
                     f32 width, f32 height)
{
    StatCardData *d = (StatCardData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(StatCardData));
    if (!d)
        return StatCard_zero();

    memset(d, 0, sizeof(StatCardData));
    StatCard sc = StatCard_zero();
    sc.id = TYPE_BYTE_ARRAY;
    sc.pointer = d;
    f32 w = width > 0.0f ? width : STAT_DEFAULT_WIDTH;
    f32 h = height > 0.0f ? height : STAT_DEFAULT_HEIGHT;
    Panel p = StatCard_baseMut(sc);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(p)), w, h, PanelHandler_fromPanel(p))) {
        MemoryArena_free(Darling_arena(), sc.pointer);
        return StatCard_zero();
    }

    statCopyText(StatCard_titleBuf(sc), title);
    statCopyText(StatCard_valueBuf(sc), value);
    statCopyText(StatCard_deltaBuf(sc), delta);
    StatCard_setPositiveField(sc, positive);

    Label tl = Label(StatCard_titlePtr(sc), Theme_color(THEME_COLOR_TEXT_MUTED));
    Label vl = Label(StatCard_valuePtr(sc), Theme_color(THEME_COLOR_TEXT));
    Panel dp = Panel(60.0f, 22.0f);
    Label dl = Label(StatCard_deltaPtr(sc), Theme_color(THEME_COLOR_SUCCESS));

    if (!tl.pointer || !vl.pointer || !dp.pointer || !dl.pointer ||
        !(Panel_addLabel)(p, tl) ||
        !(Panel_addLabel)(p, vl) ||
        !(Panel_addLabel)(dp, dl) ||
        !(Panel_add)(p, dp)) {
        Label_destroy(&dl);
        Panel_destroy(&dp);
        Label_destroy(&vl);
        Label_destroy(&tl);
        Panel_destroy(&p);
        return StatCard_zero();
    }

    Label_setFont(tl, "Helvetica", 13.0f, false);
    Label_setFont(vl, "Helvetica", 24.0f, true);
    Label_setFont(dl, "Helvetica", 11.5f, true);

    StatCard_setTitleLabelField(sc, tl);
    StatCard_setValueLabelField(sc, vl);
    StatCard_setDeltaPillField(sc, dp);
    StatCard_setDeltaLabelField(sc, dl);

    (Panel_setOnLayout)(p, statLayoutHook, sc.pointer);
    statSyncVisual(sc);
    statSyncLayout(sc, w, h);
    return sc;
}

;;CONSTRUCTOR
StatCard StatCard_4(string title, string value, string delta, bool positive)
{
    return StatCard_6(title, value, delta, positive, STAT_DEFAULT_WIDTH, STAT_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn StatCard_destroy(StatCard *card)
{
    if (!card)
        return;

    Panel p = StatCard_panel(*card);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel StatCard_panel(StatCard card)
{
    return (Panel ) StatCard_baseConst(card);
}

fn (StatCard_setTitle)(StatCard card, string title)
{
    if (!card.pointer)
        return;

    statCopyText(StatCard_titleBuf(card), title);
    Label tl = StatCard_titleLabelField(card);
    if (tl.pointer)
        Label_setText(tl, StatCard_titlePtr(card));

    Panel p = StatCard_baseMut(card);
    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

fn StatCard_setTitleArgs(StatCard card, const PrintArg *args, bytes count)
{
    if (!card.pointer)
        return;

    Label tl = StatCard_titleLabelField(card);
    if (tl.pointer) {
        Label_setTextArgs(tl, args, count);
        statCopyText(StatCard_titleBuf(card), Label_text(tl));
    }

    Panel p = StatCard_baseMut(card);
    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

fn (StatCard_setValue)(StatCard card, string value)
{
    if (!card.pointer)
        return;

    statCopyText(StatCard_valueBuf(card), value);
    Label vl = StatCard_valueLabelField(card);
    if (vl.pointer)
        Label_setText(vl, StatCard_valuePtr(card));

    Panel p = StatCard_baseMut(card);
    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

fn StatCard_setValueArgs(StatCard card, const PrintArg *args, bytes count)
{
    if (!card.pointer)
        return;

    Label vl = StatCard_valueLabelField(card);
    if (vl.pointer) {
        Label_setTextArgs(vl, args, count);
        statCopyText(StatCard_valueBuf(card), Label_text(vl));
    }

    Panel p = StatCard_baseMut(card);
    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

fn StatCard_setDelta(StatCard card, string delta, bool positive)
{
    if (!card.pointer)
        return;

    statCopyText(StatCard_deltaBuf(card), delta);
    StatCard_setPositiveField(card, positive);
    Label dl = StatCard_deltaLabelField(card);
    if (dl.pointer)
        Label_setText(dl, StatCard_deltaPtr(card));

    statSyncVisual(card);
    Panel p = StatCard_baseMut(card);
    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

fn (StatCard_setSparkline)(StatCard card, Panel sparkline)
{
    if (!card.pointer)
        return;

    Panel p = StatCard_baseMut(card);
    Panel prev = StatCard_sparklineField(card);
    if (prev.pointer == sparkline.pointer)
        return;

    if (prev.pointer) {
        (Panel_remove)(p, prev);
        Panel_destroy(&prev);
        StatCard_setSparklineField(card, Panel_zero());
    }

    if (sparkline.pointer && (Panel_add)(p, sparkline))
        StatCard_setSparklineField(card, sparkline);

    statSyncLayout(card, (Panel_width)(p), (Panel_height)(p));
}

string StatCard_title(StatCard card)
{
    if (!card.pointer)
        return "";

    Label tl = StatCard_titleLabelField(card);
    if (tl.pointer && Label_hasReactive(tl))
        return Label_text(tl);

    return StatCard_titlePtr(card);
}

string StatCard_value(StatCard card)
{
    if (!card.pointer)
        return "";

    Label vl = StatCard_valueLabelField(card);
    if (vl.pointer && Label_hasReactive(vl))
        return Label_text(vl);

    return StatCard_valuePtr(card);
}

string StatCard_delta(StatCard card)
{
    return StatCard_deltaPtr(card);
}

bool StatCard_isPositive(StatCard card)
{
    return StatCard_positiveField(card);
}
