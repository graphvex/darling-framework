/** darling/shape/svg.c -- SVG 1.1 subset parser and GraphicsImage rasterizer. */

#include "vex.h"
#include "re/type/re_type.h"
#include "shape/svg.h"
#include "shape/shape_internal.h"
#include "nio/darling_memory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SVG_MAX_FILE_BYTES (4u * 1024u * 1024u)
#define SVG_INITIAL_SHAPES 16u

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SvgDocument (graphvex/darling/shape/svg.c)
 * ============================================================================
 * Retained SVG 1.1 subset parser and GraphicsImage rasterizer. Parses XML
 * tags (<svg>, <defs>, <linearGradient>, <radialGradient>, <stop>, <g>,
 * <path>, <rect>, <circle>, <ellipse>, <line>, <polyline>, <polygon>) into
 * an array of retained Shape instances owned in Darling's MemoryArena.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SvgDocument (shape/svg.c)
 * ============================================================================
 * Parsed SVG document holding viewBox, gradient definitions, and Shapes.
 *
 * --CONSTANTS----------------------------
 * private  SVG_MAX_FILE_BYTES   4 MiB file read limit
 * private  SVG_INITIAL_SHAPES   initial shape pointer array capacity
 *
 * --FIELDS-------------------------------
 * private  Rect viewBox         parsed viewBox or width/height bounds
 * private  bool hasViewBox      true when viewBox was parsed
 * private  Shape *shapes       arena-owned Shape pointer array
 * private  u32 shapeCount       active shape count
 * private  u32 shapeCap         allocated shape pointer capacity
 * private  SvgGradDef gradients[] parsed <defs> gradients
 * private  u32 gradCount        active gradient count
 *
 * --CONSTRUCTORS-------------------------
 * public   Svg_parse            parses an SVG XML string
 * public   Svg_loadFile         loads and parses an SVG file from disk
 * public   Svg_destroy          frees all Shapes and the SvgDocument 
 * --FUNCTIONS----------------------------
 * public   Svg_rasterize        rasterizes all Shapes into a GraphicsImage
 *
 * --GETTERS------------------------------
 * public   Svg_viewBox          returns document viewBox
 * public   Svg_shapeCount       returns parsed Shape count
 * public   Svg_shapeAt          returns borrowed Shape pointer at index
 * ============================================================================
 */

;;GETTER
static Rect SvgDoc_viewBoxField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return Rect(0.0f, 0.0f, 0.0f, 0.0f);

    return (*_d).viewBox;
}

;;SETTER
static fn SvgDoc_setViewBoxField(SvgDocument doc, Rect v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).viewBox = v;
}

;;GETTER
static bool SvgDoc_hasViewBoxField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return false;

    return (*_d).hasViewBox;
}

;;SETTER
static fn SvgDoc_setHasViewBoxField(SvgDocument doc, bool v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).hasViewBox = v;
}

;;GETTER
static Shape *SvgDoc_shapesField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return nullptr;

    return (*_d).shapes;
}

;;SETTER
static fn SvgDoc_setShapesField(SvgDocument doc, Shape *v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).shapes = v;
}

;;GETTER
static u32 SvgDoc_shapeCountField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).shapeCount;
}

;;SETTER
static fn SvgDoc_setShapeCountField(SvgDocument doc, u32 v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).shapeCount = v;
}

;;GETTER
static u32 SvgDoc_shapeCapField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).shapeCap;
}

;;SETTER
static fn SvgDoc_setShapeCapField(SvgDocument doc, u32 v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).shapeCap = v;
}

;;GETTER
static u32 SvgDoc_gradCountField(SvgDocument doc)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return 0u;

    return (*_d).gradCount;
}

;;SETTER
static fn SvgDoc_setGradCountField(SvgDocument doc, u32 v)
{
    SvgDocumentData *_d = doc.pointer;
    if (!_d || _d == FREED)
        return;

    (*_d).gradCount = v;
}

;;GETTER
static SvgGradDef SvgDoc_gradAtField(SvgDocument doc, u32 idx)
{
    SvgDocumentData *_d = doc.pointer;
    SvgGradDef zero;
    memset(&zero, 0, sizeof(SvgGradDef));
    if (!doc.pointer || idx >= SVG_MAX_GRADIENTS)
        return zero;

    return (*_d).gradients[idx];
}

;;SETTER
static fn SvgDoc_setGradAtField(SvgDocument doc, u32 idx, SvgGradDef def)
{
    SvgDocumentData *_d = doc.pointer;
    if (!doc.pointer || idx >= SVG_MAX_GRADIENTS)
        return;

    (*_d).gradients[idx] = def;
}

