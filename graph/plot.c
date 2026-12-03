/** darling/graph/plot.c -- vector chart Plot widget inheriting Panel. */

#include "vex.h"
#include "re/type/re_type.h"
#include "graph/plot_internal.h"
#include "theme/theme.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PLOT_DEFAULT_WIDTH  440.0f
#define PLOT_DEFAULT_HEIGHT 240.0f
#define PLOT_INIT_CAP       4u
#define PLOT_PAD_LEFT       52.0f
#define PLOT_PAD_RIGHT      14.0f
#define PLOT_PAD_TOP        32.0f
#define PLOT_PAD_BOTTOM     18.0f

_Static_assert(offsetof(PlotData, base) == 0, "Plot must inherit Panel at offset 0");

;;INHERITS(Panel)
;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: Plot (graphvex/darling/graph/plot.c)
 * ============================================================================
 * Retained 2D data chart widget inheriting Panel at offset 0. Wraps a vector
 * Canvas for gridlines and LINE/BAR/AREA/SPARKLINE series rendering, mounts
 * formatted min/mid/max Y-axis Labels and legend pills, and computes finite
 * bounds safely in the presence of NaN or +/-Inf samples.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: Plot (graph/plot.c)
 * ============================================================================
 * Vector chart Plot wrapping Canvas with gridlines, axes, and legend pills.
 *
 * --CONSTANTS----------------------------
 * private  PLOT_DEFAULT_WIDTH  default width (440.0)
 * private  PLOT_DEFAULT_HEIGHT default height (240.0)
 * private  PLOT_INIT_CAP       initial series capacity (4)
 * private  PLOT_PAD_LEFT       left axis gutter (52.0)
 * private  PLOT_PAD_RIGHT      right padding (14.0)
 * private  PLOT_PAD_TOP        top header/legend gutter (32.0)
 * private  PLOT_PAD_BOTTOM     bottom padding (18.0)
 *
 * --FIELDS-------------------------------
 * public   Panel base          embedded Panel at offset 0
 * private  Canvas canvas      owned child Canvas private  Panel legendRow    owned legend pill row Panel private  Label titleLabel   owned chart title Label private  Label axisLabels[] owned Y-axis min/mid/max Labels
 * private  utf8 title[]        owned title string buffer
 * private  utf8 axisTexts[][]  owned axis formatted string buffers
 * private  PlotSeries *series  owned series array
 * private  u32 seriesCount     active series count
 * private  u32 seriesCap       allocated series capacity
 * private  PlotMode mode       active PlotMode
 * private  f32 minY            NaN/Inf-safe minimum Y bound
 * private  f32 maxY            NaN/Inf-safe maximum Y bound
 * private  f32 lastW           width of last chart rebuild
 * private  f32 lastH           height of last chart rebuild
 * private  bool dirty          rebuild pending flag
 *
 * --CONSTRUCTORS-------------------------
 * public   Plot(...)           0/2-arity constructors
 *
 * --FUNCTIONS----------------------------
 * public   Plot_destroy        destroys detached Plot public   Plot_bindGraphics   forwards Graphics/ImageArena to Canvas public   Plot_addSeries      copies finite/non-finite series and redraws
 * public   Plot_clear          frees all series and clears Canvas private  plotCleanupHook     Panel_setOnCleanup releases series buffers
 * private  plotComputeBounds   NaN/Inf-safe min/max calculation
 * private  plotRebuild         renders gridlines, series shapes, axes, legend
 * private  plotLayoutHook      Panel_setOnLayout callback
 *
 * --GETTERS------------------------------
 * public   Plot_panel          returns base Panel pointer
 * public   Plot_canvas         returns child Canvas pointer
 * public   Plot_mode           returns active PlotMode
 * public   Plot_seriesCount    returns active series count
 * public   Plot_minY           returns sanitized Y minimum
 * public   Plot_maxY           returns sanitized Y maximum
 *
 * --SETTERS------------------------------
 * public   Plot_setMode        updates PlotMode and redraws
 * public   Plot_setTitle       updates chart title and redraws
 * ============================================================================
 */

