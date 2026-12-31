// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional model file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_MODEL_IMPLEMENTATION
//     #include "reylib_io_model.h"
//
// That file also needs cgltf.h, from the external folder, in its include path. The textures are loaded with reylib_io_image.h,
// so the program needs its implementation too. To leave parts out, define these before the implementation:
//     REYLIB_IO_MODEL_NO_GLTF      No glTF files, cgltf.h is then not needed
//     REYLIB_IO_MODEL_NO_OBJ       No OBJ files
//     REYLIB_IO_MODEL_NO_IMAGES    No textures, reylib_io_image.h is then not needed
//
// Reads glTF 2.0 (.gltf and .glb) and OBJ with its MTL file. The format is recognized by what is in the file, not by its name.
// From glTF it takes meshes, places, colors, the color texture, how shiny and transparent things are, bones and animations.
// It does not take other kinds of textures, cameras, lights and animations that change the shape of a mesh without bones.
// In files with an animation everything that has a place becomes a bone, so all of it can be found with rlFindBone.
// Files with Draco or Meshopt compression are not supported.
// Only load files you trust, a model can name any other file as its texture.

#include <stddef.h>

#include "reylib_models.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Returns a model with NULL Parts on failure. Destroy models with rlDestroyModel.
    // A texture that is missing is not a failure, the material then only has its color.
    RLModel rlLoadModel(const char* filePath);

    // The same without the GPU. Both return data with NULL Parts on failure. Destroy it with rlDestroyModelData.
    // A file with animations but no meshes also has no Parts, those can be used with rlAddModelAnimations.
    // From memory, only what is inside of the file can be loaded, such as the textures of most .glb files.
    RLModelData rlLoadModelData(const char* filePath);
    RLModelData rlLoadModelDataFromMemory(const void* fileData, size_t fileSize);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_MODEL_IMPLEMENTATION) && !defined(REYLIB_IO_MODEL_IMPLEMENTED)
#define REYLIB_IO_MODEL_IMPLEMENTED

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reylib_io_open.h"
#include "reylib_math.h"
#include "reylib_memory.h"

#if !defined(REYLIB_IO_MODEL_NO_IMAGES)
#include "reylib_io_image.h"
#endif

//----------------------------------------------------------------------------------
// Used by both formats
//----------------------------------------------------------------------------------

// With a 0 behind the end, so that it can also be used as text. Returns NULL on failure, free it with free.
static char* rlIoModelReadFile(const char* filePath, size_t* fileSize)
{
    FILE* file = rlIoOpenFile(filePath);
    if (!file)
        return NULL;

    char* data = NULL;
    size_t size = 0, capacity = 0;
    for (;;)
    {
        if (capacity - size < 2)
        {
            capacity = capacity ? capacity * 2 : 65536;
            char* larger = (char*)realloc(data, capacity);
            if (!larger)
                break;
            data = larger;
        }

        size_t count = fread(data + size, 1, capacity - size - 1, file);
        size += count;
        if (count == 0)
        {
            bool isComplete = !ferror(file);
            fclose(file);
            if (!isComplete)
            {
                free(data);
                return NULL;
            }
            data[size] = 0;
            *fileSize = size;
            return data;
        }
    }

    fclose(file);
    free(data);
    return NULL;
}

// The path of a file that is named in another one. Returns NULL on failure, free it with free.
static char* rlIoModelGetPath(const char* basePath, const char* name)
{
    size_t folder = 0;
    for (size_t i = 0; basePath[i]; i++)
    {
        if (basePath[i] == '/' || basePath[i] == '\\')
            folder = i + 1;
    }

    // Unless it is a full path
    if (name[0] == '/' || name[0] == '\\' || (name[0] && name[1] == ':'))
        folder = 0;

    size_t length = strlen(name);
    char* path = (char*)malloc(folder + length + 1);
    if (!path)
        return NULL;

    memcpy(path, basePath, folder);
    memcpy(path + folder, name, length + 1);
    for (size_t i = folder; path[i]; i++)
    {
        if (path[i] == '\\')
            path[i] = '/';
    }
    return path;
}

static RLImage rlIoModelLoadImage(const char* basePath, const char* name)
{
    RLImage image = { 0 };
#if !defined(REYLIB_IO_MODEL_NO_IMAGES)
    char* path = basePath ? rlIoModelGetPath(basePath, name) : NULL;
    if (path)
        image = rlLoadImageFile(path);
    free(path);
#else
    (void)basePath;
    (void)name;
#endif
    return image;
}

static RLVector3F rlIoModelVector(float x, float y, float z)
{
    RLVector3F vector = { x, y, z };
    return vector;
}

static uint8_t rlIoModelToByte(float value)
{
    return value > 0 ? value < 1 ? (uint8_t)(value * 255 + 0.5f) : 255 : 0;
}

static void* rlIoModelAllocate(size_t count, size_t itemSize)
{
    if (count == 0 || count > UINT32_MAX || count > SIZE_MAX / itemSize)
        return NULL;

    void* memory = rlMemAlloc(count * itemSize);
    if (memory)
        memset(memory, 0, count * itemSize);
    return memory;
}

static RLMaterialData rlIoModelDefaultMaterial(void)
{
    const RLMaterial material = RLMaterialDefault;
    RLMaterialData data;
    data.Material = material;
    data.Material.Texture.Wrap = RLTW_REPEAT;
    data.Image = -1;
    return data;
}

//----------------------------------------------------------------------------------
// glTF
//----------------------------------------------------------------------------------

#if !defined(REYLIB_IO_MODEL_NO_GLTF)

// cgltf has no option to be private, so its functions get other names and a program can also use its own copy
#define cgltf_accessor_index          rlIoGltf_accessor_index
#define cgltf_accessor_read_float     rlIoGltf_accessor_read_float
#define cgltf_accessor_read_index     rlIoGltf_accessor_read_index
#define cgltf_accessor_read_uint      rlIoGltf_accessor_read_uint
#define cgltf_accessor_unpack_floats  rlIoGltf_accessor_unpack_floats
#define cgltf_accessor_unpack_indices rlIoGltf_accessor_unpack_indices
#define cgltf_animation_channel_index rlIoGltf_animation_channel_index
#define cgltf_animation_index         rlIoGltf_animation_index
#define cgltf_animation_sampler_index rlIoGltf_animation_sampler_index
#define cgltf_buffer_index            rlIoGltf_buffer_index
#define cgltf_buffer_view_data        rlIoGltf_buffer_view_data
#define cgltf_buffer_view_index       rlIoGltf_buffer_view_index
#define cgltf_calc_size               rlIoGltf_calc_size
#define cgltf_camera_index            rlIoGltf_camera_index
#define cgltf_component_size          rlIoGltf_component_size
#define cgltf_copy_extras_json        rlIoGltf_copy_extras_json
#define cgltf_decode_string           rlIoGltf_decode_string
#define cgltf_decode_uri              rlIoGltf_decode_uri
#define cgltf_find_accessor           rlIoGltf_find_accessor
#define cgltf_free                    rlIoGltf_free
#define cgltf_image_index             rlIoGltf_image_index
#define cgltf_light_index             rlIoGltf_light_index
#define cgltf_load_buffer_base64      rlIoGltf_load_buffer_base64
#define cgltf_load_buffers            rlIoGltf_load_buffers
#define cgltf_material_index          rlIoGltf_material_index
#define cgltf_mesh_index              rlIoGltf_mesh_index
#define cgltf_node_index              rlIoGltf_node_index
#define cgltf_node_transform_local    rlIoGltf_node_transform_local
#define cgltf_node_transform_world    rlIoGltf_node_transform_world
#define cgltf_num_components          rlIoGltf_num_components
#define cgltf_parse                   rlIoGltf_parse
#define cgltf_parse_file              rlIoGltf_parse_file
#define cgltf_parse_json              rlIoGltf_parse_json
#define cgltf_sampler_index           rlIoGltf_sampler_index
#define cgltf_scene_index             rlIoGltf_scene_index
#define cgltf_skin_index              rlIoGltf_skin_index
#define cgltf_texture_index           rlIoGltf_texture_index
#define cgltf_validate                rlIoGltf_validate

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#elif defined(_MSC_VER)
#pragma warning(push, 0)
#pragma warning(disable: 4996 4505 4701 4703)
#endif

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

