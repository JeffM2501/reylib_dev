// Checks the maths functions and the C++ operators. Needs no window or GPU.

#include <cstdio>
#include <initializer_list>
#include <type_traits>

#include "reylib.h"

static int Failures = 0;

static void Check(bool passed, const char* name)
{
    printf("%s  %s\n", passed ? "ok  " : "FAIL", name);
    if (!passed)
        Failures++;
}

static bool Near(float a, float b) { return fabsf(a - b) < 0.0005f; }
static bool Near(const RLVector2F& a, const RLVector2F& b) { return Near(a.X, b.X) && Near(a.Y, b.Y); }
static bool Near(const RLVector3F& a, const RLVector3F& b) { return Near(a.X, b.X) && Near(a.Y, b.Y) && Near(a.Z, b.Z); }
static bool Near(const RLMatrix& a, const RLMatrix& b)
{
    for (int i = 0; i < 16; i++)
    {
        if (!Near(a.M[i], b.M[i]))
            return false;
    }
    return true;
}
static bool SameRotation(const RLQuaternion& a, const RLQuaternion& b) { return fabsf(rlQuaternionDot(a, b)) > 0.99999f; }

static const float Quarter = RL_PI / 2;

// The structures are shared with C, so they have to stay plain
static_assert(std::is_aggregate_v<RLVector3F> && std::is_trivial_v<RLVector3F>, "RLVector3F must stay a plain C structure");
static_assert(std::is_aggregate_v<RLVector4F> && std::is_trivial_v<RLVector4F>, "RLVector4F must stay a plain C structure");
static_assert(std::is_aggregate_v<RLQuaternion> && std::is_trivial_v<RLQuaternion>, "RLQuaternion must stay a plain C structure");
static_assert(std::is_aggregate_v<RLMatrix> && std::is_trivial_v<RLMatrix>, "RLMatrix must stay a plain C structure");
static_assert(sizeof(RLMatrix) == 64, "RLMatrix has to match a shader matrix");
static_assert(RLVector2F{ 1, 2 } + RLVector2F{ 3, 4 } * 2.0f == RLVector2F{ 7, 10 }, "Vector operators work at compile time");

static void TestNumbers()
{
    Check(rlClamp(5, 0, 3) == 3 && rlClamp(-5, 0, 3) == 0 && rlClamp(2, 0, 3) == 2, "rlClamp");
    Check(rlLerp(10, 20, 0.25f) == 12.5f, "rlLerp");
    Check(rlRemap(5, 0, 10, 100, 200) == 150 && rlNormalize(1, 2, 2) == 0, "rlRemap and rlNormalize");
    Check(Near(rlWrap(370, 0, 360), 10) && Near(rlWrap(-10, 0, 360), 350) && rlWrap(360, 0, 360) == 0 && rlWrap(-1e-9f, 0, 360) < 360, "rlWrap");
    Check(rlFloatEquals(0.1f + 0.2f, 0.3f) && !rlFloatEquals(1, 1.001f), "rlFloatEquals");
}

static void TestVectors()
{
    Check(Near(rlVector2FRotate(RLVector2F::UnitX(), Quarter), RLVector2F::UnitY()), "rlVector2FRotate");
    Check(Near(rlVector2FAngle(RLVector2F{ 0, 2 }, RLVector2F{ 3, 0 }), -Quarter), "rlVector2FAngle");
    Check(Near(rlVector2FLineAngle(RLVector2F{ 1, 1 }, RLVector2F{ 1, 5 }), Quarter), "rlVector2FLineAngle");
    Check(rlVector2FMoveTowards(RLVector2F{ 0, 0 }, RLVector2F{ 3, 4 }, 100) == RLVector2F{ 3, 4 }
        && Near(rlVector2FMoveTowards(RLVector2F{ 0, 0 }, RLVector2F{ 3, 4 }, 2.5f), RLVector2F{ 1.5f, 2 }), "rlVector2FMoveTowards");
    Check(Near(rlVector2FReflect(RLVector2F{ 1, -1 }, RLVector2F{ 0, 1 }), RLVector2F{ 1, 1 }), "rlVector2FReflect");
    Check(Near(rlVector2FLength(rlVector2FClampLength(RLVector2F{ 30, 40 }, 0, 5)), 5), "rlVector2FClampLength");
    Check(rlVector3FNormalize(RLVector3F::Zeros()) == RLVector3F::Zeros(), "Normalizing a zero vector");
    Check(rlVector3FCross(RLVector3F::UnitX(), RLVector3F::UnitY()) == RLVector3F::UnitZ(), "rlVector3FCross");

    RLVector3F v{ 1, 2, 3 }, onto{ 0, 5, 0 };
    Check(Near(rlVector3FProject(v, onto), RLVector3F{ 0, 2, 0 }) && Near(rlVector3FReject(v, onto), RLVector3F{ 1, 0, 3 }), "rlVector3FProject and Reject");
    Check(Near(rlVector3FDot(v, rlVector3FPerpendicular(v)), 0), "rlVector3FPerpendicular");
    Check(Near(rlVector3FBarycenter(RLVector3F{ 0.25f, 0.5f, 0 }, RLVector3F::Zeros(), RLVector3F::UnitX(), RLVector3F::UnitY()), RLVector3F{ 0.25f, 0.25f, 0.5f }), "rlVector3FBarycenter");
    Check(Near(rlVector3FRotateByAxisAngle(RLVector3F::UnitX(), RLVector3F{ 0, 0, 9 }, Quarter), RLVector3F::UnitY()), "rlVector3FRotateByAxisAngle");
}

