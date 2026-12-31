#include "reylib_shapes.h"
#include "reylib_drawing.h"
#include "reylib_gpu.h"
#include "reylib_math.h"
#include "reylib_memory.h"

// Shapes are made of triangles that share their edges but do not overlap, so that transparent colors stay even.
// Only a line that bends more tightly than its own thickness covers itself.

static void DrawColorTriangle(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor colorA, RLColor colorB, RLColor colorC)
{
    static const uint32_t indices[3] = { 0, 1, 2 };
    const RLGpuVertex vertices[3] =
    {
        { a.X, a.Y, 0, 0, 0, colorA, { 0 } },
        { b.X, b.Y, 0, 0, 0, colorB, { 0 } },
        { c.X, c.Y, 0, 0, 0, colorC, { 0 } }
    };

    rlGpuDrawTriangles(NULL, vertices, 3, indices, 3);
}

static void DrawColorQuad(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, RLColor color)
{
    const RLGpuVertex corners[4] =
    {
        { a.X, a.Y, 0, 0, 0, color, { 0 } },
        { b.X, b.Y, 0, 0, 0, color, { 0 } },
        { c.X, c.Y, 0, 0, 0, color, { 0 } },
        { d.X, d.Y, 0, 0, 0, color, { 0 } }
    };

    rlGpuDrawQuad(corners);
}

//----------------------------------------------------------------------------------
// Arcs
//----------------------------------------------------------------------------------

// Part of an ellipse, with angles in radians
typedef struct Arc
{
    RLPoint2F Center;
    RLVector2F Radius;
    float Start;
    float End;
}Arc;

static Arc MakeArc(RLPoint2F center, float radius, float start, float end)
{
    return (Arc){ center, { radius, radius }, start, end };
}

static RLPoint2F GetArcPoint(const Arc* arc, uint32_t index, uint32_t segments)
{
    float angle = index == segments ? arc->End : arc->Start + (arc->End - arc->Start) * index / segments;
    return (RLPoint2F){ arc->Center.X + cosf(angle) * arc->Radius.X, arc->Center.Y + sinf(angle) * arc->Radius.Y };
}

// Enough segments to stay within a tenth of a pixel of the real curve
static uint32_t GetSegmentCount(float radius, float sweep)
{
    radius *= rlGpuGetTransformScale();

    float step = radius > 1 ? 2.0f * acosf(1.0f - 0.1f / radius) : RL_PI / 4;
    float segments = ceilf(fabsf(sweep) / step);
    return (uint32_t)rlClamp(segments, 1, 1024);
}

static void DrawArcFan(const Arc* arc, uint32_t segments, RLColor inner, RLColor outer)
{
    RLPoint2F previous = GetArcPoint(arc, 0, segments);
    for (uint32_t i = 1; i <= segments; i++)
    {
        RLPoint2F next = GetArcPoint(arc, i, segments);
        DrawColorTriangle(arc->Center, previous, next, inner, outer, outer);
        previous = next;
    }
}

// Fills the area between two arcs
static void DrawArcBand(const Arc* a, const Arc* b, uint32_t segments, RLColor color)
{
    RLPoint2F previousA = GetArcPoint(a, 0, segments);
    RLPoint2F previousB = GetArcPoint(b, 0, segments);
    for (uint32_t i = 1; i <= segments; i++)
    {
        RLPoint2F nextA = GetArcPoint(a, i, segments);
        RLPoint2F nextB = GetArcPoint(b, i, segments);
        DrawColorQuad(previousA, nextA, nextB, previousB, color);
        previousA = nextA;
        previousB = nextB;
    }
}

// Puts the angles in order and turns them into radians. Returns false if there is nothing between them.
static bool GetSweep(float startAngle, float endAngle, float* start, float* end, bool* isWhole)
{
    if (endAngle < startAngle)
    {
        float temp = startAngle;
        startAngle = endAngle;
        endAngle = temp;
    }

    *isWhole = endAngle - startAngle >= 360;
    if (*isWhole)
        endAngle = startAngle + 360;

    *start = startAngle * RL_DEG2RAD;
    *end = endAngle * RL_DEG2RAD;
    return *end > *start;
}

