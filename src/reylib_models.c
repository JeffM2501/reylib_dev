#include "reylib_models.h"
#include "reylib_gpu.h"
#include "reylib_math.h"
#include "reylib_mesh_lists.h"
#include "reylib_memory.h"

#include "SDL3/SDL_stdinc.h"

static void DestroyAnimations(RLAnimation* animations, uint32_t count)
{
    for (uint32_t i = 0; animations && i < count; i++)
    {
        for (uint32_t k = 0; animations[i].Tracks && k < animations[i].TrackCount; k++)
        {
            rlMemFree(animations[i].Tracks[k].Times);
            rlMemFree(animations[i].Tracks[k].Values);
        }
        rlMemFree(animations[i].Tracks);
    }
    rlMemFree(animations);
}

static void DestroySkins(RLSkin* skins, uint32_t count)
{
    for (uint32_t i = 0; skins && i < count; i++)
        rlMemFree(skins[i].Bones);
    rlMemFree(skins);
}

void rlDestroyModelData(const RLModelData* data)
{
    for (uint32_t i = 0; data->Meshes && i < data->MeshCount; i++)
        rlDestroyMeshData(data->Meshes[i]);
    for (uint32_t i = 0; data->Images && i < data->ImageCount; i++)
        rlDestroyImage(data->Images[i]);

    rlMemFree(data->Meshes);
    rlMemFree(data->Materials);
    rlMemFree(data->Images);
    rlMemFree(data->Parts);
    rlMemFree(data->Bones);
    DestroySkins(data->Skins, data->SkinCount);
    DestroyAnimations(data->Animations, data->AnimationCount);
}

void rlDestroyModel(const RLModel* model)
{
    for (uint32_t i = 0; model->Meshes && i < model->MeshCount; i++)
        rlDestroyMesh(model->Meshes[i]);
    for (uint32_t i = 0; model->Textures && i < model->TextureCount; i++)
        rlDestroyTexture(model->Textures[i]);

    rlMemFree(model->Meshes);
    rlMemFree(model->Materials);
    rlMemFree(model->Textures);
    rlMemFree(model->Parts);
    rlMemFree(model->Bones);
    DestroySkins(model->Skins, model->SkinCount);
    DestroyAnimations(model->Animations, model->AnimationCount);
}

// Set to 0. An empty array is NULL, and that is not a failure.
static bool AllocateArray(void** array, uint32_t count, size_t itemSize)
{
    if (count == 0)
        return true;

    if (count > SIZE_MAX / itemSize)
        return false;

    *array = rlMemAlloc(count * itemSize);
    if (*array)
        SDL_memset(*array, 0, count * itemSize);
    return *array != NULL;
}

static bool CopyArray(void** array, const void* source, uint32_t count, size_t itemSize)
{
    if (count > 0 && !source)
        return false;
    if (!AllocateArray(array, count, itemSize))
        return false;
    if (count > 0)
        SDL_memcpy(*array, source, count * itemSize);
    return true;
}

// Leaves out what has no bone. The new bones are the same ones if there is no list for them. What is copied so far has to be destroyed on failure.
static bool CopyAnimation(RLAnimation* result, const RLAnimation* source, const int32_t* newBones, uint32_t boneCount)
{
    *result = *source;
    result->Tracks = NULL;
    result->TrackCount = 0;
    if (!source->Tracks)
        return true;

    if (!AllocateArray((void**)&result->Tracks, source->TrackCount, sizeof(RLAnimationTrack)))
        return false;

    for (uint32_t i = 0; i < source->TrackCount; i++)
    {
        const RLAnimationTrack* track = &source->Tracks[i];
        if (track->Bone >= boneCount || (newBones && newBones[track->Bone] < 0) || track->KeyCount == 0 || track->KeyCount > UINT32_MAX / 12 || !track->Times || !track->Values)
            continue;

        RLAnimationTrack* copy = &result->Tracks[result->TrackCount++];
        *copy = *track;
        copy->Bone = newBones ? (uint32_t)newBones[track->Bone] : track->Bone;
        copy->Times = NULL;
        copy->Values = NULL;

        uint32_t valueCount = track->KeyCount * (track->Property == RLAP_ROTATION ? 4 : 3) * (track->Curve == RLAC_CUBIC ? 3 : 1);
        if (!CopyArray((void**)&copy->Times, track->Times, track->KeyCount, sizeof(float)) || !CopyArray((void**)&copy->Values, track->Values, valueCount, sizeof(float)))
            return false;
    }
    return true;
}

