#pragma once

// Vector, matrix and quaternion functions. Everything is in this header and works in C and C++.
//
//  - Angles are in radians, use RL_DEG2RAD and RL_RAD2DEG to convert.
//  - Matrices transform column vectors: in rlMatrixMultiply(a, b), b is applied first.
//  - rlMatrixRotateXYZ rotates around X first. raymath names the same rotation MatrixRotateZYX.
//  - Views are right handed, a camera looks along its negative Z axis.
//  - Projections map depth to 0 (near) to 1 (far), as SDL_GPU needs.
//
// Matrices are passed by const pointer in C. In C++ they can also be passed by const reference,
// and reylib_operators.h adds operators.

#include <math.h>

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

#define RL_PI 3.14159265358979323846f
#define RL_DEG2RAD (RL_PI / 180.0f)
#define RL_RAD2DEG (180.0f / RL_PI)

// How far apart numbers can be to still count as equal, relative to their size
#define RL_EPSILON 0.000001f

//----------------------------------------------------------------------------------
// Numbers
//----------------------------------------------------------------------------------

static inline float rlClamp(float value, float min, float max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

static inline float rlLerp(float start, float end, float amount)
{
    return start + (end - start) * amount;
}

// Where value is between start and end, from 0 to 1. Returns 0 if start and end are the same.
static inline float rlNormalize(float value, float start, float end)
{
    return start == end ? 0.0f : (value - start) / (end - start);
}

// Moves value from the input range to the same place in the output range
static inline float rlRemap(float value, float inputStart, float inputEnd, float outputStart, float outputEnd)
{
    return rlLerp(outputStart, outputEnd, rlNormalize(value, inputStart, inputEnd));
}

// Wraps value into the range from min up to, but not including, max
static inline float rlWrap(float value, float min, float max)
{
    float range = max - min;
    if (range == 0)
        return min;

    float result = value - range * floorf((value - min) / range);

    // Rounding can land exactly on max for values just below min
    return result >= max ? min : result;
}

// True if the numbers are the same apart from rounding errors
static inline bool rlFloatEquals(float a, float b)
{
    float scale = 1.0f;
    if (fabsf(a) > scale)
        scale = fabsf(a);
    if (fabsf(b) > scale)
        scale = fabsf(b);
    return fabsf(a - b) <= RL_EPSILON * scale;
}

//----------------------------------------------------------------------------------
// 2D vectors
//----------------------------------------------------------------------------------

static inline RLVector2F rlVector2FAdd(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { a.X + b.X, a.Y + b.Y };
    return result;
}

static inline RLVector2F rlVector2FAddValue(RLVector2F v, float value)
{
    RLVector2F result = { v.X + value, v.Y + value };
    return result;
}

static inline RLVector2F rlVector2FSubtract(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { a.X - b.X, a.Y - b.Y };
    return result;
}

static inline RLVector2F rlVector2FSubtractValue(RLVector2F v, float value)
{
    RLVector2F result = { v.X - value, v.Y - value };
    return result;
}

static inline RLVector2F rlVector2FScale(RLVector2F v, float scale)
{
    RLVector2F result = { v.X * scale, v.Y * scale };
    return result;
}

// Multiplies each component
static inline RLVector2F rlVector2FMultiply(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { a.X * b.X, a.Y * b.Y };
    return result;
}

// Divides each component
static inline RLVector2F rlVector2FDivide(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { a.X / b.X, a.Y / b.Y };
    return result;
}

static inline RLVector2F rlVector2FNegate(RLVector2F v)
{
    RLVector2F result = { -v.X, -v.Y };
    return result;
}

// 1 divided by each component
static inline RLVector2F rlVector2FInvert(RLVector2F v)
{
    RLVector2F result = { 1.0f / v.X, 1.0f / v.Y };
    return result;
}

// The smaller of each component
static inline RLVector2F rlVector2FMin(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { fminf(a.X, b.X), fminf(a.Y, b.Y) };
    return result;
}

// The larger of each component
static inline RLVector2F rlVector2FMax(RLVector2F a, RLVector2F b)
{
    RLVector2F result = { fmaxf(a.X, b.X), fmaxf(a.Y, b.Y) };
    return result;
}

static inline RLVector2F rlVector2FLerp(RLVector2F start, RLVector2F end, float amount)
{
    RLVector2F result = {
        rlLerp(start.X, end.X, amount),
        rlLerp(start.Y, end.Y, amount)
    };
    return result;
}

static inline float rlVector2FDot(RLVector2F a, RLVector2F b)
{
    return a.X * b.X + a.Y * b.Y;
}

// The squared length, cheaper when only comparing lengths
static inline float rlVector2FLengthSqr(RLVector2F v)
{
    return rlVector2FDot(v, v);
}

static inline float rlVector2FLength(RLVector2F v)
{
    return sqrtf(rlVector2FLengthSqr(v));
}

static inline float rlVector2FDistanceSqr(RLVector2F a, RLVector2F b)
{
    return rlVector2FLengthSqr(rlVector2FSubtract(b, a));
}

static inline float rlVector2FDistance(RLVector2F a, RLVector2F b)
{
    return rlVector2FLength(rlVector2FSubtract(b, a));
}

// Makes the length 1. A zero vector stays zero.
static inline RLVector2F rlVector2FNormalize(RLVector2F v)
{
    float length = rlVector2FLength(v);
    return length > 0 ? rlVector2FScale(v, 1.0f / length) : v;
}

// Moves v towards target without going past it
static inline RLVector2F rlVector2FMoveTowards(RLVector2F v, RLVector2F target, float maxDistance)
{
    RLVector2F offset = rlVector2FSubtract(target, v);
    float distance = rlVector2FLength(offset);
    if (distance <= maxDistance || distance == 0)
        return target;

    return rlVector2FAdd(v, rlVector2FScale(offset, maxDistance / distance));
}

// True if the vectors are the same apart from rounding errors
static inline bool rlVector2FEquals(RLVector2F a, RLVector2F b)
{
    return rlFloatEquals(a.X, b.X)
        && rlFloatEquals(a.Y, b.Y);
}

// Clamps each component
static inline RLVector2F rlVector2FClamp(RLVector2F v, RLVector2F min, RLVector2F max)
{
    return rlVector2FMin(rlVector2FMax(v, min), max);
}

// Keeps the direction and clamps the length
static inline RLVector2F rlVector2FClampLength(RLVector2F v, float min, float max)
{
    float length = rlVector2FLength(v);
    return length > 0 ? rlVector2FScale(v, rlClamp(length, min, max) / length) : v;
}

// Bounces v off a surface. The normal has to have a length of 1.
static inline RLVector2F rlVector2FReflect(RLVector2F v, RLVector2F normal)
{
    return rlVector2FSubtract(v, rlVector2FScale(normal, 2.0f * rlVector2FDot(v, normal)));
}

// Bends v through a surface. Both vectors have to have a length of 1, ratio is the refractive index
// v comes from divided by the one it goes into. Returns zero if all of it is reflected.
static inline RLVector2F rlVector2FRefract(RLVector2F v, RLVector2F normal, float ratio)
{
    float dot = rlVector2FDot(v, normal);
    float k = 1.0f - ratio * ratio * (1.0f - dot * dot);
    if (k < 0)
        return rlVector2FScale(v, 0);

    return rlVector2FSubtract(rlVector2FScale(v, ratio), rlVector2FScale(normal, ratio * dot + sqrtf(k)));
}

static inline float rlVector2FCross(RLVector2F a, RLVector2F b)
{
    return a.X * b.Y - a.Y * b.X;
}

// The rotation that turns the direction of from into the direction of to, from -PI to PI
static inline float rlVector2FAngle(RLVector2F from, RLVector2F to)
{
    return atan2f(rlVector2FCross(from, to), rlVector2FDot(from, to));
}

// The rotation that turns the X axis into the direction from start to end, from -PI to PI
static inline float rlVector2FLineAngle(RLVector2F start, RLVector2F end)
{
    return atan2f(end.Y - start.Y, end.X - start.X);
}

static inline RLVector2F rlVector2FRotate(RLVector2F v, float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    RLVector2F result = { v.X * cosine - v.Y * sine, v.X * sine + v.Y * cosine };
    return result;
}

// Transforms a point, with Z as 0
static inline RLVector2F rlVector2FTransform(RLVector2F v, const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLVector2F result =
    {
        m[0] * v.X + m[4] * v.Y + m[12],
        m[1] * v.X + m[5] * v.Y + m[13]
    };
    return result;
}

//----------------------------------------------------------------------------------
// 3D vectors
//----------------------------------------------------------------------------------

static inline RLVector3F rlVector3FAdd(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { a.X + b.X, a.Y + b.Y, a.Z + b.Z };
    return result;
}

static inline RLVector3F rlVector3FAddValue(RLVector3F v, float value)
{
    RLVector3F result = { v.X + value, v.Y + value, v.Z + value };
    return result;
}

static inline RLVector3F rlVector3FSubtract(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { a.X - b.X, a.Y - b.Y, a.Z - b.Z };
    return result;
}

static inline RLVector3F rlVector3FSubtractValue(RLVector3F v, float value)
{
    RLVector3F result = { v.X - value, v.Y - value, v.Z - value };
    return result;
}

static inline RLVector3F rlVector3FScale(RLVector3F v, float scale)
{
    RLVector3F result = { v.X * scale, v.Y * scale, v.Z * scale };
    return result;
}

// Multiplies each component
static inline RLVector3F rlVector3FMultiply(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { a.X * b.X, a.Y * b.Y, a.Z * b.Z };
    return result;
}

// Divides each component
static inline RLVector3F rlVector3FDivide(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { a.X / b.X, a.Y / b.Y, a.Z / b.Z };
    return result;
}

static inline RLVector3F rlVector3FNegate(RLVector3F v)
{
    RLVector3F result = { -v.X, -v.Y, -v.Z };
    return result;
}

// 1 divided by each component
static inline RLVector3F rlVector3FInvert(RLVector3F v)
{
    RLVector3F result = { 1.0f / v.X, 1.0f / v.Y, 1.0f / v.Z };
    return result;
}

// The smaller of each component
static inline RLVector3F rlVector3FMin(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { fminf(a.X, b.X), fminf(a.Y, b.Y), fminf(a.Z, b.Z) };
    return result;
}

// The larger of each component
static inline RLVector3F rlVector3FMax(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { fmaxf(a.X, b.X), fmaxf(a.Y, b.Y), fmaxf(a.Z, b.Z) };
    return result;
}

static inline RLVector3F rlVector3FLerp(RLVector3F start, RLVector3F end, float amount)
{
    RLVector3F result = {
        rlLerp(start.X, end.X, amount),
        rlLerp(start.Y, end.Y, amount),
        rlLerp(start.Z, end.Z, amount)
    };
    return result;
}

static inline float rlVector3FDot(RLVector3F a, RLVector3F b)
{
    return a.X * b.X + a.Y * b.Y + a.Z * b.Z;
}

// The squared length, cheaper when only comparing lengths
static inline float rlVector3FLengthSqr(RLVector3F v)
{
    return rlVector3FDot(v, v);
}

static inline float rlVector3FLength(RLVector3F v)
{
    return sqrtf(rlVector3FLengthSqr(v));
}

static inline float rlVector3FDistanceSqr(RLVector3F a, RLVector3F b)
{
    return rlVector3FLengthSqr(rlVector3FSubtract(b, a));
}

static inline float rlVector3FDistance(RLVector3F a, RLVector3F b)
{
    return rlVector3FLength(rlVector3FSubtract(b, a));
}

// Makes the length 1. A zero vector stays zero.
static inline RLVector3F rlVector3FNormalize(RLVector3F v)
{
    float length = rlVector3FLength(v);
    return length > 0 ? rlVector3FScale(v, 1.0f / length) : v;
}

// Moves v towards target without going past it
static inline RLVector3F rlVector3FMoveTowards(RLVector3F v, RLVector3F target, float maxDistance)
{
    RLVector3F offset = rlVector3FSubtract(target, v);
    float distance = rlVector3FLength(offset);
    if (distance <= maxDistance || distance == 0)
        return target;

    return rlVector3FAdd(v, rlVector3FScale(offset, maxDistance / distance));
}

// True if the vectors are the same apart from rounding errors
static inline bool rlVector3FEquals(RLVector3F a, RLVector3F b)
{
    return rlFloatEquals(a.X, b.X)
        && rlFloatEquals(a.Y, b.Y)
        && rlFloatEquals(a.Z, b.Z);
}

// Clamps each component
static inline RLVector3F rlVector3FClamp(RLVector3F v, RLVector3F min, RLVector3F max)
{
    return rlVector3FMin(rlVector3FMax(v, min), max);
}

// Keeps the direction and clamps the length
static inline RLVector3F rlVector3FClampLength(RLVector3F v, float min, float max)
{
    float length = rlVector3FLength(v);
    return length > 0 ? rlVector3FScale(v, rlClamp(length, min, max) / length) : v;
}

// Bounces v off a surface. The normal has to have a length of 1.
static inline RLVector3F rlVector3FReflect(RLVector3F v, RLVector3F normal)
{
    return rlVector3FSubtract(v, rlVector3FScale(normal, 2.0f * rlVector3FDot(v, normal)));
}

// Bends v through a surface. Both vectors have to have a length of 1, ratio is the refractive index
// v comes from divided by the one it goes into. Returns zero if all of it is reflected.
static inline RLVector3F rlVector3FRefract(RLVector3F v, RLVector3F normal, float ratio)
{
    float dot = rlVector3FDot(v, normal);
    float k = 1.0f - ratio * ratio * (1.0f - dot * dot);
    if (k < 0)
        return rlVector3FScale(v, 0);

    return rlVector3FSubtract(rlVector3FScale(v, ratio), rlVector3FScale(normal, ratio * dot + sqrtf(k)));
}

static inline RLVector3F rlVector3FCross(RLVector3F a, RLVector3F b)
{
    RLVector3F result = { a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X };
    return result;
}

// Any vector at a right angle to v, not normalized
static inline RLVector3F rlVector3FPerpendicular(RLVector3F v)
{
    // The axis furthest away from v gives the most precise result
    float x = fabsf(v.X), y = fabsf(v.Y), z = fabsf(v.Z);
    RLVector3F axis = { 0, 0, 0 };
    if (x <= y && x <= z)
        axis.X = 1;
    else if (y <= z)
        axis.Y = 1;
    else
        axis.Z = 1;

    return rlVector3FCross(v, axis);
}

// The angle between the vectors, from 0 to PI
static inline float rlVector3FAngle(RLVector3F a, RLVector3F b)
{
    return atan2f(rlVector3FLength(rlVector3FCross(a, b)), rlVector3FDot(a, b));
}

// The part of v that goes along onto
static inline RLVector3F rlVector3FProject(RLVector3F v, RLVector3F onto)
{
    float lengthSqr = rlVector3FLengthSqr(onto);
    return rlVector3FScale(onto, lengthSqr > 0 ? rlVector3FDot(v, onto) / lengthSqr : 0);
}

// The part of v at a right angle to from
static inline RLVector3F rlVector3FReject(RLVector3F v, RLVector3F from)
{
    return rlVector3FSubtract(v, rlVector3FProject(v, from));
}

// Normalizes both vectors and turns b so that it is at a right angle to a
static inline void rlVector3FOrthoNormalize(RLVector3F* a, RLVector3F* b)
{
    *a = rlVector3FNormalize(*a);
    *b = rlVector3FNormalize(rlVector3FReject(*b, *a));
}

// Transforms a point. For projections use rlVector4FTransform, this does not divide by W.
static inline RLVector3F rlVector3FTransform(RLVector3F v, const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLVector3F result =
    {
        m[0] * v.X + m[4] * v.Y + m[8] * v.Z + m[12],
        m[1] * v.X + m[5] * v.Y + m[9] * v.Z + m[13],
        m[2] * v.X + m[6] * v.Y + m[10] * v.Z + m[14]
    };
    return result;
}

// The quaternion has to be normalized
static inline RLVector3F rlVector3FRotateByQuaternion(RLVector3F v, RLQuaternion q)
{
    RLVector3F axis = { q.X, q.Y, q.Z };
    RLVector3F twist = rlVector3FScale(rlVector3FCross(axis, v), 2.0f);
    return rlVector3FAdd(rlVector3FAdd(v, rlVector3FScale(twist, q.W)), rlVector3FCross(axis, twist));
}

static inline RLVector3F rlVector3FRotateByAxisAngle(RLVector3F v, RLVector3F axis, float angle)
{
    axis = rlVector3FNormalize(axis);
    float sine = sinf(angle);
    float cosine = cosf(angle);

    RLVector3F result = rlVector3FScale(v, cosine);
    result = rlVector3FAdd(result, rlVector3FScale(rlVector3FCross(axis, v), sine));
    return rlVector3FAdd(result, rlVector3FScale(axis, rlVector3FDot(axis, v) * (1.0f - cosine)));
}

// A smooth curve from start to end
static inline RLVector3F rlVector3FCubicHermite(RLVector3F start, RLVector3F startTangent, RLVector3F end, RLVector3F endTangent, float amount)
{
    float amount2 = amount * amount;
    float amount3 = amount2 * amount;
    float startScale = 2 * amount3 - 3 * amount2 + 1;
    float startTangentScale = amount3 - 2 * amount2 + amount;
    float endScale = -2 * amount3 + 3 * amount2;
    float endTangentScale = amount3 - amount2;

    RLVector3F result =
    {
        start.X * startScale + startTangent.X * startTangentScale + end.X * endScale + endTangent.X * endTangentScale,
        start.Y * startScale + startTangent.Y * startTangentScale + end.Y * endScale + endTangent.Y * endTangentScale,
        start.Z * startScale + startTangent.Z * startTangentScale + end.Z * endScale + endTangent.Z * endTangentScale
    };
    return result;
}

// The weights of the corners a, b and c at a point on their triangle. Zero if the corners are on one line.
static inline RLVector3F rlVector3FBarycenter(RLVector3F point, RLVector3F a, RLVector3F b, RLVector3F c)
{
    RLVector3F ab = rlVector3FSubtract(b, a);
    RLVector3F ac = rlVector3FSubtract(c, a);
    RLVector3F ap = rlVector3FSubtract(point, a);

    float abab = rlVector3FDot(ab, ab);
    float abac = rlVector3FDot(ab, ac);
    float acac = rlVector3FDot(ac, ac);
    float apab = rlVector3FDot(ap, ab);
    float apac = rlVector3FDot(ap, ac);

    RLVector3F result = { 0, 0, 0 };
    float denominator = abab * acac - abac * abac;
    if (denominator == 0)
        return result;

    result.Y = (acac * apab - abac * apac) / denominator;
    result.Z = (abab * apac - abac * apab) / denominator;
    result.X = 1.0f - result.Y - result.Z;
    return result;
}

//----------------------------------------------------------------------------------
// 4D vectors
//----------------------------------------------------------------------------------

static inline RLVector4F rlVector4FAdd(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W };
    return result;
}