//----------------------------------------------------------------------------------
// Lines
//----------------------------------------------------------------------------------

void rlDrawPixel(RLPoint2F position, RLColor color)
{
    rlDrawRectangle((RLRectangle2F){ position.X, position.Y, 1, 1 }, color);
}

void rlDrawLine(RLPoint2F start, RLPoint2F end, float thickness, RLColor color)
{
    RLVector2F direction = rlVector2FNormalize(rlVector2FSubtract(end, start));
    RLVector2F side = { -direction.Y * thickness * 0.5f, direction.X * thickness * 0.5f };

    if (thickness <= 0 || (side.X == 0 && side.Y == 0))
        return;

    DrawColorQuad(rlVector2FAdd(start, side), rlVector2FAdd(end, side), rlVector2FSubtract(end, side), rlVector2FSubtract(start, side), color);
}

void rlDrawLineDashed(RLPoint2F start, RLPoint2F end, float thickness, float dashLength, float gapLength, RLColor color)
{
    float length = rlVector2FDistance(start, end);
    float period = dashLength + gapLength;

    if (dashLength <= 0 || length == 0)
        return;

    // Without gaps, or with more dashes than anyone could see
    if (gapLength <= 0 || length / period > 100000)
    {
        rlDrawLine(start, end, thickness, color);
        return;
    }

    uint32_t dashes = (uint32_t)ceilf(length / period);
    for (uint32_t i = 0; i < dashes; i++)
    {
        float dashStart = i * period;
        float dashEnd = fminf(dashStart + dashLength, length);
        rlDrawLine(rlVector2FLerp(start, end, dashStart / length), rlVector2FLerp(start, end, dashEnd / length), thickness, color);
    }
}

// Where the edges of a line strip are at one of its points.
// Left is the side the normals point to. The line before ends in End, the line after begins at Begin.
typedef struct LineJoint
{
    RLPoint2F EndLeft, EndRight;
    RLPoint2F BeginLeft, BeginRight;
}LineJoint;

static RLVector2F GetNormal(RLPoint2F from, RLPoint2F to)
{
    RLVector2F direction = rlVector2FNormalize(rlVector2FSubtract(to, from));
    return (RLVector2F){ -direction.Y, direction.X };
}

static LineJoint MakeLineJoint(RLPoint2F before, RLPoint2F point, RLPoint2F after, float halfThickness, RLColor color)
{
    RLVector2F normalBefore = GetNormal(before, point);
    RLVector2F normalAfter = GetNormal(point, after);
    RLVector2F sideBefore = rlVector2FScale(normalBefore, halfThickness);
    RLVector2F sideAfter = rlVector2FScale(normalAfter, halfThickness);

    LineJoint joint =
    {
        rlVector2FAdd(point, sideBefore), rlVector2FSubtract(point, sideBefore),
        rlVector2FAdd(point, sideAfter), rlVector2FSubtract(point, sideAfter)
    };

    // The point where the edges of both lines meet is this far to the side
    float cosine = rlVector2FDot(normalBefore, normalAfter);
    RLVector2F miter = { 0, 0 };
    if (cosine > -0.999f)
        miter = rlVector2FScale(rlVector2FAdd(sideBefore, sideAfter), 1.0f / (1.0f + cosine));

    bool turnsLeft = rlVector2FCross(normalBefore, normalAfter) > 0;

    // On the inside they meet unless one of the lines is too short
    float shortest = fminf(rlVector2FDistanceSqr(before, point), rlVector2FDistanceSqr(point, after));
    bool meetsInside = cosine > -0.999f && rlVector2FLengthSqr(miter) - halfThickness * halfThickness <= shortest;
    RLPoint2F inside = point;
    if (meetsInside)
    {
        inside = turnsLeft ? rlVector2FAdd(point, miter) : rlVector2FSubtract(point, miter);
        if (turnsLeft)
            joint.EndLeft = joint.BeginLeft = inside;
        else
            joint.EndRight = joint.BeginRight = inside;
    }

    // On the outside the corner of a sharp turn would stick out far, so it is cut off with a triangle
    if (cosine > -0.5f)
    {
        if (turnsLeft)
            joint.EndRight = joint.BeginRight = rlVector2FSubtract(point, miter);
        else
            joint.EndLeft = joint.BeginLeft = rlVector2FAdd(point, miter);
    }
    else if (turnsLeft)
        DrawColorTriangle(inside, joint.EndRight, joint.BeginRight, color, color, color);
    else
        DrawColorTriangle(inside, joint.EndLeft, joint.BeginLeft, color, color, color);

    return joint;
}

