#pragma once

#include "reylib_lib_utils.h"
#include "reylib_animation.h"
#include "reylib_geometry_types.h"
#include "reylib_meshes.h"
#include "reylib_models.h"

// Meshes and models that are collected first and drawn later, so that other threads can do most of the work.
//
// Every thread fills its own list, and the main thread draws them when the threads are done:
//
//     rlClearMeshList(list);                       // in any thread
//     rlAddModelPose(list, &robot, &pose, &place, WHITE);
//
//     rlBeginCamera3D(&camera);                    // in the main thread
//     rlDrawMeshList(list);
//     rlEndCamera3D();
//
// Two threads must not use the same list at the same time, also not to draw it. Several can add the same mesh, model or pose
// as long as nothing changes it. What is in a list must not be destroyed before the list was drawn for the last time or cleared.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    typedef struct RLMeshList
    {
        void* List;             // NULL if it could not be created, it is then still safe to use
    }RLMeshList;

    RL_API RLMeshList rlNewMeshList(void);
    RL_API void rlDestroyMeshList(RLMeshList list);

    // Takes everything out. The memory is kept for the next frame, so this is faster than a new list.
    RL_API void rlClearMeshList(RLMeshList list);

    // These are the same as the functions that draw, but they also work without a camera. Everything except the mesh itself is copied.
    RL_API void rlAddMesh(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform);
    RL_API void rlAddMeshInstanced(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count);
    RL_API void rlAddModel(RLMeshList list, const RLModel* model, const RLMatrix* transform, RLColor tint);
    RL_API void rlAddModelPose(RLMeshList list, const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint);
    RL_API void rlAddModelInstanced(RLMeshList list, const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint);

    // Only in the main thread, and only between rlBeginCamera3D and rlEndCamera3D. Draws everything in the order that it was added.
    // The lights, shader, blend mode and rlBeginTransform3D are those from now. The list stays as it is, so it can be drawn again,
    // for example for a shadow or the other half of a split screen.
    RL_API void rlDrawMeshList(RLMeshList list);

#if defined(__cplusplus)
}

static inline void rlAddMesh(RLMeshList list, const RLMesh& mesh, const RLMaterial& material, const RLMatrix& transform) { rlAddMesh(list, &mesh, &material, &transform); }
static inline void rlAddMeshInstanced(RLMeshList list, const RLMesh& mesh, const RLMaterial& material, const RLMatrix* transforms, uint32_t count) { rlAddMeshInstanced(list, &mesh, &material, transforms, count); }
static inline void rlAddModel(RLMeshList list, const RLModel& model, const RLMatrix& transform, RLColor tint) { rlAddModel(list, &model, &transform, tint); }
static inline void rlAddModelPose(RLMeshList list, const RLModel& model, const RLPose& pose, const RLMatrix& transform, RLColor tint) { rlAddModelPose(list, &model, &pose, &transform, tint); }
static inline void rlAddModelInstanced(RLMeshList list, const RLModel& model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint) { rlAddModelInstanced(list, &model, poses, transforms, count, tint); }
#endif