static inline RLVector4F rlVector4FAddValue(RLVector4F v, float value)
{
    RLVector4F result = { v.X + value, v.Y + value, v.Z + value, v.W + value };
    return result;
}

static inline RLVector4F rlVector4FSubtract(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { a.X - b.X, a.Y - b.Y, a.Z - b.Z, a.W - b.W };
    return result;
}

static inline RLVector4F rlVector4FSubtractValue(RLVector4F v, float value)
{
    RLVector4F result = { v.X - value, v.Y - value, v.Z - value, v.W - value };
    return result;
}

static inline RLVector4F rlVector4FScale(RLVector4F v, float scale)
{
    RLVector4F result = { v.X * scale, v.Y * scale, v.Z * scale, v.W * scale };
    return result;
}

// Multiplies each component
static inline RLVector4F rlVector4FMultiply(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { a.X * b.X, a.Y * b.Y, a.Z * b.Z, a.W * b.W };
    return result;
}

// Divides each component
static inline RLVector4F rlVector4FDivide(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { a.X / b.X, a.Y / b.Y, a.Z / b.Z, a.W / b.W };
    return result;
}

static inline RLVector4F rlVector4FNegate(RLVector4F v)
{
    RLVector4F result = { -v.X, -v.Y, -v.Z, -v.W };
    return result;
}