static cgltf_result rlIoGltfReadFile(const cgltf_memory_options* memoryOptions, const cgltf_file_options* fileOptions, const char* path, cgltf_size* size, void** data)
{
    (void)memoryOptions;
    (void)fileOptions;

    // A size that is already set is the least that is needed
    size_t fileSize = 0;
    char* file = rlIoModelReadFile(path, &fileSize);
    if (!file)
        return cgltf_result_file_not_found;
    if (fileSize < *size)
    {
        free(file);
        return cgltf_result_data_too_short;
    }

    *size = fileSize;
    *data = file;
    return cgltf_result_success;
}

static void rlIoGltfReleaseFile(const cgltf_memory_options* memoryOptions, const cgltf_file_options* fileOptions, void* data)
{
    (void)memoryOptions;
    (void)fileOptions;
    free(data);
}

// Colors in glTF are amounts of light, in reylib they are what is shown on the screen
static uint8_t rlIoGltfToByte(float value)
{
    return rlIoModelToByte(value <= 0.0031308f ? value * 12.92f : 1.055f * powf(value, 1 / 2.4f) - 0.055f);
}

static RLImage rlIoGltfLoadImage(const cgltf_options* options, const cgltf_image* source, const char* filePath)
{
    RLImage image = { 0 };
#if !defined(REYLIB_IO_MODEL_NO_IMAGES)
    if (source->buffer_view)
    {
        const uint8_t* data = cgltf_buffer_view_data(source->buffer_view);
        if (data)
            image = rlLoadImageFromMemory(data, source->buffer_view->size);
    }
    else if (source->uri && strncmp(source->uri, "data:", 5) == 0)
    {
        const char* text = strstr(source->uri, ";base64,");
        size_t length = text ? strlen(text + 8) : 0;
        while (length > 0 && text[8 + length - 1] == '=')
            length--;

        void* data = NULL;
        if (length > 1 && cgltf_load_buffer_base64(options, length * 3 / 4, text + 8, &data) == cgltf_result_success)
            image = rlLoadImageFromMemory(data, length * 3 / 4);
        free(data);
    }
    else if (source->uri && !strstr(source->uri, "://"))
    {
        char* name = (char*)malloc(strlen(source->uri) + 1);
        if (name)
        {
            memcpy(name, source->uri, strlen(source->uri) + 1);
            cgltf_decode_string(name);
            cgltf_decode_uri(name);
            image = rlIoModelLoadImage(filePath, name);
        }
        free(name);
    }
#else
    (void)source;
#endif
    (void)options;
    (void)filePath;
    return image;
}

// What the alpha of a texture means depends on the material, so one file can become several images
typedef struct rlIoGltfImage
{
    const cgltf_image* Source;
    cgltf_alpha_mode Mode;
    float Cutoff;
}rlIoGltfImage;

static void rlIoGltfApplyAlpha(RLImage image, const rlIoGltfImage* use)
{
    if (!image.Pixels || use->Mode == cgltf_alpha_mode_blend || (image.Format != RLPF_RGBA8 && image.Format != RLPF_GRAY_ALPHA8))
        return;

    uint32_t pixelSize = rlGetPixelFormatSize(image.Format);
    uint8_t* alpha = (uint8_t*)image.Pixels + pixelSize - 1;
    size_t count = (size_t)image.Width * image.Height;
    for (size_t i = 0; i < count; i++, alpha += pixelSize)
        *alpha = use->Mode == cgltf_alpha_mode_opaque || *alpha / 255.0f >= use->Cutoff ? 255 : 0;
}

static void rlIoGltfReadMaterial(RLModelData* model, rlIoGltfImage* images, const cgltf_options* options, const cgltf_material* source, RLMaterialData* result, const char* filePath)
{
    const float white[4] = { 1, 1, 1, 1 };
    const float* color = white;
    const cgltf_texture_view* view = NULL;
    float roughness = 1;
    if (source->has_pbr_metallic_roughness)
    {
        color = source->pbr_metallic_roughness.base_color_factor;
        view = &source->pbr_metallic_roughness.base_color_texture;
        roughness = source->pbr_metallic_roughness.roughness_factor;
    }
    else if (source->has_pbr_specular_glossiness)
    {
        color = source->pbr_specular_glossiness.diffuse_factor;
        view = &source->pbr_specular_glossiness.diffuse_texture;
        roughness = 1 - source->pbr_specular_glossiness.glossiness_factor;
    }

    RLMaterial* material = &result->Material;
    material->Color.R = rlIoGltfToByte(color[0]);
    material->Color.G = rlIoGltfToByte(color[1]);
    material->Color.B = rlIoGltfToByte(color[2]);
    material->Color.A = source->alpha_mode == cgltf_alpha_mode_blend ? rlIoModelToByte(color[3]) : 255;
    material->Shininess = (1 - roughness) * (1 - roughness);
    material->IsTwoSided = source->double_sided != 0;

    // With a texture only parts of it glow, and that can not be shown
    if (!source->emissive_texture.texture)
    {
        float strength = source->has_emissive_strength ? source->emissive_strength.emissive_strength : 1;
        material->Emission.R = rlIoGltfToByte(source->emissive_factor[0] * strength);
        material->Emission.G = rlIoGltfToByte(source->emissive_factor[1] * strength);
        material->Emission.B = rlIoGltfToByte(source->emissive_factor[2] * strength);
    }

    if (!view || !view->texture || !view->texture->image)
        return;

    const cgltf_sampler* sampler = view->texture->sampler;
    if (sampler && sampler->mag_filter == cgltf_filter_type_nearest)
        material->Texture.Filter = RLTF_NEAREST;
    if (sampler && sampler->wrap_s == cgltf_wrap_mode_clamp_to_edge)
        material->Texture.Wrap = RLTW_CLAMP;
    if (sampler && sampler->wrap_s == cgltf_wrap_mode_mirrored_repeat)
        material->Texture.Wrap = RLTW_MIRROR;

    rlIoGltfImage use;
    use.Source = view->texture->image;
    use.Mode = source->alpha_mode;
    use.Cutoff = use.Mode == cgltf_alpha_mode_mask ? source->alpha_cutoff / (color[3] > 0.001f ? color[3] : 0.001f) : 0;

    for (uint32_t i = 0; i < model->ImageCount; i++)
    {
        if (images[i].Source == use.Source && images[i].Mode == use.Mode && images[i].Cutoff == use.Cutoff)
        {
            result->Image = (int32_t)i;
            return;
        }
    }

    // There are never more images than materials
    RLImage image = rlIoGltfLoadImage(options, use.Source, filePath);
    if (!image.Pixels)
        return;
    rlIoGltfApplyAlpha(image, &use);
    images[model->ImageCount] = use;
    model->Images[model->ImageCount] = image;
    result->Image = (int32_t)model->ImageCount++;
}

