#pragma once

// C++ operators for the common structures. They are free functions, so the structures stay plain C.
//
//  - Vector * vector and vector / vector work on each component.
//  - quaternion * vector rotates the vector, quaternion * quaternion applies the right one first.
//  - matrix * matrix applies the right one first, the same as rlMatrixMultiply.
//  - == is exact. To allow for rounding errors use the rl...Equals functions.

#if defined(__cplusplus)

#include "reylib_math.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"

// RLVector2F
constexpr RLVector2F operator+(const RLVector2F& a, const RLVector2F& b) { return RLVector2F{ a.X + b.X, a.Y + b.Y }; }
constexpr RLVector2F operator-(const RLVector2F& a, const RLVector2F& b) { return RLVector2F{ a.X - b.X, a.Y - b.Y }; }
constexpr RLVector2F operator-(const RLVector2F& v) { return RLVector2F{ -v.X, -v.Y }; }
constexpr RLVector2F operator*(const RLVector2F& v, float scale) { return RLVector2F{ v.X * scale, v.Y * scale }; }
constexpr RLVector2F operator*(float scale, const RLVector2F& v) { return v * scale; }
constexpr RLVector2F operator*(const RLVector2F& a, const RLVector2F& b) { return RLVector2F{ a.X * b.X, a.Y * b.Y }; }
constexpr RLVector2F operator/(const RLVector2F& a, const RLVector2F& b) { return RLVector2F{ a.X / b.X, a.Y / b.Y }; }
constexpr RLVector2F operator/(const RLVector2F& v, float divisor) { return RLVector2F{ v.X / divisor, v.Y / divisor }; }
inline RLVector2F& operator+=(RLVector2F& a, const RLVector2F& b) { return a = a + b; }
inline RLVector2F& operator-=(RLVector2F& a, const RLVector2F& b) { return a = a - b; }
inline RLVector2F& operator*=(RLVector2F& a, float b) { return a = a * b; }
inline RLVector2F& operator*=(RLVector2F& a, const RLVector2F& b) { return a = a * b; }
inline RLVector2F& operator/=(RLVector2F& a, const RLVector2F& b) { return a = a / b; }
inline RLVector2F& operator/=(RLVector2F& a, float b) { return a = a / b; }
constexpr bool operator==(const RLVector2F& a, const RLVector2F& b) { return a.X == b.X && a.Y == b.Y; }
constexpr bool operator!=(const RLVector2F& a, const RLVector2F& b) { return !(a == b); }

// RLVector3F
constexpr RLVector3F operator+(const RLVector3F& a, const RLVector3F& b) { return RLVector3F{ a.X + b.X, a.Y + b.Y, a.Z + b.Z }; }
constexpr RLVector3F operator-(const RLVector3F& a, const RLVector3F& b) { return RLVector3F{ a.X - b.X, a.Y - b.Y, a.Z - b.Z }; }
constexpr RLVector3F operator-(const RLVector3F& v) { return RLVector3F{ -v.X, -v.Y, -v.Z }; }
constexpr RLVector3F operator*(const RLVector3F& v, float scale) { return RLVector3F{ v.X * scale, v.Y * scale, v.Z * scale }; }
constexpr RLVector3F operator*(float scale, const RLVector3F& v) { return v * scale; }
constexpr RLVector3F operator*(const RLVector3F& a, const RLVector3F& b) { return RLVector3F{ a.X * b.X, a.Y * b.Y, a.Z * b.Z }; }
constexpr RLVector3F operator/(const RLVector3F& a, const RLVector3F& b) { return RLVector3F{ a.X / b.X, a.Y / b.Y, a.Z / b.Z }; }
constexpr RLVector3F operator/(const RLVector3F& v, float divisor) { return RLVector3F{ v.X / divisor, v.Y / divisor, v.Z / divisor }; }
inline RLVector3F& operator+=(RLVector3F& a, const RLVector3F& b) { return a = a + b; }
inline RLVector3F& operator-=(RLVector3F& a, const RLVector3F& b) { return a = a - b; }
inline RLVector3F& operator*=(RLVector3F& a, float b) { return a = a * b; }
inline RLVector3F& operator*=(RLVector3F& a, const RLVector3F& b) { return a = a * b; }
inline RLVector3F& operator/=(RLVector3F& a, const RLVector3F& b) { return a = a / b; }
inline RLVector3F& operator/=(RLVector3F& a, float b) { return a = a / b; }
constexpr bool operator==(const RLVector3F& a, const RLVector3F& b) { return a.X == b.X && a.Y == b.Y && a.Z == b.Z; }
constexpr bool operator!=(const RLVector3F& a, const RLVector3F& b) { return !(a == b); }

