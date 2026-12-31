#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

// Moves the bones of a model, see reylib_models.h. The GPU bends the meshes, so the vertices never change in CPU memory.
//
//     RLPose pose = rlNewPose(&robot);
//     const RLAnimation* walk = rlFindAnimation(&robot, "Walk");
//
//     rlAnimatePose(&pose, walk, time, true);
//     rlDrawModelPose(&robot, &pose, &place, WHITE);

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

#define RL_MAX_NAME_LENGTH 64       // In bytes, with the 0 at the end

    // Something that can move, and takes everything with it that is attached. Not only what is inside of a character, a wheel is one too.
    typedef struct RLBone
    {
        char Name[RL_MAX_NAME_LENGTH];
        int32_t Parent;         // What it is attached to, that has to come before it. -1 if there is nothing.
        RLTransform3D Rest;     // Where it is without an animation, from the parent
    }RLBone;

    // The bones that bend a mesh. RLVertexBones counts in this list.
    typedef struct RLSkinBone
    {
        uint32_t Bone;          // Position in the Bones of the model
        RLMatrix FromMesh;      // From the vertices in the mesh to the bone
    }RLSkinBone;

    typedef struct RLSkin
    {
        RLSkinBone* Bones;
        uint32_t BoneCount;
    }RLSkin;

    typedef enum RLAnimationProperty
    {
        RLAP_TRANSLATION = 0,   // 3 values for each key
        RLAP_ROTATION,          // 4, a quaternion
        RLAP_SCALE              // 3
    }RLAnimationProperty;

    typedef enum RLAnimationCurve
    {
        RLAC_LINEAR = 0,        // Straight from one key to the next
        RLAC_STEP,              // Stays the same until the next key
        RLAC_CUBIC              // A smooth curve. Each key has the slope before it, the value and the slope after it, so 3 times as many values.
    }RLAnimationCurve;

    // How one property of a bone changes
    typedef struct RLAnimationTrack
    {
        uint32_t Bone;
        RLAnimationProperty Property;
        RLAnimationCurve Curve;
        uint32_t KeyCount;
        float* Times;           // In seconds, each one later than the one before it
        float* Values;
    }RLAnimationTrack;

    typedef struct RLAnimation
    {
        char Name[RL_MAX_NAME_LENGTH];
        float Duration;         // In seconds
        RLAnimationTrack* Tracks;
        uint32_t TrackCount;
    }RLAnimation;

    // Where all bones of a model are. Every character that moves on its own needs one, they can share the model.
    typedef struct RLPose
    {
        // From the parent of each bone. Can be changed at any time, for example to turn the head after rlAnimatePose. NULL if it could not be created.
        RLTransform3D* Bones;
        uint32_t BoneCount;

        const RLBone* Skeleton; // Belongs to the model, so the pose can not be used after that is destroyed
    }RLPose;

    // In the pose without an animation. For a model, rlNewPose is simpler.
    RL_API RLPose rlNewPoseFromBones(const RLBone* bones, uint32_t boneCount);
    RL_API void rlDestroyPose(RLPose pose);

    // Back to the pose without an animation
    RL_API void rlResetPose(const RLPose* pose);

    // Sets all bones to where they are at a time in seconds. Those that the animation does not move are where they are without one.
    // With isLooping it starts again after the end, otherwise it stays there. A NULL animation is the same as rlResetPose.
    RL_API void rlAnimatePose(const RLPose* pose, const RLAnimation* animation, float time, bool isLooping);

    // Moves all bones towards another pose of the same model. With an amount of 0 nothing changes, with 1 it becomes the other one.
    // To go from walking to running, animate two poses and let the amount grow from 0 to 1.
    RL_API void rlBlendPose(const RLPose* pose, const RLPose* other, float amount);

    // Only one bone and everything that is attached to it, for example to wave with an arm while walking
    RL_API void rlBlendPoseBranch(const RLPose* pose, const RLPose* other, uint32_t bone, float amount);

    // From a bone to the model, to attach something to it. Multiply it with the transform the model is drawn with.
    RL_API RLMatrix rlGetPoseBoneMatrix(const RLPose* pose, uint32_t bone);

#if defined(__cplusplus)
}

static inline void rlResetPose(const RLPose& pose) { rlResetPose(&pose); }
static inline void rlAnimatePose(const RLPose& pose, const RLAnimation& animation, float time, bool isLooping) { rlAnimatePose(&pose, &animation, time, isLooping); }
static inline void rlBlendPose(const RLPose& pose, const RLPose& other, float amount) { rlBlendPose(&pose, &other, amount); }
static inline void rlBlendPoseBranch(const RLPose& pose, const RLPose& other, uint32_t bone, float amount) { rlBlendPoseBranch(&pose, &other, bone, amount); }
static inline RLMatrix rlGetPoseBoneMatrix(const RLPose& pose, uint32_t bone) { return rlGetPoseBoneMatrix(&pose, bone); }
#endif