;;GETTER
static Panel Plot_baseMut(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = p.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Panel Plot_baseConst(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    Panel out = Panel_zero();
    out.id = p.id;
    out.pointer = (PanelData*) &(*d).base;
    return out;
}

;;GETTER
static Canvas Plot_canvasField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return Canvas_zero();

    return (*d).canvas;
}

;;SETTER
static fn Plot_setCanvasField(Plot p, Canvas c)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).canvas = c;
}

;;GETTER
static Panel Plot_legendField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return Panel_zero();

    return (*d).legendRow;
}

;;SETTER
static fn Plot_setLegendField(Plot p, Panel row)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).legendRow = row;
}

;;GETTER
static Label Plot_titleLabelField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return Label_zero();

    return (*d).titleLabel;
}

;;SETTER
static fn Plot_setTitleLabelField(Plot p, Label l)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).titleLabel = l;
}

;;GETTER
static Label Plot_axisLabelAt(Plot p, u32 idx)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED || idx >= 3u)
        return Label_zero();

    return (*d).axisLabels[idx];
}

;;SETTER
static fn Plot_setAxisLabelAt(Plot p, u32 idx, Label l)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED || idx >= 3u)
        return;

    (*d).axisLabels[idx] = l;
}

;;GETTER
static string Plot_titlePtr(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return "";

    return (*d).title;
}

;;GETTER
static utf8 *Plot_titleBuf(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).title;
}

;;GETTER
static utf8 *Plot_axisBufAt(Plot p, u32 idx)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED || idx >= 3u)
        return nullptr;

    return (*d).axisTexts[idx];
}

;;GETTER
static PlotSeries *Plot_seriesField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return nullptr;

    return (*d).series;
}

;;GETTER
static u32 Plot_seriesCountField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).seriesCount;
}

;;SETTER
static fn Plot_setSeriesCountField(Plot p, u32 count)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).seriesCount = count;
}

;;GETTER
static u32 Plot_seriesCapField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 0u;

    return (*d).seriesCap;
}

;;SETTER
static fn Plot_setSeriesStorage(Plot p, PlotSeries *s, u32 cap)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).series = s;
    (*d).seriesCap = cap;
}

;;GETTER
static PlotMode Plot_modeField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return PLOT_LINE;

    return (*d).mode;
}

;;SETTER
static fn Plot_setModeField(Plot p, PlotMode m)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).mode = m;
}

;;GETTER
static f32 Plot_minYField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).minY;
}

;;GETTER
static f32 Plot_maxYField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 1.0f;

    return (*d).maxY;
}

;;SETTER
static fn Plot_setBoundsFields(Plot p, f32 minY, f32 maxY)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).minY = minY;
    (*d).maxY = maxY;
}

;;GETTER
static f32 Plot_lastWField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lastW;
}

;;GETTER
static f32 Plot_lastHField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return 0.0f;

    return (*d).lastH;
}

;;SETTER
static fn Plot_setLastDimsFields(Plot p, f32 w, f32 h)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).lastW = w;
    (*d).lastH = h;
}

;;GETTER
static bool Plot_dirtyField(Plot p)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return false;

    return (*d).dirty;
}

;;SETTER
static fn Plot_setDirtyField(Plot p, bool v)
{
    PlotData *d = p.pointer;
    if (!d || d == FREED)
        return;

    (*d).dirty = v;
}

;;GETTER
static string Series_namePtr(const PlotSeries *s)
{
    if (!s)
        return "";

    return (*s).name;
}

;;GETTER
static utf8 *Series_nameBuf(PlotSeries *s)
{
    if (!s)
        return nullptr;

    return (*s).name;
}

;;GETTER
static f32 *Series_valuesField(const PlotSeries *s)
{
    if (!s)
        return nullptr;

    return (*s).values;
}