static RLMatrix rlIoGltfGetTransform(const cgltf_node* node)
{
    RLMatrix result;
    cgltf_node_transform_world(node, result.M);
    return result;
}

typedef struct rlIoGltfAttributes
{
    const cgltf_accessor* Position;
    const cgltf_accessor* Normal;
    const cgltf_accessor* TexCoord;
    const cgltf_accessor* Color;
    const cgltf_accessor* Joints;
    const cgltf_accessor* Weights;
    const cgltf_texture_transform* TextureTransform;
}rlIoGltfAttributes;

static RLVertex rlIoGltfReadVertex(const rlIoGltfAttributes* from, size_t index)
{
    RLVertex vertex = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0 }, { 255, 255, 255, 255 } };
    float values[4] = { 0, 0, 0, 0 };

    if (cgltf_accessor_read_float(from->Position, index, values, 3))
        vertex.Position = rlIoModelVector(values[0], values[1], values[2]);
    if (from->Normal && cgltf_accessor_read_float(from->Normal, index, values, 3))
        vertex.Normal = rlIoModelVector(values[0], values[1], values[2]);

    if (from->TexCoord && cgltf_accessor_read_float(from->TexCoord, index, values, 2))
    {
        vertex.TexCoord.X = values[0];
        vertex.TexCoord.Y = values[1];
        if (from->TextureTransform)
        {
            const cgltf_texture_transform* transform = from->TextureTransform;
            float x = values[0] * transform->scale[0], y = values[1] * transform->scale[1];
            float sine = sinf(transform->rotation), cosine = cosf(transform->rotation);
            vertex.TexCoord.X = transform->offset[0] + cosine * x + sine * y;
            vertex.TexCoord.Y = transform->offset[1] - sine * x + cosine * y;
        }
    }

    float color[4] = { 1, 1, 1, 1 };
    if (from->Color && cgltf_accessor_read_float(from->Color, index, color, cgltf_num_components(from->Color->type)))
    {
        vertex.Color.R = rlIoGltfToByte(color[0]);
        vertex.Color.G = rlIoGltfToByte(color[1]);
        vertex.Color.B = rlIoGltfToByte(color[2]);
        vertex.Color.A = rlIoModelToByte(color[3]);
    }

    vertex.Normal = rlVector3FNormalize(vertex.Normal);
    return vertex;
}

static RLVertexBones rlIoGltfReadVertexBones(const rlIoGltfAttributes* from, size_t index)
{
    cgltf_uint joints[4] = { 0, 0, 0, 0 };
    float weights[4] = { 0, 0, 0, 0 };
    float sum = 0;
    if (cgltf_accessor_read_uint(from->Joints, index, joints, 4) && cgltf_accessor_read_float(from->Weights, index, weights, 4))
    {
        for (int i = 0; i < 4; i++)
        {
            // Also not a number
            if (!(weights[i] > 0) || joints[i] > UINT16_MAX)
                weights[i] = 0;
            sum += weights[i];
        }
    }

    RLVertexBones result;
    memset(&result, 0, sizeof(result));
    if (!(sum > 0))
        result.Weights[0] = 1;
    for (int i = 0; sum > 0 && i < 4; i++)
    {
        result.Bones[i] = weights[i] > 0 ? (uint16_t)joints[i] : 0;
        result.Weights[i] = weights[i] / sum;
    }
    return result;
}

static bool rlIoGltfIsUseful(const cgltf_primitive* primitive)
{
    const cgltf_accessor* position = cgltf_find_accessor(primitive, cgltf_attribute_type_position, 0);
    size_t count = primitive->indices ? primitive->indices->count : position ? position->count : 0;
    return position && position->type == cgltf_type_vec3 && position->count <= UINT32_MAX && count >= 3 && count <= UINT32_MAX / 3
        && (primitive->type == cgltf_primitive_type_triangles || primitive->type == cgltf_primitive_type_triangle_strip || primitive->type == cgltf_primitive_type_triangle_fan);
}

// Only for useful ones. Returns data with NULL Vertices on failure.
static RLMeshData rlIoGltfReadMesh(const cgltf_primitive* primitive)
{
    int texCoord = 0;
    rlIoGltfAttributes from;
    memset(&from, 0, sizeof(from));
    if (primitive->material && (primitive->material->has_pbr_metallic_roughness || primitive->material->has_pbr_specular_glossiness))
    {
        const cgltf_texture_view* view = primitive->material->has_pbr_metallic_roughness ? &primitive->material->pbr_metallic_roughness.base_color_texture : &primitive->material->pbr_specular_glossiness.diffuse_texture;
        texCoord = view->texcoord;
        if (view->has_transform)
        {
            from.TextureTransform = &view->transform;
            if (view->transform.has_texcoord)
                texCoord = view->transform.texcoord;
        }
    }

    from.Position = cgltf_find_accessor(primitive, cgltf_attribute_type_position, 0);
    from.Normal = cgltf_find_accessor(primitive, cgltf_attribute_type_normal, 0);
    from.TexCoord = cgltf_find_accessor(primitive, cgltf_attribute_type_texcoord, texCoord);
    from.Color = cgltf_find_accessor(primitive, cgltf_attribute_type_color, 0);
    from.Joints = cgltf_find_accessor(primitive, cgltf_attribute_type_joints, 0);
    from.Weights = cgltf_find_accessor(primitive, cgltf_attribute_type_weights, 0);
    if (from.Color && from.Color->type != cgltf_type_vec3 && from.Color->type != cgltf_type_vec4)
        from.Color = NULL;
    size_t cornerCount = primitive->indices ? primitive->indices->count : from.Position->count;
    bool isList = primitive->type == cgltf_primitive_type_triangles;
    uint32_t triangleCount = (uint32_t)(isList ? cornerCount / 3 : cornerCount - 2);
    uint32_t vertexCount = (uint32_t)from.Position->count;

    // Without normals the triangles are flat, so they can not share vertices
    bool isFlat = !from.Normal;
    RLMeshData data = rlNewMeshData(isFlat ? triangleCount * 3 : vertexCount, isFlat ? 0 : triangleCount * 3);
    if (!data.Vertices)
        return data;

    if (from.Joints && from.Weights)
    {
        data.Bones = (RLVertexBones*)rlIoModelAllocate(data.VertexCount, sizeof(RLVertexBones));
        if (!data.Bones)
        {
            RLMeshData empty;
            memset(&empty, 0, sizeof(empty));
            rlDestroyMeshData(data);
            return empty;
        }
    }

    for (uint32_t i = 0; !isFlat && i < vertexCount; i++)
    {
        data.Vertices[i] = rlIoGltfReadVertex(&from, i);
        if (data.Bones)
            data.Bones[i] = rlIoGltfReadVertexBones(&from, i);
    }

    for (uint32_t i = 0; i < triangleCount; i++)
    {
        // In a strip every second triangle goes the other way around
        uint32_t corners[3] = { i, i + 1 + i % 2, i + 2 - i % 2 };
        for (uint32_t k = 0; k < 3; k++)
        {
            if (isList)
                corners[k] = i * 3 + k;
            else if (primitive->type == cgltf_primitive_type_triangle_fan)
                corners[k] = k == 0 ? 0 : i + k;

            size_t index = primitive->indices ? cgltf_accessor_read_index(primitive->indices, corners[k]) : corners[k];
            if (index >= vertexCount)
                index = 0;

            if (isFlat)
                data.Vertices[i * 3 + k] = rlIoGltfReadVertex(&from, index);
            if (isFlat && data.Bones)
                data.Bones[i * 3 + k] = rlIoGltfReadVertexBones(&from, index);
            if (!isFlat)
                data.Indices[i * 3 + k] = (uint32_t)index;
        }
    }

    if (isFlat)
        rlCalculateMeshDataNormals(data);
    return data;
}