static bool svgIsSpace(utf8 c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static bool svgIsDigit(utf8 c)
{
    return c >= '0' && c <= '9';
}

static bool svgIsAlpha(utf8 c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static utf8 svgToLower(utf8 c)
{
    if (c >= 'A' && c <= 'Z')
        return (utf8) (c + ('a' - 'A'));

    return c;
}

static bool svgStrEqSpan(string a, bytes aLen, string b)
{
    if (!a || !b)
        return false;

    bytes i = 0u;
    while (i < aLen && b[i] != '\0') {
        if (a[i] != b[i])
            return false;

        i++;
    }
    return i == aLen && b[i] == '\0';
}

static bool svgStrCaseEqSpan(string a, bytes aLen, string b)
{
    if (!a || !b)
        return false;

    bytes i = 0u;
    while (i < aLen && b[i] != '\0') {
        if (svgToLower(a[i]) != svgToLower(b[i]))
            return false;

        i++;
    }
    return i == aLen && b[i] == '\0';
}

static bool svgStartsWithSpan(string a, bytes aLen, string prefix)
{
    if (!a || !prefix)
        return false;

    bytes i = 0u;
    while (prefix[i] != '\0') {
        if (i >= aLen || svgToLower(a[i]) != svgToLower(prefix[i]))
            return false;

        i++;
    }
    return true;
}

static fn svgSkipWsComma(string s, bytes len, bytes *pos)
{
    bytes p = *pos;
    while (p < len && (svgIsSpace(s[p]) || s[p] == ','))
        p++;

    *pos = p;
}

static bool svgParseFloat(string s, bytes len, bytes *pos, f32 *outVal)
{
    svgSkipWsComma(s, len, pos);
    bytes p = *pos;
    if (p >= len)
        return false;

    f32 sign = 1.0f;
    if (s[p] == '-') {
        sign = -1.0f;
        p++;
    } else if (s[p] == '+') {
        p++;
    }

    if (p >= len || (!svgIsDigit(s[p]) && s[p] != '.'))
        return false;

    d64 val = 0.0;
    bool hasDigits = false;
    while (p < len && svgIsDigit(s[p])) {
        val = val * 10.0 + (d64) (s[p] - '0');
        p++;
        hasDigits = true;
    }

    if (p < len && s[p] == '.') {
        p++;
        d64 frac = 0.1;
        while (p < len && svgIsDigit(s[p])) {
            val += (d64) (s[p] - '0') * frac;
            frac *= 0.1;
            p++;
            hasDigits = true;
        }
    }

    if (!hasDigits)
        return false;

    if (p < len && (s[p] == 'e' || s[p] == 'E')) {
        bytes expSave = p;
        p++;
        i32 expSign = 1;
        if (p < len && s[p] == '-') {
            expSign = -1;
            p++;
        } else if (p < len && s[p] == '+') {
            p++;
        }
        if (p < len && svgIsDigit(s[p])) {
            i32 expVal = 0;
            while (p < len && svgIsDigit(s[p])) {
                if (expVal < 100)
                    expVal = expVal * 10 + (s[p] - '0');

                p++;
            }
            val *= pow(10.0, (d64) (expSign * expVal));
        } else {
            p = expSave;
        }
    }

    f32 res = (f32) (val * (d64) sign);
    if (!isfinite(res))
        return false;

    *pos = p;
    *outVal = res;
    return true;
}

static bool svgParseFlag(string s, bytes len, bytes *pos, bool *outFlag)
{
    svgSkipWsComma(s, len, pos);
    bytes p = *pos;
    if (p >= len)
        return false;

    if (s[p] == '0') {
        *outFlag = false;
        *pos = p + 1u;
        return true;
    }
    if (s[p] == '1') {
        *outFlag = true;
        *pos = p + 1u;
        return true;
    }
    return false;
}

static i32 svgHexDigit(utf8 c)
{
    if (c >= '0' && c <= '9')
        return c - '0';

    if (c >= 'a' && c <= 'f')
        return 10 + (c - 'a');

    if (c >= 'A' && c <= 'F')
        return 10 + (c - 'A');

    return -1;
}

static bool svgLookupNamedColor(string s, bytes len, u32 *outRGBA)
{
    if (svgStrCaseEqSpan(s, len, "black")) {
        *outRGBA = 0x000000FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "white")) {
        *outRGBA = 0xFFFFFFFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "red")) {
        *outRGBA = 0xFF0000FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "green")) {
        *outRGBA = 0x008000FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "lime")) {
        *outRGBA = 0x00FF00FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "blue")) {
        *outRGBA = 0x0000FFFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "yellow")) {
        *outRGBA = 0xFFFF00FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "cyan") || svgStrCaseEqSpan(s, len, "aqua")) {
        *outRGBA = 0x00FFFFFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "magenta") || svgStrCaseEqSpan(s, len, "fuchsia")) {
        *outRGBA = 0xFF00FFFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "gray") || svgStrCaseEqSpan(s, len, "grey")) {
        *outRGBA = 0x808080FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "silver")) {
        *outRGBA = 0xC0C0C0FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "orange")) {
        *outRGBA = 0xFFA500FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "purple")) {
        *outRGBA = 0x800080FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "pink")) {
        *outRGBA = 0xFFC0CBFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "brown")) {
        *outRGBA = 0xA52A2AFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "navy")) {
        *outRGBA = 0x000080FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "teal")) {
        *outRGBA = 0x008080FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "gold")) {
        *outRGBA = 0xFFD700FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "coral")) {
        *outRGBA = 0xFF7F50FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "crimson")) {
        *outRGBA = 0xDC143CFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "indigo")) {
        *outRGBA = 0x4B0082FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "violet")) {
        *outRGBA = 0xEE82EEFFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "olive")) {
        *outRGBA = 0x808000FFu;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "maroon")) {
        *outRGBA = 0x800000FFu;
        return true;
    }
    return false;
}