static void TestMatrices()
{
    RLMatrix move = rlMatrixTranslate(10, 0, 0);
    RLMatrix turn = rlMatrixRotateZ(Quarter);

    Check(Near(rlVector3FTransform(RLVector3F::UnitX(), move * turn), RLVector3F{ 10, 1, 0 }), "move * turn rotates first");
    Check(Near(rlVector3FTransform(RLVector3F::UnitX(), turn * move), RLVector3F{ 0, 11, 0 }), "turn * move moves first");
    Check(Near(rlVector2FTransform(RLVector2F{ 1, 2 }, move), RLVector2F{ 11, 2 }), "rlVector2FTransform");

    RLVector3F angles{ 0.3f, -0.7f, 1.1f };
    Check(Near(rlMatrixRotateXYZ(angles), rlMatrixRotateZ(angles.Z) * rlMatrixRotateY(angles.Y) * rlMatrixRotateX(angles.X)), "rlMatrixRotateXYZ");
    Check(Near(rlMatrixRotate(RLVector3F{ 0, 3, 0 }, 0.4f), rlMatrixRotateY(0.4f)), "rlMatrixRotate");

    RLMatrix matrix = move * rlMatrixRotateXYZ(angles) * rlMatrixScale(2, 3, 4);
    RLMatrix inverse;
    Check(rlMatrixInvert(matrix, inverse) && Near(matrix * inverse, RLMatrix::Identity()), "rlMatrixInvert");
    Check(Near(rlMatrixDeterminant(matrix), 24), "rlMatrixDeterminant");
    Check(!rlMatrixInvert(rlMatrixScale(1, 0, 1), inverse) && inverse == RLMatrix::Identity(), "rlMatrixInvert refuses a flat matrix");
    Check(rlMatrixTranspose(rlMatrixTranspose(matrix)) == matrix, "rlMatrixTranspose");

    RLVector3F translation, scale;
    RLQuaternion rotation;
    rlMatrixDecompose(matrix, translation, rotation, scale);
    Check(Near(translation, RLVector3F{ 10, 0, 0 }) && Near(scale, RLVector3F{ 2, 3, 4 }) && SameRotation(rotation, rlQuaternionFromEuler(angles)), "rlMatrixDecompose");

    RLMatrix mirrored = rlMatrixCompose(RLVector3F{ 1, 2, 3 }, rlQuaternionFromEuler(angles), RLVector3F{ 2, -3, 4 });
    rlMatrixDecompose(mirrored, translation, rotation, scale);
    Check(Near(rlMatrixCompose(translation, rotation, scale), mirrored), "rlMatrixDecompose with a mirrored matrix");
}

static void TestProjections()
{
    RLMatrix screen = rlMatrixOrtho(0, 800, 600, 0, 0, 1);
    Check(Near(rlVector3FTransform(RLVector3F{ 0, 0, 0 }, screen), RLVector3F{ -1, 1, 0 })
        && Near(rlVector3FTransform(RLVector3F{ 800, 600, -1 }, screen), RLVector3F{ 1, -1, 1 }), "rlMatrixOrtho maps depth to 0 to 1");

    RLMatrix projection = rlMatrixPerspective(60 * RL_DEG2RAD, 16.0f / 9.0f, 0.1f, 100);
    RLVector4F nearPoint = projection * RLVector4F{ 0, 0, -0.1f, 1 };
    RLVector4F farPoint = projection * RLVector4F{ 0, 0, -100, 1 };
    Check(Near(nearPoint.Z / nearPoint.W, 0) && Near(farPoint.Z / farPoint.W, 1), "rlMatrixPerspective maps depth to 0 to 1");

    RLMatrix view = rlMatrixLookAt(RLVector3F{ 0, 0, 5 }, RLVector3F::Zeros(), RLVector3F::UnitY());
    Check(Near(rlVector3FTransform(RLVector3F{ 1, 2, 0 }, view), RLVector3F{ 1, 2, -5 }), "rlMatrixLookAt");

    RLMatrix down = rlMatrixLookAt(RLVector3F{ 0, 5, 0 }, RLVector3F::Zeros(), RLVector3F::UnitY());
    Check(Near(rlVector3FTransform(RLVector3F::Zeros(), down), RLVector3F{ 0, 0, -5 }) && Near(rlMatrixDeterminant(down), 1), "rlMatrixLookAt straight down");

    RLVector3F world{ 0.5f, -1, 2 };
    RLVector4F clip = projection * view * RLVector4F{ world.X, world.Y, world.Z, 1 };
    RLVector3F point{ clip.X / clip.W, clip.Y / clip.W, clip.Z / clip.W };
    Check(rlVector3FDistance(rlVector3FUnproject(point, projection, view), world) < 0.01f, "rlVector3FUnproject");
}