static void rlIoGltfCopyName(char* result, char* name)
{
    result[0] = 0;
    if (!name)
        return;

    cgltf_decode_string(name);
    size_t length = strlen(name);
    if (length >= RL_MAX_NAME_LENGTH)
    {
        // Not in the middle of a letter
        length = RL_MAX_NAME_LENGTH - 1;
        while (length > 0 && ((unsigned char)name[length] & 0xC0) == 0x80)
            length--;
    }
    memcpy(result, name, length);
    result[length] = 0;
}

// Every node becomes a bone, with its parent before it. NodeBones gets the bone of each node, counted from 1.
static bool rlIoGltfReadBones(RLModelData* model, const cgltf_data* gltf, uint32_t* nodeBones)
{
    const cgltf_node** nodes = (const cgltf_node**)rlIoModelAllocate(gltf->nodes_count, sizeof(cgltf_node*));
    model->Bones = (RLBone*)rlIoModelAllocate(gltf->nodes_count, sizeof(RLBone));
    if (!nodes || !model->Bones || gltf->nodes_count > INT32_MAX)
    {
        rlMemFree(nodes);
        return false;
    }

    uint32_t count = 0;
    for (size_t i = 0; i < gltf->nodes_count; i++)
    {
        if (!gltf->nodes[i].parent)
            nodes[count++] = &gltf->nodes[i];
    }

    // The list grows while it goes through it. A node never has two parents, cgltf checks that.
    for (uint32_t i = 0; i < count; i++)
    {
        const cgltf_node* node = nodes[i];
        nodeBones[cgltf_node_index(gltf, node)] = i + 1;
        for (size_t k = 0; k < node->children_count && count < gltf->nodes_count; k++)
            nodes[count++] = node->children[k];

        RLBone* bone = &model->Bones[model->BoneCount++];
        rlIoGltfCopyName(bone->Name, node->name);
        bone->Parent = node->parent ? (int32_t)nodeBones[cgltf_node_index(gltf, node->parent)] - 1 : -1;

        RLMatrix matrix;
        cgltf_node_transform_local(node, matrix.M);
        if (node->has_matrix)
        {
            rlMatrixDecompose(&matrix, &bone->Rest.Translation, &bone->Rest.Rotation, &bone->Rest.Scale);
            continue;
        }

        const RLTransform3D identity = RLTransform3DIdentity;
        bone->Rest = identity;
        bone->Rest.Translation = rlIoModelVector(matrix.M[12], matrix.M[13], matrix.M[14]);
        if (node->has_rotation)
        {
            RLQuaternion rotation = { node->rotation[0], node->rotation[1], node->rotation[2], node->rotation[3] };
            bone->Rest.Rotation = rlQuaternionNormalize(rotation);
        }
        if (node->has_scale)
            bone->Rest.Scale = rlIoModelVector(node->scale[0], node->scale[1], node->scale[2]);
    }

    rlMemFree(nodes);
    return true;
}

static bool rlIoGltfReadSkins(RLModelData* model, const cgltf_data* gltf, const uint32_t* nodeBones)
{
    if (gltf->skins_count == 0)
        return true;

    model->Skins = (RLSkin*)rlIoModelAllocate(gltf->skins_count, sizeof(RLSkin));
    if (!model->Skins)
        return false;
    model->SkinCount = (uint32_t)gltf->skins_count;

    for (size_t i = 0; i < gltf->skins_count; i++)
    {
        const cgltf_skin* source = &gltf->skins[i];
        if (source->joints_count == 0 || source->joints_count > UINT16_MAX)
            continue;

        RLSkin* skin = &model->Skins[i];
        skin->Bones = (RLSkinBone*)rlIoModelAllocate(source->joints_count, sizeof(RLSkinBone));
        if (!skin->Bones)
            return false;
        skin->BoneCount = (uint32_t)source->joints_count;

        for (size_t k = 0; k < source->joints_count; k++)
        {
            const RLMatrix identity = RLMatrixIdentity;
            uint32_t bone = nodeBones[cgltf_node_index(gltf, source->joints[k])];
            if (bone == 0)
                return false;
            skin->Bones[k].Bone = bone - 1;
            skin->Bones[k].FromMesh = identity;
            if (source->inverse_bind_matrices)
                cgltf_accessor_read_float(source->inverse_bind_matrices, k, skin->Bones[k].FromMesh.M, 16);
        }
    }
    return true;
}

// Returns false without memory. A track that can not be used is left out.
static bool rlIoGltfReadTrack(RLAnimation* animation, const cgltf_data* gltf, const cgltf_animation_channel* channel, const uint32_t* nodeBones)
{
    const cgltf_animation_sampler* sampler = channel->sampler;
    bool isRotation = channel->target_path == cgltf_animation_path_type_rotation;
    if (!channel->target_node || !sampler || (!isRotation && channel->target_path != cgltf_animation_path_type_translation && channel->target_path != cgltf_animation_path_type_scale))
        return true;

    const cgltf_accessor* times = sampler->input;
    const cgltf_accessor* values = sampler->output;
    bool isCubic = sampler->interpolation == cgltf_interpolation_type_cubic_spline;
    uint32_t bone = nodeBones[cgltf_node_index(gltf, channel->target_node)];
    size_t size = isRotation ? 4 : 3, valuesPerKey = isCubic ? 3 : 1;
    if (bone == 0 || !times->buffer_view || !values->buffer_view || times->type != cgltf_type_scalar || values->type != (isRotation ? cgltf_type_vec4 : cgltf_type_vec3)
        || times->count == 0 || times->count > UINT32_MAX / 12 || values->count < times->count * valuesPerKey)
        return true;

    // It is already in the list, so it is freed with it
    RLAnimationTrack* track = &animation->Tracks[animation->TrackCount++];
    track->Bone = bone - 1;
    track->Property = isRotation ? RLAP_ROTATION : channel->target_path == cgltf_animation_path_type_scale ? RLAP_SCALE : RLAP_TRANSLATION;
    track->Curve = isCubic ? RLAC_CUBIC : sampler->interpolation == cgltf_interpolation_type_step ? RLAC_STEP : RLAC_LINEAR;
    track->KeyCount = (uint32_t)times->count;
    track->Times = (float*)rlIoModelAllocate(times->count, sizeof(float));
    track->Values = (float*)rlIoModelAllocate(times->count * valuesPerKey * size, sizeof(float));
    if (!track->Times || !track->Values)
        return false;

    cgltf_accessor_unpack_floats(times, track->Times, times->count);
    cgltf_accessor_unpack_floats(values, track->Values, times->count * valuesPerKey * size);
    if (track->Times[times->count - 1] > animation->Duration)
        animation->Duration = track->Times[times->count - 1];
    return true;
}

