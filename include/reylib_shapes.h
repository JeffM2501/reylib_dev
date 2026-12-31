#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"

// 2d shapes. Plain rectangles are in reylib_drawing.h.
//
//  - Angles are in degrees. 0 points right and they go clockwise.
//  - Outlines are drawn inside the edge of the shape. Lines and splines are centered on their points.
//  - Curves get as many segments as they need for their size on the screen, including the zoom of the camera.
//  - Points can be in any order, clockwise or counter-clockwise.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    RL_API void rlDrawPixel(RLPoint2F position, RLColor color);

    // Lines

    RL_API void rlDrawLine(RLPoint2F start, RLPoint2F end, float thickness, RLColor color);
    RL_API void rlDrawLineDashed(RLPoint2F start, RLPoint2F end, float thickness, float dashLength, float gapLength, RLColor color);

    // Connected lines with joined corners, very sharp corners are cut off. Closed also connects the last point to the first.
    RL_API void rlDrawLineStrip(const RLPoint2F* points, uint32_t pointCount, bool closed, float thickness, RLColor color);

    // Triangles

    RL_API void rlDrawTriangle(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor color);
    RL_API void rlDrawTriangleGradient(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor colorA, RLColor colorB, RLColor colorC);
    RL_API void rlDrawTriangleOutline(RLPoint2F a, RLPoint2F b, RLPoint2F c, float thickness, RLColor color);

    // Every triangle uses the first point
    RL_API void rlDrawTriangleFan(const RLPoint2F* points, uint32_t pointCount, RLColor color);

    // Every triangle uses the last two points of the one before
    RL_API void rlDrawTriangleStrip(const RLPoint2F* points, uint32_t pointCount, RLColor color);

    // Rectangles

    RL_API void rlDrawRectangleOutline(RLRectangle2F rectangle, float thickness, RLColor color);

    // Center is the point to rotate around, relative to the upper left corner, the same as for textures
    RL_API void rlDrawRectangleRotated(RLRectangle2F rectangle, float rotation, RLPoint2F center, RLColor color);

    RL_API void rlDrawRectangleGradient(RLRectangle2F rectangle, RLColor topLeft, RLColor topRight, RLColor bottomRight, RLColor bottomLeft);

    // The radius of the corners is limited to half of the shorter side
    RL_API void rlDrawRectangleRounded(RLRectangle2F rectangle, float radius, RLColor color);
    RL_API void rlDrawRectangleRoundedOutline(RLRectangle2F rectangle, float radius, float thickness, RLColor color);

    // Circles

    RL_API void rlDrawCircle(RLPoint2F center, float radius, RLColor color);
    RL_API void rlDrawCircleGradient(RLPoint2F center, float radius, RLColor inner, RLColor outer);
    RL_API void rlDrawCircleOutline(RLPoint2F center, float radius, float thickness, RLColor color);

    // A slice of a circle
    RL_API void rlDrawCircleSector(RLPoint2F center, float radius, float startAngle, float endAngle, RLColor color);
    RL_API void rlDrawCircleSectorOutline(RLPoint2F center, float radius, float startAngle, float endAngle, float thickness, RLColor color);

    RL_API void rlDrawEllipse(RLPoint2F center, RLVector2F radius, RLColor color);
    RL_API void rlDrawEllipseOutline(RLPoint2F center, RLVector2F radius, float thickness, RLColor color);

    // Use 0 and 360 for the whole ring
    RL_API void rlDrawRing(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, RLColor color);
    RL_API void rlDrawRingOutline(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, float thickness, RLColor color);

    // Polygons with equal sides. The first corner points right, rotation turns it clockwise.

    RL_API void rlDrawPolygon(RLPoint2F center, uint32_t sides, float radius, float rotation, RLColor color);
    RL_API void rlDrawPolygonOutline(RLPoint2F center, uint32_t sides, float radius, float rotation, float thickness, RLColor color);

    // Splines. For straight lines use rlDrawLineStrip.

    // Smooth curves that need at least 4 points. Basis does not touch the points,
    // CatmullRom goes through all but the first and the last.
    RL_API void rlDrawSplineBasis(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);
    RL_API void rlDrawSplineCatmullRom(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

    // Points on the curve with one control point between them: point, control, point, control, point...
    RL_API void rlDrawSplineBezierQuadratic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

    // Points on the curve with two control points between them: point, control, control, point...
    RL_API void rlDrawSplineBezierCubic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

    // The position on one segment of a spline, amount goes from 0 to 1

    RL_API RLPoint2F rlGetSplinePointBasis(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount);
    RL_API RLPoint2F rlGetSplinePointCatmullRom(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount);
    RL_API RLPoint2F rlGetSplinePointBezierQuadratic(RLPoint2F start, RLPoint2F control, RLPoint2F end, float amount);
    RL_API RLPoint2F rlGetSplinePointBezierCubic(RLPoint2F start, RLPoint2F startControl, RLPoint2F endControl, RLPoint2F end, float amount);

#if defined(__cplusplus)
}
#endif
