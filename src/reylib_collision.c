#include "reylib_collision.h"
#include "reylib_math.h"

bool rlCheckCollisionRectangles(RLRectangle2F a, RLRectangle2F b)
{
    return a.X < b.X + b.Width && b.X < a.X + a.Width
        && a.Y < b.Y + b.Height && b.Y < a.Y + a.Height;
}

RLRectangle2F rlGetCollisionRectangle(RLRectangle2F a, RLRectangle2F b)
{
    float left = fmaxf(a.X, b.X);
    float top = fmaxf(a.Y, b.Y);
    float right = fminf(a.X + a.Width, b.X + b.Width);
    float bottom = fminf(a.Y + a.Height, b.Y + b.Height);

    if (left >= right || top >= bottom)
        return RLRectangle2FZeroes;

    return (RLRectangle2F){ left, top, right - left, bottom - top };
}

bool rlCheckCollisionCircles(RLPoint2F centerA, float radiusA, RLPoint2F centerB, float radiusB)
{
    float distance = radiusA + radiusB;
    return rlVector2FDistanceSqr(centerA, centerB) < distance * distance;
}

bool rlCheckCollisionCircleRectangle(RLPoint2F center, float radius, RLRectangle2F rectangle)
{
    RLPoint2F nearest =
    {
        rlClamp(center.X, rectangle.X, rectangle.X + rectangle.Width),
        rlClamp(center.Y, rectangle.Y, rectangle.Y + rectangle.Height)
    };
    return rlVector2FDistanceSqr(center, nearest) < radius * radius;
}

static float LineDistanceSqr(RLPoint2F point, RLPoint2F start, RLPoint2F end)
{
    RLVector2F line = rlVector2FSubtract(end, start);
    float lengthSqr = rlVector2FLengthSqr(line);
    float amount = lengthSqr > 0 ? rlClamp(rlVector2FDot(rlVector2FSubtract(point, start), line) / lengthSqr, 0, 1) : 0;

    return rlVector2FDistanceSqr(point, rlVector2FAdd(start, rlVector2FScale(line, amount)));
}

bool rlCheckCollisionCircleLine(RLPoint2F center, float radius, RLPoint2F start, RLPoint2F end)
{
    return LineDistanceSqr(center, start, end) < radius * radius;
}

bool rlCheckCollisionLines(RLPoint2F startA, RLPoint2F endA, RLPoint2F startB, RLPoint2F endB, RLPoint2F* collisionPoint)
{
    // Rounding errors allowed, relative to the lengths
    const float tolerance = 0.00001f;

    RLVector2F a = rlVector2FSubtract(endA, startA);
    RLVector2F b = rlVector2FSubtract(endB, startB);
    float lengthSqrA = rlVector2FLengthSqr(a);
    float lengthSqrB = rlVector2FLengthSqr(b);

    // If only A is a single point, look at it from B
    if (lengthSqrA == 0 && lengthSqrB > 0)
        return rlCheckCollisionLines(startB, endB, startA, endA, collisionPoint);

    RLVector2F offset = rlVector2FSubtract(startB, startA);
    float cross = rlVector2FCross(a, b);
    float amount = 0;

    if (cross * cross > tolerance * tolerance * lengthSqrA * lengthSqrB)
    {
        amount = rlVector2FCross(offset, b) / cross;
        float amountB = rlVector2FCross(offset, a) / cross;

        if (amount < 0 || amount > 1 || amountB < 0 || amountB > 1)
            return false;
    }
    else if (lengthSqrA == 0)
    {
        if (offset.X != 0 || offset.Y != 0)
            return false;
    }
    else
    {
        // Parallel, so they only meet if they are on the same line and overlap
        float side = rlVector2FCross(offset, a);
        if (side * side > tolerance * tolerance * lengthSqrA * rlVector2FLengthSqr(offset))
            return false;

        float first = rlVector2FDot(offset, a) / lengthSqrA;
        float second = rlVector2FDot(rlVector2FSubtract(endB, startA), a) / lengthSqrA;

        amount = fmaxf(0, fminf(first, second));
        if (amount > fminf(1, fmaxf(first, second)))
            return false;
    }

    if (collisionPoint)
        *collisionPoint = rlVector2FAdd(startA, rlVector2FScale(a, amount));

    return true;
}

bool rlCheckCollisionPointRectangle(RLPoint2F point, RLRectangle2F rectangle)
{
    return point.X >= rectangle.X && point.X < rectangle.X + rectangle.Width
        && point.Y >= rectangle.Y && point.Y < rectangle.Y + rectangle.Height;
}

bool rlCheckCollisionPointCircle(RLPoint2F point, RLPoint2F center, float radius)
{
    return rlVector2FDistanceSqr(point, center) < radius * radius;
}

bool rlCheckCollisionPointTriangle(RLPoint2F point, RLPoint2F a, RLPoint2F b, RLPoint2F c)
{
    float sideA = rlVector2FCross(rlVector2FSubtract(b, a), rlVector2FSubtract(point, a));
    float sideB = rlVector2FCross(rlVector2FSubtract(c, b), rlVector2FSubtract(point, b));
    float sideC = rlVector2FCross(rlVector2FSubtract(a, c), rlVector2FSubtract(point, c));

    // All corners on one line, the sides below say nothing then
    if (rlVector2FCross(rlVector2FSubtract(b, a), rlVector2FSubtract(c, a)) == 0)
        return false;

    // On the same side of every edge
    bool hasNegative = sideA < 0 || sideB < 0 || sideC < 0;
    bool hasPositive = sideA > 0 || sideB > 0 || sideC > 0;
    return !(hasNegative && hasPositive);
}

bool rlCheckCollisionPointLine(RLPoint2F point, RLPoint2F start, RLPoint2F end, float maxDistance)
{
    return maxDistance >= 0 && LineDistanceSqr(point, start, end) <= maxDistance * maxDistance;
}

bool rlCheckCollisionPointPolygon(RLPoint2F point, const RLPoint2F* points, uint32_t pointCount)
{
    if (!points || pointCount < 3)
        return false;

    // A line from the point to the right crosses the edges an odd number of times if the point is inside
    bool inside = false;
    for (uint32_t i = 0, previous = pointCount - 1; i < pointCount; previous = i++)
    {
        RLPoint2F a = points[i];
        RLPoint2F b = points[previous];

        if ((a.Y > point.Y) != (b.Y > point.Y) && point.X < (b.X - a.X) * (point.Y - a.Y) / (b.Y - a.Y) + a.X)
            inside = !inside;
    }

    return inside;
}