// The points must not repeat right after each other
static void DrawJoinedLines(const RLPoint2F* points, uint32_t count, bool closed, float thickness, RLColor color)
{
    if (count == 2)
        closed = false;

    float half = thickness * 0.5f;
    LineJoint first;

    if (closed)
        first = MakeLineJoint(points[count - 1], points[0], points[1], half, color);
    else
    {
        RLVector2F side = rlVector2FScale(GetNormal(points[0], points[1]), half);
        first.BeginLeft = rlVector2FAdd(points[0], side);
        first.BeginRight = rlVector2FSubtract(points[0], side);
        first.EndLeft = first.BeginLeft;
        first.EndRight = first.BeginRight;
    }

    LineJoint previous = first;
    uint32_t lines = closed ? count : count - 1;
    for (uint32_t i = 1; i <= lines; i++)
    {
        LineJoint next = first;
        if (i < count - 1 || (closed && i < count))
            next = MakeLineJoint(points[i - 1], points[i], points[(i + 1) % count], half, color);
        else if (!closed)
        {
            RLVector2F side = rlVector2FScale(GetNormal(points[i - 1], points[i]), half);
            next.EndLeft = rlVector2FAdd(points[i], side);
            next.EndRight = rlVector2FSubtract(points[i], side);
        }

        DrawColorQuad(previous.BeginLeft, next.EndLeft, next.EndRight, previous.BeginRight, color);
        previous = next;
    }
}

void rlDrawLineStrip(const RLPoint2F* points, uint32_t pointCount, bool closed, float thickness, RLColor color)
{
    if (!points || pointCount < 2 || thickness <= 0)
        return;

    // Repeated points have no direction to draw a corner with
    RLPoint2F* unique = (RLPoint2F*)rlMemAlloc(pointCount * sizeof(RLPoint2F));
    if (!unique)
        return;

    uint32_t count = 0;
    for (uint32_t i = 0; i < pointCount; i++)
    {
        if (count == 0 || points[i].X != unique[count - 1].X || points[i].Y != unique[count - 1].Y)
            unique[count++] = points[i];
    }

    while (closed && count > 1 && unique[count - 1].X == unique[0].X && unique[count - 1].Y == unique[0].Y)
        count--;

    if (count >= 2)
        DrawJoinedLines(unique, count, closed, thickness, color);

    rlMemFree(unique);
}

//----------------------------------------------------------------------------------
// Triangles
//----------------------------------------------------------------------------------

void rlDrawTriangle(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor color)
{
    DrawColorTriangle(a, b, c, color, color, color);
}

void rlDrawTriangleGradient(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor colorA, RLColor colorB, RLColor colorC)
{
    DrawColorTriangle(a, b, c, colorA, colorB, colorC);
}

