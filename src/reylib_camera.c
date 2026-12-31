#include "reylib_camera.h"
#include "reylib_display.h"
#include "reylib_gpu.h"
#include "reylib_math.h"

void rlBeginCamera2D(RLCamera2D camera)
{
    RLMatrix matrix = rlGetCameraMatrix2D(camera);
    rlGpuSetView(NULL);
    rlGpuSetTransform(&matrix);
}

void rlEndCamera2D(void)
{
    rlGpuSetView(NULL);
}

RLPoint2F rlGetWorldToScreen2D(RLPoint2F position, RLCamera2D camera)
{
    RLVector2F offset = rlVector2FRotate(rlVector2FSubtract(position, camera.Target), camera.Rotation * RL_DEG2RAD);
    return rlVector2FAdd(camera.Offset, rlVector2FScale(offset, camera.Zoom));
}

RLPoint2F rlGetScreenToWorld2D(RLPoint2F position, RLCamera2D camera)
{
    if (camera.Zoom == 0)
        return camera.Target;

    RLVector2F offset = rlVector2FScale(rlVector2FSubtract(position, camera.Offset), 1.0f / camera.Zoom);
    return rlVector2FAdd(camera.Target, rlVector2FRotate(offset, -camera.Rotation * RL_DEG2RAD));
}

RLMatrix rlGetCameraMatrix2D(RLCamera2D camera)
{
    float sine = sinf(camera.Rotation * RL_DEG2RAD) * camera.Zoom;
    float cosine = cosf(camera.Rotation * RL_DEG2RAD) * camera.Zoom;

    RLMatrix result = rlMatrixTranslate(
        camera.Offset.X - camera.Target.X * cosine + camera.Target.Y * sine,
        camera.Offset.Y - camera.Target.X * sine - camera.Target.Y * cosine,
        0);

    result.M[0] = cosine;
    result.M[1] = sine;
    result.M[4] = -sine;
    result.M[5] = cosine;
    return result;
}

//----------------------------------------------------------------------------------
// 3D
//----------------------------------------------------------------------------------

// The same camera with real values in place of 0
static RLCamera3D GetCompleteCamera(const RLCamera3D* camera)
{
    RLCamera3D result = *camera;
    bool isOrthographic = camera->Projection == RLCP_ORTHOGRAPHIC;

    if (rlVector3FLengthSqr(result.Up) == 0)
        result.Up = RLVector3FUnitY;
    result.Up = rlVector3FNormalize(result.Up);

    // Without a direction it looks forward
    if (rlVector3FDistanceSqr(result.Position, result.Target) == 0)
        result.Target = rlVector3FSubtract(result.Position, RLVector3FUnitZ);

    if (result.FieldOfView <= 0)
        result.FieldOfView = isOrthographic ? 10.0f : 45.0f;
    else if (!isOrthographic)
        result.FieldOfView = fminf(result.FieldOfView, 179);

    if (result.NearPlane <= 0)
        result.NearPlane = 0.05f;
    if (result.FarPlane <= 0)
        result.FarPlane = 4000;
    if (result.FarPlane <= result.NearPlane)
        result.FarPlane = result.NearPlane * 2;

    return result;
}

// Half of what is visible from top to bottom. With perspective this is at a distance of 1.
static float GetHalfHeight(const RLCamera3D* complete)
{
    return complete->Projection == RLCP_ORTHOGRAPHIC ? complete->FieldOfView / 2 : tanf(complete->FieldOfView * RL_DEG2RAD / 2);
}

RLMatrix rlGetCameraViewMatrix3D(const RLCamera3D* camera)
{
    RLCamera3D complete = GetCompleteCamera(camera);
    return rlMatrixLookAt(complete.Position, complete.Target, complete.Up);
}

RLMatrix rlGetCameraProjectionMatrix3D(const RLCamera3D* camera, float aspect)
{
    RLCamera3D complete = GetCompleteCamera(camera);

    if (complete.Projection == RLCP_ORTHOGRAPHIC)
    {
        float top = GetHalfHeight(&complete);
        return rlMatrixOrtho(-top * aspect, top * aspect, -top, top, complete.NearPlane, complete.FarPlane);
    }

    return rlMatrixPerspective(complete.FieldOfView * RL_DEG2RAD, aspect, complete.NearPlane, complete.FarPlane);
}

// A window that is minimized can have no size
static RLVector2F GetUsableSize(RLVector2F size)
{
    return rlVector2FMax(size, RLVector2FOnes);
}

void rlBeginCamera3D(const RLCamera3D* camera)
{
    RLVector2F size = GetUsableSize(rlGpuGetTargetSize());
    RLCamera3D complete = GetCompleteCamera(camera);
    RLMatrix projection = rlGetCameraProjectionMatrix3D(camera, size.X / size.Y);

    RLGpuView view;
    view.View = rlGetCameraViewMatrix3D(camera);
    view.ViewProjection = rlMatrixMultiply(&projection, &view.View);
    view.NearPlane = complete.NearPlane;
    view.UnitsPerPixel = GetHalfHeight(&complete) * 2 / size.Y;
    view.IsOrthographic = complete.Projection == RLCP_ORTHOGRAPHIC;
    rlGpuSetView(&view);
}