static bool FillBones(RLModel* model, const RLModelData* data)
{
    if (!CopyArray((void**)&model->Bones, data->Bones, data->BoneCount, sizeof(RLBone)))
        return false;
    model->BoneCount = data->BoneCount;

    for (uint32_t i = 0; i < data->BoneCount; i++)
    {
        if (data->Bones[i].Parent >= (int32_t)i)
            return false;
    }

    if ((data->SkinCount > 0 && !data->Skins) || !AllocateArray((void**)&model->Skins, data->SkinCount, sizeof(RLSkin)))
        return false;
    model->SkinCount = data->SkinCount;

    for (uint32_t i = 0; i < data->SkinCount; i++)
    {
        const RLSkin* skin = &data->Skins[i];
        if (!CopyArray((void**)&model->Skins[i].Bones, skin->Bones, skin->BoneCount, sizeof(RLSkinBone)))
            return false;
        model->Skins[i].BoneCount = skin->BoneCount;

        for (uint32_t k = 0; k < skin->BoneCount; k++)
        {
            if (skin->Bones[k].Bone >= data->BoneCount)
                return false;
        }
    }

    if ((data->AnimationCount > 0 && !data->Animations) || !AllocateArray((void**)&model->Animations, data->AnimationCount, sizeof(RLAnimation)))
        return false;
    model->AnimationCount = data->AnimationCount;

    for (uint32_t i = 0; i < data->AnimationCount; i++)
    {
        if (!CopyAnimation(&model->Animations[i], &data->Animations[i], NULL, data->BoneCount))
            return false;
    }
    return true;
}

// The matrices from each bone to the model. Without a pose that fits, they are where they are without an animation.
static void GetBonePlaces(const RLBone* bones, uint32_t boneCount, const RLPose* pose, RLMatrix* places)
{
    bool hasPose = pose && pose->Bones && pose->BoneCount == boneCount;
    for (uint32_t i = 0; i < boneCount; i++)
    {
        places[i] = rlTransform3DToMatrix(hasPose ? pose->Bones[i] : bones[i].Rest);
        int32_t parent = bones[i].Parent;
        if (parent >= 0 && parent < (int32_t)i)
            places[i] = rlMatrixMultiply(&places[parent], &places[i]);
    }
}

static RLVertex MoveVertex(RLVertex vertex, const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLVector3F x = { m[0], m[4], m[8] }, y = { m[1], m[5], m[9] }, z = { m[2], m[6], m[10] };
    RLVector3F normal =
    {
        rlVector3FDot(rlVector3FCross(y, z), vertex.Normal),
        rlVector3FDot(rlVector3FCross(z, x), vertex.Normal),
        rlVector3FDot(rlVector3FCross(x, y), vertex.Normal)
    };

    // A mirrored one would point inside
    if (rlVector3FDot(rlVector3FCross(x, y), z) < 0)
        normal = rlVector3FScale(normal, -1);

    vertex.Position = rlVector3FTransform(vertex.Position, matrix);
    vertex.Normal = rlVector3FNormalize(normal);
    return vertex;
}