static void TestQuaternions()
{
    RLVector3F angles{ 0.3f, -0.7f, 1.1f };
    RLVector3F v{ 1, 2, 3 };
    RLQuaternion q = rlQuaternionFromEuler(angles);

    Check(Near(rlQuaternionToMatrix(q), rlMatrixRotateXYZ(angles)), "rlQuaternionFromEuler matches rlMatrixRotateXYZ");
    Check(Near(rlQuaternionToEuler(q), angles), "rlQuaternionToEuler");
    Check(Near(q * v, rlVector3FTransform(v, rlQuaternionToMatrix(q))), "quaternion * vector");

    RLQuaternion turn = rlQuaternionFromAxisAngle(RLVector3F::UnitY(), 2.5f);
    Check(Near((turn * q) * v, turn * (q * v)), "quaternion * quaternion applies the right one first");
    Check(SameRotation(q * rlQuaternionInvert(q), RLQuaternion::Identity()), "rlQuaternionInvert");

    bool matrices = true;
    for (float angle = -3; angle <= 3; angle += 0.5f)
    {
        for (RLVector3F axis : { RLVector3F::UnitX(), RLVector3F::UnitY(), RLVector3F::UnitZ() })
        {
            RLQuaternion rotation = rlQuaternionFromAxisAngle(axis, angle);
            matrices = matrices && SameRotation(rlQuaternionFromMatrix(rlQuaternionToMatrix(rotation)), rotation);
        }
    }
    Check(matrices, "rlQuaternionFromMatrix for every axis");

    RLVector3F axis;
    float angle;
    rlQuaternionToAxisAngle(turn, &axis, &angle);
    Check(Near(axis, RLVector3F::UnitY()) && Near(angle, 2.5f), "rlQuaternionToAxisAngle");

    RLQuaternion half = rlQuaternionSlerp(RLQuaternion::Identity(), turn, 0.5f);
    Check(SameRotation(half, rlQuaternionFromAxisAngle(RLVector3F::UnitY(), 1.25f)), "rlQuaternionSlerp");
    Check(SameRotation(rlQuaternionSlerp(RLQuaternion::Identity(), -turn, 0.5f), half), "rlQuaternionSlerp takes the short way");
    Check(rlQuaternionEquals(q, -q) && !rlQuaternionEquals(q, turn), "rlQuaternionEquals");

    Check(Near(rlQuaternionFromVector3FToVector3F(RLVector3F::UnitX(), RLVector3F{ 0, 0, 7 }) * RLVector3F::UnitX(), RLVector3F::UnitZ())
        && Near(rlQuaternionFromVector3FToVector3F(RLVector3F::UnitX(), -RLVector3F::UnitX()) * RLVector3F::UnitX(), -RLVector3F::UnitX()),
        "rlQuaternionFromVector3FToVector3F, also for opposite directions");
}

static void TestOperators()
{
    RLVector3F v{ 1, 2, 3 };
    v += RLVector3F::Ones();
    v *= 2;
    v -= RLVector3F{ 4, 0, 0 };
    v /= RLVector3F{ 1, 2, 4 };
    Check(v == RLVector3F{ 0, 3, 2 } && v != RLVector3F::Zeros(), "Vector assignment operators");
    Check(2.0f * v == v * 2.0f && -v + v == RLVector3F::Zeros() && v / 2.0f == RLVector3F{ 0, 1.5f, 1 }, "Vector operators");

    RLMatrix matrix = rlMatrixTranslate(1, 2, 3);
    matrix *= rlMatrixTranslate(1, 1, 1);
    Check(matrix == rlMatrixTranslate(2, 3, 4) && matrix + matrix == 2.0f * matrix, "Matrix operators");
    Check(RED == RED && RED != BLUE, "Color operators");
    Check(RLRectangle2F{ 1, 2, 3, 4 } == RLRectangle2F{ 1, 2, 3, 4 } && RLRectangle2F{ 1, 2, 3, 4 } != RLRectangle2F{ 1, 2, 3, 5 }, "Rectangle operators");
}

int main()
{
    TestNumbers();
    TestVectors();
    TestMatrices();
    TestProjections();
    TestQuaternions();
    TestOperators();

    printf("%d failed\n", Failures);
    return Failures == 0 ? 0 : 1;
}
