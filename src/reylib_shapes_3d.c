#include "reylib_shapes_3d.h"
#include "reylib_gpu.h"
#include "reylib_math.h"

#define MAX_SLICES 96

static RLGpuVertex MakeVertex(RLPoint3F position, RLColor color)
{
    RLGpuVertex vertex = { 0 };
    vertex.X = position.X;
    vertex.Y = position.Y;
    vertex.Z = position.Z;
    vertex.Color = color;
    return vertex;
}

static const uint32_t QuadIndices[6] = { 0, 1, 2, 0, 2, 3 };

//----------------------------------------------------------------------------------
// Lines
//----------------------------------------------------------------------------------

static RLPoint3F GetWorldPosition(RLPoint3F position)
{
    const RLMatrix* transform = rlGpuGetTransform();
    return transform ? rlVector3FTransform(position, transform) : position;
}

// From the coordinates of the camera to those of the world. View matrices only move and turn, so the inverse is simple.
static RLPoint3F GetViewToWorld(const RLMatrix* view, RLPoint3F position)
{
    const float* m = view->M;
    float x = position.X - m[12], y = position.Y - m[13], z = position.Z - m[14];
    RLPoint3F result = { m[0] * x + m[1] * y + m[2] * z, m[4] * x + m[5] * y + m[6] * z, m[8] * x + m[9] * y + m[10] * z };
    return result;
}

// Lines are flat and face the camera, so that they have the same thickness everywhere
void rlDrawLine3D(RLPoint3F start, RLPoint3F end, float thickness, RLColor color)
{
    const RLGpuView* view = rlGpuGetView();
    if (!view || !(thickness > 0))
        return;

    RLPoint3F points[2] = { rlVector3FTransform(GetWorldPosition(start), &view->View), rlVector3FTransform(GetWorldPosition(end), &view->View) };

    // What is behind the camera has no place on the screen
    if (!view->IsOrthographic)
    {
        float nearZ = -view->NearPlane;
        if (points[0].Z > nearZ && points[1].Z > nearZ)
            return;

        int behind = points[0].Z > nearZ ? 0 : 1;
        if (points[behind].Z > nearZ)
        {
            RLPoint3F other = points[1 - behind];
            points[behind] = rlVector3FLerp(other, points[behind], (nearZ - other.Z) / (points[behind].Z - other.Z));
        }
    }

    // A line on a surface would sink into it with one side, so it moves towards the camera by a few times its thickness.
    // This does not change where it is on the screen.
    float shift = 2 * thickness * view->UnitsPerPixel;
    float pixelSizes[2];
    RLVector2F screen[2];
    for (int i = 0; i < 2; i++)
    {
        if (view->IsOrthographic)
            points[i].Z += shift;
        else
            points[i] = rlVector3FScale(points[i], 1 - fminf(shift, 0.1f));

        pixelSizes[i] = view->UnitsPerPixel * (view->IsOrthographic ? 1 : -points[i].Z);
        screen[i] = (RLVector2F){ points[i].X / pixelSizes[i], points[i].Y / pixelSizes[i] };
    }

    // Half a thickness longer at both ends, which closes the corners of outlines
    RLVector2F along = rlVector2FNormalize(rlVector2FSubtract(screen[1], screen[0]));
    if (along.X == 0 && along.Y == 0)
        along.X = 1;
    along = rlVector2FScale(along, thickness / 2);

    static const float alongSigns[4] = { -1, 1, 1, -1 };
    static const float sideSigns[4] = { -1, -1, 1, 1 };
    RLGpuVertex corners[4];
    for (int i = 0; i < 4; i++)
    {
        int point = alongSigns[i] < 0 ? 0 : 1;
        RLPoint3F corner = points[point];
        corner.X += (along.X * alongSigns[i] - along.Y * sideSigns[i]) * pixelSizes[point];
        corner.Y += (along.Y * alongSigns[i] + along.X * sideSigns[i]) * pixelSizes[point];
        corners[i] = MakeVertex(GetViewToWorld(&view->View, corner), color);
    }

    rlGpuDrawTriangles3D(corners, 4, QuadIndices, 6, RLGD_IN_WORLD);
}

