#pragma once

#include "reylib_lib_utils.h"
#include "reylib_animation.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"
#include "reylib_meshes.h"
#include "reylib_textures.h"

// Models are several meshes that belong together, with their materials and textures.
// To load them from files, see reylib_io_model.h.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // One mesh at one place. Several parts can use the same mesh.
    typedef struct RLModelPart
    {
        uint32_t Mesh;          // Position in the Meshes of the model
        uint32_t Material;      // Position in the Materials
        RLMatrix Transform;     // From the mesh to the model, or to its bone if it has one. Not used with a skin.
        int32_t Bone;           // The bone that it is attached to, or -1
        int32_t Skin;           // Position in the Skins if it bends, or -1
    }RLModelPart;

    typedef struct RLMaterialData
    {
        // Everything except the Texture inside of its Texture. Filter and Wrap are used.
        RLMaterial Material;
        int32_t Image;          // Position in the Images, or -1 if it has none
    }RLMaterialData;

    // A model in CPU memory. All arrays have to come from rlMemAlloc, rlDestroyModelData frees them and what is in them.
    // Parts are drawn in their order, so transparent ones belong at the end. Parts is NULL in data that failed to load.
    typedef struct RLModelData
    {
        RLMeshData* Meshes;
        RLMaterialData* Materials;
        RLImage* Images;
        RLModelPart* Parts;

        // Only for models that can move, all of these can be NULL
        RLBone* Bones;
        RLSkin* Skins;
        RLAnimation* Animations;

        uint32_t MeshCount;
        uint32_t MaterialCount;
        uint32_t ImageCount;
        uint32_t PartCount;
        uint32_t BoneCount;
        uint32_t SkinCount;
        uint32_t AnimationCount;
    }RLModelData;

    RL_API void rlDestroyModelData(const RLModelData* data);

    typedef struct RLModel
    {
        RLMesh* Meshes;
        RLMaterial* Materials;  // Can be changed at any time
        RLTexture* Textures;    // Destroyed with the model, also if no material uses them
        RLModelPart* Parts;     // Can be changed too, for example to turn a wheel. NULL if the model could not be created.
        RLBone* Bones;          // NULL if it can not move
        RLSkin* Skins;
        RLAnimation* Animations;

        uint32_t MeshCount;
        uint32_t MaterialCount;
        uint32_t TextureCount;
        uint32_t PartCount;
        uint32_t BoneCount;
        uint32_t SkinCount;
        uint32_t AnimationCount;

        RLBoundingBox Bounds;   // Of all parts together, as they were when the model was created and without an animation
    }RLModel;

    // The data is not needed afterwards, but rlGetRayCollisionModel uses it. The textures get mipmaps.
    // Loading and destroying works in any thread. To draw from other threads, see reylib_mesh_lists.h.
    RL_API RLModel rlLoadModelFromData(const RLModelData* data);
    RL_API void rlDestroyModel(const RLModel* model);

    // Only draws between rlBeginCamera3D and rlEndCamera3D. The transform places it in the world, NULL is the middle of it.
    // The tint is multiplied with the colors of the materials, WHITE changes nothing.
    RL_API void rlDrawModel(const RLModel* model, const RLMatrix* transform, RLColor tint);

    // In the pose without an animation. Every character that moves on its own needs a pose, destroy it with rlDestroyPose.
    // Has NULL Bones if the model has none, and is then still safe to use.
    RL_API RLPose rlNewPose(const RLModel* model);

    // The GPU bends the meshes. A NULL pose is the same as rlDrawModel.
    RL_API void rlDrawModelPose(const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint);

    // Many of the same model, each with its own pose and transform. This is one draw call for each part, so it is the fastest way to draw a crowd.
    // Without poses they are all in the one without an animation.
    RL_API void rlDrawModelInstanced(const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint);

    // The position of a bone, or -1 if there is none with that name
    RL_API int32_t rlFindBone(const RLModel* model, const char* name);

    // NULL if there is none with that name. See reylib_animation.h for how to use it. Adding more animations moves them in memory.
    RL_API const RLAnimation* rlFindAnimation(const RLModel* model, const char* name);

    // Copies the animations from another file with the same character. Its bones are found by their names, those that are missing do not move.
    // Returns false if no bone was found, or without memory. The model then stays the same.
    RL_API bool rlAddModelAnimations(RLModel* model, const RLModelData* data);

    // One part as it is in a pose, in the space of the model. This is done by the CPU, for example to check with rlGetRayCollisionMesh what was hit.
    // To draw it, rlDrawModelPose is much faster. A NULL pose is the one without an animation. Returns NULL Vertices on failure.
    RL_API RLMeshData rlNewMeshDataFromPose(const RLModelData* data, uint32_t part, const RLPose* pose);

#if defined(__cplusplus)
}

static inline void rlDestroyModelData(const RLModelData& data) { rlDestroyModelData(&data); }
static inline RLModel rlLoadModelFromData(const RLModelData& data) { return rlLoadModelFromData(&data); }
static inline void rlDestroyModel(const RLModel& model) { rlDestroyModel(&model); }
static inline void rlDrawModel(const RLModel& model, const RLMatrix& transform, RLColor tint) { rlDrawModel(&model, &transform, tint); }
static inline RLPose rlNewPose(const RLModel& model) { return rlNewPose(&model); }
static inline void rlDrawModelPose(const RLModel& model, const RLPose& pose, const RLMatrix& transform, RLColor tint) { rlDrawModelPose(&model, &pose, &transform, tint); }
static inline void rlDrawModelInstanced(const RLModel& model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint) { rlDrawModelInstanced(&model, poses, transforms, count, tint); }
static inline int32_t rlFindBone(const RLModel& model, const char* name) { return rlFindBone(&model, name); }
static inline const RLAnimation* rlFindAnimation(const RLModel& model, const char* name) { return rlFindAnimation(&model, name); }
static inline bool rlAddModelAnimations(RLModel& model, const RLModelData& data) { return rlAddModelAnimations(&model, &data); }
static inline RLMeshData rlNewMeshDataFromPose(const RLModelData& data, uint32_t part, const RLPose& pose) { return rlNewMeshDataFromPose(&data, part, &pose); }
#endif
