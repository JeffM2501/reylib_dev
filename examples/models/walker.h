// A small character that is made in code, with bones and animations. Real ones come from files, see model_loading.c.
#pragma once

#include "examples.h"

typedef enum WalkerBone
{
    WB_HIPS = 0, WB_CHEST, WB_HEAD, WB_LEFT_ARM, WB_LEFT_ELBOW, WB_RIGHT_ARM, WB_RIGHT_ELBOW, WB_LEFT_LEG, WB_LEFT_KNEE, WB_RIGHT_LEG, WB_RIGHT_KNEE, WB_COUNT
}WalkerBone;

// Rows of points around a line, with round ends. The upper half follows the first bone, the lower one the second, and the middle bends.
#define LIMB_ROWS 14
#define LIMB_SIDES 12

static inline void AddLimb(RLMeshData* data, RLPoint3F start, RLPoint3F end, float radius, WalkerBone first, WalkerBone second, RLColor color)
{
    RLVector3F way = rlVector3FSubtract(end, start), forward = rlVector3FNormalize(way);
    RLVector3F side = rlVector3FPerpendicular(forward);
    side = rlVector3FNormalize(side);
    RLVector3F other = rlVector3FCross(forward, side);
    uint32_t firstVertex = data->VertexCount;

    for (int row = 0; row < LIMB_ROWS; row++)
    {
        // 5 rows for each round end, and the others between them
        float along = rlClamp((row - 4) / (float)(LIMB_ROWS - 9), 0, 1);
        float angle = row < 5 ? (4 - row) * RL_PI / 8 : row > LIMB_ROWS - 6 ? (row - LIMB_ROWS + 5) * RL_PI / 8 : 0;
        float beyond = (row < 5 ? -1 : 1) * sinf(angle) * radius, width = cosf(angle) * radius;
        RLPoint3F center = rlVector3FAdd(start, rlVector3FAdd(rlVector3FScale(way, along), rlVector3FScale(forward, beyond)));
        float weight = rlClamp((along - 0.3f) / 0.4f, 0, 1);

        for (int i = 0; i < LIMB_SIDES; i++)
        {
            float turn = i * 2 * RL_PI / LIMB_SIDES;
            RLVertex* vertex = &data->Vertices[data->VertexCount];
            vertex->Position = rlVector3FAdd(center, rlVector3FAdd(rlVector3FScale(side, cosf(turn) * width), rlVector3FScale(other, sinf(turn) * width)));
            vertex->Color = color;
            RLVertexBones* bones = &data->Bones[data->VertexCount++];
            bones->Bones[0] = (uint16_t)first;
            bones->Bones[1] = (uint16_t)second;
            bones->Weights[0] = 1 - weight;
            bones->Weights[1] = weight;

            if (row == LIMB_ROWS - 1)
                continue;
            uint32_t a = firstVertex + (uint32_t)(row * LIMB_SIDES + i), b = firstVertex + (uint32_t)(row * LIMB_SIDES + (i + 1) % LIMB_SIDES);
            const uint32_t corners[6] = { a, b, b + LIMB_SIDES, a, b + LIMB_SIDES, a + LIMB_SIDES };
            for (int j = 0; j < 6; j++)
                data->Indices[data->IndexCount++] = corners[j];
        }
    }
}

// How a bone swings: around an axis, with angles in degrees
typedef struct WalkerSwing
{
    WalkerBone Bone;
    char Axis;
    float Middle, Amount;
    float Phase;            // 0.5 is half of the animation later
}WalkerSwing;

#define WALKER_KEYS 17

static inline void SetWalkerAnimation(RLAnimation* animation, const char* name, float duration, const WalkerSwing* swings, uint32_t count)
{
    snprintf(animation->Name, sizeof(animation->Name), "%s", name);
    animation->Duration = duration;
    animation->Tracks = (RLAnimationTrack*)rlMemAlloc(count * sizeof(RLAnimationTrack));
    for (uint32_t i = 0; animation->Tracks && i < count; i++)
    {
        RLAnimationTrack* track = &animation->Tracks[animation->TrackCount++];
        memset(track, 0, sizeof(*track));
        track->Bone = swings[i].Bone;
        track->Property = RLAP_ROTATION;
        track->Times = (float*)rlMemAlloc(WALKER_KEYS * sizeof(float));
        track->Values = (float*)rlMemAlloc(WALKER_KEYS * 4 * sizeof(float));
        if (!track->Times || !track->Values)
            return;

        track->KeyCount = WALKER_KEYS;
        RLVector3F axis = swings[i].Axis == 'x' ? (RLVector3F){ 1, 0, 0 } : swings[i].Axis == 'y' ? (RLVector3F){ 0, 1, 0 } : (RLVector3F){ 0, 0, 1 };
        for (int key = 0; key < WALKER_KEYS; key++)
        {
            float time = key / (float)(WALKER_KEYS - 1);
            float angle = swings[i].Middle + swings[i].Amount * sinf((time + swings[i].Phase) * 2 * RL_PI);
            RLQuaternion turn = rlQuaternionFromAxisAngle(axis, angle * RL_DEG2RAD);
            track->Times[key] = time * duration;
            memcpy(&track->Values[key * 4], &turn, sizeof(turn));
        }
    }
}

// About 2 units high. It stands on the ground and looks along the Z axis.
static inline RLModelData MakeWalkerData(void)
{
    static const char* const names[WB_COUNT] = { "Hips", "Chest", "Head", "LeftArm", "LeftElbow", "RightArm", "RightElbow", "LeftLeg", "LeftKnee", "RightLeg", "RightKnee" };
    static const int parents[WB_COUNT] = { -1, WB_HIPS, WB_CHEST, WB_CHEST, WB_LEFT_ARM, WB_CHEST, WB_RIGHT_ARM, WB_HIPS, WB_LEFT_LEG, WB_HIPS, WB_RIGHT_LEG };
    static const RLPoint3F places[WB_COUNT] =
    {
        { 0, 0.95f, 0 }, { 0, 1.2f, 0 }, { 0, 1.65f, 0 }, { 0.33f, 1.45f, 0 }, { 0.38f, 1.15f, 0 }, { -0.33f, 1.45f, 0 }, { -0.38f, 1.15f, 0 },
        { 0.13f, 0.9f, 0 }, { 0.13f, 0.5f, 0 }, { -0.13f, 0.9f, 0 }, { -0.13f, 0.5f, 0 }
    };

    RLModelData data = { 0 };
    data.Meshes = (RLMeshData*)rlMemAlloc(sizeof(RLMeshData));
    data.Materials = (RLMaterialData*)rlMemAlloc(sizeof(RLMaterialData));
    data.Parts = (RLModelPart*)rlMemAlloc(sizeof(RLModelPart));
    data.Bones = (RLBone*)rlMemAlloc(WB_COUNT * sizeof(RLBone));
    data.Skins = (RLSkin*)rlMemAlloc(sizeof(RLSkin));
    data.Animations = (RLAnimation*)rlMemAlloc(4 * sizeof(RLAnimation));
    RLSkinBone* skinBones = (RLSkinBone*)rlMemAlloc(WB_COUNT * sizeof(RLSkinBone));
    const uint32_t limbs = 11;
    RLMeshData mesh = rlNewMeshData(limbs * LIMB_ROWS * LIMB_SIDES, limbs * (LIMB_ROWS - 1) * LIMB_SIDES * 6);
    mesh.Bones = (RLVertexBones*)rlMemAlloc(mesh.VertexCount * sizeof(RLVertexBones));
    if (!data.Meshes || !data.Materials || !data.Parts || !data.Bones || !data.Skins || !data.Animations || !skinBones || !mesh.Vertices || !mesh.Bones)
    {
        // The counts are still 0, so this only frees the lists
        rlDestroyModelData(&data);
        rlMemFree(skinBones);
        rlDestroyMeshData(mesh);
        return CLITERAL(RLModelData){ 0 };
    }

    memset(mesh.Bones, 0, mesh.VertexCount * sizeof(RLVertexBones));
    mesh.VertexCount = mesh.IndexCount = 0;
    AddLimb(&mesh, (RLPoint3F){ 0, 1.5f, 0 }, (RLPoint3F){ 0, 1, 0 }, 0.24f, WB_CHEST, WB_HIPS, SKYBLUE);
    AddLimb(&mesh, (RLPoint3F){ 0, 1.95f, 0 }, (RLPoint3F){ 0, 1.85f, 0 }, 0.2f, WB_HEAD, WB_HEAD, BEIGE);
    for (int i = 0; i < 2; i++)
    {
        float side = i ? -1.0f : 1.0f;
        WalkerBone arm = i ? WB_RIGHT_ARM : WB_LEFT_ARM, leg = i ? WB_RIGHT_LEG : WB_LEFT_LEG;
        AddLimb(&mesh, (RLPoint3F){ side * 0.33f, 1.47f, 0 }, (RLPoint3F){ side * 0.43f, 0.85f, 0 }, 0.08f, arm, (WalkerBone)(arm + 1), BEIGE);
        AddLimb(&mesh, (RLPoint3F){ side * 0.13f, 0.9f, 0 }, (RLPoint3F){ side * 0.13f, 0.12f, 0 }, 0.11f, leg, (WalkerBone)(leg + 1), DARKBLUE);
        AddLimb(&mesh, (RLPoint3F){ side * 0.13f, 0.08f, -0.02f }, (RLPoint3F){ side * 0.13f, 0.08f, 0.16f }, 0.08f, (WalkerBone)(leg + 1), (WalkerBone)(leg + 1), DARKBROWN);
        AddLimb(&mesh, (RLPoint3F){ side * 0.08f, 1.93f, 0.17f }, (RLPoint3F){ side * 0.08f, 1.9f, 0.17f }, 0.035f, WB_HEAD, WB_HEAD, BLACK);
    }
    AddLimb(&mesh, (RLPoint3F){ 0, 2.1f, 0 }, (RLPoint3F){ 0, 2.13f, 0 }, 0.11f, WB_HEAD, WB_HEAD, MAROON);
    rlCalculateMeshDataNormals(mesh);
    data.Meshes[data.MeshCount++] = mesh;

    data.Materials[0].Material = RLMaterialDefault;
    data.Materials[0].Material.Shininess = 0.2f;
    data.Materials[0].Image = -1;
    data.MaterialCount = 1;

    data.Parts[0].Mesh = data.Parts[0].Material = 0;
    data.Parts[0].Transform = RLMatrixIdentity;
    data.Parts[0].Bone = -1;
    data.Parts[0].Skin = 0;
    data.PartCount = 1;

    for (uint32_t i = 0; i < WB_COUNT; i++)
    {
        // Bones are placed from their parent, and the skin needs the way from the mesh to the bone
        RLBone* bone = &data.Bones[i];
        memset(bone, 0, sizeof(*bone));
        snprintf(bone->Name, sizeof(bone->Name), "%s", names[i]);
        bone->Parent = parents[i];
        bone->Rest = RLTransform3DIdentity;
        bone->Rest.Translation = parents[i] < 0 ? places[i] : rlVector3FSubtract(places[i], places[parents[i]]);
        skinBones[i].Bone = i;
        skinBones[i].FromMesh = rlMatrixTranslate(-places[i].X, -places[i].Y, -places[i].Z);
    }
    data.BoneCount = WB_COUNT;
    data.Skins[0].Bones = skinBones;
    data.Skins[0].BoneCount = WB_COUNT;
    data.SkinCount = 1;

    static const WalkerSwing stand[] = { { WB_CHEST, 'x', 0, 2, 0 }, { WB_HEAD, 'y', 0, 12, 0 }, { WB_LEFT_ARM, 'z', 6, 2, 0 }, { WB_RIGHT_ARM, 'z', -6, 2, 0.5f } };
    static const WalkerSwing walk[] =
    {
        { WB_LEFT_LEG, 'x', 0, 28, 0 }, { WB_RIGHT_LEG, 'x', 0, 28, 0.5f }, { WB_LEFT_KNEE, 'x', 22, 22, -0.25f }, { WB_RIGHT_KNEE, 'x', 22, 22, 0.25f },
        { WB_LEFT_ARM, 'x', 0, 25, 0.5f }, { WB_RIGHT_ARM, 'x', 0, 25, 0 }, { WB_LEFT_ELBOW, 'x', -20, 10, 0.5f }, { WB_RIGHT_ELBOW, 'x', -20, 10, 0 }, { WB_CHEST, 'y', 0, 6, 0 }
    };
    static const WalkerSwing run[] =
    {
        { WB_LEFT_LEG, 'x', -10, 50, 0 }, { WB_RIGHT_LEG, 'x', -10, 50, 0.5f }, { WB_LEFT_KNEE, 'x', 50, 45, -0.25f }, { WB_RIGHT_KNEE, 'x', 50, 45, 0.25f },
        { WB_LEFT_ARM, 'x', 0, 50, 0.5f }, { WB_RIGHT_ARM, 'x', 0, 50, 0 }, { WB_LEFT_ELBOW, 'x', -85, 10, 0.5f }, { WB_RIGHT_ELBOW, 'x', -85, 10, 0 }, { WB_CHEST, 'x', 15, 3, 0 }
    };
    static const WalkerSwing wave[] = { { WB_LEFT_ARM, 'z', 135, 6, 0 }, { WB_LEFT_ELBOW, 'z', 30, 28, 0 }, { WB_HEAD, 'z', 0, 5, 0 } };
    memset(data.Animations, 0, 4 * sizeof(RLAnimation));
    data.AnimationCount = 4;
    SetWalkerAnimation(&data.Animations[0], "Stand", 4, stand, sizeof(stand) / sizeof(stand[0]));
    SetWalkerAnimation(&data.Animations[1], "Walk", 1, walk, sizeof(walk) / sizeof(walk[0]));
    SetWalkerAnimation(&data.Animations[2], "Run", 0.6f, run, sizeof(run) / sizeof(run[0]));
    SetWalkerAnimation(&data.Animations[3], "Wave", 0.8f, wave, sizeof(wave) / sizeof(wave[0]));
    return data;
}

static inline RLModel MakeWalker(void)
{
    RLModelData data = MakeWalkerData();
    RLModel model = rlLoadModelFromData(&data);
    rlDestroyModelData(&data);
    return model;
}