static bool svgParseColor(string s, bytes len, u32 *outRGBA, bool *outIsNone)
{
    if (outIsNone)
        *outIsNone = false;

    bytes start = 0u;
    while (start < len && svgIsSpace(s[start]))
        start++;

    while (len > start && svgIsSpace(s[len - 1u]))
        len--;

    s += start;
    len -= start;
    if (len == 0u)
        return false;

    if (svgStrCaseEqSpan(s, len, "none")) {
        if (outIsNone)
            *outIsNone = true;

        *outRGBA = 0u;
        return true;
    }
    if (svgStrCaseEqSpan(s, len, "transparent")) {
        *outRGBA = 0u;
        return true;
    }

    if (s[0] == '#') {
        if (len == 4u) {
            i32 r = svgHexDigit(s[1]);
            i32 g = svgHexDigit(s[2]);
            i32 b = svgHexDigit(s[3]);
            if (r < 0 || g < 0 || b < 0)
                return false;

            *outRGBA = ((u32) (r * 17) << 24) | ((u32) (g * 17) << 16) |
                       ((u32) (b * 17) << 8) | 0xFFu;
            return true;
        }
        if (len == 7u || len == 9u) {
            i32 vals[8];
            u32 digits = (u32) (len - 1u);
            for (u32 i = 0u; i < digits; i++) {
                vals[i] = svgHexDigit(s[1u + i]);
                if (vals[i] < 0)
                    return false;
            }
            u32 r = (u32) ((vals[0] << 4) | vals[1]);
            u32 g = (u32) ((vals[2] << 4) | vals[3]);
            u32 b = (u32) ((vals[4] << 4) | vals[5]);
            u32 a = digits == 8u ? (u32) ((vals[6] << 4) | vals[7]) : 0xFFu;
            *outRGBA = (r << 24) | (g << 16) | (b << 8) | a;
            return true;
        }
        return false;
    }

    if (svgStartsWithSpan(s, len, "rgb(") || svgStartsWithSpan(s, len, "rgba(")) {
        bytes pos = s[3] == '(' ? 4u : 5u;
        f32 r = 0.0f;
        f32 g = 0.0f;
        f32 b = 0.0f;
        f32 a = 1.0f;
        if (!svgParseFloat(s, len, &pos, &r) ||
            !svgParseFloat(s, len, &pos, &g) ||
            !svgParseFloat(s, len, &pos, &b)) {
            return false;
        }
        bool hasAlpha = svgParseFloat(s, len, &pos, &a);
        if (!hasAlpha)
            a = 1.0f;

        u32 ir = (u32) (r < 0.0f ? 0.0f : (r > 255.0f ? 255.0f : r + 0.5f));
        u32 ig = (u32) (g < 0.0f ? 0.0f : (g > 255.0f ? 255.0f : g + 0.5f));
        u32 ib = (u32) (b < 0.0f ? 0.0f : (b > 255.0f ? 255.0f : b + 0.5f));
        f32 fa = a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a);
        u32 ia = (u32) (fa * 255.0f + 0.5f);
        *outRGBA = (ir << 24) | (ig << 16) | (ib << 8) | ia;
        return true;
    }

    return svgLookupNamedColor(s, len, outRGBA);
}

static bool svgFindGradient(SvgDocument doc, string id, bytes idLen, Gradient *outGrad)
{
    u32 count = SvgDoc_gradCountField(doc);
    for (u32 i = 0u; i < count; i++) {
        SvgGradDef def = SvgDoc_gradAtField(doc, i);
        if (svgStrEqSpan(id, idLen, def.id)) {
            *outGrad = def.grad;
            return true;
        }
    }
    return false;
}

static bool svgParseUrlRef(string s, bytes len, string *outId, bytes *outIdLen)
{
    bytes p = 0u;
    while (p < len && svgIsSpace(s[p]))
        p++;

    if (!svgStartsWithSpan(s + p, len - p, "url("))
        return false;

    p += 4u;
    while (p < len && (svgIsSpace(s[p]) || s[p] == '"' || s[p] == '\''))
        p++;

    if (p < len && s[p] == '#')
        p++;

    bytes start = p;
    while (p < len && s[p] != ')' && s[p] != '"' && s[p] != '\'' && !svgIsSpace(s[p]))
        p++;

    if (p <= start)
        return false;

    *outId = s + start;
    *outIdLen = p - start;
    return true;
}

static bool svgDocAddShape(SvgDocument doc, Shape shape)
{
    if (!doc.pointer || !shape.pointer)
        return false;

    u32 count = SvgDoc_shapeCountField(doc);
    u32 cap = SvgDoc_shapeCapField(doc);
    Shape *shapes = SvgDoc_shapesField(doc);

    if (count >= cap) {
        u32 nextCap = cap > 0u ? cap * 2u : SVG_INITIAL_SHAPES;
        Shape *next = (Shape*) MemoryArena_alloc(
            Darling_arena(), 0, (bytes) nextCap * sizeof(Shape));
        if (!next)
            return false;

        if (shapes && count > 0u)
            memcpy(next, shapes, (bytes) count * sizeof(Shape));

        if (shapes)
            MemoryArena_free(Darling_arena(), shapes);

        SvgDoc_setShapesField(doc, next);
        SvgDoc_setShapeCapField(doc, nextCap);
        shapes = next;
    }

    shapes[count] = shape;
    SvgDoc_setShapeCountField(doc, count + 1u);
    return true;
}

static fn svgApplyStyle(Shape shape, SvgStyle style)
{
    if (!shape.pointer)
        return;

    Shape_setFillRule(shape, style.fillRule);
    Shape_setOpacity(shape, style.opacity);
    if (!style.fillNone) {
        if (style.hasFillGrad)
            Shape_setFillGradient(shape, style.fillGrad);
        else if (style.hasFill)
            Shape_setFillColor(shape, style.fillRGBA);
    }
    if (!style.strokeNone && style.hasStroke) {
        if (style.hasStrokeGrad)
            Shape_setStrokeGradient(shape, style.strokeGrad);
        else
            Shape_setStrokeColor(shape, style.strokeRGBA);

        Shape_setStrokeWidth(shape, style.strokeWidth);
    }
}