;;GETTER
static u32 Series_countField(const PlotSeries *s)
{
    if (!s)
        return 0u;

    return (*s).count;
}

;;GETTER
static u32 Series_colorField(const PlotSeries *s)
{
    if (!s)
        return 0x38BDF8FFu;

    return (*s).colorRGBA;
}

;;SETTER
static fn Series_initRecord(PlotSeries *s, string name, f32 *values, u32 count, u32 colorRGBA)
{
    if (!s)
        return;

    memset(s, 0, sizeof(PlotSeries));
    (*s).values = values;
    (*s).count = count;
    (*s).colorRGBA = colorRGBA != 0u ? colorRGBA : Theme_color(THEME_COLOR_ACCENT);
    utf8 *dst = Series_nameBuf(s);
    if (dst && name) {
        bytes n = strlen(name);
        if (n >= PLOT_NAME_CAP)
            n = PLOT_NAME_CAP - 1u;

        if (n > 0u)
            memcpy(dst, name, n);

        dst[n] = '\0';
    }
}

;;SETTER
static fn Series_clearOwned(PlotSeries *s)
{
    if (!s)
        return;

    (*s).values = nullptr;
    (*s).count = 0u;
}

static fn plotFreeSeriesBuffers(Plot p)
{
    PlotSeries *series = Plot_seriesField(p);
    u32 scount = Plot_seriesCountField(p);
    for (u32 i = 0u; i < scount; i++) {
        f32 *vals = Series_valuesField(&series[i]);
        if (vals)
            MemoryArena_free(Darling_arena(), vals);

        Series_clearOwned(&series[i]);
    }
    Plot_setSeriesCountField(p, 0u);
}

static fn plotComputeBounds(Plot p)
{
    PlotSeries *series = Plot_seriesField(p);
    u32 scount = Plot_seriesCountField(p);
    PlotMode mode = Plot_modeField(p);

    bool hasFinite = false;
    f32 minV = 0.0f;
    f32 maxV = 0.0f;
    for (u32 si = 0u; si < scount; si++) {
        const f32 *vals = Series_valuesField(&series[si]);
        u32 vc = Series_countField(&series[si]);
        for (u32 vi = 0u; vi < vc; vi++) {
            f32 v = vals[vi];
            if (!isfinite(v))
                continue;

            if (!hasFinite) {
                minV = v;
                maxV = v;
                hasFinite = true;
            } else {
                if (v < minV)
                    minV = v;

                if (v > maxV)
                    maxV = v;
            }
        }
    }

    if (!hasFinite) {
        Plot_setBoundsFields(p, 0.0f, 1.0f);
        return;
    }

    if (mode == PLOT_BAR) {
        if (minV > 0.0f)
            minV = 0.0f;

        if (maxV < 0.0f)
            maxV = 0.0f;
    }

    if (maxV - minV < 1e-5f) {
        minV -= 0.5f;
        maxV += 0.5f;
    }

    Plot_setBoundsFields(p, minV, maxV);
}

static f32 plotMapY(f32 v, f32 minY, f32 maxY, f32 plotY, f32 plotH)
{
    f32 span = maxY - minY;
    if (span <= 1e-6f)
        span = 1.0f;

    f32 norm = (v - minY) / span;
    if (norm < 0.0f)
        norm = 0.0f;

    if (norm > 1.0f)
        norm = 1.0f;

    return plotY + plotH - norm * plotH;
}

static fn plotFormatAxisValue(utf8 *buf, f32 val)
{
    if (!buf)
        return;

    f32 av = fabsf(val);
    if (av >= 1000.0f)
        snprintf(buf, PLOT_AXIS_TXT_CAP, "%.0f", (d64) val);
    else if (av >= 10.0f)
        snprintf(buf, PLOT_AXIS_TXT_CAP, "%.1f", (d64) val);
    else
        snprintf(buf, PLOT_AXIS_TXT_CAP, "%.2f", (d64) val);
}