RLMeshData rlNewMeshDataFromPose(const RLModelData* data, uint32_t partIndex, const RLPose* pose)
{
    RLMeshData result = { 0 };
    if (!data->Parts || partIndex >= data->PartCount || data->Parts[partIndex].Mesh >= data->MeshCount || (data->BoneCount > 0 && !data->Bones))
        return result;

    const RLModelPart* part = &data->Parts[partIndex];
    const RLMeshData* mesh = &data->Meshes[part->Mesh];
    if (!mesh->Vertices)
        return result;

    RLMatrix* places = NULL;
    if (!AllocateArray((void**)&places, data->BoneCount, sizeof(RLMatrix)))
        return result;
    GetBonePlaces(data->Bones, data->BoneCount, pose, places);

    result = rlNewMeshData(mesh->VertexCount, mesh->Indices ? mesh->IndexCount : 0);
    if (!result.Vertices)
    {
        rlMemFree(places);
        return result;
    }
    if (mesh->Indices)
        SDL_memcpy(result.Indices, mesh->Indices, mesh->IndexCount * sizeof(uint32_t));

    RLMatrix place = part->Transform;
    if (part->Bone >= 0 && (uint32_t)part->Bone < data->BoneCount)
        place = rlMatrixMultiply(&places[part->Bone], &part->Transform);

    const RLSkin* skin = part->Skin >= 0 && (uint32_t)part->Skin < data->SkinCount && mesh->Bones ? &data->Skins[part->Skin] : NULL;
    for (uint32_t i = 0; i < mesh->VertexCount; i++)
    {
        for (int k = 0; skin && k < 16; k++)
            place.M[k] = 0;

        // Every bone moves the vertex, as much as its weight says. The shader does the same.
        for (int k = 0; skin && k < 4; k++)
        {
            uint32_t bone = mesh->Bones[i].Bones[k];
            float weight = mesh->Bones[i].Weights[k];
            if (weight == 0 || bone >= skin->BoneCount || skin->Bones[bone].Bone >= data->BoneCount)
                continue;

            RLMatrix matrix = rlMatrixMultiply(&places[skin->Bones[bone].Bone], &skin->Bones[bone].FromMesh);
            for (int n = 0; n < 16; n++)
                place.M[n] += matrix.M[n] * weight;
        }
        result.Vertices[i] = MoveVertex(mesh->Vertices[i], &place);
    }

    rlMemFree(places);
    return result;
}

static bool FillModel(RLModel* model, const RLModelData* data)
{
    if (!AllocateArray((void**)&model->Meshes, data->MeshCount, sizeof(RLMesh))
        || !AllocateArray((void**)&model->Textures, data->ImageCount, sizeof(RLTexture))
        || !AllocateArray((void**)&model->Materials, data->MaterialCount, sizeof(RLMaterial))
        || !AllocateArray((void**)&model->Parts, data->PartCount, sizeof(RLModelPart)))
        return false;

    model->MeshCount = data->MeshCount;
    model->TextureCount = data->ImageCount;
    model->MaterialCount = data->MaterialCount;
    model->PartCount = data->PartCount;

    for (uint32_t i = 0; i < data->MeshCount; i++)
    {
        model->Meshes[i] = rlLoadMeshFromData(data->Meshes[i]);
        if (!model->Meshes[i].Mesh)
            return false;
    }

    // An image that is missing only leaves the color of the material
    for (uint32_t i = 0; i < data->ImageCount; i++)
        model->Textures[i] = rlLoadTextureFromImageWithMipmaps(data->Images[i]);

    for (uint32_t i = 0; i < data->MaterialCount; i++)
    {
        const RLMaterialData* source = &data->Materials[i];
        model->Materials[i] = source->Material;

        RLTexture texture = { 0 };
        if (source->Image >= 0 && (uint32_t)source->Image < data->ImageCount)
            texture = model->Textures[source->Image];
        texture.Filter = source->Material.Texture.Filter;
        texture.Wrap = source->Material.Texture.Wrap;
        model->Materials[i].Texture = texture;
    }

    if (!FillBones(model, data))
        return false;

    RLPose rest = rlNewPose(model);
    if (model->BoneCount > 0 && !rest.Bones)
        return false;

    for (uint32_t i = 0; i < data->PartCount; i++)
    {
        const RLModelPart* part = &data->Parts[i];
        if (part->Mesh >= data->MeshCount || part->Material >= data->MaterialCount)
        {
            rlDestroyPose(rest);
            return false;
        }
        model->Parts[i] = *part;

        // Where it bends, only the vertices know how large it is
        RLBoundingBox box = model->Meshes[part->Mesh].Bounds;
        RLMatrix place = part->Transform;
        if (part->Skin >= 0 && (uint32_t)part->Skin < data->SkinCount)
        {
            RLMeshData bent = rlNewMeshDataFromPose(data, i, NULL);
            if (bent.Vertices)
                box = rlGetMeshDataBounds(bent);
            rlDestroyMeshData(bent);
            place = RLMatrixIdentity;
        }
        else if (part->Bone >= 0 && (uint32_t)part->Bone < data->BoneCount)
        {
            RLMatrix bone = rlGetPoseBoneMatrix(&rest, (uint32_t)part->Bone);
            place = rlMatrixMultiply(&bone, &part->Transform);
        }

        for (int corner = 0; corner < 8; corner++)
        {
            RLPoint3F point = { corner & 1 ? box.Max.X : box.Min.X, corner & 2 ? box.Max.Y : box.Min.Y, corner & 4 ? box.Max.Z : box.Min.Z };
            point = rlVector3FTransform(point, &place);

            bool isFirst = i == 0 && corner == 0;
            model->Bounds.Min = isFirst ? point : rlVector3FMin(model->Bounds.Min, point);
            model->Bounds.Max = isFirst ? point : rlVector3FMax(model->Bounds.Max, point);
        }
    }

    rlDestroyPose(rest);
    return true;
}

