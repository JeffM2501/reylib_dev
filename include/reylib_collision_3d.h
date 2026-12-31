#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"
#include "reylib_meshes.h"
#include "reylib_models.h"

// 3d collision checks. Shapes that only touch do not collide.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    RL_API bool rlCheckCollisionSpheres(RLPoint3F centerA, float radiusA, RLPoint3F centerB, float radiusB);
    RL_API bool rlCheckCollisionBoxes(RLBoundingBox a, RLBoundingBox b);
    RL_API bool rlCheckCollisionSphereBox(RLPoint3F center, float radius, RLBoundingBox box);

    // Where a ray first meets something. Everything is 0 if it does not.
    typedef struct RLRayCollision
    {
        bool Hit;
        float Distance;         // From the start of the ray
        RLPoint3F Point;
        RLVector3F Normal;      // Points straight away from the surface, on the side the ray comes from. Its length is 1.
    }RLRayCollision;

    // For what is under the mouse, use the ray from rlGetScreenToWorldRay. If several things are hit, the one with the smallest Distance is in front.
    // Rays do not have to be normalized. They only go forward, and hit flat things from both sides.

    // If the ray starts inside, these give the place where it leaves
    RL_API RLRayCollision rlGetRayCollisionSphere(RLRay ray, RLPoint3F center, float radius);
    RL_API RLRayCollision rlGetRayCollisionBox(RLRay ray, RLBoundingBox box);

    RL_API RLRayCollision rlGetRayCollisionTriangle(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c);

    // The corners go around the edge, and have to be on one plane
    RL_API RLRayCollision rlGetRayCollisionQuad(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c, RLPoint3F d);

    // A plane without an end. For the ground use the origin and the Y axis.
    RL_API RLRayCollision rlGetRayCollisionPlane(RLRay ray, RLPoint3F point, RLVector3F normal);

    // Checks every triangle of the mesh, so first check a box around it if there are many. Transform is the one it is drawn with, NULL is none.
    RL_API RLRayCollision rlGetRayCollisionMesh(RLRay ray, RLMeshData data, const RLMatrix* transform);
    RL_API RLRayCollision rlGetRayCollisionModel(RLRay ray, const RLModelData* data, const RLMatrix* transform);

#if defined(__cplusplus)
}

static inline RLRayCollision rlGetRayCollisionMesh(RLRay ray, RLMeshData data, const RLMatrix& transform) { return rlGetRayCollisionMesh(ray, data, &transform); }
static inline RLRayCollision rlGetRayCollisionModel(RLRay ray, const RLModelData& data, const RLMatrix& transform) { return rlGetRayCollisionModel(ray, &data, &transform); }
#endif