static bool rlIoGltfReadAnimations(RLModelData* model, const cgltf_data* gltf, const uint32_t* nodeBones)
{
    if (gltf->animations_count == 0)
        return true;

    model->Animations = (RLAnimation*)rlIoModelAllocate(gltf->animations_count, sizeof(RLAnimation));
    if (!model->Animations)
        return false;

    for (size_t i = 0; i < gltf->animations_count; i++)
    {
        const cgltf_animation* source = &gltf->animations[i];
        RLAnimation* animation = &model->Animations[model->AnimationCount++];
        rlIoGltfCopyName(animation->Name, source->name);
        if (source->channels_count == 0)
            continue;

        animation->Tracks = (RLAnimationTrack*)rlIoModelAllocate(source->channels_count, sizeof(RLAnimationTrack));
        if (!animation->Tracks)
            return false;
        for (size_t k = 0; k < source->channels_count; k++)
        {
            if (!rlIoGltfReadTrack(animation, gltf, &source->channels[k], nodeBones))
                return false;
        }
    }
    return true;
}

// Files can have several scenes, and things that are in none of them
static bool rlIoGltfIsInScene(const cgltf_data* gltf, const cgltf_node* node)
{
    const cgltf_scene* scene = gltf->scene ? gltf->scene : gltf->scenes_count > 0 ? &gltf->scenes[0] : NULL;
    if (!scene)
        return true;

    while (node->parent)
        node = node->parent;
    for (size_t i = 0; i < scene->nodes_count; i++)
    {
        if (scene->nodes[i] == node)
            return true;
    }
    return false;
}

// NodeBones is NULL if nothing can move
static bool rlIoGltfReadParts(RLModelData* model, const cgltf_data* gltf, const uint32_t* nodeBones)
{
    size_t partCount = 0;
    for (size_t i = 0; i < gltf->nodes_count; i++)
        partCount += gltf->nodes[i].mesh ? gltf->nodes[i].mesh->primitives_count : 0;

    size_t primitiveCount = 0;
    for (size_t i = 0; i < gltf->meshes_count; i++)
        primitiveCount += gltf->meshes[i].primitives_count;

    // Then it can still have animations
    if (partCount == 0)
        return true;

    // Where the data of each primitive is in the model, counted from 1
    uint32_t* loaded = (uint32_t*)rlIoModelAllocate(primitiveCount, sizeof(uint32_t));
    model->Parts = (RLModelPart*)rlIoModelAllocate(partCount, sizeof(RLModelPart));
    model->Meshes = (RLMeshData*)rlIoModelAllocate(partCount, sizeof(RLMeshData));
    bool isGood = loaded && model->Parts && model->Meshes;

    // What can be seen through comes last
    for (int pass = 0; isGood && pass < 2; pass++)
    {
        for (size_t i = 0; isGood && i < gltf->nodes_count; i++)
        {
            const cgltf_node* node = &gltf->nodes[i];
            if (!node->mesh || !rlIoGltfIsInScene(gltf, node))
                continue;

            size_t first = 0;
            for (const cgltf_mesh* mesh = gltf->meshes; mesh != node->mesh; mesh++)
                first += mesh->primitives_count;

            for (size_t k = 0; isGood && k < node->mesh->primitives_count; k++)
            {
                const cgltf_primitive* primitive = &node->mesh->primitives[k];
                bool isTransparent = primitive->material && primitive->material->alpha_mode == cgltf_alpha_mode_blend;
                if (isTransparent != (pass == 1) || !rlIoGltfIsUseful(primitive))
                    continue;

                uint32_t mesh = loaded[first + k];
                if (mesh == 0)
                {
                    RLMeshData data = rlIoGltfReadMesh(primitive);
                    isGood = data.Vertices != NULL;
                    if (!isGood)
                        break;

                    model->Meshes[model->MeshCount++] = data;
                    mesh = model->MeshCount;
                    loaded[first + k] = mesh;
                }

                // What bends is only placed by its bones, and the last material is for those without one
                bool isBent = nodeBones && node->skin && model->Skins[cgltf_skin_index(gltf, node->skin)].Bones && model->Meshes[mesh - 1].Bones;
                const RLMatrix identity = RLMatrixIdentity;
                RLModelPart* part = &model->Parts[model->PartCount++];
                part->Mesh = mesh - 1;
                part->Material = primitive->material ? (uint32_t)cgltf_material_index(gltf, primitive->material) : model->MaterialCount - 1;
                part->Transform = nodeBones ? identity : rlIoGltfGetTransform(node);
                part->Bone = nodeBones && !isBent ? (int32_t)nodeBones[cgltf_node_index(gltf, node)] - 1 : -1;
                part->Skin = isBent ? (int32_t)cgltf_skin_index(gltf, node->skin) : -1;
            }
        }
    }

    rlMemFree(loaded);
    return isGood;
}

static bool rlIoGltfRead(RLModelData* model, const cgltf_options* options, const cgltf_data* gltf, const char* filePath)
{
    for (size_t i = 0; i < gltf->extensions_required_count; i++)
    {
        if (strcmp(gltf->extensions_required[i], "KHR_draco_mesh_compression") == 0 || strstr(gltf->extensions_required[i], "_meshopt_compression"))
            return false;
    }

    // One more for things without a material
    size_t materialCount = gltf->materials_count + 1;
    model->Materials = (RLMaterialData*)rlIoModelAllocate(materialCount, sizeof(RLMaterialData));
    model->Images = (RLImage*)rlIoModelAllocate(materialCount, sizeof(RLImage));
    rlIoGltfImage* images = (rlIoGltfImage*)rlIoModelAllocate(materialCount, sizeof(rlIoGltfImage));

    bool isGood = model->Materials && model->Images && images;
    for (size_t i = 0; isGood && i < materialCount; i++)
    {
        model->Materials[i] = rlIoModelDefaultMaterial();
        model->MaterialCount++;
        if (i < gltf->materials_count)
            rlIoGltfReadMaterial(model, images, options, &gltf->materials[i], &model->Materials[i], filePath);
    }

    rlMemFree(images);
    if (!isGood || gltf->nodes_count == 0)
        return false;

    uint32_t* nodeBones = NULL;
    if (gltf->skins_count > 0 || gltf->animations_count > 0)
    {
        nodeBones = (uint32_t*)rlIoModelAllocate(gltf->nodes_count, sizeof(uint32_t));
        isGood = nodeBones && rlIoGltfReadBones(model, gltf, nodeBones) && rlIoGltfReadSkins(model, gltf, nodeBones) && rlIoGltfReadAnimations(model, gltf, nodeBones);
    }
    isGood = isGood && rlIoGltfReadParts(model, gltf, nodeBones);
    rlMemFree(nodeBones);

    // Without any parts, an array with none in it would look like a model
    if (model->PartCount == 0)
    {
        rlMemFree(model->Parts);
        model->Parts = NULL;
    }
    return isGood && (model->PartCount > 0 || model->AnimationCount > 0);
}

static bool rlIoModelLoadGltf(RLModelData* model, const char* fileData, size_t fileSize, const char* filePath)
{
    cgltf_options options;
    memset(&options, 0, sizeof(options));
    options.file.read = rlIoGltfReadFile;
    options.file.release = rlIoGltfReleaseFile;

    cgltf_data* gltf = NULL;
    if (cgltf_parse(&options, fileData, fileSize, &gltf) != cgltf_result_success)
        return false;

    bool isGood = cgltf_load_buffers(&options, gltf, filePath) == cgltf_result_success && cgltf_validate(gltf) == cgltf_result_success
        && rlIoGltfRead(model, &options, gltf, filePath);
    cgltf_free(gltf);
    return isGood;
}