void rlDrawTriangleOutline(RLPoint2F a, RLPoint2F b, RLPoint2F c, float thickness, RLColor color)
{
    if (thickness <= 0)
        return;

    float lengthA = rlVector2FDistance(b, c);
    float lengthB = rlVector2FDistance(c, a);
    float lengthC = rlVector2FDistance(a, b);
    float around = lengthA + lengthB + lengthC;
    float area = fabsf(rlVector2FCross(rlVector2FSubtract(b, a), rlVector2FSubtract(c, a)));

    // The largest circle that fits touches all sides, so this is how thick the outline can get
    float radius = around > 0 ? area / around : 0;
    if (thickness >= radius)
    {
        rlDrawTriangle(a, b, c, color);
        return;
    }

    RLPoint2F center =
    {
        (a.X * lengthA + b.X * lengthB + c.X * lengthC) / around,
        (a.Y * lengthA + b.Y * lengthB + c.Y * lengthC) / around
    };

    // Shrinking towards the center of that circle moves all sides by the same distance
    RLPoint2F innerA = rlVector2FLerp(a, center, thickness / radius);
    RLPoint2F innerB = rlVector2FLerp(b, center, thickness / radius);
    RLPoint2F innerC = rlVector2FLerp(c, center, thickness / radius);

    DrawColorQuad(a, b, innerB, innerA, color);
    DrawColorQuad(b, c, innerC, innerB, color);
    DrawColorQuad(c, a, innerA, innerC, color);
}

void rlDrawTriangleFan(const RLPoint2F* points, uint32_t pointCount, RLColor color)
{
    for (uint32_t i = 2; points && i < pointCount; i++)
        rlDrawTriangle(points[0], points[i - 1], points[i], color);
}

void rlDrawTriangleStrip(const RLPoint2F* points, uint32_t pointCount, RLColor color)
{
    for (uint32_t i = 2; points && i < pointCount; i++)
        rlDrawTriangle(points[i - 2], points[i - 1], points[i], color);
}

//----------------------------------------------------------------------------------
// Rectangles
//----------------------------------------------------------------------------------

static RLRectangle2F WithPositiveSize(RLRectangle2F rectangle)
{
    if (rectangle.Width < 0)
    {
        rectangle.X += rectangle.Width;
        rectangle.Width = -rectangle.Width;
    }

    if (rectangle.Height < 0)
    {
        rectangle.Y += rectangle.Height;
        rectangle.Height = -rectangle.Height;
    }

    return rectangle;
}

void rlDrawRectangleOutline(RLRectangle2F rectangle, float thickness, RLColor color)
{
    if (thickness <= 0)
        return;

    rectangle = WithPositiveSize(rectangle);
    if (thickness * 2 >= fminf(rectangle.Width, rectangle.Height))
    {
        rlDrawRectangle(rectangle, color);
        return;
    }

    float innerHeight = rectangle.Height - thickness * 2;
    rlDrawRectangle((RLRectangle2F){ rectangle.X, rectangle.Y, rectangle.Width, thickness }, color);
    rlDrawRectangle((RLRectangle2F){ rectangle.X, rectangle.Y + rectangle.Height - thickness, rectangle.Width, thickness }, color);
    rlDrawRectangle((RLRectangle2F){ rectangle.X, rectangle.Y + thickness, thickness, innerHeight }, color);
    rlDrawRectangle((RLRectangle2F){ rectangle.X + rectangle.Width - thickness, rectangle.Y + thickness, thickness, innerHeight }, color);
}

void rlDrawRectangleRotated(RLRectangle2F rectangle, float rotation, RLPoint2F center, RLColor color)
{
    RLPoint2F corners[4] = { { 0, 0 }, { rectangle.Width, 0 }, { rectangle.Width, rectangle.Height }, { 0, rectangle.Height } };
    RLPoint2F pivot = { rectangle.X + center.X, rectangle.Y + center.Y };

    for (int i = 0; i < 4; i++)
        corners[i] = rlVector2FAdd(pivot, rlVector2FRotate(rlVector2FSubtract(corners[i], center), rotation * RL_DEG2RAD));

    DrawColorQuad(corners[0], corners[1], corners[2], corners[3], color);
}

void rlDrawRectangleGradient(RLRectangle2F rectangle, RLColor topLeft, RLColor topRight, RLColor bottomRight, RLColor bottomLeft)
{
    float right = rectangle.X + rectangle.Width;
    float bottom = rectangle.Y + rectangle.Height;

    const RLGpuVertex corners[4] =
    {
        { rectangle.X, rectangle.Y, 0, 0, 0, topLeft, { 0 } },
        { right, rectangle.Y, 0, 0, 0, topRight, { 0 } },
        { right, bottom, 0, 0, 0, bottomRight, { 0 } },
        { rectangle.X, bottom, 0, 0, 0, bottomLeft, { 0 } }
    };

    rlGpuDrawQuad(corners);
}