static fn plotRebuildLegend(Plot p, f32 availW)
{
    Panel legend = Plot_legendField(p);
    if (!legend.pointer)
        return;

    Panel_clearChildren(legend);
    PlotMode mode = Plot_modeField(p);
    if (mode == PLOT_SPARKLINE) {
        (Panel_setVisible)(legend, false);
        return;
    }

    PlotSeries *series = Plot_seriesField(p);
    u32 scount = Plot_seriesCountField(p);
    (Panel_setVisible)(legend, scount > 0u);
    (Panel_setSize)(legend, availW, 24.0f);

    f32 curX = availW;
    for (u32 idx = scount; idx > 0u; idx--) {
        u32 si = idx - 1u;
        string name = Series_namePtr(&series[si]);
        if (name[0] == '\0')
            continue;

        u32 col = Series_colorField(&series[si]);
        u32 pillBg = (col & 0xFFFFFF00u) | 0x26u;
        Label lbl = Label(name, Theme_color(THEME_COLOR_TEXT));
        if (!lbl.pointer)
            continue;

        Label_setFont(lbl, "Helvetica", 11.0f, true);
        f32 lw = 0.0f;
        f32 lh = 0.0f;
        Label_measure(lbl, &lw, &lh);
        f32 pw = lw + 22.0f;
        f32 ph = 20.0f;
        if (curX - pw < 10.0f) {
            Label_destroy(&lbl);
            break;
        }

        Panel pill = Panel(pw, ph);
        Panel dot = Panel(8.0f, 8.0f);
        if (!pill.pointer || !dot.pointer) {
            Label_destroy(&lbl);
            Panel_destroy(&pill);
            Panel_destroy(&dot);
            continue;
        }

        curX -= pw;
        (Panel_setLocation)(pill, curX, 2.0f);
        (Panel_setBackground)(pill, pillBg);
        (Panel_setBorder)(pill, col, 1.0f);
        (Panel_setRadius)(pill, 10.0f);
        (Panel_setLocation)(dot, 6.0f, 6.0f);
        (Panel_setBackground)(dot, col);
        (Panel_setRadius)(dot, 4.0f);
        Label_setOffset(lbl, 17.0f, (ph - lh) * 0.5f);

        if (!(Panel_add)(pill, dot) || !(Panel_addLabel)(pill, lbl) || !(Panel_add)(legend, pill)) {
            if (!Panel_parent(dot).pointer)
                Panel_destroy(&dot);

            if (!Panel_parent(pill).pointer)
                Panel_destroy(&pill);

            continue;
        }
        curX -= 6.0f;
    }
}

static fn plotDrawSeriesLineOrArea(Canvas cv, const PlotSeries *ser, PlotMode mode,
                                    f32 minY, f32 maxY, f32 px, f32 py, f32 pw, f32 ph)
{
    const f32 *vals = Series_valuesField(ser);
    u32 count = Series_countField(ser);
    if (!vals || count == 0u)
        return;

    u32 col = Series_colorField(ser);
    u32 fillCol = (col & 0xFFFFFF00u) | 0x48u;
    f32 baseY = py + ph;
    f32 stepX = count > 1u ? pw / (f32) (count - 1u) : 0.0f;

    bytes polyFloats = (bytes) (count + 2u) * 2u * sizeof(f32);
    f32 *pts = (f32*) MemoryArena_alloc(Darling_arena(), 0, polyFloats);
    if (!pts)
        return;

    u32 segLen = 0u;
    for (u32 i = 0u; i <= count; i++) {
        bool finitePt = (i < count) && isfinite(vals[i]);
        if (finitePt) {
            f32 vx = count > 1u ? (px + (f32) i * stepX) : (px + pw * 0.5f);
            f32 vy = plotMapY(vals[i], minY, maxY, py, ph);
            pts[segLen * 2u] = vx;
            pts[segLen * 2u + 1u] = vy;
            segLen++;
            continue;
        }

        if (segLen == 1u) {
            (discard) Canvas_drawCircle(cv, pts[0], pts[1], 3.0f, col, 0u, 0.0f);
        } else if (segLen >= 2u) {
            if (mode == PLOT_AREA || mode == PLOT_SPARKLINE) {
                f32 lastX = pts[(segLen - 1u) * 2u];
                f32 firstX = pts[0];
                pts[segLen * 2u] = lastX;
                pts[segLen * 2u + 1u] = baseY;
                pts[(segLen + 1u) * 2u] = firstX;
                pts[(segLen + 1u) * 2u + 1u] = baseY;
                (discard) Canvas_drawPolygon(cv, pts, segLen + 2u, fillCol, 0u, 0.0f);
            }
            (discard) Canvas_drawPolyline(cv, pts, segLen, col, mode == PLOT_SPARKLINE ? 2.0f : 2.5f);
            if (mode == PLOT_LINE && count <= 32u) {
                for (u32 di = 0u; di < segLen; di++)
                    (discard) Canvas_drawCircle(cv, pts[di * 2u], pts[di * 2u + 1u], 3.0f, col, 0u, 0.0f);
            }
        }
        segLen = 0u;
    }

    MemoryArena_free(Darling_arena(), pts);
}