// 1 divided by each component
static inline RLVector4F rlVector4FInvert(RLVector4F v)
{
    RLVector4F result = { 1.0f / v.X, 1.0f / v.Y, 1.0f / v.Z, 1.0f / v.W };
    return result;
}

// The smaller of each component
static inline RLVector4F rlVector4FMin(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { fminf(a.X, b.X), fminf(a.Y, b.Y), fminf(a.Z, b.Z), fminf(a.W, b.W) };
    return result;
}

// The larger of each component
static inline RLVector4F rlVector4FMax(RLVector4F a, RLVector4F b)
{
    RLVector4F result = { fmaxf(a.X, b.X), fmaxf(a.Y, b.Y), fmaxf(a.Z, b.Z), fmaxf(a.W, b.W) };
    return result;
}

static inline RLVector4F rlVector4FLerp(RLVector4F start, RLVector4F end, float amount)
{
    RLVector4F result = {
        rlLerp(start.X, end.X, amount),
        rlLerp(start.Y, end.Y, amount),
        rlLerp(start.Z, end.Z, amount),
        rlLerp(start.W, end.W, amount)
    };
    return result;
}

static inline float rlVector4FDot(RLVector4F a, RLVector4F b)
{
    return a.X * b.X + a.Y * b.Y + a.Z * b.Z + a.W * b.W;
}