static fn svgParsePathData(Shape shape, string d, bytes dLen)
{
    if (!shape.pointer || !d || dLen == 0u)
        return;

    bytes p = 0u;
    utf8 cmd = 0;
    f32 curX = 0.0f;
    f32 curY = 0.0f;
    f32 startX = 0.0f;
    f32 startY = 0.0f;
    f32 lastCtrlX = 0.0f;
    f32 lastCtrlY = 0.0f;
    utf8 lastCmd = 0;

    while (p < dLen) {
        svgSkipWsComma(d, dLen, &p);
        if (p >= dLen)
            break;

        if (svgIsAlpha(d[p])) {
            cmd = d[p];
            p++;
            if (cmd == 'Z' || cmd == 'z') {
                Shape_close(shape);
                curX = startX;
                curY = startY;
                lastCmd = cmd;
                continue;
            }
        } else if (cmd == 0) {
            break;
        }

        if (cmd == 'M' || cmd == 'm') {
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y))
                break;

            if (cmd == 'm') {
                x += curX;
                y += curY;
            }
            Shape_moveTo(shape, x, y);
            curX = x;
            curY = y;
            startX = x;
            startY = y;
            lastCmd = cmd;
            cmd = (cmd == 'm') ? 'l' : 'L';
        } else if (cmd == 'L' || cmd == 'l') {
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y))
                break;

            if (cmd == 'l') {
                x += curX;
                y += curY;
            }
            Shape_lineTo(shape, x, y);
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'H' || cmd == 'h') {
            f32 x = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x))
                break;

            if (cmd == 'h')
                x += curX;

            Shape_lineTo(shape, x, curY);
            curX = x;
            lastCmd = cmd;
        } else if (cmd == 'V' || cmd == 'v') {
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &y))
                break;

            if (cmd == 'v')
                y += curY;

            Shape_lineTo(shape, curX, y);
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'C' || cmd == 'c') {
            f32 x1 = 0.0f;
            f32 y1 = 0.0f;
            f32 x2 = 0.0f;
            f32 y2 = 0.0f;
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x1) || !svgParseFloat(d, dLen, &p, &y1) ||
                !svgParseFloat(d, dLen, &p, &x2) || !svgParseFloat(d, dLen, &p, &y2) ||
                !svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y)) {
                break;
            }
            if (cmd == 'c') {
                x1 += curX;
                y1 += curY;
                x2 += curX;
                y2 += curY;
                x += curX;
                y += curY;
            }
            Shape_cubicTo(shape, x1, y1, x2, y2, x, y);
            lastCtrlX = x2;
            lastCtrlY = y2;
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'S' || cmd == 's') {
            f32 x2 = 0.0f;
            f32 y2 = 0.0f;
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x2) || !svgParseFloat(d, dLen, &p, &y2) ||
                !svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y)) {
                break;
            }
            f32 x1 = curX;
            f32 y1 = curY;
            if (lastCmd == 'C' || lastCmd == 'c' || lastCmd == 'S' || lastCmd == 's') {
                x1 = 2.0f * curX - lastCtrlX;
                y1 = 2.0f * curY - lastCtrlY;
            }
            if (cmd == 's') {
                x2 += curX;
                y2 += curY;
                x += curX;
                y += curY;
            }
            Shape_cubicTo(shape, x1, y1, x2, y2, x, y);
            lastCtrlX = x2;
            lastCtrlY = y2;
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'Q' || cmd == 'q') {
            f32 x1 = 0.0f;
            f32 y1 = 0.0f;
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x1) || !svgParseFloat(d, dLen, &p, &y1) ||
                !svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y)) {
                break;
            }
            if (cmd == 'q') {
                x1 += curX;
                y1 += curY;
                x += curX;
                y += curY;
            }
            Shape_quadTo(shape, x1, y1, x, y);
            lastCtrlX = x1;
            lastCtrlY = y1;
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'T' || cmd == 't') {
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y))
                break;

            f32 x1 = curX;
            f32 y1 = curY;
            if (lastCmd == 'Q' || lastCmd == 'q' || lastCmd == 'T' || lastCmd == 't') {
                x1 = 2.0f * curX - lastCtrlX;
                y1 = 2.0f * curY - lastCtrlY;
            }
            if (cmd == 't') {
                x += curX;
                y += curY;
            }
            Shape_quadTo(shape, x1, y1, x, y);
            lastCtrlX = x1;
            lastCtrlY = y1;
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else if (cmd == 'A' || cmd == 'a') {
            f32 rx = 0.0f;
            f32 ry = 0.0f;
            f32 rot = 0.0f;
            bool largeArc = false;
            bool sweep = false;
            f32 x = 0.0f;
            f32 y = 0.0f;
            if (!svgParseFloat(d, dLen, &p, &rx) || !svgParseFloat(d, dLen, &p, &ry) ||
                !svgParseFloat(d, dLen, &p, &rot) ||
                !svgParseFlag(d, dLen, &p, &largeArc) || !svgParseFlag(d, dLen, &p, &sweep) ||
                !svgParseFloat(d, dLen, &p, &x) || !svgParseFloat(d, dLen, &p, &y)) {
                break;
            }
            if (cmd == 'a') {
                x += curX;
                y += curY;
            }
            Shape_arcTo(shape, rx, ry, rot, largeArc, sweep, x, y);
            curX = x;
            curY = y;
            lastCmd = cmd;
        } else {
            break;
        }
    }
}

static bool svgFindAttr(string tagBody, bytes bodyLen, string attrName,
                        string *outVal, bytes *outValLen)
{
    bytes p = 0u;
    while (p < bodyLen) {
        while (p < bodyLen && svgIsSpace(tagBody[p]))
            p++;

        bytes nameStart = p;
        while (p < bodyLen && tagBody[p] != '=' && !svgIsSpace(tagBody[p]))
            p++;

        bytes nameLen = p - nameStart;
        while (p < bodyLen && svgIsSpace(tagBody[p]))
            p++;

        if (p >= bodyLen || tagBody[p] != '=')
            continue;

        p++;
        while (p < bodyLen && svgIsSpace(tagBody[p]))
            p++;

        if (p >= bodyLen)
            break;

        utf8 quote = tagBody[p];
        if (quote == '"' || quote == '\'') {
            p++;
            bytes valStart = p;
            while (p < bodyLen && tagBody[p] != quote)
                p++;

            bytes valLen = p - valStart;
            if (p < bodyLen)
                p++;

            if (svgStrEqSpan(tagBody + nameStart, nameLen, attrName)) {
                *outVal = tagBody + valStart;
                *outValLen = valLen;
                return true;
            }
        } else {
            bytes valStart = p;
            while (p < bodyLen && !svgIsSpace(tagBody[p]))
                p++;

            bytes valLen = p - valStart;
            if (svgStrEqSpan(tagBody + nameStart, nameLen, attrName)) {
                *outVal = tagBody + valStart;
                *outValLen = valLen;
                return true;
            }
        }
    }
    return false;
}