#endif

//----------------------------------------------------------------------------------
// OBJ
//----------------------------------------------------------------------------------

#if !defined(REYLIB_IO_MODEL_NO_OBJ)

typedef struct rlIoObjArray
{
    void* Items;
    size_t Count;
    size_t Capacity;
}rlIoObjArray;

// Returns the new item, set to 0, or NULL on failure
static void* rlIoObjAdd(rlIoObjArray* array, size_t itemSize)
{
    if (array->Count == array->Capacity)
    {
        size_t capacity = array->Capacity ? array->Capacity * 2 : 64;
        void* items = capacity < SIZE_MAX / 2 / itemSize ? rlMemRealloc(array->Items, capacity * itemSize) : NULL;
        if (!items)
            return NULL;
        array->Items = items;
        array->Capacity = capacity;
    }

    void* item = (char*)array->Items + array->Count++ * itemSize;
    memset(item, 0, itemSize);
    return item;
}

typedef struct rlIoObjCorner
{
    uint32_t Position;          // All of them counted from 1, 0 if there is none
    uint32_t TexCoord;
    uint32_t Normal;
}rlIoObjCorner;

typedef struct rlIoObjTriangle
{
    rlIoObjCorner Corners[3];
    uint32_t Material;
}rlIoObjTriangle;

typedef struct rlIoObjPosition
{
    RLPoint3F Position;
    RLColor Color;
}rlIoObjPosition;

typedef struct rlIoObjMaterial
{
    char* Name;
    char* ImageName;            // The path is relative to the MTL file
    RLMaterialData Data;
}rlIoObjMaterial;

typedef struct rlIoObjReader
{
    rlIoObjArray Positions;     // rlIoObjPosition
    rlIoObjArray TexCoords;     // RLVector2F
    rlIoObjArray Normals;       // RLVector3F
    rlIoObjArray Triangles;     // rlIoObjTriangle
    rlIoObjArray Materials;     // rlIoObjMaterial
    rlIoObjArray Polygon;       // rlIoObjCorner, of the current line
}rlIoObjReader;

static bool rlIoObjIsSpace(char c)
{
    return c == ' ' || c == '\t';
}

// Goes to the next line, and ends this one with a 0. Returns NULL at the end of the text.
static char* rlIoObjNextLine(char** text)
{
    char* line = *text;
    if (*line == 0)
        return NULL;

    char* end = line + strcspn(line, "\r\n");
    *text = end + (*end != 0);
    *end = 0;

    // Also without spaces at both ends
    while (end > line && rlIoObjIsSpace(end[-1]))
        *--end = 0;
    while (rlIoObjIsSpace(*line))
        line++;
    return line;
}

// Returns what comes after the word, or NULL if the line begins with another one
static char* rlIoObjAfter(char* line, const char* word)
{
    size_t length = strlen(word);
    if (strncmp(line, word, length) != 0 || !rlIoObjIsSpace(line[length]))
        return NULL;

    line += length;
    while (rlIoObjIsSpace(*line))
        line++;
    return line;
}

// Returns how many there were
static int rlIoObjReadNumbers(const char* text, float* numbers, int count)
{
    for (int i = 0; i < count; i++)
    {
        char* end = NULL;
        float number = strtof(text, &end);
        if (end == text)
            return i;
        numbers[i] = number;
        text = end;
    }
    return count;
}

static char* rlIoObjCopyText(const char* text)
{
    size_t size = strlen(text) + 1;
    char* copy = (char*)rlMemAlloc(size);
    if (copy)
        memcpy(copy, text, size);
    return copy;
}

// Adds it if it is not there yet. Returns the position, or UINT32_MAX on failure.
static uint32_t rlIoObjFindMaterial(rlIoObjReader* reader, const char* name)
{
    rlIoObjMaterial* materials = (rlIoObjMaterial*)reader->Materials.Items;
    for (size_t i = 0; i < reader->Materials.Count; i++)
    {
        if (strcmp(materials[i].Name, name) == 0)
            return (uint32_t)i;
    }

    char* copy = rlIoObjCopyText(name);
    rlIoObjMaterial* material = copy ? (rlIoObjMaterial*)rlIoObjAdd(&reader->Materials, sizeof(rlIoObjMaterial)) : NULL;
    if (!material)
    {
        rlMemFree(copy);
        return UINT32_MAX;
    }

    material->Name = copy;
    material->Data = rlIoModelDefaultMaterial();
    return (uint32_t)reader->Materials.Count - 1;
}

// A file that is missing leaves the materials white
static void rlIoObjReadMaterials(rlIoObjReader* reader, const char* objPath, const char* name)
{
    size_t size = 0;
    char* path = objPath ? rlIoModelGetPath(objPath, name) : NULL;
    char* file = path ? rlIoModelReadFile(path, &size) : NULL;
    char* text = file;
    char* line = NULL;
    uint32_t current = UINT32_MAX;

    while (text && (line = rlIoObjNextLine(&text)) != NULL)
    {
        char* rest = rlIoObjAfter(line, "newmtl");
        if (rest)
        {
            current = rlIoObjFindMaterial(reader, rest);
            continue;
        }
        if (current == UINT32_MAX)
            continue;

        rlIoObjMaterial* material = (rlIoObjMaterial*)reader->Materials.Items + current;
        RLMaterial* result = &material->Data.Material;
        float numbers[3] = { 0, 0, 0 };
        if ((rest = rlIoObjAfter(line, "Kd")) != NULL && rlIoObjReadNumbers(rest, numbers, 3) == 3)
        {
            result->Color.R = rlIoModelToByte(numbers[0]);
            result->Color.G = rlIoModelToByte(numbers[1]);
            result->Color.B = rlIoModelToByte(numbers[2]);
        }
        else if ((rest = rlIoObjAfter(line, "Ke")) != NULL && rlIoObjReadNumbers(rest, numbers, 3) == 3)
        {
            result->Emission.R = rlIoModelToByte(numbers[0]);
            result->Emission.G = rlIoModelToByte(numbers[1]);
            result->Emission.B = rlIoModelToByte(numbers[2]);
        }
        else if ((rest = rlIoObjAfter(line, "Ns")) != NULL && rlIoObjReadNumbers(rest, numbers, 1) == 1)
            result->Shininess = numbers[0] > 0 ? fminf(numbers[0] / 1000, 1) : 0;
        else if ((rest = rlIoObjAfter(line, "d")) != NULL && rlIoObjReadNumbers(rest, numbers, 1) == 1)
            result->Color.A = rlIoModelToByte(numbers[0]);
        else if ((rest = rlIoObjAfter(line, "Tr")) != NULL && rlIoObjReadNumbers(rest, numbers, 1) == 1)
            result->Color.A = rlIoModelToByte(1 - numbers[0]);
        else if ((rest = rlIoObjAfter(line, "map_Kd")) != NULL)
        {
            // Options come first, each with a few numbers or "on" and "off"
            while (*rest == '-')
            {
                do
                {
                    rest += strcspn(rest, " \t");
                    rest += strspn(rest, " \t");
                } while (*rest && (strspn(rest, "+-.0123456789eE") == strcspn(rest, " \t") || strncmp(rest, "on ", 3) == 0 || strncmp(rest, "off ", 4) == 0));
            }

            // Both files are nearly always in the same folder, but not necessarily
            rlMemFree(material->ImageName);
            char* imagePath = rlIoModelGetPath(path, rest);
            material->ImageName = imagePath ? rlIoObjCopyText(imagePath) : NULL;
            free(imagePath);
        }
    }

    free(file);
    free(path);
}