// One corner of a rounded rectangle, counted clockwise from the bottom right.
// Inset is the distance to the edge of the rectangle, the radius shrinks with it.
static Arc GetCornerArc(const RLRectangle2F* rectangle, float radius, float inset, int corner)
{
    float distance = fmaxf(radius, inset);
    bool isLeft = corner == 1 || corner == 2;
    bool isTop = corner >= 2;

    RLPoint2F center =
    {
        isLeft ? rectangle->X + distance : rectangle->X + rectangle->Width - distance,
        isTop ? rectangle->Y + distance : rectangle->Y + rectangle->Height - distance
    };

    return MakeArc(center, fmaxf(radius - inset, 0), corner * RL_PI / 2, (corner + 1) * RL_PI / 2);
}

void rlDrawRectangleRounded(RLRectangle2F rectangle, float radius, RLColor color)
{
    rectangle = WithPositiveSize(rectangle);
    radius = fminf(radius, fminf(rectangle.Width, rectangle.Height) * 0.5f);

    if (radius <= 0)
    {
        rlDrawRectangle(rectangle, color);
        return;
    }

    RLPoint2F center = { rectangle.X + rectangle.Width * 0.5f, rectangle.Y + rectangle.Height * 0.5f };
    uint32_t segments = GetSegmentCount(radius, RL_PI / 2);

    Arc last = GetCornerArc(&rectangle, radius, 0, 3);
    RLPoint2F previous = GetArcPoint(&last, segments, segments);
    for (int corner = 0; corner < 4; corner++)
    {
        Arc arc = GetCornerArc(&rectangle, radius, 0, corner);
        for (uint32_t i = 0; i <= segments; i++)
        {
            RLPoint2F next = GetArcPoint(&arc, i, segments);
            rlDrawTriangle(center, previous, next, color);
            previous = next;
        }
    }
}

void rlDrawRectangleRoundedOutline(RLRectangle2F rectangle, float radius, float thickness, RLColor color)
{
    if (thickness <= 0)
        return;

    rectangle = WithPositiveSize(rectangle);
    float shortest = fminf(rectangle.Width, rectangle.Height);
    radius = fminf(radius, shortest * 0.5f);

    if (radius <= 0)
    {
        rlDrawRectangleOutline(rectangle, thickness, color);
        return;
    }

    if (thickness * 2 >= shortest)
    {
        rlDrawRectangleRounded(rectangle, radius, color);
        return;
    }

    uint32_t segments = GetSegmentCount(radius, RL_PI / 2);

    Arc outer = GetCornerArc(&rectangle, radius, 0, 3);
    Arc inner = GetCornerArc(&rectangle, radius, thickness, 3);
    for (int corner = 0; corner < 4; corner++)
    {
        Arc nextOuter = GetCornerArc(&rectangle, radius, 0, corner);
        Arc nextInner = GetCornerArc(&rectangle, radius, thickness, corner);

        // The straight side before the corner, then the corner itself
        DrawColorQuad(GetArcPoint(&outer, segments, segments), GetArcPoint(&nextOuter, 0, segments),
            GetArcPoint(&nextInner, 0, segments), GetArcPoint(&inner, segments, segments), color);
        DrawArcBand(&nextOuter, &nextInner, segments, color);

        outer = nextOuter;
        inner = nextInner;
    }
}

//----------------------------------------------------------------------------------
// Circles
//----------------------------------------------------------------------------------

void rlDrawCircle(RLPoint2F center, float radius, RLColor color)
{
    rlDrawCircleGradient(center, radius, color, color);
}

void rlDrawCircleGradient(RLPoint2F center, float radius, RLColor inner, RLColor outer)
{
    if (radius <= 0)
        return;

    Arc arc = MakeArc(center, radius, 0, RL_PI * 2);
    DrawArcFan(&arc, GetSegmentCount(radius, RL_PI * 2), inner, outer);
}