static f32 svgAttrFloat(string body, bytes bodyLen, string attr, f32 fallback)
{
    string val = nullptr;
    bytes valLen = 0u;
    if (!svgFindAttr(body, bodyLen, attr, &val, &valLen))
        return fallback;

    bytes pos = 0u;
    f32 out = fallback;
    if (!svgParseFloat(val, valLen, &pos, &out))
        return fallback;

    return out;
}

static f32 svgAttrPercentOrFloat(string body, bytes bodyLen, string attr, f32 fallback)
{
    string val = nullptr;
    bytes valLen = 0u;
    if (!svgFindAttr(body, bodyLen, attr, &val, &valLen))
        return fallback;

    bytes pos = 0u;
    f32 out = fallback;
    if (!svgParseFloat(val, valLen, &pos, &out))
        return fallback;

    if (pos < valLen && val[pos] == '%')
        out *= 0.01f;

    return out;
}

static SvgStyle svgUpdateStyleFromAttrs(SvgDocument doc, string body, bytes bodyLen, SvgStyle style)
{
    string val = nullptr;
    bytes valLen = 0u;

    if (svgFindAttr(body, bodyLen, "fill", &val, &valLen)) {
        string gradId = nullptr;
        bytes gradIdLen = 0u;
        Gradient grad;
        bool isNone = false;
        u32 rgba = 0u;
        if (svgParseUrlRef(val, valLen, &gradId, &gradIdLen) &&
            svgFindGradient(doc, gradId, gradIdLen, &grad)) {
            style.fillGrad = grad;
            style.hasFillGrad = true;
            style.hasFill = true;
            style.fillNone = false;
        } else if (svgParseColor(val, valLen, &rgba, &isNone)) {
            style.fillNone = isNone;
            style.hasFill = !isNone;
            style.hasFillGrad = false;
            style.fillRGBA = rgba;
        }
    }

    if (svgFindAttr(body, bodyLen, "stroke", &val, &valLen)) {
        string gradId = nullptr;
        bytes gradIdLen = 0u;
        Gradient grad;
        bool isNone = false;
        u32 rgba = 0u;
        if (svgParseUrlRef(val, valLen, &gradId, &gradIdLen) &&
            svgFindGradient(doc, gradId, gradIdLen, &grad)) {
            style.strokeGrad = grad;
            style.hasStrokeGrad = true;
            style.hasStroke = true;
            style.strokeNone = false;
        } else if (svgParseColor(val, valLen, &rgba, &isNone)) {
            style.strokeNone = isNone;
            style.hasStroke = !isNone;
            style.hasStrokeGrad = false;
            style.strokeRGBA = rgba;
        }
    }

    if (svgFindAttr(body, bodyLen, "stroke-width", &val, &valLen)) {
        bytes pos = 0u;
        f32 sw = 1.0f;
        if (svgParseFloat(val, valLen, &pos, &sw) && sw >= 0.0f)
            style.strokeWidth = sw;
    }

    if (svgFindAttr(body, bodyLen, "opacity", &val, &valLen)) {
        bytes pos = 0u;
        f32 op = 1.0f;
        if (svgParseFloat(val, valLen, &pos, &op)) {
            if (op < 0.0f)
                op = 0.0f;
            if (op > 1.0f)
                op = 1.0f;

            style.opacity *= op;
        }
    }

    if (svgFindAttr(body, bodyLen, "fill-rule", &val, &valLen)) {
        if (svgStrCaseEqSpan(val, valLen, "evenodd"))
            style.fillRule = SHAPE_FILL_EVENODD;
        else if (svgStrCaseEqSpan(val, valLen, "nonzero"))
            style.fillRule = SHAPE_FILL_NONZERO;
    }

    return style;
}

static fn svgParsePoints(Shape shape, string ptsStr, bytes ptsLen, bool closed)
{
    if (!shape.pointer || !ptsStr || ptsLen == 0u)
        return;

    bytes pos = 0u;
    bool first = true;
    while (pos < ptsLen) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        if (!svgParseFloat(ptsStr, ptsLen, &pos, &x) ||
            !svgParseFloat(ptsStr, ptsLen, &pos, &y)) {
            break;
        }
        if (first) {
            Shape_moveTo(shape, x, y);
            first = false;
        } else {
            Shape_lineTo(shape, x, y);
        }
    }
    if (closed && !first)
        Shape_close(shape);
}