void rlDrawPoint3D(RLPoint3F position, float size, RLColor color)
{
    rlDrawLine3D(position, position, size, color);
}

void rlDrawRay(RLRay ray, float thickness, RLColor color)
{
    rlDrawLine3D(ray.Position, rlVector3FAdd(ray.Position, rlVector3FScale(ray.Direction, 10000)), thickness, color);
}

void rlDrawGrid(uint32_t squares, float squareSize, RLColor color)
{
    float half = squares * squareSize / 2;
    for (uint32_t i = 0; squares > 0 && i <= squares; i++)
    {
        float offset = i * squareSize - half;
        rlDrawLine3D((RLPoint3F){ offset, 0, -half }, (RLPoint3F){ offset, 0, half }, 1, color);
        rlDrawLine3D((RLPoint3F){ -half, 0, offset }, (RLPoint3F){ half, 0, offset }, 1, color);
    }
}

//----------------------------------------------------------------------------------
// Shapes that are round around an axis
//----------------------------------------------------------------------------------

// One edge of the shape. It is turned around the axis to make the whole shape.
typedef struct ProfilePoint
{
    float Radius;
    float Height;       // Along the axis
    bool HasRing;       // Outlines have a line around the shape here
}ProfilePoint;

typedef struct Axis
{
    RLPoint3F Origin;
    RLVector3F Direction;
    RLVector3F Side;
    RLVector3F OtherSide;
}Axis;

static Axis MakeAxis(RLPoint3F origin, RLVector3F direction)
{
    Axis axis;
    axis.Origin = origin;
    axis.Direction = rlVector3FLengthSqr(direction) > 0 ? rlVector3FNormalize(direction) : RLVector3FUnitY;
    axis.Side = rlVector3FNormalize(rlVector3FPerpendicular(axis.Direction));
    axis.OtherSide = rlVector3FCross(axis.Direction, axis.Side);
    return axis;
}

static RLPoint3F GetProfilePosition(const Axis* axis, ProfilePoint point, uint32_t slice, uint32_t slices)
{
    float angle = slice == slices ? 0 : slice * 2 * RL_PI / slices;
    RLPoint3F result = rlVector3FAdd(axis->Origin, rlVector3FScale(axis->Direction, point.Height));
    result = rlVector3FAdd(result, rlVector3FScale(axis->Side, cosf(angle) * point.Radius));
    return rlVector3FAdd(result, rlVector3FScale(axis->OtherSide, sinf(angle) * point.Radius));
}

// Enough slices to stay within a fifth of a pixel of the real curve. The nearest part of the shape decides.
static uint32_t GetSliceCount(RLPoint3F center, float size, float radius)
{
    const RLGpuView* view = rlGpuGetView();
    if (!view)
        return 3;

    float pixelsPerUnit = rlGpuGetTransformScale();
    float scale = pixelsPerUnit * view->UnitsPerPixel;      // Only that of the transform
    if (!view->IsOrthographic)
    {
        float distance = -rlVector3FTransform(GetWorldPosition(center), &view->View).Z;
        pixelsPerUnit /= fmaxf(distance - size * scale, view->NearPlane);
    }

    float pixels = radius * pixelsPerUnit;
    float slices = pixels > 0.5f ? RL_PI / acosf(1 - 0.2f / pixels) : 0;
    return (uint32_t)rlClamp(ceilf(slices / 4) * 4, 8, MAX_SLICES);
}

