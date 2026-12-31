#include "reylib_animation.h"
#include "reylib_math.h"
#include "reylib_memory.h"

#include "SDL3/SDL_stdinc.h"

RLPose rlNewPoseFromBones(const RLBone* bones, uint32_t boneCount)
{
    RLPose pose = { 0 };
    if (!bones || boneCount == 0 || boneCount > UINT32_MAX / sizeof(RLTransform3D))
        return pose;

    pose.Bones = (RLTransform3D*)rlMemAlloc(boneCount * sizeof(RLTransform3D));
    if (!pose.Bones)
        return pose;

    pose.BoneCount = boneCount;
    pose.Skeleton = bones;
    rlResetPose(&pose);
    return pose;
}

void rlDestroyPose(RLPose pose)
{
    rlMemFree(pose.Bones);
}

void rlResetPose(const RLPose* pose)
{
    for (uint32_t i = 0; pose->Bones && i < pose->BoneCount; i++)
        pose->Bones[i] = pose->Skeleton[i].Rest;
}

// The last key that is not after the time, or the first one
static uint32_t FindKey(const RLAnimationTrack* track, float time)
{
    uint32_t first = 0, end = track->KeyCount;
    while (end - first > 1)
    {
        uint32_t middle = first + (end - first) / 2;
        if (track->Times[middle] <= time)
            first = middle;
        else
            end = middle;
    }
    return first;
}

static RLVector3F ReadVector(const float* values)
{
    RLVector3F vector = { values[0], values[1], values[2] };
    return vector;
}

static RLQuaternion ReadQuaternion(const float* values)
{
    RLQuaternion quaternion = { values[0], values[1], values[2], values[3] };
    return quaternion;
}

static void ApplyTrack(const RLAnimationTrack* track, float time, RLTransform3D* bone)
{
    uint32_t key = FindKey(track, time);
    uint32_t next = key + 1 < track->KeyCount ? key + 1 : key;
    float duration = track->Times[next] - track->Times[key];
    float amount = duration > 0 ? (time - track->Times[key]) / duration : 0;
    amount = amount > 0 ? amount < 1 ? amount : 1 : 0;
    if (track->Curve == RLAC_STEP)
        next = key;

    bool isCubic = track->Curve == RLAC_CUBIC;
    uint32_t size = track->Property == RLAP_ROTATION ? 4 : 3;
    uint32_t stride = isCubic ? size * 3 : size;
    const float* a = track->Values + (size_t)key * stride + (isCubic ? size : 0);
    const float* b = track->Values + (size_t)next * stride + (isCubic ? size : 0);

    // The slopes are for one second
    if (track->Property == RLAP_ROTATION)
    {
        bone->Rotation = isCubic
            ? rlQuaternionNormalize(rlQuaternionCubicHermite(ReadQuaternion(a), rlQuaternionScale(ReadQuaternion(a + size), duration), ReadQuaternion(b), rlQuaternionScale(ReadQuaternion(b - size), duration), amount))
            : rlQuaternionSlerp(ReadQuaternion(a), ReadQuaternion(b), amount);
        return;
    }

    RLVector3F value = isCubic
        ? rlVector3FCubicHermite(ReadVector(a), rlVector3FScale(ReadVector(a + size), duration), ReadVector(b), rlVector3FScale(ReadVector(b - size), duration), amount)
        : rlVector3FLerp(ReadVector(a), ReadVector(b), amount);
    if (track->Property == RLAP_SCALE)
        bone->Scale = value;
    else
        bone->Translation = value;
}

void rlAnimatePose(const RLPose* pose, const RLAnimation* animation, float time, bool isLooping)
{
    rlResetPose(pose);
    if (!pose->Bones || !animation)
        return;

    if (isLooping)
    {
        time = animation->Duration > 0 ? SDL_fmodf(time, animation->Duration) : 0;
        if (time < 0)
            time += animation->Duration;
    }

    for (uint32_t i = 0; animation->Tracks && i < animation->TrackCount; i++)
    {
        const RLAnimationTrack* track = &animation->Tracks[i];
        if (track->Bone < pose->BoneCount && track->KeyCount > 0 && track->Times && track->Values)
            ApplyTrack(track, time, &pose->Bones[track->Bone]);
    }
}

void rlBlendPose(const RLPose* pose, const RLPose* other, float amount)
{
    if (!pose->Bones || !other->Bones)
        return;

    for (uint32_t i = 0; i < pose->BoneCount && i < other->BoneCount; i++)
        pose->Bones[i] = rlTransform3DBlend(pose->Bones[i], other->Bones[i], amount);
}

void rlBlendPoseBranch(const RLPose* pose, const RLPose* other, uint32_t bone, float amount)
{
    if (!pose->Bones || !other->Bones)
        return;

    for (uint32_t i = bone; i < pose->BoneCount && i < other->BoneCount; i++)
    {
        // Parents always come first, so this goes towards the start until it meets the bone or passes it
        int32_t parent = (int32_t)i;
        while (parent > (int32_t)bone && pose->Skeleton[parent].Parent < parent)
            parent = pose->Skeleton[parent].Parent;
        if (parent == (int32_t)bone)
            pose->Bones[i] = rlTransform3DBlend(pose->Bones[i], other->Bones[i], amount);
    }
}

RLMatrix rlGetPoseBoneMatrix(const RLPose* pose, uint32_t bone)
{
    RLMatrix result = RLMatrixIdentity;
    if (!pose->Bones || bone >= pose->BoneCount)
        return result;

    result = rlTransform3DToMatrix(pose->Bones[bone]);
    int32_t child = (int32_t)bone;
    int32_t parent = pose->Skeleton[child].Parent;
    while (parent >= 0 && parent < child)
    {
        RLMatrix place = rlTransform3DToMatrix(pose->Bones[parent]);
        result = rlMatrixMultiply(&place, &result);
        child = parent;
        parent = pose->Skeleton[child].Parent;
    }
    return result;
}