static fn plotDrawBars(Canvas cv, Plot p, f32 minY, f32 maxY, f32 px, f32 py, f32 pw, f32 ph)
{
    PlotSeries *series = Plot_seriesField(p);
    u32 scount = Plot_seriesCountField(p);
    if (scount == 0u)
        return;

    u32 maxPts = 0u;
    for (u32 si = 0u; si < scount; si++) {
        u32 vc = Series_countField(&series[si]);
        if (vc > maxPts)
            maxPts = vc;
    }
    if (maxPts == 0u)
        return;

    f32 groupW = pw / (f32) maxPts;
    f32 barAreaW = groupW * 0.78f;
    f32 barW = barAreaW / (f32) scount;
    if (barW < 2.0f)
        barW = 2.0f;

    f32 zeroClamp = 0.0f;
    if (zeroClamp < minY)
        zeroClamp = minY;

    if (zeroClamp > maxY)
        zeroClamp = maxY;

    f32 zeroY = plotMapY(zeroClamp, minY, maxY, py, ph);

    for (u32 bi = 0u; bi < maxPts; bi++) {
        f32 gx = px + (f32) bi * groupW + (groupW - barAreaW) * 0.5f;
        for (u32 si = 0u; si < scount; si++) {
            const f32 *vals = Series_valuesField(&series[si]);
            u32 vc = Series_countField(&series[si]);
            if (!vals || bi >= vc || !isfinite(vals[bi]))
                continue;

            f32 vy = plotMapY(vals[bi], minY, maxY, py, ph);
            f32 topY = vy < zeroY ? vy : zeroY;
            f32 barH = fabsf(zeroY - vy);
            if (barH < 2.0f)
                barH = 2.0f;

            f32 bx = gx + (f32) si * barW;
            (discard) Canvas_drawRect(cv, bx, topY, barW > 3.0f ? barW - 1.5f : barW,
                                      barH, 2.0f, Series_colorField(&series[si]), 0u, 0.0f);
        }
    }
}

