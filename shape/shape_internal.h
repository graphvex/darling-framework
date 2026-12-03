#ifndef DARLING_SHAPE_SHAPE_INTERNAL_H
#define DARLING_SHAPE_SHAPE_INTERNAL_H

/**
 * darling/shape/shape_internal.h -- internal storage for Shape path commands
 * and flattened scanline rasterizer buffers.
 */

#include "vex.h"
#include "shape/shape.h"

;;CLASSNAME("ShapeCmdKind")

/**
 * Path command discriminant inside a retained Shape command stream.
 */
typedef enum ShapeCmdKind {
    SHAPE_CMD_MOVE  = 0,
    SHAPE_CMD_LINE  = 1,
    SHAPE_CMD_QUAD  = 2,
    SHAPE_CMD_CUBIC = 3,
    SHAPE_CMD_ARC   = 4,
    SHAPE_CMD_CLOSE = 5
} ShapeCmdKind;

/**
 * Single retained vector path command.
 *
 * ShapeCmdKind kind - command verb
 * f32 x0            - first X / rx / cx / c1x
 * f32 y0            - first Y / ry / cy / c1y
 * f32 x1            - second X / xAxisRotDeg / c2x
 * f32 y1            - second Y / packed arc flags / c2y
 * f32 x2            - endpoint X
 * f32 y2            - endpoint Y
 * u32 _pad          - 32-byte alignment padding
 */
typedef struct ShapeCmd {
    ShapeCmdKind kind;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    f32 x2;
    f32 y2;
    u32 _pad;
} ShapeCmd;

_Static_assert(sizeof(ShapeCmd) == 32, "ShapeCmd obeys 32-byte floor");

/**
 * 2D point in flattened polyline storage.
 *
 * f32 x - horizontal coordinate
 * f32 y - vertical coordinate
 */
typedef struct ShapePt {
    f32 x;
    f32 y;
} ShapePt;

/**
 * Flattened subpath slice into a ShapePt buffer.
 *
 * u32 start   - starting point index
 * u32 count   - number of vertices in subpath
 * bool closed - true if subpath was explicitly closed
 */
typedef struct ShapeSubpath {
    u32 start;
    u32 count;
    bool closed;
} ShapeSubpath;

/**
 * Scanline edge crossing record for polygon fill rasterization.
 *
 * f32 x   - horizontal intersection coordinate
 * i32 dir - winding direction (+1 or -1)
 */
typedef struct ShapeCrossing {
    f32 x;
    i32 dir;
} ShapeCrossing;

/**
 * Temporary arena-allocated flattened polyline context used during Shape_bounds
 * and Shape_rasterize.
 *
 * ShapePt *pts       - flattened vertex array
 * u32 ptCount        - active vertex count
 * u32 ptCap          - allocated vertex capacity
 * ShapeSubpath *subs - subpath slice array
 * u32 subCount       - active subpath count
 * u32 subCap         - allocated subpath capacity
 */
typedef struct ShapeFlatCtx {
    ShapePt *pts;
    u32 ptCount;
    u32 ptCap;
    ShapeSubpath *subs;
    u32 subCount;
    u32 subCap;
} ShapeFlatCtx;

/**
 * Retained 2D vector Shape storage.
 *
 * ShapeCmd *cmds            - arena-owned path command array
 * u32 cmdCount              - active command count
 * u32 cmdCap                - allocated command capacity
 * ShapeFillRule fillRule    - winding rule (NONZERO or EVENODD)
 * u32 fillRGBA              - solid fill color (packed 0xRRGGBBAA)
 * Gradient fillGradient     - optional fill gradient
 * bool hasFill              - true when fill is enabled
 * bool hasFillGradient      - true when fillGradient is active
 * u32 strokeRGBA            - solid stroke color (packed 0xRRGGBBAA)
 * Gradient strokeGradient   - optional stroke gradient
 * f32 strokeWidth           - stroke thickness in local path units
 * bool hasStroke            - true when stroke is enabled
 * bool hasStrokeGradient    - true when strokeGradient is active
 * f32 opacity               - overall shape opacity in [0.0, 1.0]
 * f32 curX                  - current pen X for relative/arc continuity
 * f32 curY                  - current pen Y for relative/arc continuity
 * f32 startX                - subpath start X for close
 * f32 startY                - subpath start Y for close
 * bool hasCurrent           - true after initial moveTo
 */
struct ShapeData {
    ShapeCmd *cmds;
    u32 cmdCount;
    u32 cmdCap;
    ShapeFillRule fillRule;
    u32 fillRGBA;
    Gradient fillGradient;
    bool hasFill;
    bool hasFillGradient;
    u32 strokeRGBA;
    Gradient strokeGradient;
    f32 strokeWidth;
    bool hasStroke;
    bool hasStrokeGradient;
    f32 opacity;
    f32 curX;
    f32 curY;
    f32 startX;
    f32 startY;
    bool hasCurrent;
};

#define SVG_MAX_GRADIENTS 32u
#define SVG_GRAD_ID_CAP   64u
#define SVG_MAX_STYLE_DEPTH 16u

/**
 * Named gradient definition parsed from SVG <defs>.
 *
 * utf8 id[]     - gradient id attribute
 * Gradient grad - compiled Gradient descriptor
 */
typedef struct SvgGradDef {
    utf8 id[SVG_GRAD_ID_CAP];
    Gradient grad;
} SvgGradDef;

/**
 * Inheritable SVG group/element style state.
 *
 * bool hasFill        - fill explicitly set or default
 * bool fillNone       - fill="none"
 * u32 fillRGBA        - solid fill color
 * bool hasFillGrad    - fill references a gradient
 * Gradient fillGrad   - fill gradient
 * bool hasStroke      - stroke explicitly set
 * bool strokeNone     - stroke="none"
 * u32 strokeRGBA      - solid stroke color
 * bool hasStrokeGrad  - stroke references a gradient
 * Gradient strokeGrad - stroke gradient
 * f32 strokeWidth     - stroke-width
 * f32 opacity         - element/group opacity
 * ShapeFillRule fillRule - fill-rule
 */
typedef struct SvgStyle {
    bool hasFill;
    bool fillNone;
    u32 fillRGBA;
    bool hasFillGrad;
    Gradient fillGrad;
    bool hasStroke;
    bool strokeNone;
    u32 strokeRGBA;
    bool hasStrokeGrad;
    Gradient strokeGrad;
    f32 strokeWidth;
    f32 opacity;
    ShapeFillRule fillRule;
} SvgStyle;

/**
 * Parsed SVG document owning retained Shapes and gradient definitions.
 *
 * Rect viewBox             - parsed viewBox (or width/height fallback)
 * bool hasViewBox          - true if viewBox or dimensions were parsed
 * Shape *shapes           - arena-owned array of Shape pointers
 * u32 shapeCount           - active shape count
 * u32 shapeCap             - allocated shape pointer capacity
 * SvgGradDef gradients[]   - parsed <defs> gradients
 * u32 gradCount            - active gradient count
 */
struct SvgDocumentData {
    Rect viewBox;
    bool hasViewBox;
    Shape *shapes;
    u32 shapeCount;
    u32 shapeCap;
    SvgGradDef gradients[SVG_MAX_GRADIENTS];
    u32 gradCount;
};

#endif
