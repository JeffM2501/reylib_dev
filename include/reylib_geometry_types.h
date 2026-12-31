#pragma once

#include "reylib_lib_utils.h"

// These structures have no C++ constructors on purpose. With one, MSVC returns the structure from a function
// differently than C does, and C++ callers would read garbage from the C library. Use { } to initialize them.

// 2d Vector that uses floats
typedef struct RLVector2F
{
    float X;
    float Y;
#if defined(__cplusplus)
    static constexpr RLVector2F Zeros() { return RLVector2F{ 0, 0 }; }
    static constexpr RLVector2F Ones() { return RLVector2F{ 1, 1 }; }
    static constexpr RLVector2F UnitX() { return RLVector2F{ 1, 0 }; }
    static constexpr RLVector2F UnitY() { return RLVector2F{ 0, 1 }; }
#endif
}RLVector2F;

typedef RLVector2F RLPoint2F;

#define RLVector2FZeros  CLITERAL(RLVector2F){ 0, 0 }
#define RLVector2FOnes   CLITERAL(RLVector2F){ 1, 1 }
#define RLVector2FUnitX  CLITERAL(RLVector2F){ 1, 0 }
#define RLVector2FUnitY  CLITERAL(RLVector2F){ 0, 1 }

#define RLPoint2FZeros   CLITERAL(RLPoint2F){ 0, 0 }

// 3d Vector that uses floats
typedef struct RLVector3F
{
    float X;
    float Y;
    float Z;
#if defined(__cplusplus)
    static constexpr RLVector3F Zeros() { return RLVector3F{ 0, 0, 0 }; }
    static constexpr RLVector3F Ones() { return RLVector3F{ 1, 1, 1 }; }
    static constexpr RLVector3F UnitX() { return RLVector3F{ 1, 0, 0 }; }
    static constexpr RLVector3F UnitY() { return RLVector3F{ 0, 1, 0 }; }
    static constexpr RLVector3F UnitZ() { return RLVector3F{ 0, 0, 1 }; }
#endif
}RLVector3F;

typedef RLVector3F RLPoint3F;

#define RLVector3FZeros  CLITERAL(RLVector3F){ 0, 0, 0 }
#define RLVector3FOnes   CLITERAL(RLVector3F){ 1, 1, 1 }
#define RLVector3FUnitX  CLITERAL(RLVector3F){ 1, 0, 0 }
#define RLVector3FUnitY  CLITERAL(RLVector3F){ 0, 1, 0 }
#define RLVector3FUnitZ  CLITERAL(RLVector3F){ 0, 0, 1 }

// 4d Vector that uses floats
typedef struct RLVector4F
{
    float X;
    float Y;
    float Z;
    float W;
#if defined(__cplusplus)
    static constexpr RLVector4F Zeros() { return RLVector4F{ 0, 0, 0, 0 }; }
    static constexpr RLVector4F Ones() { return RLVector4F{ 1, 1, 1, 1 }; }
#endif
}RLVector4F;

#define RLVector4FZeros  CLITERAL(RLVector4F){ 0, 0, 0, 0 }
#define RLVector4FOnes   CLITERAL(RLVector4F){ 1, 1, 1, 1 }

// A 3d rotation. W is the real part.
typedef struct RLQuaternion
{
    float X;
    float Y;
    float Z;
    float W;
#if defined(__cplusplus)
    static constexpr RLQuaternion Identity() { return RLQuaternion{ 0, 0, 0, 1 }; }
#endif
}RLQuaternion;

#define RLQuaternionIdentity  CLITERAL(RLQuaternion){ 0, 0, 0, 1 }

// 4 x 4 matrix, stored one column after another, the way shaders expect it: M[column * 4 + row].
// It transforms column vectors, so the translation is in M[12], M[13] and M[14].
typedef struct RLMatrix
{
    float M[16];
#if defined(__cplusplus)
    static constexpr RLMatrix Identity() { return RLMatrix{ { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } }; }
#endif
}RLMatrix;

#define RLMatrixIdentity  CLITERAL(RLMatrix){ { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } }

// A half-line in 3d. Direction has a length of 1.
typedef struct RLRay
{
    RLPoint3F Position;
    RLVector3F Direction;
}RLRay;

// A 3d box that is not rotated. Min has the smallest value along each axis.
typedef struct RLBoundingBox
{
    RLPoint3F Min;
    RLPoint3F Max;
}RLBoundingBox;

// 2d Rectangle that uses floats
typedef struct RLRectangle2F
{
    float X, Y, Width, Height;
}RLRectangle2F;

#define RLRectangle2FZeroes  CLITERAL(RLRectangle2F){ 0, 0, 0, 0 }


typedef struct RLTransform2D
{
    RLPoint2F Translation;
    float Rotation;
    RLVector2F Scale;

#if defined(__cplusplus)
    static constexpr RLTransform2D FromTranslation(const RLPoint2F& translation, float rotation = 0)
    {
        return RLTransform2D{ translation, rotation, { 1, 1 } };
    }
#endif
}RLTransform2D;

#define RLTransform2DIdentity  CLITERAL(RLTransform2D){ { 0, 0 }, 0, { 1, 1 } }

// The scale comes first, then the rotation and the translation. rlTransform3DToMatrix makes a matrix of it.
typedef struct RLTransform3D
{
    RLPoint3F Translation;
    RLQuaternion Rotation;
    RLVector3F Scale;
}RLTransform3D;

#define RLTransform3DIdentity  CLITERAL(RLTransform3D){ { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }
