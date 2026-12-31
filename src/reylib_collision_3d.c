#include "reylib_collision_3d.h"
#include "reylib_math.h"

#include <stddef.h>

bool rlCheckCollisionSpheres(RLPoint3F centerA, float radiusA, RLPoint3F centerB, float radiusB)
{
    float distance = radiusA + radiusB;
    return rlVector3FDistanceSqr(centerA, centerB) < distance * distance;
}

bool rlCheckCollisionBoxes(RLBoundingBox a, RLBoundingBox b)
{
    return a.Min.X < b.Max.X && b.Min.X < a.Max.X
        && a.Min.Y < b.Max.Y && b.Min.Y < a.Max.Y
        && a.Min.Z < b.Max.Z && b.Min.Z < a.Max.Z;
}

bool rlCheckCollisionSphereBox(RLPoint3F center, float radius, RLBoundingBox box)
{
    return rlVector3FDistanceSqr(center, rlVector3FClamp(center, box.Min, box.Max)) < radius * radius;
}

static const RLRayCollision NoCollision = { 0 };

// Returns false if the ray has no direction
static bool NormalizeRay(RLRay* ray)
{
    ray->Direction = rlVector3FNormalize(ray->Direction);
    return rlVector3FLengthSqr(ray->Direction) > 0;
}

// Turns the normal to the side the ray comes from
static RLRayCollision MakeCollision(const RLRay* ray, float distance, RLVector3F normal)
{
    RLRayCollision result;
    result.Hit = true;
    result.Distance = distance;
    result.Point = rlVector3FAdd(ray->Position, rlVector3FScale(ray->Direction, distance));
    result.Normal = rlVector3FDot(normal, ray->Direction) > 0 ? rlVector3FNegate(normal) : normal;
    return result;
}

RLRayCollision rlGetRayCollisionSphere(RLRay ray, RLPoint3F center, float radius)
{
    if (!NormalizeRay(&ray))
        return NoCollision;

    // The place on the ray that is nearest to the center
    RLVector3F toCenter = rlVector3FSubtract(center, ray.Position);
    float middle = rlVector3FDot(toCenter, ray.Direction);
    float missedBySqr = rlVector3FLengthSqr(rlVector3FSubtract(toCenter, rlVector3FScale(ray.Direction, middle)));
    if (radius == 0 || missedBySqr > radius * radius)
        return NoCollision;

    float half = sqrtf(radius * radius - missedBySqr);
    float distance = middle - half >= 0 ? middle - half : middle + half;
    if (distance < 0)
        return NoCollision;

    RLPoint3F point = rlVector3FAdd(ray.Position, rlVector3FScale(ray.Direction, distance));
    return MakeCollision(&ray, distance, rlVector3FNormalize(rlVector3FSubtract(point, center)));
}

RLRayCollision rlGetRayCollisionBox(RLRay ray, RLBoundingBox box)
{
    if (!NormalizeRay(&ray))
        return NoCollision;

    const float position[3] = { ray.Position.X, ray.Position.Y, ray.Position.Z };
    const float direction[3] = { ray.Direction.X, ray.Direction.Y, ray.Direction.Z };
    const float smallest[3] = { box.Min.X, box.Min.Y, box.Min.Z };
    const float largest[3] = { box.Max.X, box.Max.Y, box.Max.Z };

    // The ray is in the box while it is between both sides along every axis
    float enter = -INFINITY, leave = INFINITY;
    int enterAxis = 0, leaveAxis = 0;
    for (int i = 0; i < 3; i++)
    {
        if (direction[i] == 0)
        {
            if (position[i] < smallest[i] || position[i] > largest[i])
                return NoCollision;
            continue;
        }

        float first = (smallest[i] - position[i]) / direction[i];
        float second = (largest[i] - position[i]) / direction[i];
        if (fminf(first, second) > enter)
        {
            enter = fminf(first, second);
            enterAxis = i;
        }
        if (fmaxf(first, second) < leave)
        {
            leave = fmaxf(first, second);
            leaveAxis = i;
        }
    }

    if (enter > leave || leave < 0)
        return NoCollision;

    int axis = enter >= 0 ? enterAxis : leaveAxis;
    RLVector3F normal = { axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f };
    return MakeCollision(&ray, enter >= 0 ? enter : leave, normal);
}

RLRayCollision rlGetRayCollisionPlane(RLRay ray, RLPoint3F point, RLVector3F normal)
{
    normal = rlVector3FNormalize(normal);
    if (!NormalizeRay(&ray))
        return NoCollision;

    float speed = rlVector3FDot(normal, ray.Direction);
    if (fabsf(speed) < RL_EPSILON)
        return NoCollision;

    float distance = rlVector3FDot(normal, rlVector3FSubtract(point, ray.Position)) / speed;
    return distance >= 0 ? MakeCollision(&ray, distance, normal) : NoCollision;
}