// The squared length, cheaper when only comparing lengths
static inline float rlVector4FLengthSqr(RLVector4F v)
{
    return rlVector4FDot(v, v);
}

static inline float rlVector4FLength(RLVector4F v)
{
    return sqrtf(rlVector4FLengthSqr(v));
}

static inline float rlVector4FDistanceSqr(RLVector4F a, RLVector4F b)
{
    return rlVector4FLengthSqr(rlVector4FSubtract(b, a));
}

static inline float rlVector4FDistance(RLVector4F a, RLVector4F b)
{
    return rlVector4FLength(rlVector4FSubtract(b, a));
}

// Makes the length 1. A zero vector stays zero.
static inline RLVector4F rlVector4FNormalize(RLVector4F v)
{
    float length = rlVector4FLength(v);
    return length > 0 ? rlVector4FScale(v, 1.0f / length) : v;
}

// Moves v towards target without going past it
static inline RLVector4F rlVector4FMoveTowards(RLVector4F v, RLVector4F target, float maxDistance)
{
    RLVector4F offset = rlVector4FSubtract(target, v);
    float distance = rlVector4FLength(offset);
    if (distance <= maxDistance || distance == 0)
        return target;

    return rlVector4FAdd(v, rlVector4FScale(offset, maxDistance / distance));
}

// True if the vectors are the same apart from rounding errors
static inline bool rlVector4FEquals(RLVector4F a, RLVector4F b)
{
    return rlFloatEquals(a.X, b.X)
        && rlFloatEquals(a.Y, b.Y)
        && rlFloatEquals(a.Z, b.Z)
        && rlFloatEquals(a.W, b.W);
}

// Clamps each component
static inline RLVector4F rlVector4FClamp(RLVector4F v, RLVector4F min, RLVector4F max)
{
    return rlVector4FMin(rlVector4FMax(v, min), max);
}

// Keeps the direction and clamps the length
static inline RLVector4F rlVector4FClampLength(RLVector4F v, float min, float max)
{
    float length = rlVector4FLength(v);
    return length > 0 ? rlVector4FScale(v, rlClamp(length, min, max) / length) : v;
}

static inline RLVector4F rlVector4FTransform(RLVector4F v, const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLVector4F result =
    {
        m[0] * v.X + m[4] * v.Y + m[8] * v.Z + m[12] * v.W,
        m[1] * v.X + m[5] * v.Y + m[9] * v.Z + m[13] * v.W,
        m[2] * v.X + m[6] * v.Y + m[10] * v.Z + m[14] * v.W,
        m[3] * v.X + m[7] * v.Y + m[11] * v.Z + m[15] * v.W
    };
    return result;
}

//----------------------------------------------------------------------------------
// Matrices
//----------------------------------------------------------------------------------

// a times b. The result transforms by b first and then by a, so a full 3d transform is
// projection * view * model.
static inline RLMatrix rlMatrixMultiply(const RLMatrix* a, const RLMatrix* b)
{
    RLMatrix result;
    for (int column = 0; column < 4; column++)
    {
        for (int row = 0; row < 4; row++)
        {
            result.M[column * 4 + row] =
                a->M[row] * b->M[column * 4] +
                a->M[4 + row] * b->M[column * 4 + 1] +
                a->M[8 + row] * b->M[column * 4 + 2] +
                a->M[12 + row] * b->M[column * 4 + 3];
        }
    }
    return result;
}

static inline RLMatrix rlMatrixAdd(const RLMatrix* a, const RLMatrix* b)
{
    RLMatrix result;
    for (int i = 0; i < 16; i++)
        result.M[i] = a->M[i] + b->M[i];
    return result;
}

static inline RLMatrix rlMatrixSubtract(const RLMatrix* a, const RLMatrix* b)
{
    RLMatrix result;
    for (int i = 0; i < 16; i++)
        result.M[i] = a->M[i] - b->M[i];
    return result;
}

static inline RLMatrix rlMatrixMultiplyValue(const RLMatrix* matrix, float value)
{
    RLMatrix result;
    for (int i = 0; i < 16; i++)
        result.M[i] = matrix->M[i] * value;
    return result;
}