void rlDrawCircleOutline(RLPoint2F center, float radius, float thickness, RLColor color)
{
    rlDrawEllipseOutline(center, (RLVector2F){ radius, radius }, thickness, color);
}

void rlDrawCircleSector(RLPoint2F center, float radius, float startAngle, float endAngle, RLColor color)
{
    float start, end;
    bool isWhole;
    if (radius <= 0 || !GetSweep(startAngle, endAngle, &start, &end, &isWhole))
        return;

    Arc arc = MakeArc(center, radius, start, end);
    DrawArcFan(&arc, GetSegmentCount(radius, end - start), color, color);
}

void rlDrawCircleSectorOutline(RLPoint2F center, float radius, float startAngle, float endAngle, float thickness, RLColor color)
{
    float start, end;
    bool isWhole;
    if (radius <= 0 || thickness <= 0 || !GetSweep(startAngle, endAngle, &start, &end, &isWhole))
        return;

    if (isWhole)
    {
        rlDrawCircleOutline(center, radius, thickness, color);
        return;
    }

    // How far the straight edges move the ends of the inner arc
    float halfSweep = (end - start) * 0.5f;
    float innerRadius = radius - thickness;
    float inset = innerRadius > thickness ? asinf(thickness / innerRadius) : RL_PI;
    if (inset >= halfSweep)
    {
        rlDrawCircleSector(center, radius, startAngle, endAngle, color);
        return;
    }

    uint32_t segments = GetSegmentCount(radius, end - start);
    Arc outer = MakeArc(center, radius, start, end);
    Arc inner = MakeArc(center, innerRadius, start + inset, end - inset);
    DrawArcBand(&outer, &inner, segments, color);

    // Where the inner edges meet near the center
    RLPoint2F startCorner, endCorner;
    if (halfSweep < RL_PI * 2 / 3)
    {
        RLVector2F middle = { cosf(start + halfSweep), sinf(start + halfSweep) };
        startCorner = rlVector2FAdd(center, rlVector2FScale(middle, thickness / sinf(halfSweep)));
        endCorner = startCorner;
    }
    else
    {
        // That would be far away if the sector is almost a whole circle, so the corner is cut off
        startCorner = (RLPoint2F){ center.X - sinf(start) * thickness, center.Y + cosf(start) * thickness };
        endCorner = (RLPoint2F){ center.X + sinf(end) * thickness, center.Y - cosf(end) * thickness };
        rlDrawTriangle(center, startCorner, endCorner, color);
    }

    DrawColorQuad(center, GetArcPoint(&outer, 0, segments), GetArcPoint(&inner, 0, segments), startCorner, color);
    DrawColorQuad(center, GetArcPoint(&outer, segments, segments), GetArcPoint(&inner, segments, segments), endCorner, color);
}

void rlDrawEllipse(RLPoint2F center, RLVector2F radius, RLColor color)
{
    if (radius.X <= 0 || radius.Y <= 0)
        return;

    Arc arc = { center, radius, 0, RL_PI * 2 };
    DrawArcFan(&arc, GetSegmentCount(fmaxf(radius.X, radius.Y), RL_PI * 2), color, color);
}

void rlDrawEllipseOutline(RLPoint2F center, RLVector2F radius, float thickness, RLColor color)
{
    if (thickness <= 0 || radius.X <= 0 || radius.Y <= 0)
        return;

    if (thickness >= radius.X || thickness >= radius.Y)
    {
        rlDrawEllipse(center, radius, color);
        return;
    }

    Arc outer = { center, radius, 0, RL_PI * 2 };
    Arc inner = { center, { radius.X - thickness, radius.Y - thickness }, 0, RL_PI * 2 };
    DrawArcBand(&outer, &inner, GetSegmentCount(fmaxf(radius.X, radius.Y), RL_PI * 2), color);
}