RLModel rlLoadModelFromData(const RLModelData* data)
{
    RLModel model = { 0 };
    if (!data->Parts || data->PartCount == 0 || !data->Meshes || !data->Materials || (data->ImageCount > 0 && !data->Images))
        return model;

    if (!FillModel(&model, data))
    {
        rlDestroyModel(&model);
        return (RLModel){ 0 };
    }
    return model;
}

RLPose rlNewPose(const RLModel* model)
{
    return rlNewPoseFromBones(model->Bones, model->BoneCount);
}

int32_t rlFindBone(const RLModel* model, const char* name)
{
    for (uint32_t i = 0; name && model->Bones && i < model->BoneCount; i++)
    {
        if (SDL_strcmp(model->Bones[i].Name, name) == 0)
            return (int32_t)i;
    }
    return -1;
}

const RLAnimation* rlFindAnimation(const RLModel* model, const char* name)
{
    for (uint32_t i = 0; name && model->Animations && i < model->AnimationCount; i++)
    {
        if (SDL_strcmp(model->Animations[i].Name, name) == 0)
            return &model->Animations[i];
    }
    return NULL;
}

bool rlAddModelAnimations(RLModel* model, const RLModelData* data)
{
    if (!data->Bones || data->BoneCount == 0 || !data->Animations || data->AnimationCount == 0 || data->AnimationCount > UINT32_MAX - model->AnimationCount)
        return false;

    int32_t* newBones = NULL;
    RLAnimation* animations = NULL;
    uint32_t count = model->AnimationCount + data->AnimationCount;
    bool isGood = AllocateArray((void**)&newBones, data->BoneCount, sizeof(int32_t)) && AllocateArray((void**)&animations, count, sizeof(RLAnimation));

    bool hasBone = false;
    for (uint32_t i = 0; isGood && i < data->BoneCount; i++)
    {
        newBones[i] = data->Bones[i].Name[0] ? rlFindBone(model, data->Bones[i].Name) : -1;
        hasBone = hasBone || newBones[i] >= 0;
    }
    isGood = isGood && hasBone;

    RLAnimation* added = animations ? animations + model->AnimationCount : NULL;
    for (uint32_t i = 0; isGood && i < data->AnimationCount; i++)
        isGood = CopyAnimation(&added[i], &data->Animations[i], newBones, data->BoneCount);
    rlMemFree(newBones);

    // The old ones only move, so they are not destroyed. In a failure they were not moved yet.
    if (!isGood)
    {
        DestroyAnimations(animations, animations ? count : 0);
        return false;
    }

    if (model->AnimationCount > 0)
        SDL_memcpy(animations, model->Animations, model->AnimationCount * sizeof(RLAnimation));
    rlMemFree(model->Animations);
    model->Animations = animations;
    model->AnimationCount = count;
    return true;
}

// The bones of all skins, for one instance after another
static bool AddSkinBones(RLGpuMeshList* list, const RLModel* model, const RLMatrix* places, uint32_t count, RLGpuBoneRange* range)
{
    uint64_t stride = 0;
    for (uint32_t i = 0; i < model->SkinCount; i++)
        stride += model->Skins[i].BoneCount;
    if (stride == 0 || stride * count > UINT32_MAX)
        return false;

    uint32_t total = (uint32_t)stride * count;
    RLGpuBone* bone = list ? rlGpuAddMeshListBones(list, total, &range->First) : rlGpuAddBones(total, &range->First);
    if (!bone)
        return false;
    range->Stride = (uint32_t)stride;

    for (uint32_t instance = 0; instance < count; instance++, places += model->BoneCount)
    {
        for (uint32_t i = 0; i < model->SkinCount; i++)
        {
            for (uint32_t k = 0; k < model->Skins[i].BoneCount; k++, bone++)
            {
                const RLSkinBone* source = &model->Skins[i].Bones[k];
                RLMatrix matrix = source->Bone < model->BoneCount ? rlMatrixMultiply(&places[source->Bone], &source->FromMesh) : source->FromMesh;
                for (int n = 0; n < 12; n++)
                    bone->Rows[n / 4][n % 4] = matrix.M[n % 4 * 4 + n / 4];
            }
        }
    }
    return true;
}