// True if the matrices are the same apart from rounding errors
static inline bool rlMatrixEquals(const RLMatrix* a, const RLMatrix* b)
{
    for (int i = 0; i < 16; i++)
    {
        if (!rlFloatEquals(a->M[i], b->M[i]))
            return false;
    }
    return true;
}

// Swaps rows and columns
static inline RLMatrix rlMatrixTranspose(const RLMatrix* matrix)
{
    RLMatrix result;
    for (int column = 0; column < 4; column++)
    {
        for (int row = 0; row < 4; row++)
            result.M[column * 4 + row] = matrix->M[row * 4 + column];
    }
    return result;
}

static inline float rlMatrixTrace(const RLMatrix* matrix)
{
    return matrix->M[0] + matrix->M[5] + matrix->M[10] + matrix->M[15];
}

static inline float rlMatrixDeterminant(const RLMatrix* matrix)
{
    const float* m = matrix->M;

    // Determinants of the 2 x 2 blocks in the left and right half
    float a0 = m[0] * m[5] - m[1] * m[4];
    float a1 = m[0] * m[6] - m[2] * m[4];
    float a2 = m[0] * m[7] - m[3] * m[4];
    float a3 = m[1] * m[6] - m[2] * m[5];
    float a4 = m[1] * m[7] - m[3] * m[5];
    float a5 = m[2] * m[7] - m[3] * m[6];
    float b0 = m[8] * m[13] - m[9] * m[12];
    float b1 = m[8] * m[14] - m[10] * m[12];
    float b2 = m[8] * m[15] - m[11] * m[12];
    float b3 = m[9] * m[14] - m[10] * m[13];
    float b4 = m[9] * m[15] - m[11] * m[13];
    float b5 = m[10] * m[15] - m[11] * m[14];

    return a0 * b5 - a1 * b4 + a2 * b3 + a3 * b2 - a4 * b1 + a5 * b0;
}

// Finds the matrix that undoes this one. Returns false and the identity matrix if there is none,
// for example after scaling by 0.
static inline bool rlMatrixInvert(const RLMatrix* matrix, RLMatrix* result)
{
    const float* m = matrix->M;

    // Determinants of the 2 x 2 blocks in the left and right half
    float a0 = m[0] * m[5] - m[1] * m[4];
    float a1 = m[0] * m[6] - m[2] * m[4];
    float a2 = m[0] * m[7] - m[3] * m[4];
    float a3 = m[1] * m[6] - m[2] * m[5];
    float a4 = m[1] * m[7] - m[3] * m[5];
    float a5 = m[2] * m[7] - m[3] * m[6];
    float b0 = m[8] * m[13] - m[9] * m[12];
    float b1 = m[8] * m[14] - m[10] * m[12];
    float b2 = m[8] * m[15] - m[11] * m[12];
    float b3 = m[9] * m[14] - m[10] * m[13];
    float b4 = m[9] * m[15] - m[11] * m[13];
    float b5 = m[10] * m[15] - m[11] * m[14];

    float determinant = a0 * b5 - a1 * b4 + a2 * b3 + a3 * b2 - a4 * b1 + a5 * b0;
    float scale = 1.0f / determinant;
    if (determinant == 0 || !isfinite(scale))
    {
        *result = RLMatrixIdentity;
        return false;
    }

    RLMatrix inverse =
    { {
        (m[5] * b5 - m[6] * b4 + m[7] * b3) * scale,
        (-m[1] * b5 + m[2] * b4 - m[3] * b3) * scale,
        (m[13] * a5 - m[14] * a4 + m[15] * a3) * scale,
        (-m[9] * a5 + m[10] * a4 - m[11] * a3) * scale,
        (-m[4] * b5 + m[6] * b2 - m[7] * b1) * scale,
        (m[0] * b5 - m[2] * b2 + m[3] * b1) * scale,
        (-m[12] * a5 + m[14] * a2 - m[15] * a1) * scale,
        (m[8] * a5 - m[10] * a2 + m[11] * a1) * scale,
        (m[4] * b4 - m[5] * b2 + m[7] * b0) * scale,
        (-m[0] * b4 + m[1] * b2 - m[3] * b0) * scale,
        (m[12] * a4 - m[13] * a2 + m[15] * a0) * scale,
        (-m[8] * a4 + m[9] * a2 - m[11] * a0) * scale,
        (-m[4] * b3 + m[5] * b1 - m[6] * b0) * scale,
        (m[0] * b3 - m[1] * b1 + m[2] * b0) * scale,
        (-m[12] * a3 + m[13] * a1 - m[14] * a0) * scale,
        (m[8] * a3 - m[9] * a1 + m[10] * a0) * scale
    } };
    *result = inverse;
    return true;
}

static inline RLMatrix rlMatrixTranslate(float x, float y, float z)
{
    RLMatrix result =
    { {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        x, y, z, 1
    } };
    return result;
}

static inline RLMatrix rlMatrixScale(float x, float y, float z)
{
    RLMatrix result =
    { {
        x, 0, 0, 0,
        0, y, 0, 0,
        0, 0, z, 0,
        0, 0, 0, 1
    } };
    return result;
}

static inline RLMatrix rlMatrixRotateX(float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    RLMatrix result =
    { {
        1, 0, 0, 0,
        0, cosine, sine, 0,
        0, -sine, cosine, 0,
        0, 0, 0, 1
    } };
    return result;
}

static inline RLMatrix rlMatrixRotateY(float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    RLMatrix result =
    { {
        cosine, 0, -sine, 0,
        0, 1, 0, 0,
        sine, 0, cosine, 0,
        0, 0, 0, 1
    } };
    return result;
}

static inline RLMatrix rlMatrixRotateZ(float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    RLMatrix result =
    { {
        cosine, sine, 0, 0,
        -sine, cosine, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    } };
    return result;
}

static inline RLMatrix rlMatrixRotate(RLVector3F axis, float angle)
{
    axis = rlVector3FNormalize(axis);
    float x = axis.X, y = axis.Y, z = axis.Z;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    float t = 1.0f - cosine;

    RLMatrix result =
    { {
        x * x * t + cosine, y * x * t + z * sine, z * x * t - y * sine, 0,
        x * y * t - z * sine, y * y * t + cosine, z * y * t + x * sine, 0,
        x * z * t + y * sine, y * z * t - x * sine, z * z * t + cosine, 0,
        0, 0, 0, 1
    } };
    return result;
}