void rlDrawRing(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, RLColor color)
{
    if (innerRadius <= 0)
    {
        rlDrawCircleSector(center, outerRadius, startAngle, endAngle, color);
        return;
    }

    float start, end;
    bool isWhole;
    if (outerRadius <= innerRadius || !GetSweep(startAngle, endAngle, &start, &end, &isWhole))
        return;

    Arc outer = MakeArc(center, outerRadius, start, end);
    Arc inner = MakeArc(center, innerRadius, start, end);
    DrawArcBand(&outer, &inner, GetSegmentCount(outerRadius, end - start), color);
}

void rlDrawRingOutline(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, float thickness, RLColor color)
{
    if (innerRadius <= 0)
    {
        rlDrawCircleSectorOutline(center, outerRadius, startAngle, endAngle, thickness, color);
        return;
    }

    float start, end;
    bool isWhole;
    if (thickness <= 0 || outerRadius <= innerRadius || !GetSweep(startAngle, endAngle, &start, &end, &isWhole))
        return;

    // The outline has an outer and an inner band. These are the edges of the hole between them.
    float holeOuter = outerRadius - thickness;
    float holeInner = innerRadius + thickness;
    float insetOuter = 0;
    float insetInner = 0;

    if (!isWhole)
    {
        // How far the straight ends move the ends of the hole
        insetOuter = holeOuter > thickness ? asinf(thickness / holeOuter) : RL_PI;
        insetInner = asinf(thickness / holeInner);
    }

    if (holeInner >= holeOuter || fmaxf(insetInner, insetOuter) * 2 >= end - start)
    {
        rlDrawRing(center, innerRadius, outerRadius, startAngle, endAngle, color);
        return;
    }

    uint32_t segments = GetSegmentCount(outerRadius, end - start);
    Arc outer = MakeArc(center, outerRadius, start, end);
    Arc outerEdge = MakeArc(center, holeOuter, start + insetOuter, end - insetOuter);
    Arc innerEdge = MakeArc(center, holeInner, start + insetInner, end - insetInner);
    Arc inner = MakeArc(center, innerRadius, start, end);

    DrawArcBand(&outer, &outerEdge, segments, color);
    DrawArcBand(&innerEdge, &inner, segments, color);

    for (uint32_t i = 0; !isWhole && i <= segments; i += segments)
        DrawColorQuad(GetArcPoint(&outer, i, segments), GetArcPoint(&outerEdge, i, segments), GetArcPoint(&innerEdge, i, segments), GetArcPoint(&inner, i, segments), color);
}

//----------------------------------------------------------------------------------
// Polygons
//----------------------------------------------------------------------------------

void rlDrawPolygon(RLPoint2F center, uint32_t sides, float radius, float rotation, RLColor color)
{
    if (sides < 3 || radius <= 0)
        return;

    Arc arc = MakeArc(center, radius, rotation * RL_DEG2RAD, rotation * RL_DEG2RAD + RL_PI * 2);
    DrawArcFan(&arc, sides, color, color);
}

void rlDrawPolygonOutline(RLPoint2F center, uint32_t sides, float radius, float rotation, float thickness, RLColor color)
{
    if (sides < 3 || radius <= 0 || thickness <= 0)
        return;

    // The corners have to move further than the sides
    float innerRadius = radius - thickness / cosf(RL_PI / sides);
    if (innerRadius <= 0)
    {
        rlDrawPolygon(center, sides, radius, rotation, color);
        return;
    }

    Arc outer = MakeArc(center, radius, rotation * RL_DEG2RAD, rotation * RL_DEG2RAD + RL_PI * 2);
    Arc inner = outer;
    inner.Radius = (RLVector2F){ innerRadius, innerRadius };
    DrawArcBand(&outer, &inner, sides, color);
}

//----------------------------------------------------------------------------------
// Splines
//----------------------------------------------------------------------------------

typedef RLPoint2F(*SplineFunction)(const RLPoint2F* points, float amount);

static RLPoint2F Blend(const RLPoint2F* points, const float* weights, int count)
{
    RLPoint2F result = { 0, 0 };
    for (int i = 0; i < count; i++)
        result = rlVector2FAdd(result, rlVector2FScale(points[i], weights[i]));
    return result;
}