// Counted from 1, or from the end if it is negative. Returns 0 if there is no such item.
static uint32_t rlIoObjGetIndex(long index, size_t count)
{
    if (index < 0)
        index = (unsigned long)-(index + 1) < count ? (long)(count - (size_t)-(index + 1)) : 0;
    return index > 0 && (size_t)index <= count ? (uint32_t)index : 0;
}

// Returns false on failure. A face that is damaged is left out.
static bool rlIoObjReadFace(rlIoObjReader* reader, char* text, uint32_t material)
{
    reader->Polygon.Count = 0;
    while (*text)
    {
        // Position, position/texcoord, position//normal or position/texcoord/normal
        long indices[3] = { 0, 0, 0 };
        for (int i = 0; i < 3; i++)
        {
            char* end = text;
            indices[i] = strtol(text, &end, 10);
            text = end;
            if (*text != '/')
                break;
            text++;
        }

        rlIoObjCorner* corner = (rlIoObjCorner*)rlIoObjAdd(&reader->Polygon, sizeof(rlIoObjCorner));
        if (!corner)
            return false;
        corner->Position = rlIoObjGetIndex(indices[0], reader->Positions.Count);
        corner->TexCoord = rlIoObjGetIndex(indices[1], reader->TexCoords.Count);
        corner->Normal = rlIoObjGetIndex(indices[2], reader->Normals.Count);
        if (corner->Position == 0 || (*text && !rlIoObjIsSpace(*text)))
            return true;
        while (rlIoObjIsSpace(*text))
            text++;
    }

    const rlIoObjCorner* corners = (const rlIoObjCorner*)reader->Polygon.Items;
    for (size_t i = 2; i < reader->Polygon.Count; i++)
    {
        rlIoObjTriangle* triangle = (rlIoObjTriangle*)rlIoObjAdd(&reader->Triangles, sizeof(rlIoObjTriangle));
        if (!triangle)
            return false;
        triangle->Corners[0] = corners[0];
        triangle->Corners[1] = corners[i - 1];
        triangle->Corners[2] = corners[i];
        triangle->Material = material;
    }
    return true;
}

static bool rlIoObjReadText(rlIoObjReader* reader, char* text, const char* filePath)
{
    uint32_t material = UINT32_MAX;
    char* line = NULL;
    while ((line = rlIoObjNextLine(&text)) != NULL)
    {
        char* rest = NULL;
        float numbers[6] = { 0, 0, 0, 1, 1, 1 };
        if ((rest = rlIoObjAfter(line, "v")) != NULL)
        {
            int count = rlIoObjReadNumbers(rest, numbers, 6);
            rlIoObjPosition* position = (rlIoObjPosition*)rlIoObjAdd(&reader->Positions, sizeof(rlIoObjPosition));
            if (!position)
                return false;

            // Some programs write a color behind it. A single number more is a weight that nothing uses.
            position->Position = rlIoModelVector(numbers[0], numbers[1], numbers[2]);
            position->Color.R = count == 6 ? rlIoModelToByte(numbers[3]) : 255;
            position->Color.G = count == 6 ? rlIoModelToByte(numbers[4]) : 255;
            position->Color.B = count == 6 ? rlIoModelToByte(numbers[5]) : 255;
            position->Color.A = 255;
        }
        else if ((rest = rlIoObjAfter(line, "vt")) != NULL)
        {
            rlIoObjReadNumbers(rest, numbers, 2);
            RLVector2F* texCoord = (RLVector2F*)rlIoObjAdd(&reader->TexCoords, sizeof(RLVector2F));
            if (!texCoord)
                return false;

            // Here 0 is the lower edge of the texture
            texCoord->X = numbers[0];
            texCoord->Y = 1 - numbers[1];
        }
        else if ((rest = rlIoObjAfter(line, "vn")) != NULL)
        {
            rlIoObjReadNumbers(rest, numbers, 3);
            RLVector3F* normal = (RLVector3F*)rlIoObjAdd(&reader->Normals, sizeof(RLVector3F));
            if (!normal)
                return false;
            *normal = rlVector3FNormalize(rlIoModelVector(numbers[0], numbers[1], numbers[2]));
        }
        else if ((rest = rlIoObjAfter(line, "f")) != NULL)
        {
            if (material == UINT32_MAX)
                material = rlIoObjFindMaterial(reader, "");
            if (material == UINT32_MAX || !rlIoObjReadFace(reader, rest, material))
                return false;
        }
        else if ((rest = rlIoObjAfter(line, "usemtl")) != NULL)
            material = rlIoObjFindMaterial(reader, rest);
        else if ((rest = rlIoObjAfter(line, "mtllib")) != NULL)
            rlIoObjReadMaterials(reader, filePath, rest);
    }
    return reader->Triangles.Count > 0 && reader->Triangles.Count < UINT32_MAX / 3;
}

// The triangles with one material. Corners that are the same share a vertex.
static RLMeshData rlIoObjMakeMesh(const rlIoObjReader* reader, uint32_t material, uint32_t triangleCount)
{
    const rlIoObjPosition* positions = (const rlIoObjPosition*)reader->Positions.Items;
    const RLVector2F* texCoords = (const RLVector2F*)reader->TexCoords.Items;
    const RLVector3F* normals = (const RLVector3F*)reader->Normals.Items;
    const rlIoObjTriangle* triangles = (const rlIoObjTriangle*)reader->Triangles.Items;

    // A hash table of corners. Each place has the number of a vertex, counted from 1.
    size_t tableSize = 16;
    while (tableSize < (size_t)triangleCount * 6)
        tableSize *= 2;
    uint32_t* table = (uint32_t*)rlIoModelAllocate(tableSize, sizeof(uint32_t));
    rlIoObjCorner* sources = (rlIoObjCorner*)rlIoModelAllocate((size_t)triangleCount * 3, sizeof(rlIoObjCorner));
    RLMeshData data = rlNewMeshData(triangleCount * 3, triangleCount * 3);
    if (!table || !sources || !data.Vertices)
    {
        rlMemFree(table);
        rlMemFree(sources);
        rlDestroyMeshData(data);
        return rlNewMeshData(0, 0);
    }

    uint32_t vertexCount = 0, indexCount = 0;
    for (size_t i = 0; i < reader->Triangles.Count; i++)
    {
        const rlIoObjTriangle* triangle = &triangles[i];
        if (triangle->Material != material)
            continue;

        // Without normals the triangle is flat, and does not share its vertices
        bool isFlat = triangle->Corners[0].Normal == 0 || triangle->Corners[1].Normal == 0 || triangle->Corners[2].Normal == 0;
        RLVector3F flatNormal = { 0, 0, 0 };
        if (isFlat)
        {
            RLPoint3F a = positions[triangle->Corners[0].Position - 1].Position;
            RLVector3F ab = rlVector3FSubtract(positions[triangle->Corners[1].Position - 1].Position, a);
            RLVector3F ac = rlVector3FSubtract(positions[triangle->Corners[2].Position - 1].Position, a);
            flatNormal = rlVector3FNormalize(rlVector3FCross(ab, ac));
        }

        for (int k = 0; k < 3; k++)
        {
            const rlIoObjCorner* corner = &triangle->Corners[k];
            uint32_t vertex = 0;
            size_t place = (corner->Position * 73856093u ^ corner->TexCoord * 19349663u ^ corner->Normal * 83492791u) & (tableSize - 1);
            while (!isFlat && table[place] != 0)
            {
                if (memcmp(&sources[table[place] - 1], corner, sizeof(*corner)) == 0)
                {
                    vertex = table[place];
                    break;
                }
                place = (place + 1) & (tableSize - 1);
            }

            if (vertex == 0)
            {
                RLVertex* result = &data.Vertices[vertexCount];
                result->Position = positions[corner->Position - 1].Position;
                result->Color = positions[corner->Position - 1].Color;
                result->Normal = isFlat ? flatNormal : normals[corner->Normal - 1];
                if (corner->TexCoord > 0)
                    result->TexCoord = texCoords[corner->TexCoord - 1];

                sources[vertexCount++] = *corner;
                vertex = vertexCount;
                if (!isFlat)
                    table[place] = vertex;
            }
            data.Indices[indexCount++] = vertex - 1;
        }
    }

    // Give back what the shared vertices saved
    RLVertex* smaller = (RLVertex*)rlMemRealloc(data.Vertices, vertexCount * sizeof(RLVertex));
    if (smaller)
        data.Vertices = smaller;
    data.VertexCount = vertexCount;

    rlMemFree(table);
    rlMemFree(sources);
    return data;
}