// Rotates around the X axis first, then Y, then Z
static inline RLMatrix rlMatrixRotateXYZ(RLVector3F angles)
{
    RLMatrix first = rlMatrixRotateX(angles.X);
    RLMatrix second = rlMatrixRotateY(angles.Y);
    RLMatrix third = rlMatrixRotateZ(angles.Z);
    RLMatrix result = rlMatrixMultiply(&second, &first);
    return rlMatrixMultiply(&third, &result);
}

// Rotates around the Z axis first, then Y, then X
static inline RLMatrix rlMatrixRotateZYX(RLVector3F angles)
{
    RLMatrix first = rlMatrixRotateZ(angles.Z);
    RLMatrix second = rlMatrixRotateY(angles.Y);
    RLMatrix third = rlMatrixRotateX(angles.X);
    RLMatrix result = rlMatrixMultiply(&second, &first);
    return rlMatrixMultiply(&third, &result);
}

static inline RLMatrix rlMatrixFrustum(float left, float right, float bottom, float top, float nearPlane, float farPlane)
{
    float width = right - left;
    float height = top - bottom;
    float depth = nearPlane - farPlane;

    RLMatrix result =
    { {
        2.0f * nearPlane / width, 0, 0, 0,
        0, 2.0f * nearPlane / height, 0, 0,
        (right + left) / width, (top + bottom) / height, farPlane / depth, -1,
        0, 0, nearPlane * farPlane / depth, 0
    } };
    return result;
}

// fovY is the full vertical view angle, aspect is width divided by height
static inline RLMatrix rlMatrixPerspective(float fovY, float aspect, float nearPlane, float farPlane)
{
    float top = nearPlane * tanf(fovY * 0.5f);
    float right = top * aspect;
    return rlMatrixFrustum(-right, right, -top, top, nearPlane, farPlane);
}

static inline RLMatrix rlMatrixOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane)
{
    float width = right - left;
    float height = top - bottom;
    float depth = nearPlane - farPlane;

    RLMatrix result =
    { {
        2.0f / width, 0, 0, 0,
        0, 2.0f / height, 0, 0,
        0, 0, 1.0f / depth, 0,
        -(right + left) / width, -(top + bottom) / height, nearPlane / depth, 1
    } };
    return result;
}

// The view matrix of a camera at eye that looks at target
static inline RLMatrix rlMatrixLookAt(RLVector3F eye, RLVector3F target, RLVector3F up)
{
    RLVector3F back = rlVector3FNormalize(rlVector3FSubtract(eye, target));
    RLVector3F right = rlVector3FCross(up, back);

    // Looking straight along up, so any other direction has to do
    if (rlVector3FLengthSqr(right) < RL_EPSILON * RL_EPSILON)
        right = rlVector3FPerpendicular(back);

    right = rlVector3FNormalize(right);
    up = rlVector3FCross(back, right);

    RLMatrix result =
    { {
        right.X, up.X, back.X, 0,
        right.Y, up.Y, back.Y, 0,
        right.Z, up.Z, back.Z, 0,
        -rlVector3FDot(right, eye), -rlVector3FDot(up, eye), -rlVector3FDot(back, eye), 1
    } };
    return result;
}

// Turns a point in clip space (X and Y from -1 to 1, Z from 0 to 1) back into a world position
static inline RLVector3F rlVector3FUnproject(RLVector3F source, const RLMatrix* projection, const RLMatrix* view)
{
    RLMatrix viewProjection = rlMatrixMultiply(projection, view);
    RLMatrix inverse;
    rlMatrixInvert(&viewProjection, &inverse);

    RLVector4F clip = { source.X, source.Y, source.Z, 1 };
    RLVector4F world = rlVector4FTransform(clip, &inverse);
    float scale = world.W != 0 ? 1.0f / world.W : 0;

    RLVector3F result = { world.X * scale, world.Y * scale, world.Z * scale };
    return result;
}

//----------------------------------------------------------------------------------
// Quaternions
//----------------------------------------------------------------------------------

static inline RLQuaternion rlQuaternionAdd(RLQuaternion a, RLQuaternion b)
{
    RLQuaternion result = { a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W };
    return result;
}

static inline RLQuaternion rlQuaternionSubtract(RLQuaternion a, RLQuaternion b)
{
    RLQuaternion result = { a.X - b.X, a.Y - b.Y, a.Z - b.Z, a.W - b.W };
    return result;
}

static inline RLQuaternion rlQuaternionScale(RLQuaternion q, float scale)
{
    RLQuaternion result = { q.X * scale, q.Y * scale, q.Z * scale, q.W * scale };
    return result;
}

// The rotation b followed by the rotation a, the same order as rlMatrixMultiply
static inline RLQuaternion rlQuaternionMultiply(RLQuaternion a, RLQuaternion b)
{
    RLQuaternion result =
    {
        a.W * b.X + a.X * b.W + a.Y * b.Z - a.Z * b.Y,
        a.W * b.Y - a.X * b.Z + a.Y * b.W + a.Z * b.X,
        a.W * b.Z + a.X * b.Y - a.Y * b.X + a.Z * b.W,
        a.W * b.W - a.X * b.X - a.Y * b.Y - a.Z * b.Z
    };
    return result;
}

static inline float rlQuaternionDot(RLQuaternion a, RLQuaternion b)
{
    return a.X * b.X + a.Y * b.Y + a.Z * b.Z + a.W * b.W;
}

static inline float rlQuaternionLength(RLQuaternion q)
{
    return sqrtf(rlQuaternionDot(q, q));
}

// Makes the length 1. Returns no rotation for a zero quaternion.
static inline RLQuaternion rlQuaternionNormalize(RLQuaternion q)
{
    float length = rlQuaternionLength(q);
    return length > 0 ? rlQuaternionScale(q, 1.0f / length) : RLQuaternionIdentity;
}

// The opposite rotation
static inline RLQuaternion rlQuaternionInvert(RLQuaternion q)
{
    float lengthSqr = rlQuaternionDot(q, q);
    if (lengthSqr == 0)
        return q;

    float scale = 1.0f / lengthSqr;
    RLQuaternion result = { -q.X * scale, -q.Y * scale, -q.Z * scale, q.W * scale };
    return result;
}