static fn plotRebuild(Plot p, f32 w, f32 h)
{
    if (!p.pointer)
        return;

    f32 useW = w > 40.0f ? w : PLOT_DEFAULT_WIDTH;
    f32 useH = h > 40.0f ? h : PLOT_DEFAULT_HEIGHT;
    PlotMode mode = Plot_modeField(p);
    bool spark = (mode == PLOT_SPARKLINE);

    Panel base = Plot_baseMut(p);
    if (!spark) {
        (Panel_setBackground)(base, Theme_color(THEME_COLOR_SURFACE));
        (Panel_setBorder)(base, Theme_color(THEME_COLOR_BORDER), 1.0f);
        (Panel_setRadius)(base, 10.0f);
    } else {
        (Panel_setBackground)(base, 0u);
        (Panel_setBorder)(base, 0u, 0.0f);
        (Panel_setRadius)(base, 0.0f);
    }

    plotComputeBounds(p);
    f32 minY = Plot_minYField(p);
    f32 maxY = Plot_maxYField(p);
    f32 midY = (minY + maxY) * 0.5f;

    Canvas cv = Plot_canvasField(p);
    if (!cv.pointer)
        return;

    Panel cvPanel = Canvas_panel(cv);
    (Panel_setLocation)(cvPanel, 0.0f, 0.0f);
    (Panel_setSize)(cvPanel, useW, useH);
    Canvas_clear(cv);

    f32 gx = spark ? 4.0f : PLOT_PAD_LEFT;
    f32 gy = spark ? 4.0f : PLOT_PAD_TOP;
    f32 gw = useW - gx - (spark ? 4.0f : PLOT_PAD_RIGHT);
    f32 gh = useH - gy - (spark ? 4.0f : PLOT_PAD_BOTTOM);
    if (gw < 16.0f)
        gw = 16.0f;

    if (gh < 16.0f)
        gh = 16.0f;

    Label tl = Plot_titleLabelField(p);
    if (tl.pointer) {
        string titleStr = Plot_titlePtr(p);
        Label_setVisible(tl, !spark && titleStr[0] != '\0');
        Label_setColor(tl, Theme_color(THEME_COLOR_TEXT));
        Label_setOffset(tl, 14.0f, 8.0f);
    }

    if (!spark) {
        u32 gridCol = (Theme_color(THEME_COLOR_BORDER) & 0xFFFFFF00u) | 0x66u;
        for (u32 gi = 0u; gi <= 4u; gi++) {
            f32 lineY = gy + gh * ((f32) gi / 4.0f);
            (discard) Canvas_drawLine(cv, gx, lineY, gx + gw, lineY, gridCol, 1.0f);
        }
        for (u32 xi = 0u; xi <= 4u; xi++) {
            f32 lineX = gx + gw * ((f32) xi / 4.0f);
            (discard) Canvas_drawLine(cv, lineX, gy, lineX, gy + gh, gridCol, 1.0f);
        }

        f32 axisVals[3];
        axisVals[0] = maxY;
        axisVals[1] = midY;
        axisVals[2] = minY;
        f32 axisYs[3];
        axisYs[0] = gy - 7.0f;
        axisYs[1] = gy + gh * 0.5f - 7.0f;
        axisYs[2] = gy + gh - 7.0f;
        for (u32 ai = 0u; ai < 3u; ai++) {
            utf8 *buf = Plot_axisBufAt(p, ai);
            Label al = Plot_axisLabelAt(p, ai);
            plotFormatAxisValue(buf, axisVals[ai]);
            if (al.pointer) {
                Label_setVisible(al, true);
                Label_setText(al, buf);
                Label_setColor(al, Theme_color(THEME_COLOR_TEXT_MUTED));
                Label_setOffset(al, 8.0f, axisYs[ai]);
            }
        }
    } else {
        for (u32 ai = 0u; ai < 3u; ai++) {
            Label al = Plot_axisLabelAt(p, ai);
            if (al.pointer)
                Label_setVisible(al, false);
        }
    }

    plotRebuildLegend(p, useW - PLOT_PAD_RIGHT);

    if (mode == PLOT_BAR) {
        plotDrawBars(cv, p, minY, maxY, gx, gy, gw, gh);
    } else {
        PlotSeries *series = Plot_seriesField(p);
        u32 scount = Plot_seriesCountField(p);
        for (u32 si = 0u; si < scount; si++)
            plotDrawSeriesLineOrArea(cv, &series[si], mode, minY, maxY, gx, gy, gw, gh);
    }

    Plot_setLastDimsFields(p, useW, useH);
    Plot_setDirtyField(p, false);
}