static bool rlIoObjMakeModel(RLModelData* model, const rlIoObjReader* reader)
{
    const rlIoObjMaterial* materials = (const rlIoObjMaterial*)reader->Materials.Items;
    const rlIoObjTriangle* triangles = (const rlIoObjTriangle*)reader->Triangles.Items;
    size_t count = reader->Materials.Count;

    model->Meshes = (RLMeshData*)rlIoModelAllocate(count, sizeof(RLMeshData));
    model->Materials = (RLMaterialData*)rlIoModelAllocate(count, sizeof(RLMaterialData));
    model->Images = (RLImage*)rlIoModelAllocate(count, sizeof(RLImage));
    model->Parts = (RLModelPart*)rlIoModelAllocate(count, sizeof(RLModelPart));
    uint32_t* triangleCounts = (uint32_t*)rlIoModelAllocate(count, sizeof(uint32_t));
    bool isGood = model->Meshes && model->Materials && model->Images && model->Parts && triangleCounts;

    for (size_t i = 0; isGood && i < reader->Triangles.Count; i++)
        triangleCounts[triangles[i].Material]++;

    for (size_t i = 0; isGood && i < count; i++)
    {
        model->Materials[i] = materials[i].Data;
        model->MaterialCount++;
        if (!materials[i].ImageName || triangleCounts[i] == 0)
            continue;

        for (size_t k = 0; k < i && model->Materials[i].Image < 0; k++)
        {
            if (materials[k].ImageName && strcmp(materials[k].ImageName, materials[i].ImageName) == 0)
                model->Materials[i].Image = model->Materials[k].Image;
        }

        // The name is already a path
        RLImage image = { 0 };
        if (model->Materials[i].Image < 0)
            image = rlIoModelLoadImage("", materials[i].ImageName);
        if (image.Pixels)
        {
            model->Images[model->ImageCount] = image;
            model->Materials[i].Image = (int32_t)model->ImageCount++;
        }
    }

    // What can be seen through comes last
    for (int pass = 0; isGood && pass < 2; pass++)
    {
        for (size_t i = 0; isGood && i < count; i++)
        {
            bool isTransparent = model->Materials[i].Material.Color.A < 255;
            if (triangleCounts[i] == 0 || isTransparent != (pass == 1))
                continue;

            RLMeshData data = rlIoObjMakeMesh(reader, (uint32_t)i, triangleCounts[i]);
            isGood = data.Vertices != NULL;
            if (!isGood)
                break;

            const RLMatrix identity = RLMatrixIdentity;
            RLModelPart* part = &model->Parts[model->PartCount++];
            part->Bone = -1;
            part->Skin = -1;
            part->Mesh = model->MeshCount;
            part->Material = (uint32_t)i;
            part->Transform = identity;
            model->Meshes[model->MeshCount++] = data;
        }
    }

    rlMemFree(triangleCounts);
    return isGood;
}

// Changes the text
static bool rlIoModelLoadObj(RLModelData* model, char* text, const char* filePath)
{
    rlIoObjReader reader;
    memset(&reader, 0, sizeof(reader));
    bool isGood = rlIoObjReadText(&reader, text, filePath) && rlIoObjMakeModel(model, &reader);

    rlIoObjMaterial* materials = (rlIoObjMaterial*)reader.Materials.Items;
    for (size_t i = 0; i < reader.Materials.Count; i++)
    {
        rlMemFree(materials[i].Name);
        rlMemFree(materials[i].ImageName);
    }
    rlMemFree(reader.Positions.Items);
    rlMemFree(reader.TexCoords.Items);
    rlMemFree(reader.Normals.Items);
    rlMemFree(reader.Triangles.Items);
    rlMemFree(reader.Materials.Items);
    rlMemFree(reader.Polygon.Items);
    return isGood;
}

#endif

//----------------------------------------------------------------------------------

// The data has a 0 behind its end, and can be changed. Without a path other files are not loaded.
static RLModelData rlIoModelLoad(char* fileData, size_t fileSize, const char* filePath)
{
    RLModelData model;
    memset(&model, 0, sizeof(model));

    // glTF is JSON, or begins with its name
    size_t start = strspn(fileData, "\xEF\xBB\xBF \t\r\n");
    bool isGltf = fileData[start] == '{' || strncmp(fileData, "glTF", 4) == 0;
    bool isGood = false;

#if !defined(REYLIB_IO_MODEL_NO_GLTF)
    if (isGltf)
        isGood = rlIoModelLoadGltf(&model, fileData, fileSize, filePath);
#endif
#if !defined(REYLIB_IO_MODEL_NO_OBJ)
    if (!isGltf)
        isGood = rlIoModelLoadObj(&model, fileData + start, filePath);
#endif

    (void)fileSize;
    (void)filePath;
    if (!isGood)
    {
        rlDestroyModelData(&model);
        memset(&model, 0, sizeof(model));
    }
    return model;
}

#if defined(__cplusplus)
extern "C" {
#endif

RLModelData rlLoadModelData(const char* filePath)
{
    RLModelData model;
    memset(&model, 0, sizeof(model));

    size_t size = 0;
    char* file = rlIoModelReadFile(filePath, &size);
    if (file)
        model = rlIoModelLoad(file, size, filePath);
    free(file);
    return model;
}

RLModelData rlLoadModelDataFromMemory(const void* fileData, size_t fileSize)
{
    RLModelData model;
    memset(&model, 0, sizeof(model));

    char* copy = fileData && fileSize < SIZE_MAX ? (char*)malloc(fileSize + 1) : NULL;
    if (copy)
    {
        memcpy(copy, fileData, fileSize);
        copy[fileSize] = 0;
        model = rlIoModelLoad(copy, fileSize, NULL);
    }
    free(copy);
    return model;
}

RLModel rlLoadModel(const char* filePath)
{
    RLModelData data = rlLoadModelData(filePath);
    RLModel model = rlLoadModelFromData(&data);
    rlDestroyModelData(&data);
    return model;
}

#if defined(__cplusplus)
}
#endif

#endif