RLRayCollision rlGetRayCollisionTriangle(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c)
{
    if (!NormalizeRay(&ray))
        return NoCollision;

    // Moeller and Trumbore: solves for the distance and the position between the corners at once
    RLVector3F ab = rlVector3FSubtract(b, a);
    RLVector3F ac = rlVector3FSubtract(c, a);
    RLVector3F normal = rlVector3FCross(ab, ac);

    float determinant = -rlVector3FDot(ray.Direction, normal);
    if (fabsf(determinant) <= RL_EPSILON * rlVector3FLength(normal))
        return NoCollision;

    RLVector3F offset = rlVector3FSubtract(ray.Position, a);
    RLVector3F side = rlVector3FCross(offset, ray.Direction);
    float amountB = rlVector3FDot(ac, side) / determinant;
    float amountC = -rlVector3FDot(ab, side) / determinant;
    float distance = rlVector3FDot(offset, normal) / determinant;

    // A little more than the triangle, so that nothing gets through between two that share an edge
    if (distance < 0 || amountB < -RL_EPSILON || amountC < -RL_EPSILON || amountB + amountC > 1 + RL_EPSILON)
        return NoCollision;

    return MakeCollision(&ray, distance, rlVector3FNormalize(normal));
}

RLRayCollision rlGetRayCollisionQuad(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c, RLPoint3F d)
{
    RLRayCollision result = rlGetRayCollisionTriangle(ray, a, b, c);
    return result.Hit ? result : rlGetRayCollisionTriangle(ray, a, c, d);
}

RLRayCollision rlGetRayCollisionMesh(RLRay ray, RLMeshData data, const RLMatrix* transform)
{
    // It is faster to move the ray into the mesh than the whole mesh into the world
    RLMatrix inverse = RLMatrixIdentity;
    if (!NormalizeRay(&ray) || !data.Vertices || (transform && !rlMatrixInvert(transform, &inverse)))
        return NoCollision;

    RLRay local;
    local.Position = rlVector3FTransform(ray.Position, &inverse);
    local.Direction = rlVector3FSubtract(rlVector3FTransform(rlVector3FAdd(ray.Position, ray.Direction), &inverse), local.Position);

    RLRayCollision nearest = NoCollision;
    uint32_t count = data.Indices ? data.IndexCount : data.VertexCount;
    for (uint32_t i = 0; i + 2 < count; i += 3)
    {
        uint32_t a = data.Indices ? data.Indices[i] : i;
        uint32_t b = data.Indices ? data.Indices[i + 1] : i + 1;
        uint32_t c = data.Indices ? data.Indices[i + 2] : i + 2;
        if (a >= data.VertexCount || b >= data.VertexCount || c >= data.VertexCount)
            continue;

        RLRayCollision collision = rlGetRayCollisionTriangle(local, data.Vertices[a].Position, data.Vertices[b].Position, data.Vertices[c].Position);
        if (collision.Hit && (!nearest.Hit || collision.Distance < nearest.Distance))
            nearest = collision;
    }

    if (!nearest.Hit || !transform)
        return nearest;

    // Normals turn like the rows of the inverse, or they would not stay straight when the sides are scaled differently
    const float* m = inverse.M;
    RLVector3F n = nearest.Normal;
    RLVector3F normal = { m[0] * n.X + m[1] * n.Y + m[2] * n.Z, m[4] * n.X + m[5] * n.Y + m[6] * n.Z, m[8] * n.X + m[9] * n.Y + m[10] * n.Z };
    float distance = rlVector3FDistance(ray.Position, rlVector3FTransform(nearest.Point, transform));
    return MakeCollision(&ray, distance, rlVector3FNormalize(normal));
}

RLRayCollision rlGetRayCollisionModel(RLRay ray, const RLModelData* data, const RLMatrix* transform)
{
    RLRayCollision nearest = NoCollision;
    for (uint32_t i = 0; data->Parts && i < data->PartCount; i++)
    {
        const RLModelPart* part = &data->Parts[i];
        if (part->Mesh >= data->MeshCount)
            continue;

        // With bones it has to be moved to where they are first
        RLRayCollision collision = NoCollision;
        if (data->BoneCount > 0 && (part->Bone >= 0 || part->Skin >= 0))
        {
            RLMeshData mesh = rlNewMeshDataFromPose(data, i, NULL);
            collision = rlGetRayCollisionMesh(ray, mesh, transform);
            rlDestroyMeshData(mesh);
        }
        else
        {
            RLMatrix place = transform ? rlMatrixMultiply(transform, &part->Transform) : part->Transform;
            collision = rlGetRayCollisionMesh(ray, data->Meshes[part->Mesh], &place);
        }
        if (collision.Hit && (!nearest.Hit || collision.Distance < nearest.Distance))
            nearest = collision;
    }
    return nearest;
}