;;CONSTRUCTOR
SvgDocument Svg_parse(string xml)
{
    if (!xml)
        return SvgDocument_zero();

    SvgDocumentData *_sd = (SvgDocumentData*) MemoryArena_alloc(Darling_arena(), TYPE_BYTE_ARRAY, sizeof(SvgDocumentData));
    SvgDocument doc = SvgDocument_zero();
    doc.id = TYPE_BYTE_ARRAY;
    doc.pointer = _sd;
    if (!doc.pointer)
        return SvgDocument_zero();

    memset(doc.pointer, 0, sizeof(SvgDocumentData));

    SvgStyle stack[SVG_MAX_STYLE_DEPTH];
    memset(stack, 0, sizeof(stack));
    stack[0].hasFill = true;
    stack[0].fillRGBA = 0x000000FFu;
    stack[0].strokeWidth = 1.0f;
    stack[0].opacity = 1.0f;
    stack[0].fillRule = SHAPE_FILL_NONZERO;
    u32 depth = 0u;

    bool inGrad = false;
    SvgGradDef curGrad;
    memset(&curGrad, 0, sizeof(SvgGradDef));

    bytes len = strlen(xml);
    bytes p = 0u;

    while (p < len) {
        if (xml[p] != '<') {
            p++;
            continue;
        }
        p++;
        if (p >= len)
            break;

        if (xml[p] == '?' || xml[p] == '!') {
            if (p + 2u < len && xml[p] == '!' && xml[p + 1u] == '-' && xml[p + 2u] == '-') {
                p += 3u;
                while (p + 2u < len && !(xml[p] == '-' && xml[p + 1u] == '-' && xml[p + 2u] == '>'))
                    p++;

                p = p + 2u < len ? p + 3u : len;
            } else {
                while (p < len && xml[p] != '>')
                    p++;

                if (p < len)
                    p++;
            }
            continue;
        }

        bool isClosing = false;
        if (xml[p] == '/') {
            isClosing = true;
            p++;
        }

        bytes tagStart = p;
        while (p < len && !svgIsSpace(xml[p]) && xml[p] != '>' && xml[p] != '/')
            p++;

        bytes tagLen = p - tagStart;
        string tagName = xml + tagStart;

        bytes bodyStart = p;
        bool inQuote = false;
        utf8 quoteChar = 0;
        while (p < len) {
            utf8 c = xml[p];
            if (inQuote) {
                if (c == quoteChar)
                    inQuote = false;
            } else {
                if (c == '"' || c == '\'') {
                    inQuote = true;
                    quoteChar = c;
                } else if (c == '>') {
                    break;
                }
            }
            p++;
        }

        bytes bodyEnd = p;
        bool selfClosing = bodyEnd > bodyStart && xml[bodyEnd - 1u] == '/';
        if (selfClosing)
            bodyEnd--;

        if (p < len && xml[p] == '>')
            p++;

        string body = xml + bodyStart;
        bytes bodyLen = bodyEnd - bodyStart;

        if (isClosing) {
            if (svgStrEqSpan(tagName, tagLen, "g") && depth > 0u) {
                depth--;
            } else if ((svgStrEqSpan(tagName, tagLen, "linearGradient") ||
                        svgStrEqSpan(tagName, tagLen, "radialGradient")) && inGrad) {
                u32 gc = SvgDoc_gradCountField(doc);
                if (gc < SVG_MAX_GRADIENTS && curGrad.id[0] != '\0') {
                    SvgDoc_setGradAtField(doc, gc, curGrad);
                    SvgDoc_setGradCountField(doc, gc + 1u);
                }
                inGrad = false;
            }
            continue;
        }

        if (svgStrEqSpan(tagName, tagLen, "svg")) {
            string vb = nullptr;
            bytes vbLen = 0u;
            if (svgFindAttr(body, bodyLen, "viewBox", &vb, &vbLen)) {
                bytes vpos = 0u;
                f32 vx = 0.0f;
                f32 vy = 0.0f;
                f32 vw = 0.0f;
                f32 vh = 0.0f;
                if (svgParseFloat(vb, vbLen, &vpos, &vx) &&
                    svgParseFloat(vb, vbLen, &vpos, &vy) &&
                    svgParseFloat(vb, vbLen, &vpos, &vw) &&
                    svgParseFloat(vb, vbLen, &vpos, &vh) &&
                    vw > 0.0f && vh > 0.0f) {
                    SvgDoc_setViewBoxField(doc, Rect(vx, vy, vw, vh));
                    SvgDoc_setHasViewBoxField(doc, true);
                }
            }
            if (!SvgDoc_hasViewBoxField(doc)) {
                f32 sw = svgAttrFloat(body, bodyLen, "width", 0.0f);
                f32 sh = svgAttrFloat(body, bodyLen, "height", 0.0f);
                if (sw > 0.0f && sh > 0.0f) {
                    SvgDoc_setViewBoxField(doc, Rect(0.0f, 0.0f, sw, sh));
                    SvgDoc_setHasViewBoxField(doc, true);
                }
            }
            stack[depth] = svgUpdateStyleFromAttrs(doc, body, bodyLen, stack[depth]);
            continue;
        }

        if (svgStrEqSpan(tagName, tagLen, "linearGradient") ||
            svgStrEqSpan(tagName, tagLen, "radialGradient")) {
            memset(&curGrad, 0, sizeof(SvgGradDef));
            string gid = nullptr;
            bytes gidLen = 0u;
            if (svgFindAttr(body, bodyLen, "id", &gid, &gidLen) && gidLen > 0u) {
                bytes copyLen = gidLen < (SVG_GRAD_ID_CAP - 1u) ? gidLen : (SVG_GRAD_ID_CAP - 1u);
                memcpy(curGrad.id, gid, copyLen);
                curGrad.id[copyLen] = '\0';
            }
            if (svgStrEqSpan(tagName, tagLen, "linearGradient")) {
                f32 x1 = svgAttrPercentOrFloat(body, bodyLen, "x1", 0.0f);
                f32 y1 = svgAttrPercentOrFloat(body, bodyLen, "y1", 0.0f);
                f32 x2 = svgAttrPercentOrFloat(body, bodyLen, "x2", 1.0f);
                f32 y2 = svgAttrPercentOrFloat(body, bodyLen, "y2", 0.0f);
                f32 angDeg = atan2f(y2 - y1, x2 - x1) * (180.0f / 3.1415926535f);
                curGrad.grad = Gradient_linear(angDeg, 0x000000FFu, 0xFFFFFFFFu);
                curGrad.grad.stopCount = 0u;
            } else {
                f32 cx = svgAttrPercentOrFloat(body, bodyLen, "cx", 0.5f);
                f32 cy = svgAttrPercentOrFloat(body, bodyLen, "cy", 0.5f);
                f32 r = svgAttrPercentOrFloat(body, bodyLen, "r", 0.5f);
                curGrad.grad = Gradient_radial(cx, cy, r, 0x000000FFu, 0xFFFFFFFFu);
                curGrad.grad.stopCount = 0u;
            }
            if (!selfClosing) {
                inGrad = true;
            } else {
                u32 gc = SvgDoc_gradCountField(doc);
                if (gc < SVG_MAX_GRADIENTS && curGrad.id[0] != '\0') {
                    SvgDoc_setGradAtField(doc, gc, curGrad);
                    SvgDoc_setGradCountField(doc, gc + 1u);
                }
            }
            continue;
        }

        if (svgStrEqSpan(tagName, tagLen, "stop") && inGrad) {
            f32 off = svgAttrPercentOrFloat(body, bodyLen, "offset", 0.0f);
            if (off < 0.0f)
                off = 0.0f;
            if (off > 1.0f)
                off = 1.0f;

            u32 stopColor = 0x000000FFu;
            string sc = nullptr;
            bytes scLen = 0u;
            if (svgFindAttr(body, bodyLen, "stop-color", &sc, &scLen)) {
                bool isNone = false;
                svgParseColor(sc, scLen, &stopColor, &isNone);
            }
            f32 sop = svgAttrFloat(body, bodyLen, "stop-opacity", 1.0f);
            if (sop < 0.0f)
                sop = 0.0f;
            if (sop > 1.0f)
                sop = 1.0f;

            u32 a = (u32) ((f32) (stopColor & 0xFFu) * sop + 0.5f);
            stopColor = (stopColor & 0xFFFFFF00u) | (a & 0xFFu);
            curGrad.grad = Gradient_addStop(curGrad.grad, off, stopColor);
            continue;
        }

        if (svgStrEqSpan(tagName, tagLen, "g")) {
            if (!selfClosing && depth + 1u < SVG_MAX_STYLE_DEPTH) {
                stack[depth + 1u] = stack[depth];
                depth++;
                stack[depth] = svgUpdateStyleFromAttrs(doc, body, bodyLen, stack[depth]);
            }
            continue;
        }

        SvgStyle elemStyle = svgUpdateStyleFromAttrs(doc, body, bodyLen, stack[depth]);

        if (svgStrEqSpan(tagName, tagLen, "path")) {
            string dStr = nullptr;
            bytes dLen = 0u;
            if (svgFindAttr(body, bodyLen, "d", &dStr, &dLen)) {
                Shape sh = Shape();
                if (sh.pointer) {
                    svgApplyStyle(sh, elemStyle);
                    svgParsePathData(sh, dStr, dLen);
                    if (!svgDocAddShape(doc, sh))
                        Shape_destroy(&sh);
                }
            }
        } else if (svgStrEqSpan(tagName, tagLen, "rect")) {
            f32 x = svgAttrFloat(body, bodyLen, "x", 0.0f);
            f32 y = svgAttrFloat(body, bodyLen, "y", 0.0f);
            f32 w = svgAttrFloat(body, bodyLen, "width", 0.0f);
            f32 h = svgAttrFloat(body, bodyLen, "height", 0.0f);
            f32 rx = svgAttrFloat(body, bodyLen, "rx", 0.0f);
            f32 ry = svgAttrFloat(body, bodyLen, "ry", rx);
            if (w > 0.0f && h > 0.0f) {
                Shape sh = Shape();
                if (sh.pointer) {
                    svgApplyStyle(sh, elemStyle);
                    Shape_addRect(sh, x, y, w, h, rx, ry);
                    if (!svgDocAddShape(doc, sh))
                        Shape_destroy(&sh);
                }
            }
        } else if (svgStrEqSpan(tagName, tagLen, "circle")) {
            f32 cx = svgAttrFloat(body, bodyLen, "cx", 0.0f);
            f32 cy = svgAttrFloat(body, bodyLen, "cy", 0.0f);
            f32 r = svgAttrFloat(body, bodyLen, "r", 0.0f);
            if (r > 0.0f) {
                Shape sh = Shape();
                if (sh.pointer) {
                    svgApplyStyle(sh, elemStyle);
                    Shape_addCircle(sh, cx, cy, r);
                    if (!svgDocAddShape(doc, sh))
                        Shape_destroy(&sh);
                }
            }
        } else if (svgStrEqSpan(tagName, tagLen, "ellipse")) {
            f32 cx = svgAttrFloat(body, bodyLen, "cx", 0.0f);
            f32 cy = svgAttrFloat(body, bodyLen, "cy", 0.0f);
            f32 rx = svgAttrFloat(body, bodyLen, "rx", 0.0f);
            f32 ry = svgAttrFloat(body, bodyLen, "ry", 0.0f);
            if (rx > 0.0f && ry > 0.0f) {
                Shape sh = Shape();
                if (sh.pointer) {
                    svgApplyStyle(sh, elemStyle);
                    Shape_addEllipse(sh, cx, cy, rx, ry);
                    if (!svgDocAddShape(doc, sh))
                        Shape_destroy(&sh);
                }
            }
        } else if (svgStrEqSpan(tagName, tagLen, "line")) {
            f32 x1 = svgAttrFloat(body, bodyLen, "x1", 0.0f);
            f32 y1 = svgAttrFloat(body, bodyLen, "y1", 0.0f);
            f32 x2 = svgAttrFloat(body, bodyLen, "x2", 0.0f);
            f32 y2 = svgAttrFloat(body, bodyLen, "y2", 0.0f);
            Shape sh = Shape();
            if (sh.pointer) {
                elemStyle.fillNone = true;
                svgApplyStyle(sh, elemStyle);
                Shape_moveTo(sh, x1, y1);
                Shape_lineTo(sh, x2, y2);
                if (!svgDocAddShape(doc, sh))
                    Shape_destroy(&sh);
            }
        } else if (svgStrEqSpan(tagName, tagLen, "polyline") ||
                   svgStrEqSpan(tagName, tagLen, "polygon")) {
            string pts = nullptr;
            bytes ptsLen = 0u;
            if (svgFindAttr(body, bodyLen, "points", &pts, &ptsLen)) {
                Shape sh = Shape();
                if (sh.pointer) {
                    bool closed = svgStrEqSpan(tagName, tagLen, "polygon");
                    svgApplyStyle(sh, elemStyle);
                    svgParsePoints(sh, pts, ptsLen, closed);
                    if (!svgDocAddShape(doc, sh))
                        Shape_destroy(&sh);
                }
            }
        }
    }

    return doc;
}