static fn plotLayoutHook([[maybe_unused]] Panel panel, Rect resolvedRect, any ud)
{
    Plot p = Plot_zero();
    p.id = TYPE_BYTE_ARRAY;
    p.pointer = (PlotData*) ud;
    if (!p.pointer || resolvedRect.width < 1.0f || resolvedRect.height < 1.0f)
        return;

    if (Plot_dirtyField(p) ||
        fabsf(resolvedRect.width - Plot_lastWField(p)) > 0.5f ||
        fabsf(resolvedRect.height - Plot_lastHField(p)) > 0.5f) {
        plotRebuild(p, resolvedRect.width, resolvedRect.height);
    }
}

static fn plotCleanupHook(Panel panel, any ud)
{
    Plot p = Plot_zero();
    p.id = TYPE_BYTE_ARRAY;
    p.pointer = (PlotData*) ud;
    if (panel.pointer)
        Panel_clearChildren(panel);

    if (!p.pointer)
        return;

    plotFreeSeriesBuffers(p);
    PlotSeries *series = Plot_seriesField(p);
    if (series)
        MemoryArena_free(Darling_arena(), series);

    Plot_setSeriesStorage(p, nullptr, 0u);
}

;;CONSTRUCTOR
Plot Plot_2(f32 width, f32 height)
{
    PlotData *d = (PlotData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(PlotData));
    if (!d)
        return Plot_zero();

    memset(d, 0, sizeof(PlotData));
    Plot p = Plot_zero();
    p.id = TYPE_BYTE_ARRAY;
    p.pointer = d;
    f32 w = (isfinite(width) && width > 0.0f) ? width : PLOT_DEFAULT_WIDTH;
    f32 h = (isfinite(height) && height > 0.0f) ? height : PLOT_DEFAULT_HEIGHT;
    Panel base = Plot_baseMut(p);
    if (!ContentPanel_initBase(ContentPanel_fromPanel(Panel_as(base)), w, h, PanelHandler_fromPanel(base))) {
        MemoryArena_free(Darling_arena(), p.pointer);
        return Plot_zero();
    }

    Canvas cv = Canvas(w, h);
    Panel legend = Panel(w, 24.0f);
    Label tl = Label(Plot_titlePtr(p), Theme_color(THEME_COLOR_TEXT));
    if (!cv.pointer || !legend.pointer || !tl.pointer ||
        !(Panel_add)(base, Canvas_panel(cv)) ||
        !(Panel_add)(base, legend) ||
        !(Panel_addLabel)(base, tl)) {
        Label_destroy(&tl);
        Panel_destroy(&legend);
        Canvas_destroy(&cv);
        Panel_destroy(&base);
        return Plot_zero();
    }

    Label_setFont(tl, "Helvetica", 13.0f, true);
    Label_setVisible(tl, false);
    (Panel_setBackground)(legend, 0u);
    (Panel_setLocation)(legend, 0.0f, 6.0f);
    (Panel_setPointerEvents)(legend, PANEL_POINTER_NONE);
    (Panel_setPointerEvents)(Canvas_panel(cv), PANEL_POINTER_NONE);

    Plot_setCanvasField(p, cv);
    Plot_setLegendField(p, legend);
    Plot_setTitleLabelField(p, tl);
    Plot_setBoundsFields(p, 0.0f, 1.0f);

    for (u32 ai = 0u; ai < 3u; ai++) {
        Label al = Label(Plot_axisBufAt(p, ai), Theme_color(THEME_COLOR_TEXT_MUTED));
        if (!al.pointer || !(Panel_addLabel)(base, al)) {
            Label_destroy(&al);
            Panel_destroy(&base);
            return Plot_zero();
        }
        Label_setFont(al, "Menlo", 10.5f, false);
        Plot_setAxisLabelAt(p, ai, al);
    }

    (Panel_setOnCleanup)(base, plotCleanupHook, p.pointer);
    (Panel_setOnLayout)(base, plotLayoutHook, p.pointer);
    plotRebuild(p, w, h);
    return p;
}

;;CONSTRUCTOR
Plot Plot_0()
{
    return Plot_2(PLOT_DEFAULT_WIDTH, PLOT_DEFAULT_HEIGHT);
}