// True if both are the same rotation apart from rounding errors. A negated quaternion is the same rotation.
static inline bool rlQuaternionEquals(RLQuaternion a, RLQuaternion b)
{
    bool same = rlFloatEquals(a.X, b.X) && rlFloatEquals(a.Y, b.Y) && rlFloatEquals(a.Z, b.Z) && rlFloatEquals(a.W, b.W);
    bool negated = rlFloatEquals(a.X, -b.X) && rlFloatEquals(a.Y, -b.Y) && rlFloatEquals(a.Z, -b.Z) && rlFloatEquals(a.W, -b.W);
    return same || negated;
}

// Not normalized. To blend rotations use rlQuaternionNlerp or rlQuaternionSlerp.
static inline RLQuaternion rlQuaternionLerp(RLQuaternion start, RLQuaternion end, float amount)
{
    return rlQuaternionAdd(start, rlQuaternionScale(rlQuaternionSubtract(end, start), amount));
}

// Blends rotations the short way around. Fast, but the speed is not quite even.
static inline RLQuaternion rlQuaternionNlerp(RLQuaternion start, RLQuaternion end, float amount)
{
    if (rlQuaternionDot(start, end) < 0)
        end = rlQuaternionScale(end, -1);
    return rlQuaternionNormalize(rlQuaternionLerp(start, end, amount));
}

// Blends rotations the short way around at an even speed
static inline RLQuaternion rlQuaternionSlerp(RLQuaternion start, RLQuaternion end, float amount)
{
    float cosine = rlQuaternionDot(start, end);
    if (cosine < 0)
    {
        end = rlQuaternionScale(end, -1);
        cosine = -cosine;
    }

    // Too close together to divide by the sine
    if (cosine > 0.9995f)
        return rlQuaternionNlerp(start, end, amount);

    float angle = acosf(cosine);
    float sine = sinf(angle);
    return rlQuaternionAdd(
        rlQuaternionScale(start, sinf((1.0f - amount) * angle) / sine),
        rlQuaternionScale(end, sinf(amount * angle) / sine));
}

// A smooth curve from start to end
static inline RLQuaternion rlQuaternionCubicHermite(RLQuaternion start, RLQuaternion startTangent, RLQuaternion end, RLQuaternion endTangent, float amount)
{
    float amount2 = amount * amount;
    float amount3 = amount2 * amount;
    float startScale = 2 * amount3 - 3 * amount2 + 1;
    float startTangentScale = amount3 - 2 * amount2 + amount;
    float endScale = -2 * amount3 + 3 * amount2;
    float endTangentScale = amount3 - amount2;

    RLQuaternion result =
    {
        start.X * startScale + startTangent.X * startTangentScale + end.X * endScale + endTangent.X * endTangentScale,
        start.Y * startScale + startTangent.Y * startTangentScale + end.Y * endScale + endTangent.Y * endTangentScale,
        start.Z * startScale + startTangent.Z * startTangentScale + end.Z * endScale + endTangent.Z * endTangentScale,
        start.W * startScale + startTangent.W * startTangentScale + end.W * endScale + endTangent.W * endTangentScale
    };
    return rlQuaternionNormalize(result);
}

// The shortest rotation from one direction to another
static inline RLQuaternion rlQuaternionFromVector3FToVector3F(RLVector3F from, RLVector3F to)
{
    from = rlVector3FNormalize(from);
    to = rlVector3FNormalize(to);

    float w = 1.0f + rlVector3FDot(from, to);
    RLVector3F axis = rlVector3FCross(from, to);

    // Opposite directions, half a turn around any axis at a right angle will do
    if (w < RL_EPSILON)
    {
        w = 0;
        axis = rlVector3FPerpendicular(from);
    }

    RLQuaternion result = { axis.X, axis.Y, axis.Z, w };
    return rlQuaternionNormalize(result);
}

static inline RLQuaternion rlQuaternionFromAxisAngle(RLVector3F axis, float angle)
{
    axis = rlVector3FScale(rlVector3FNormalize(axis), sinf(angle * 0.5f));
    RLQuaternion result = { axis.X, axis.Y, axis.Z, cosf(angle * 0.5f) };
    return result;
}

// The axis is X if there is no rotation
static inline void rlQuaternionToAxisAngle(RLQuaternion q, RLVector3F* axis, float* angle)
{
    q = rlQuaternionNormalize(q);
    RLVector3F vector = { q.X, q.Y, q.Z };
    float sine = rlVector3FLength(vector);

    *angle = 2.0f * atan2f(sine, q.W);
    *axis = sine > 0 ? rlVector3FScale(vector, 1.0f / sine) : RLVector3FUnitX;
}

// Rotates around the X axis first, then Y, then Z, like rlMatrixRotateXYZ
static inline RLQuaternion rlQuaternionFromEuler(RLVector3F angles)
{
    RLQuaternion x = rlQuaternionFromAxisAngle(RLVector3FUnitX, angles.X);
    RLQuaternion y = rlQuaternionFromAxisAngle(RLVector3FUnitY, angles.Y);
    RLQuaternion z = rlQuaternionFromAxisAngle(RLVector3FUnitZ, angles.Z);
    return rlQuaternionMultiply(z, rlQuaternionMultiply(y, x));
}

// The angles for rlQuaternionFromEuler. The quaternion has to be normalized.
static inline RLVector3F rlQuaternionToEuler(RLQuaternion q)
{
    RLVector3F result =
    {
        atan2f(2.0f * (q.W * q.X + q.Y * q.Z), 1.0f - 2.0f * (q.X * q.X + q.Y * q.Y)),
        asinf(rlClamp(2.0f * (q.W * q.Y - q.Z * q.X), -1.0f, 1.0f)),
        atan2f(2.0f * (q.W * q.Z + q.X * q.Y), 1.0f - 2.0f * (q.Y * q.Y + q.Z * q.Z))
    };
    return result;
}

// The quaternion has to be normalized
static inline RLMatrix rlQuaternionToMatrix(RLQuaternion q)
{
    float xx = q.X * q.X, yy = q.Y * q.Y, zz = q.Z * q.Z;
    float xy = q.X * q.Y, xz = q.X * q.Z, yz = q.Y * q.Z;
    float wx = q.W * q.X, wy = q.W * q.Y, wz = q.W * q.Z;

    RLMatrix result =
    { {
        1.0f - 2.0f * (yy + zz), 2.0f * (xy + wz), 2.0f * (xz - wy), 0,
        2.0f * (xy - wz), 1.0f - 2.0f * (xx + zz), 2.0f * (yz + wx), 0,
        2.0f * (xz + wy), 2.0f * (yz - wx), 1.0f - 2.0f * (xx + yy), 0,
        0, 0, 0, 1
    } };
    return result;
}