;;CONSTRUCTOR
SvgDocument Svg_loadFile(string path)
{
    if (!path)
        return SvgDocument_zero();

    FILE *fp = fopen(path, "rb");
    if (!fp)
        return SvgDocument_zero();

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return SvgDocument_zero();
    }
    i64 rawLen = (i64) ftell(fp);
    if (rawLen <= 0 || (u64) rawLen > SVG_MAX_FILE_BYTES) {
        fclose(fp);
        return SvgDocument_zero();
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return SvgDocument_zero();
    }

    bytes fileBytes = (bytes) rawLen;
    utf8 *buf = (utf8*) MemoryArena_alloc(Darling_arena(), 0, fileBytes + 1u);
    if (!buf) {
        fclose(fp);
        return SvgDocument_zero();
    }

    bytes got = (bytes) fread(buf, 1u, fileBytes, fp);
    fclose(fp);
    buf[got] = '\0';

    SvgDocument doc = Svg_parse(buf);
    MemoryArena_free(Darling_arena(), buf);
    return doc;
}

;;DECONSTRUCT
fn Svg_destroy(SvgDocument doc)
{
    if (!doc.pointer)
        return;

    Shape *shapes = SvgDoc_shapesField(doc);
    u32 count = SvgDoc_shapeCountField(doc);
    for (u32 i = 0u; i < count; i++) {
        if (shapes[i].pointer)
        {
            Shape_destroy(&shapes[i]);
        }
    }
    if (shapes)
        MemoryArena_free(Darling_arena(), shapes);

    MemoryArena_free(Darling_arena(), doc.pointer);
}