static void DrawMesh(RLGpuMeshList* list, const RLGpuMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count, const RLGpuBoneRange* bones)
{
    if (list)
        rlGpuAddToMeshList(list, mesh, material, transforms, count, bones);
    else
        rlGpuDrawMesh(mesh, material, transforms, count, bones);
}

// Without a list it is drawn right away. With one this can be any thread, so nothing here may use the state of the main thread.
static void DrawModel(RLGpuMeshList* list, const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint)
{
    if (!model->Parts || !transforms || count == 0)
        return;

    // First the places of the parts, then those of the bones
    uint32_t boneCount = model->Bones ? model->BoneCount : 0;
    RLMatrix single;
    RLMatrix* matrices = count == 1 && boneCount == 0 ? &single : NULL;
    if (!matrices && count <= SIZE_MAX / sizeof(RLMatrix) / ((size_t)boneCount + 1))
        matrices = (RLMatrix*)SDL_malloc(count * ((size_t)boneCount + 1) * sizeof(RLMatrix));
    if (!matrices)
        return;

    RLMatrix* places = matrices + count;
    for (uint32_t i = 0; boneCount > 0 && i < count; i++)
        GetBonePlaces(model->Bones, boneCount, poses ? &poses[i] : NULL, places + (size_t)i * boneCount);

    RLGpuBoneRange bones = { 0 };
    bool hasSkins = boneCount > 0 && model->Skins && AddSkinBones(list, model, places, count, &bones);

    for (uint32_t i = 0; i < model->PartCount; i++)
    {
        const RLModelPart* part = &model->Parts[i];
        if (part->Mesh >= model->MeshCount || part->Material >= model->MaterialCount || !model->Meshes[part->Mesh].Mesh)
            continue;

        RLMaterial material = model->Materials[part->Material];
        material.Color = rlColorTint(material.Color, tint);
        material.Emission = rlColorTint(material.Emission, tint);

        const RLGpuMesh* mesh = (const RLGpuMesh*)model->Meshes[part->Mesh].Mesh;
        if (hasSkins && part->Skin >= 0 && (uint32_t)part->Skin < model->SkinCount)
        {
            RLGpuBoneRange range = bones;
            range.Count = model->Skins[part->Skin].BoneCount;
            for (int32_t k = 0; k < part->Skin; k++)
                range.First += model->Skins[k].BoneCount;
            DrawMesh(list, mesh, &material, transforms, count, &range);
            continue;
        }

        bool hasBone = part->Bone >= 0 && (uint32_t)part->Bone < boneCount;
        for (uint32_t k = 0; k < count; k++)
        {
            matrices[k] = hasBone ? rlMatrixMultiply(&places[(size_t)k * boneCount + part->Bone], &part->Transform) : part->Transform;
            matrices[k] = rlMatrixMultiply(&transforms[k], &matrices[k]);
        }
        DrawMesh(list, mesh, &material, matrices, count, NULL);
    }

    if (matrices != &single)
        SDL_free(matrices);
}

void rlDrawModelInstanced(const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint)
{
    if (rlGpuGetView())
        DrawModel(NULL, model, poses, transforms, count, tint);
}

void rlAddModelInstanced(RLMeshList list, const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint)
{
    if (list.List)
        DrawModel((RLGpuMeshList*)list.List, model, poses, transforms, count, tint);
}

void rlAddModelPose(RLMeshList list, const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint)
{
    const RLMatrix identity = RLMatrixIdentity;
    rlAddModelInstanced(list, model, pose, transform ? transform : &identity, 1, tint);
}

void rlAddModel(RLMeshList list, const RLModel* model, const RLMatrix* transform, RLColor tint)
{
    rlAddModelPose(list, model, NULL, transform, tint);
}

void rlDrawModelPose(const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint)
{
    const RLMatrix identity = RLMatrixIdentity;
    rlDrawModelInstanced(model, pose, transform ? transform : &identity, 1, tint);
}

void rlDrawModel(const RLModel* model, const RLMatrix* transform, RLColor tint)
{
    rlDrawModelPose(model, NULL, transform, tint);
}