// The matrix must not have any scale, use rlMatrixDecompose if it might
static inline RLQuaternion rlQuaternionFromMatrix(const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLQuaternion result;

    // Start from the largest component, to never divide by a small number
    if (m[0] + m[5] + m[10] > 0)
    {
        float s = 2.0f * sqrtf(1.0f + m[0] + m[5] + m[10]);
        result.X = (m[6] - m[9]) / s;
        result.Y = (m[8] - m[2]) / s;
        result.Z = (m[1] - m[4]) / s;
        result.W = 0.25f * s;
    }
    else if (m[0] > m[5] && m[0] > m[10])
    {
        float s = 2.0f * sqrtf(1.0f + m[0] - m[5] - m[10]);
        result.X = 0.25f * s;
        result.Y = (m[4] + m[1]) / s;
        result.Z = (m[8] + m[2]) / s;
        result.W = (m[6] - m[9]) / s;
    }
    else if (m[5] > m[10])
    {
        float s = 2.0f * sqrtf(1.0f + m[5] - m[0] - m[10]);
        result.X = (m[4] + m[1]) / s;
        result.Y = 0.25f * s;
        result.Z = (m[9] + m[6]) / s;
        result.W = (m[8] - m[2]) / s;
    }
    else
    {
        float s = 2.0f * sqrtf(1.0f + m[10] - m[0] - m[5]);
        result.X = (m[8] + m[2]) / s;
        result.Y = (m[9] + m[6]) / s;
        result.Z = 0.25f * s;
        result.W = (m[1] - m[4]) / s;
    }

    return rlQuaternionNormalize(result);
}

// Scales first, then rotates, then translates
static inline RLMatrix rlMatrixCompose(RLVector3F translation, RLQuaternion rotation, RLVector3F scale)
{
    RLMatrix result = rlQuaternionToMatrix(rotation);
    for (int row = 0; row < 3; row++)
    {
        result.M[row] *= scale.X;
        result.M[4 + row] *= scale.Y;
        result.M[8 + row] *= scale.Z;
    }
    result.M[12] = translation.X;
    result.M[13] = translation.Y;
    result.M[14] = translation.Z;
    return result;
}

static inline RLMatrix rlTransform3DToMatrix(RLTransform3D transform)
{
    return rlMatrixCompose(transform.Translation, transform.Rotation, transform.Scale);
}

// Something between both. Turns the short way around.
static inline RLTransform3D rlTransform3DBlend(RLTransform3D start, RLTransform3D end, float amount)
{
    RLTransform3D result;
    result.Translation = rlVector3FLerp(start.Translation, end.Translation, amount);
    result.Rotation = rlQuaternionSlerp(start.Rotation, end.Rotation, amount);
    result.Scale = rlVector3FLerp(start.Scale, end.Scale, amount);
    return result;
}

// Splits a matrix made by rlMatrixCompose. The rotation is lost if any scale is 0.
static inline void rlMatrixDecompose(const RLMatrix* matrix, RLVector3F* translation, RLQuaternion* rotation, RLVector3F* scale)
{
    const float* m = matrix->M;
    RLVector3F x = { m[0], m[1], m[2] };
    RLVector3F y = { m[4], m[5], m[6] };
    RLVector3F z = { m[8], m[9], m[10] };

    RLVector3F size = { rlVector3FLength(x), rlVector3FLength(y), rlVector3FLength(z) };

    // A mirrored matrix has no rotation that matches it, so one axis has to have a negative scale
    if (rlVector3FDot(rlVector3FCross(x, y), z) < 0)
        size.X = -size.X;

    RLMatrix rotationMatrix = RLMatrixIdentity;
    if (size.X != 0 && size.Y != 0 && size.Z != 0)
    {
        for (int row = 0; row < 3; row++)
        {
            rotationMatrix.M[row] = m[row] / size.X;
            rotationMatrix.M[4 + row] = m[4 + row] / size.Y;
            rotationMatrix.M[8 + row] = m[8 + row] / size.Z;
        }
    }

    translation->X = m[12];
    translation->Y = m[13];
    translation->Z = m[14];
    *rotation = rlQuaternionFromMatrix(&rotationMatrix);
    *scale = size;
}

//----------------------------------------------------------------------------------
// C++ versions that take matrices by reference
//----------------------------------------------------------------------------------
#if defined(__cplusplus)

static inline RLVector2F rlVector2FTransform(RLVector2F v, const RLMatrix& matrix) { return rlVector2FTransform(v, &matrix); }
static inline RLVector3F rlVector3FTransform(RLVector3F v, const RLMatrix& matrix) { return rlVector3FTransform(v, &matrix); }
static inline RLVector4F rlVector4FTransform(RLVector4F v, const RLMatrix& matrix) { return rlVector4FTransform(v, &matrix); }
static inline RLMatrix rlMatrixMultiply(const RLMatrix& a, const RLMatrix& b) { return rlMatrixMultiply(&a, &b); }
static inline RLMatrix rlMatrixAdd(const RLMatrix& a, const RLMatrix& b) { return rlMatrixAdd(&a, &b); }
static inline RLMatrix rlMatrixSubtract(const RLMatrix& a, const RLMatrix& b) { return rlMatrixSubtract(&a, &b); }
static inline RLMatrix rlMatrixMultiplyValue(const RLMatrix& matrix, float value) { return rlMatrixMultiplyValue(&matrix, value); }
static inline bool rlMatrixEquals(const RLMatrix& a, const RLMatrix& b) { return rlMatrixEquals(&a, &b); }
static inline RLMatrix rlMatrixTranspose(const RLMatrix& matrix) { return rlMatrixTranspose(&matrix); }
static inline float rlMatrixTrace(const RLMatrix& matrix) { return rlMatrixTrace(&matrix); }
static inline float rlMatrixDeterminant(const RLMatrix& matrix) { return rlMatrixDeterminant(&matrix); }
static inline bool rlMatrixInvert(const RLMatrix& matrix, RLMatrix& result) { return rlMatrixInvert(&matrix, &result); }
static inline RLVector3F rlVector3FUnproject(RLVector3F source, const RLMatrix& projection, const RLMatrix& view) { return rlVector3FUnproject(source, &projection, &view); }
static inline RLQuaternion rlQuaternionFromMatrix(const RLMatrix& matrix) { return rlQuaternionFromMatrix(&matrix); }
static inline void rlMatrixDecompose(const RLMatrix& matrix, RLVector3F& translation, RLQuaternion& rotation, RLVector3F& scale) { rlMatrixDecompose(&matrix, &translation, &rotation, &scale); }

#endif