// The profile goes from the top to the bottom
static void DrawRound(const Axis* axis, const ProfilePoint* profile, uint32_t pointCount, uint32_t slices, uint32_t flags, RLColor color)
{
    if (!rlGpuGetView())
        return;

    uint32_t indices[MAX_SLICES * 6];
    for (uint32_t i = 0; i < slices; i++)
    {
        uint32_t next = (i + 1) % slices;
        const uint32_t quad[6] = { i, slices + i, slices + next, i, slices + next, next };
        for (int j = 0; j < 6; j++)
            indices[i * 6 + j] = quad[j];
    }

    // The bottom row of one ring is the top row of the next
    RLGpuVertex vertices[MAX_SLICES * 2];
    for (uint32_t i = 0; i < slices; i++)
        vertices[slices + i] = MakeVertex(GetProfilePosition(axis, profile[0], i, slices), color);

    for (uint32_t row = 1; row < pointCount; row++)
    {
        for (uint32_t i = 0; i < slices; i++)
        {
            vertices[i] = vertices[slices + i];
            vertices[slices + i] = MakeVertex(GetProfilePosition(axis, profile[row], i, slices), color);
        }
        rlGpuDrawTriangles3D(vertices, slices * 2, indices, slices * 6, flags);
    }
}

// How often each part of an outline has to be divided to follow the curve. Otherwise it would sink into the filled shape.
static uint32_t GetSubdivision(uint32_t needed, uint32_t count)
{
    return (needed + count - 1) / count;
}

// Rings have the needed number of segments, whatever the number of slices is
static void DrawRoundOutline(const Axis* axis, const ProfilePoint* profile, uint32_t pointCount, uint32_t slices, uint32_t neededSlices, float thickness, RLColor color)
{
    uint32_t segments = slices * GetSubdivision(neededSlices, slices);
    for (uint32_t row = 0; row < pointCount; row++)
    {
        for (uint32_t i = 0; profile[row].HasRing && profile[row].Radius > 0 && i < segments; i++)
            rlDrawLine3D(GetProfilePosition(axis, profile[row], i, segments), GetProfilePosition(axis, profile[row], i + 1, segments), thickness, color);

        for (uint32_t i = 0; row + 1 < pointCount && i < slices; i++)
            rlDrawLine3D(GetProfilePosition(axis, profile[row], i, slices), GetProfilePosition(axis, profile[row + 1], i, slices), thickness, color);
    }
}

// Two half spheres with a distance between them, or a whole sphere without one. Returns the number of points.
// Every ring is divided into this many rows.
#define MAX_CAPSULE_POINTS (MAX_SLICES * 2 + 2)
static uint32_t MakeCapsuleProfile(ProfilePoint points[MAX_CAPSULE_POINTS], float radius, float length, uint32_t halfRings, uint32_t subdivision)
{
    uint32_t rows = halfRings * subdivision;
    uint32_t count = 0;
    for (uint32_t i = 0; i <= rows; i++)
    {
        float angle = i * RL_PI / 2 / rows;
        points[count++] = (ProfilePoint){ i == 0 ? 0 : sinf(angle) * radius, length + cosf(angle) * radius, i % subdivision == 0 };
    }

    for (uint32_t i = length > 0 ? 0 : 1; i <= rows; i++)
    {
        float angle = i * RL_PI / 2 / rows;
        points[count++] = (ProfilePoint){ i == rows ? 0 : cosf(angle) * radius, -sinf(angle) * radius, i % subdivision == 0 };
    }
    return count;
}

static uint32_t LimitCount(uint32_t count, uint32_t smallest, uint32_t largest)
{
    return count < smallest ? smallest : count > largest ? largest : count;
}

void rlDrawCircle3D(RLPoint3F center, float radius, RLVector3F normal, RLColor color)
{
    Axis axis = MakeAxis(center, normal);
    radius = fabsf(radius);
    const ProfilePoint profile[2] = { { 0, 0, false }, { radius, 0, false } };
    DrawRound(&axis, profile, 2, GetSliceCount(center, radius, radius), RLGD_NONE, color);
}