;;DECONSTRUCT
fn Plot_destroy(Plot *plot)
{
    if (!plot)
        return;

    Panel p = Plot_panel(*plot);
    if (p.pointer && !(Panel_parent)(p).pointer && !(Panel_isOwnedByFrame)(p))
        Panel_destroy(&p);
}

;;GETTER
Panel Plot_panel(Plot plot)
{
    return (Panel ) Plot_baseConst(plot);
}

;;GETTER
Canvas Plot_canvas(Plot plot)
{
    return Plot_canvasField(plot);
}

fn Plot_bindGraphics(Plot plot, Graphics g, ImageArena arena)
{
    Canvas cv = Plot_canvasField(plot);
    if (!cv.pointer)
        return;

    Canvas_bindGraphics(cv, g, arena);
}

i32 Plot_addSeries(Plot plot, string name, const f32 *values, u32 count, u32 colorRGBA)
{
    if (!plot.pointer || !values || count == 0u)
        return -1;

    u32 scount = Plot_seriesCountField(plot);
    u32 scap = Plot_seriesCapField(plot);
    PlotSeries *series = Plot_seriesField(plot);

    if (scount >= scap) {
        u32 nextCap = scap > 0u ? scap * 2u : PLOT_INIT_CAP;
        PlotSeries *next = (PlotSeries*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(PlotSeries));
        if (!next)
            return -1;

        if (series && scount > 0u)
            memcpy(next, series, (bytes) scount * sizeof(PlotSeries));

        if (series)
            MemoryArena_free(Darling_arena(), series);

        Plot_setSeriesStorage(plot, next, nextCap);
        series = next;
    }

    f32 *valCopy = (f32*) MemoryArena_alloc(Darling_arena(), 0, (bytes) count * sizeof(f32));
    if (!valCopy)
        return -1;

    memcpy(valCopy, values, (bytes) count * sizeof(f32));
    Series_initRecord(&series[scount], name ? name : "", valCopy, count, colorRGBA);
    Plot_setSeriesCountField(plot, scount + 1u);

    Panel base = Plot_baseMut(plot);
    plotRebuild(plot, (Panel_width)(base), (Panel_height)(base));
    return (i32) scount;
}

fn Plot_clear(Plot plot)
{
    if (!plot.pointer)
        return;

    plotFreeSeriesBuffers(plot);
    Panel base = Plot_baseMut(plot);
    plotRebuild(plot, (Panel_width)(base), (Panel_height)(base));
}

fn Plot_setMode(Plot plot, PlotMode mode)
{
    if (!plot.pointer)
        return;

    Plot_setModeField(plot, mode);
    Panel base = Plot_baseMut(plot);
    plotRebuild(plot, (Panel_width)(base), (Panel_height)(base));
}

PlotMode Plot_mode(Plot plot)
{
    return Plot_modeField(plot);
}

fn Plot_setTitle(Plot plot, string title)
{
    if (!plot.pointer)
        return;

    utf8 *dst = Plot_titleBuf(plot);
    if (dst) {
        if (!title) {
            dst[0] = '\0';
        } else {
            bytes n = strlen(title);
            if (n >= PLOT_TITLE_CAP)
                n = PLOT_TITLE_CAP - 1u;

            if (n > 0u)
                memcpy(dst, title, n);

            dst[n] = '\0';
        }
    }

    Label tl = Plot_titleLabelField(plot);
    if (tl.pointer)
        Label_setText(tl, Plot_titlePtr(plot));

    Panel base = Plot_baseMut(plot);
    plotRebuild(plot, (Panel_width)(base), (Panel_height)(base));
}

u32 Plot_seriesCount(Plot plot)
{
    return Plot_seriesCountField(plot);
}

f32 Plot_minY(Plot plot)
{
    return Plot_minYField(plot);
}

f32 Plot_maxY(Plot plot)
{
    return Plot_maxYField(plot);
}