static RLPoint2F GetBasisPoint(const RLPoint2F* points, float t)
{
    float s = 1 - t;
    const float weights[4] =
    {
        s * s * s / 6,
        (3 * t * t * t - 6 * t * t + 4) / 6,
        (3 * s * s * s - 6 * s * s + 4) / 6,
        t * t * t / 6
    };
    return Blend(points, weights, 4);
}

static RLPoint2F GetCatmullRomPoint(const RLPoint2F* points, float t)
{
    const float weights[4] =
    {
        (-t * t * t + 2 * t * t - t) / 2,
        (3 * t * t * t - 5 * t * t + 2) / 2,
        (-3 * t * t * t + 4 * t * t + t) / 2,
        (t * t * t - t * t) / 2
    };
    return Blend(points, weights, 4);
}

static RLPoint2F GetBezierQuadraticPoint(const RLPoint2F* points, float t)
{
    float s = 1 - t;
    const float weights[3] = { s * s, 2 * s * t, t * t };
    return Blend(points, weights, 3);
}

static RLPoint2F GetBezierCubicPoint(const RLPoint2F* points, float t)
{
    float s = 1 - t;
    const float weights[4] = { s * s * s, 3 * s * s * t, 3 * s * t * t, t * t * t };
    return Blend(points, weights, 4);
}

// Each segment uses pointsPerSegment points and begins step points after the one before
static void DrawSpline(const RLPoint2F* points, uint32_t pointCount, uint32_t pointsPerSegment, uint32_t step, SplineFunction function, float thickness, RLColor color)
{
    if (!points || pointCount < pointsPerSegment || thickness <= 0)
        return;

    float longest = 0;
    for (uint32_t i = 1; i < pointCount; i++)
        longest = fmaxf(longest, rlVector2FDistance(points[i - 1], points[i]));

    uint32_t divisions = (uint32_t)rlClamp(sqrtf(longest * rlGpuGetTransformScale()) * 3, 8, 128);
    uint32_t segments = (pointCount - pointsPerSegment) / step + 1;

    RLPoint2F* line = (RLPoint2F*)rlMemAlloc(((size_t)segments * divisions + 1) * sizeof(RLPoint2F));
    if (!line)
        return;

    uint32_t count = 0;
    line[count++] = function(points, 0);
    for (uint32_t segment = 0; segment < segments; segment++)
    {
        for (uint32_t i = 1; i <= divisions; i++)
            line[count++] = function(points + (size_t)segment * step, (float)i / divisions);
    }

    rlDrawLineStrip(line, count, false, thickness, color);
    rlMemFree(line);
}

void rlDrawSplineBasis(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color)
{
    DrawSpline(points, pointCount, 4, 1, GetBasisPoint, thickness, color);
}

void rlDrawSplineCatmullRom(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color)
{
    DrawSpline(points, pointCount, 4, 1, GetCatmullRomPoint, thickness, color);
}

void rlDrawSplineBezierQuadratic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color)
{
    DrawSpline(points, pointCount, 3, 2, GetBezierQuadraticPoint, thickness, color);
}

void rlDrawSplineBezierCubic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color)
{
    DrawSpline(points, pointCount, 4, 3, GetBezierCubicPoint, thickness, color);
}

RLPoint2F rlGetSplinePointBasis(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount)
{
    const RLPoint2F points[4] = { a, b, c, d };
    return GetBasisPoint(points, amount);
}

RLPoint2F rlGetSplinePointCatmullRom(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount)
{
    const RLPoint2F points[4] = { a, b, c, d };
    return GetCatmullRomPoint(points, amount);
}

RLPoint2F rlGetSplinePointBezierQuadratic(RLPoint2F start, RLPoint2F control, RLPoint2F end, float amount)
{
    const RLPoint2F points[3] = { start, control, end };
    return GetBezierQuadraticPoint(points, amount);
}

RLPoint2F rlGetSplinePointBezierCubic(RLPoint2F start, RLPoint2F startControl, RLPoint2F endControl, RLPoint2F end, float amount)
{
    const RLPoint2F points[4] = { start, startControl, endControl, end };
    return GetBezierCubicPoint(points, amount);
}