// RLVector4F
constexpr RLVector4F operator+(const RLVector4F& a, const RLVector4F& b) { return RLVector4F{ a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W }; }
constexpr RLVector4F operator-(const RLVector4F& a, const RLVector4F& b) { return RLVector4F{ a.X - b.X, a.Y - b.Y, a.Z - b.Z, a.W - b.W }; }
constexpr RLVector4F operator-(const RLVector4F& v) { return RLVector4F{ -v.X, -v.Y, -v.Z, -v.W }; }
constexpr RLVector4F operator*(const RLVector4F& v, float scale) { return RLVector4F{ v.X * scale, v.Y * scale, v.Z * scale, v.W * scale }; }
constexpr RLVector4F operator*(float scale, const RLVector4F& v) { return v * scale; }
constexpr RLVector4F operator*(const RLVector4F& a, const RLVector4F& b) { return RLVector4F{ a.X * b.X, a.Y * b.Y, a.Z * b.Z, a.W * b.W }; }
constexpr RLVector4F operator/(const RLVector4F& a, const RLVector4F& b) { return RLVector4F{ a.X / b.X, a.Y / b.Y, a.Z / b.Z, a.W / b.W }; }
constexpr RLVector4F operator/(const RLVector4F& v, float divisor) { return RLVector4F{ v.X / divisor, v.Y / divisor, v.Z / divisor, v.W / divisor }; }
inline RLVector4F& operator+=(RLVector4F& a, const RLVector4F& b) { return a = a + b; }
inline RLVector4F& operator-=(RLVector4F& a, const RLVector4F& b) { return a = a - b; }
inline RLVector4F& operator*=(RLVector4F& a, float b) { return a = a * b; }
inline RLVector4F& operator*=(RLVector4F& a, const RLVector4F& b) { return a = a * b; }
inline RLVector4F& operator/=(RLVector4F& a, const RLVector4F& b) { return a = a / b; }
inline RLVector4F& operator/=(RLVector4F& a, float b) { return a = a / b; }
constexpr bool operator==(const RLVector4F& a, const RLVector4F& b) { return a.X == b.X && a.Y == b.Y && a.Z == b.Z && a.W == b.W; }
constexpr bool operator!=(const RLVector4F& a, const RLVector4F& b) { return !(a == b); }

// RLQuaternion
constexpr RLQuaternion operator+(const RLQuaternion& a, const RLQuaternion& b) { return RLQuaternion{ a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W }; }
constexpr RLQuaternion operator-(const RLQuaternion& a, const RLQuaternion& b) { return RLQuaternion{ a.X - b.X, a.Y - b.Y, a.Z - b.Z, a.W - b.W }; }
constexpr RLQuaternion operator-(const RLQuaternion& v) { return RLQuaternion{ -v.X, -v.Y, -v.Z, -v.W }; }
constexpr RLQuaternion operator*(const RLQuaternion& v, float scale) { return RLQuaternion{ v.X * scale, v.Y * scale, v.Z * scale, v.W * scale }; }
constexpr RLQuaternion operator*(float scale, const RLQuaternion& v) { return v * scale; }
inline RLQuaternion& operator+=(RLQuaternion& a, const RLQuaternion& b) { return a = a + b; }
inline RLQuaternion& operator-=(RLQuaternion& a, const RLQuaternion& b) { return a = a - b; }
inline RLQuaternion& operator*=(RLQuaternion& a, float b) { return a = a * b; }
inline RLQuaternion operator*(const RLQuaternion& a, const RLQuaternion& b) { return rlQuaternionMultiply(a, b); }
inline RLQuaternion& operator*=(RLQuaternion& a, const RLQuaternion& b) { return a = a * b; }
inline RLVector3F operator*(const RLQuaternion& q, const RLVector3F& v) { return rlVector3FRotateByQuaternion(v, q); }
constexpr bool operator==(const RLQuaternion& a, const RLQuaternion& b) { return a.X == b.X && a.Y == b.Y && a.Z == b.Z && a.W == b.W; }
constexpr bool operator!=(const RLQuaternion& a, const RLQuaternion& b) { return !(a == b); }

// RLMatrix
inline RLMatrix operator+(const RLMatrix& a, const RLMatrix& b) { return rlMatrixAdd(a, b); }
inline RLMatrix operator-(const RLMatrix& a, const RLMatrix& b) { return rlMatrixSubtract(a, b); }
inline RLMatrix operator*(const RLMatrix& a, const RLMatrix& b) { return rlMatrixMultiply(a, b); }
inline RLVector4F operator*(const RLMatrix& matrix, const RLVector4F& v) { return rlVector4FTransform(v, matrix); }
inline RLMatrix operator*(const RLMatrix& matrix, float value) { return rlMatrixMultiplyValue(matrix, value); }
inline RLMatrix operator*(float value, const RLMatrix& matrix) { return rlMatrixMultiplyValue(matrix, value); }
inline RLMatrix& operator+=(RLMatrix& a, const RLMatrix& b) { return a = a + b; }
inline RLMatrix& operator-=(RLMatrix& a, const RLMatrix& b) { return a = a - b; }
inline RLMatrix& operator*=(RLMatrix& a, const RLMatrix& b) { return a = a * b; }
inline RLMatrix& operator*=(RLMatrix& a, float value) { return a = a * value; }
inline bool operator==(const RLMatrix& a, const RLMatrix& b)
{
    for (int i = 0; i < 16; i++)
    {
        if (a.M[i] != b.M[i])
            return false;
    }
    return true;
}
inline bool operator!=(const RLMatrix& a, const RLMatrix& b) { return !(a == b); }

// RLRectangle2F
constexpr bool operator==(const RLRectangle2F& a, const RLRectangle2F& b) { return a.X == b.X && a.Y == b.Y && a.Width == b.Width && a.Height == b.Height; }
constexpr bool operator!=(const RLRectangle2F& a, const RLRectangle2F& b) { return !(a == b); }

// RLColor
constexpr bool operator==(const RLColor& a, const RLColor& b) { return a.R == b.R && a.G == b.G && a.B == b.B && a.A == b.A; }
constexpr bool operator!=(const RLColor& a, const RLColor& b) { return !(a == b); }

#endif