void rlDrawCircleOutline3D(RLPoint3F center, float radius, RLVector3F normal, float thickness, RLColor color)
{
    Axis axis = MakeAxis(center, normal);
    radius = fabsf(radius);
    const ProfilePoint profile = { radius, 0, true };
    uint32_t slices = GetSliceCount(center, radius, radius);
    DrawRoundOutline(&axis, &profile, 1, slices, slices, thickness, color);
}

void rlDrawSphere(RLPoint3F center, float radius, RLColor color)
{
    rlDrawCapsule(center, center, radius, color);
}

void rlDrawSphereOutline(RLPoint3F center, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color)
{
    rings = LimitCount(rings, 2, MAX_SLICES);
    slices = LimitCount(slices, 3, MAX_SLICES);
    radius = fabsf(radius);

    uint32_t neededSlices = GetSliceCount(center, radius, radius);
    uint32_t subdivision = GetSubdivision(neededSlices / 2, rings);
    uint32_t rows = rings * subdivision;

    ProfilePoint profile[MAX_SLICES * 2 + 1];
    for (uint32_t i = 0; i <= rows; i++)
    {
        float angle = i * RL_PI / rows;
        profile[i] = (ProfilePoint){ i == 0 || i == rows ? 0 : sinf(angle) * radius, cosf(angle) * radius, i % subdivision == 0 };
    }

    Axis axis = MakeAxis(center, RLVector3FUnitY);
    DrawRoundOutline(&axis, profile, rows + 1, slices, neededSlices, thickness, color);
}

// For a shape between two points that is round around them
static uint32_t GetSliceCountBetween(RLPoint3F start, RLPoint3F end, float radius)
{
    return GetSliceCount(rlVector3FLerp(start, end, 0.5f), rlVector3FDistance(start, end) / 2 + radius, radius);
}

void rlDrawCylinder(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, RLColor color)
{
    Axis axis = MakeAxis(start, rlVector3FSubtract(end, start));
    float length = rlVector3FDistance(start, end);
    startRadius = fabsf(startRadius);
    endRadius = fabsf(endRadius);

    uint32_t slices = GetSliceCountBetween(start, end, fmaxf(startRadius, endRadius));

    const ProfilePoint profile[4] = { { 0, length, false }, { endRadius, length, false }, { startRadius, 0, false }, { 0, 0, false } };
    DrawRound(&axis, profile, 4, slices, RLGD_SOLID, color);
}

void rlDrawCylinderOutline(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, uint32_t slices, float thickness, RLColor color)
{
    Axis axis = MakeAxis(start, rlVector3FSubtract(end, start));
    startRadius = fabsf(startRadius);
    endRadius = fabsf(endRadius);

    uint32_t neededSlices = GetSliceCountBetween(start, end, fmaxf(startRadius, endRadius));
    const ProfilePoint profile[2] = { { endRadius, rlVector3FDistance(start, end), true }, { startRadius, 0, true } };
    DrawRoundOutline(&axis, profile, 2, LimitCount(slices, 3, MAX_SLICES), neededSlices, thickness, color);
}

void rlDrawCapsule(RLPoint3F start, RLPoint3F end, float radius, RLColor color)
{
    Axis axis = MakeAxis(start, rlVector3FSubtract(end, start));
    radius = fabsf(radius);
    uint32_t slices = GetSliceCountBetween(start, end, radius);

    ProfilePoint profile[MAX_CAPSULE_POINTS];
    uint32_t pointCount = MakeCapsuleProfile(profile, radius, rlVector3FDistance(start, end), slices / 4, 1);
    DrawRound(&axis, profile, pointCount, slices, RLGD_SOLID, color);
}