void rlEndCamera3D(void)
{
    rlGpuSetView(NULL);
}

void rlBeginTransform3D(const RLMatrix* transform)
{
    if (rlGpuGetView())
        rlGpuSetTransform(transform);
}

void rlEndTransform3D(void)
{
    if (rlGpuGetView())
        rlGpuSetTransform(NULL);
}

void rlClearDepth(void)
{
    rlGpuClearDepth();
}

RLVector3F rlGetWorldToView3D(RLPoint3F position, const RLCamera3D* camera, RLVector2F viewSize)
{
    viewSize = GetUsableSize(viewSize);
    RLCamera3D complete = GetCompleteCamera(camera);
    RLMatrix view = rlGetCameraViewMatrix3D(camera);
    RLVector3F local = rlVector3FTransform(position, &view);
    float depth = -local.Z;

    float unitsPerPixel = GetHalfHeight(&complete) * 2 / viewSize.Y;
    if (complete.Projection != RLCP_ORTHOGRAPHIC)
        unitsPerPixel *= fmaxf(fabsf(depth), RL_EPSILON);

    RLVector3F result = { viewSize.X / 2 + local.X / unitsPerPixel, viewSize.Y / 2 - local.Y / unitsPerPixel, depth };
    return result;
}

RLRay rlGetViewToWorldRay(RLPoint2F position, const RLCamera3D* camera, RLVector2F viewSize)
{
    viewSize = GetUsableSize(viewSize);
    RLCamera3D complete = GetCompleteCamera(camera);
    RLMatrix view = rlGetCameraViewMatrix3D(camera);

    RLVector3F right = { view.M[0], view.M[4], view.M[8] };
    RLVector3F up = { view.M[1], view.M[5], view.M[9] };
    RLVector3F forward = { -view.M[2], -view.M[6], -view.M[10] };

    float unitsPerPixel = GetHalfHeight(&complete) * 2 / viewSize.Y;
    RLVector3F offset = rlVector3FAdd(
        rlVector3FScale(right, (position.X - viewSize.X / 2) * unitsPerPixel),
        rlVector3FScale(up, (viewSize.Y / 2 - position.Y) * unitsPerPixel));

    RLRay ray = { complete.Position, forward };
    if (complete.Projection == RLCP_ORTHOGRAPHIC)
        ray.Position = rlVector3FAdd(ray.Position, offset);
    else
        ray.Direction = rlVector3FNormalize(rlVector3FAdd(forward, offset));
    return ray;
}

RLVector3F rlGetWorldToScreen3D(RLPoint3F position, const RLCamera3D* camera)
{
    return rlGetWorldToView3D(position, camera, rlGetWindowSize());
}

RLRay rlGetScreenToWorldRay(RLPoint2F position, const RLCamera3D* camera)
{
    return rlGetViewToWorldRay(position, camera, rlGetWindowSize());
}

void rlMoveCamera3D(RLCamera3D* camera, RLVector3F distance, bool isLevel)
{
    RLMatrix view = rlGetCameraViewMatrix3D(camera);
    RLVector3F right = { view.M[0], view.M[4], view.M[8] };
    RLVector3F up = { view.M[1], view.M[5], view.M[9] };
    if (isLevel)
        up = GetCompleteCamera(camera).Up;
    RLVector3F forward = rlVector3FNormalize(rlVector3FCross(up, right));

    RLVector3F offset = rlVector3FScale(right, distance.X);
    offset = rlVector3FAdd(offset, rlVector3FScale(up, distance.Y));
    offset = rlVector3FAdd(offset, rlVector3FScale(forward, distance.Z));

    camera->Position = rlVector3FAdd(camera->Position, offset);
    camera->Target = rlVector3FAdd(camera->Target, offset);
}

// From the camera to its target, after turning
static RLVector3F GetTurnedOffset(const RLCamera3D* camera, float right, float up)
{
    RLCamera3D complete = GetCompleteCamera(camera);
    RLVector3F offset = rlVector3FSubtract(complete.Target, complete.Position);

    if (up != 0)
    {
        RLMatrix view = rlGetCameraViewMatrix3D(camera);
        RLVector3F axis = { view.M[0], view.M[4], view.M[8] };

        // Straight up and down there is no left and right anymore, so it stops a little before
        float angle = rlVector3FAngle(offset, complete.Up);
        float newAngle = rlClamp(angle - up * RL_DEG2RAD, 1 * RL_DEG2RAD, 179 * RL_DEG2RAD);
        offset = rlVector3FRotateByAxisAngle(offset, axis, angle - newAngle);
    }

    return rlVector3FRotateByAxisAngle(offset, complete.Up, -right * RL_DEG2RAD);
}

void rlTurnCamera3D(RLCamera3D* camera, float right, float up)
{
    camera->Target = rlVector3FAdd(camera->Position, GetTurnedOffset(camera, right, up));
}

void rlOrbitCamera3D(RLCamera3D* camera, float right, float up, float distanceScale)
{
    // At 0 the direction would be lost
    distanceScale = fmaxf(distanceScale, RL_EPSILON);
    camera->Position = rlVector3FSubtract(camera->Target, rlVector3FScale(GetTurnedOffset(camera, right, up), distanceScale));
}