Rect Svg_viewBox(SvgDocument doc)
{
    if (!doc.pointer)
        return Rect(0.0f, 0.0f, 0.0f, 0.0f);

    if (SvgDoc_hasViewBoxField(doc))
        return SvgDoc_viewBoxField(doc);

    u32 count = SvgDoc_shapeCountField(doc);
    if (count == 0u)
        return Rect(0.0f, 0.0f, 0.0f, 0.0f);

    Shape *shapes = SvgDoc_shapesField(doc);
    Rect merged = Shape_bounds(shapes[0]);
    for (u32 i = 1u; i < count; i++)
        merged = Rect_union(merged, Shape_bounds(shapes[i]));

    return merged;
}

u32 Svg_shapeCount(SvgDocument doc)
{
    return SvgDoc_shapeCountField(doc);
}

Shape Svg_shapeAt(SvgDocument doc, u32 idx)
{
    if (!doc.pointer || idx >= SvgDoc_shapeCountField(doc))
        return Shape_zero();

    Shape *shapes = SvgDoc_shapesField(doc);
    return shapes ? shapes[idx] : Shape_zero();
}

bool Svg_rasterize(SvgDocument doc, Graphics g, ImageArena arena,
                   u32 w, u32 h, GraphicsImage *outImage)
{
    if (!doc.pointer || !g.pointer || !arena.pointer || !outImage || w == 0u || h == 0u)
        return false;

    GraphicsImage img = GraphicsImage(g, arena, w, h, PIXEL_FORMAT_RGBA8_UNORM);
    if (!GraphicsImage_isValid(&img))
        return false;

    ImagePool pool = Graphics_pool(g);
    u8 *dst = (u8*) ImageMemory_map(pool, GraphicsImage_data(&img));
    if (!dst)
        return false;

    u32 stride = GraphicsImage_strideBytes(&img);
    bytes tightBytes = (bytes) w * (bytes) h * 4u;
    u8 *scratch = (u8*) MemoryArena_alloc(Darling_arena(), 0, tightBytes);
    if (!scratch)
        return false;

    memset(scratch, 0, tightBytes);

    Rect vb = Svg_viewBox(doc);
    f32 vbW = vb.width > 1e-4f ? vb.width : (f32) w;
    f32 vbH = vb.height > 1e-4f ? vb.height : (f32) h;
    f32 sx = (f32) w / vbW;
    f32 sy = (f32) h / vbH;
    f32 scale = sx < sy ? sx : sy;
    f32 offX = ((f32) w - vbW * scale) * 0.5f - vb.x * scale;
    f32 offY = ((f32) h - vbH * scale) * 0.5f - vb.y * scale;

    u32 count = SvgDoc_shapeCountField(doc);
    Shape *shapes = SvgDoc_shapesField(doc);
    for (u32 i = 0u; i < count; i++) {
        if (shapes[i].pointer)
            Shape_rasterize(shapes[i], scratch, w, h, scale, scale, offX, offY);
    }

    bytes rowBytes = (bytes) w * 4u;
    for (u32 row = 0u; row < h; row++)
        memcpy(dst + (bytes) row * (bytes) stride, scratch + (bytes) row * rowBytes, rowBytes);

    MemoryArena_free(Darling_arena(), scratch);
    *outImage = img;
    return true;
}