void rlDrawCapsuleOutline(RLPoint3F start, RLPoint3F end, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color)
{
    Axis axis = MakeAxis(start, rlVector3FSubtract(end, start));
    radius = fabsf(radius);
    rings = LimitCount(rings, 1, MAX_SLICES / 2);
    uint32_t neededSlices = GetSliceCountBetween(start, end, radius);

    ProfilePoint profile[MAX_CAPSULE_POINTS];
    uint32_t pointCount = MakeCapsuleProfile(profile, radius, rlVector3FDistance(start, end), rings, GetSubdivision(neededSlices / 4, rings));
    DrawRoundOutline(&axis, profile, pointCount, LimitCount(slices, 3, MAX_SLICES), neededSlices, thickness, color);
}

//----------------------------------------------------------------------------------
// Shapes with straight edges
//----------------------------------------------------------------------------------

void rlDrawTriangle3D(RLPoint3F a, RLPoint3F b, RLPoint3F c, RLColor color)
{
    const RLGpuVertex vertices[3] = { MakeVertex(a, color), MakeVertex(b, color), MakeVertex(c, color) };
    rlGpuDrawTriangles3D(vertices, 3, QuadIndices, 3, RLGD_NONE);
}

void rlDrawTriangleStrip3D(const RLPoint3F* points, uint32_t pointCount, RLColor color)
{
    for (uint32_t i = 2; points && i < pointCount; i++)
        rlDrawTriangle3D(points[i - 2], points[i - 1], points[i], color);
}

void rlDrawPlane(RLPoint3F center, RLVector2F size, RLColor color)
{
    float x = size.X / 2, z = size.Y / 2;
    const RLGpuVertex corners[4] =
    {
        MakeVertex((RLPoint3F){ center.X - x, center.Y, center.Z - z }, color),
        MakeVertex((RLPoint3F){ center.X - x, center.Y, center.Z + z }, color),
        MakeVertex((RLPoint3F){ center.X + x, center.Y, center.Z + z }, color),
        MakeVertex((RLPoint3F){ center.X + x, center.Y, center.Z - z }, color)
    };
    rlGpuDrawTriangles3D(corners, 4, QuadIndices, 6, RLGD_NONE);
}

// Bit 0 of the index is the side along X, bit 1 along Y and bit 2 along Z
static RLPoint3F GetCubeCorner(RLPoint3F center, RLVector3F size, uint32_t index)
{
    RLPoint3F corner =
    {
        center.X + (index & 1 ? 0.5f : -0.5f) * fabsf(size.X),
        center.Y + (index & 2 ? 0.5f : -0.5f) * fabsf(size.Y),
        center.Z + (index & 4 ? 0.5f : -0.5f) * fabsf(size.Z)
    };
    return corner;
}

void rlDrawCube(RLPoint3F center, RLVector3F size, RLColor color)
{
    static const uint32_t indices[36] =
    {
        5, 1, 3, 5, 3, 7,       // Right
        0, 4, 6, 0, 6, 2,       // Left
        6, 7, 3, 6, 3, 2,       // Top
        0, 1, 5, 0, 5, 4,       // Bottom
        4, 5, 7, 4, 7, 6,       // Front
        1, 0, 2, 1, 2, 3        // Back
    };

    RLGpuVertex vertices[8];
    for (uint32_t i = 0; i < 8; i++)
        vertices[i] = MakeVertex(GetCubeCorner(center, size, i), color);
    rlGpuDrawTriangles3D(vertices, 8, indices, 36, RLGD_SOLID);
}

void rlDrawCubeOutline(RLPoint3F center, RLVector3F size, float thickness, RLColor color)
{
    // From every corner along each axis, if it is on the lower side of it
    for (uint32_t i = 0; i < 8; i++)
    {
        for (uint32_t axis = 1; axis < 8; axis *= 2)
        {
            if (!(i & axis))
                rlDrawLine3D(GetCubeCorner(center, size, i), GetCubeCorner(center, size, i | axis), thickness, color);
        }
    }
}

void rlDrawBoundingBox(RLBoundingBox box, float thickness, RLColor color)
{
    rlDrawCubeOutline(rlVector3FLerp(box.Min, box.Max, 0.5f), rlVector3FSubtract(box.Max, box.Min), thickness, color);
}
