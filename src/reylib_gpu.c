#include "reylib_gpu.h"
#include "reylib_log.h"
#include "reylib_image_drawing.h"
#include "reylib_image_pixels.h"
#include "reylib_math.h"

#include "shaders/reylib_shaders_2d.h"

#include <limits.h>
#include <stddef.h>

typedef struct RLGpuDrawCall
{
    SDL_GPUTexture* Texture;
    RLTextureFilter Filter;
    RLTextureWrap Wrap;
    RLBlendMode Blend;
    bool HasScissor;
    RLRectangle2F Scissor;
    SDL_GPUCullMode Cull;
    bool HasHoles;              // Can have empty pixels, which must not hide anything in 3D
    bool HasMipmaps;            // Only for triangles in the batch without a custom shader, the others do not need to know
    uint32_t View;              // Position in the views of the batch, counted from 1. 0 is 2D.
    uint32_t Lights;            // The same for the lights, 0 is without
    uint32_t Shader;            // And for custom shaders with their values
    bool IsLit;

    // The buffers of a mesh, or NULL for triangles that are in the batch
    SDL_GPUBuffer* MeshVertices;
    SDL_GPUBuffer* MeshIndices;
    SDL_GPUBuffer* MeshBones;   // Also NULL for a mesh that does not bend

    uint32_t FirstIndex;
    uint32_t IndexCount;

    // Only for meshes
    uint32_t FirstInstance;
    uint32_t InstanceCount;
}RLGpuDrawCall;

// One time that a mesh is drawn
typedef struct RLGpuInstance
{
    float Rows[3][4];           // Of the matrix that moves it into the world
    RLColor Color;
    RLColor Emission;           // The alpha is how shiny it is
    uint32_t FirstBone;         // Position in the bones of the batch, only for meshes that bend
}RLGpuInstance;

// A custom shader with the values and textures that it had when something was drawn
typedef struct RLGpuShaderState
{
    RLGpuShader* Shader;
    uint32_t FirstValue;        // Position in the shader values of the batch
    RLGpuShaderTexture Textures[RL_MAX_SHADER_TEXTURES];
}RLGpuShaderState;

// What the pixel shader of every custom shader gets, in the same order as in reylib_shader.hlsl
typedef struct RLGpuShaderFrame
{
    RLGpuLights Lights;
    float TargetSize[2];
    float HasHoles;
    float IsLit;
}RLGpuShaderFrame;

// Draw calls that go to the same target without another one in between
typedef struct RLGpuPass
{
    // A copy, so the target can be destroyed before the frame is sent. The window has no texture here.
    RLGpuTarget Target;

    bool Clear;
    SDL_FColor ClearColor;
    bool ClearDepth;

    // Where the pass begins in the batch. It ends where the next one begins.
    uint32_t FirstCall;
    uint32_t FirstIndex;
    uint32_t FirstVertex;
    uint32_t FirstInstance;
    uint32_t FirstBone;
}RLGpuPass;

// What applies to the drawing that is being recorded
typedef struct RLGpuDrawState
{
    bool HasView;
    RLGpuView View;

    bool HasLights;
    RLGpuLights Lights;

    bool HasTransform;
    RLMatrix Transform;

    bool HasScissor;
    RLRectangle2F Scissor;

    RLBlendMode Blend;
    RLGpuShader* Shader;        // NULL without a custom one
}RLGpuDrawState;

typedef struct RLGpuBatch
{
    RLGpuVertex* Vertices;
    uint32_t VertexCount;
    uint32_t VertexCapacity;

    uint32_t* Indices;
    uint32_t IndexCount;
    uint32_t IndexCapacity;

    RLGpuInstance* Instances;
    uint32_t InstanceCount;
    uint32_t InstanceCapacity;

    RLGpuBone* Bones;
    uint32_t BoneCount;
    uint32_t BoneCapacity;

    RLGpuDrawCall* Calls;
    uint32_t CallCount;
    uint32_t CallCapacity;

    RLGpuPass* Passes;
    uint32_t PassCount;
    uint32_t PassCapacity;

    RLMatrix* Views;            // The ViewProjection of 3D cameras
    uint32_t ViewCount;
    uint32_t ViewCapacity;

    RLGpuLights* Lights;
    uint32_t LightsCount;
    uint32_t LightsCapacity;

    RLGpuShaderState* Shaders;
    uint32_t ShaderCount;
    uint32_t ShaderCapacity;

    uint8_t* ShaderValues;      // In bytes
    uint32_t ShaderValuesSize;
    uint32_t ShaderValuesCapacity;

    SDL_FColor ClearColor;      // Of the window

    SDL_GPUBuffer* VertexBuffer;
    uint32_t VertexBufferSize;

    SDL_GPUBuffer* IndexBuffer;
    uint32_t IndexBufferSize;

    SDL_GPUBuffer* InstanceBuffer;
    uint32_t InstanceBufferSize;

    SDL_GPUBuffer* BoneBuffer;
    uint32_t BoneBufferSize;

    SDL_GPUTransferBuffer* TransferBuffer;
    uint32_t TransferBufferSize;
}RLGpuBatch;

RLGpuState rlGpuState = { 0 };

static RLGpuBatch Batch = { 0 };

static RLGpuDrawState State = { 0 };
static RLGpuDrawState WindowState = { 0 };      // Set aside while drawing to another target
static RLGpuTarget CurrentTarget = { 0 };       // Without a texture it is the window
static RLGpuTarget* CurrentTargetSource = NULL; // What CurrentTarget is a copy of, NULL for the window

// An image takes the place of the target while it has Pixels
static RLImage CurrentImage = { 0 };
static RLGpuDrawState StateBeforeImage = { 0 };

static RLImage ImageBeforeOwn = { 0 };          // See rlGpuBeginOwnImage
static RLGpuDrawState StateBeforeOwn = { 0 };

// The pixels of textures that were drawn to the image, so that they are only read once
typedef struct RLGpuReadTexture
{
    SDL_GPUTexture* Texture;
    RLImage Image;
}RLGpuReadTexture;

#define MAX_READ_TEXTURES 8
static RLGpuReadTexture ReadTextures[MAX_READ_TEXTURES] = { 0 };
static uint32_t NextReadTexture = 0;

typedef enum RLGpuDepthMode
{
    DEPTH_NONE,         // The target has no depth
    DEPTH_IGNORE,       // It has, but 2D does not use it
    DEPTH_TEST,

    DEPTH_MODES
}RLGpuDepthMode;

typedef enum RLGpuDrawKind
{
    DRAW_BATCH,         // Triangles in the batch
    DRAW_MESH,
    DRAW_LIT_MESH,
    DRAW_BONE_MESH,     // They bend
    DRAW_LIT_BONE_MESH,

    DRAW_KINDS
}RLGpuDrawKind;

// One for each blend mode, SDL_GPUSampleCount, depth mode, SDL_GPUCullMode, without and with holes, and kind. Created when they are first used.
#define SAMPLE_COUNT_OPTIONS 4
typedef struct RLGpuPipelines
{
    SDL_GPUGraphicsPipeline* Items[RLBM_MAX][SAMPLE_COUNT_OPTIONS][DEPTH_MODES][3][2][2][DRAW_KINDS];
}RLGpuPipelines;

static RLGpuPipelines Pipelines = { 0 };        // Custom shaders have their own
static RLGpuShader* FirstShader = NULL;
static SDL_GPUSampler* Samplers[2][3] = { 0 };    // One for each RLTextureFilter and RLTextureWrap
static SDL_GPUTexture* WhiteTexture = NULL;

// Textures that change in every frame use the same buffer again, as making a new one takes long.
// Larger ones get their own, so that this does not keep much memory.
#define MAX_KEPT_UPLOAD (16 * 1024 * 1024)
static SDL_GPUTransferBuffer* UploadBuffer = NULL;
static uint32_t UploadBufferSize = 0;

// With antialiasing everything for the window is drawn to this texture, which has several samples per pixel.
// The GPU then writes their average to the real target.
static SDL_GPUSampleCount WindowSampleCount = SDL_GPU_SAMPLECOUNT_1;
static bool HasVsync = true;
static SDL_GPUTexture* MultisampleTexture = NULL;
static uint32_t MultisampleWidth = 0;
static uint32_t MultisampleHeight = 0;

// The distance of everything that was drawn to the window in 3D, created when it is first needed
static SDL_GPUTexture* DepthTexture = NULL;
static SDL_GPUSampleCount DepthSampleCount = SDL_GPU_SAMPLECOUNT_1;
static uint32_t DepthWidth = 0;
static uint32_t DepthHeight = 0;
static bool IsWindow3D = false;         // Something in this frame was drawn to the window in 3D
static bool IsDepthKept = false;        // The recording goes on from an earlier part of the frame, see FlushFrame

// One of them, the others are NULL
typedef struct RLGpuPendingRelease
{
    SDL_GPUTexture* Texture;
    SDL_GPUBuffer* Buffer;
    RLGpuShader* Shader;
}RLGpuPendingRelease;

// Other threads can load and destroy things. This is for what they share with the main thread: the pending releases,
// the list of shaders, the WindowSampleCount and making mipmaps. Everything else here belongs to the main thread.
static SDL_Mutex* ResourceLock = NULL;

static RLGpuPendingRelease* PendingReleases = NULL;
static uint32_t PendingReleaseCount = 0;
static uint32_t PendingReleaseCapacity = 0;

static bool EnsureCapacity(void** items, uint32_t* capacity, uint32_t needed, size_t itemSize)
{
    if (needed <= *capacity)
        return true;

    uint32_t newCapacity = *capacity ? *capacity : 256;
    while (newCapacity < needed)
        newCapacity *= 2;

    void* newItems = SDL_realloc(*items, newCapacity * itemSize);
    if (!newItems)
        return false;

    *items = newItems;
    *capacity = newCapacity;
    return true;
}

typedef enum RLGpuOwnShader
{
    SHADER_VERTEX,
    SHADER_MESH,
    SHADER_LIT_MESH,
    SHADER_BONE_MESH,
    SHADER_LIT_BONE_MESH,   // The last one for vertices

    SHADER_FRAGMENT,
    SHADER_CUTOUT,          // What is fully transparent does not count as drawn
    SHADER_MIPMAP,          // Slower, and only needed for textures with mipmaps
    SHADER_MIPMAP_CUTOUT,
    SHADER_LIT,
    SHADER_LIT_CUTOUT
}RLGpuOwnShader;

static SDL_GPUShader* CreateShader(RLGpuOwnShader shader)
{
    static const struct
    {
        const char* Name;
        const uint8_t* Dxil;
        size_t DxilSize;
        const uint8_t* Spirv;
        size_t SpirvSize;
    }codes[] =
    {
        { "VertexMain", rl2DVertexDxil, sizeof(rl2DVertexDxil), rl2DVertexSpirv, sizeof(rl2DVertexSpirv) },
        { "MeshMain", rl2DMeshDxil, sizeof(rl2DMeshDxil), rl2DMeshSpirv, sizeof(rl2DMeshSpirv) },
        { "LitMeshMain", rl2DLitMeshDxil, sizeof(rl2DLitMeshDxil), rl2DLitMeshSpirv, sizeof(rl2DLitMeshSpirv) },
        { "BoneMeshMain", rl2DBoneMeshDxil, sizeof(rl2DBoneMeshDxil), rl2DBoneMeshSpirv, sizeof(rl2DBoneMeshSpirv) },
        { "LitBoneMeshMain", rl2DLitBoneMeshDxil, sizeof(rl2DLitBoneMeshDxil), rl2DLitBoneMeshSpirv, sizeof(rl2DLitBoneMeshSpirv) },
        { "FragmentMain", rl2DFragmentDxil, sizeof(rl2DFragmentDxil), rl2DFragmentSpirv, sizeof(rl2DFragmentSpirv) },
        { "CutoutMain", rl2DCutoutDxil, sizeof(rl2DCutoutDxil), rl2DCutoutSpirv, sizeof(rl2DCutoutSpirv) },
        { "MipmapMain", rl2DMipmapDxil, sizeof(rl2DMipmapDxil), rl2DMipmapSpirv, sizeof(rl2DMipmapSpirv) },
        { "MipmapCutoutMain", rl2DMipmapCutoutDxil, sizeof(rl2DMipmapCutoutDxil), rl2DMipmapCutoutSpirv, sizeof(rl2DMipmapCutoutSpirv) },
        { "LitMain", rl2DLitDxil, sizeof(rl2DLitDxil), rl2DLitSpirv, sizeof(rl2DLitSpirv) },
        { "LitCutoutMain", rl2DLitCutoutDxil, sizeof(rl2DLitCutoutDxil), rl2DLitCutoutSpirv, sizeof(rl2DLitCutoutSpirv) }
    };

    bool isVertex = shader <= SHADER_LIT_BONE_MESH;

    SDL_GPUShaderCreateInfo info = { 0 };
    info.stage = isVertex ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.entrypoint = codes[shader].Name;
    info.num_uniform_buffers = isVertex || shader >= SHADER_LIT ? 1 : 0;
    info.num_samplers = isVertex ? 0 : 1;
    info.num_storage_buffers = shader == SHADER_BONE_MESH || shader == SHADER_LIT_BONE_MESH ? 1 : 0;

    SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(rlGpuState.Device);
    if (formats & SDL_GPU_SHADERFORMAT_DXIL)
    {
        info.format = SDL_GPU_SHADERFORMAT_DXIL;
        info.code = codes[shader].Dxil;
        info.code_size = codes[shader].DxilSize;
    }
    else if (formats & SDL_GPU_SHADERFORMAT_SPIRV)
    {
        info.format = SDL_GPU_SHADERFORMAT_SPIRV;
        info.code = codes[shader].Spirv;
        info.code_size = codes[shader].SpirvSize;
    }
    else
    {
        info.format = SDL_GPU_SHADERFORMAT_MSL;
        info.code = rl2DMetal;
        info.code_size = sizeof(rl2DMetal);
    }

    return SDL_CreateGPUShader(rlGpuState.Device, &info);
}

// The colors are already multiplied by their alpha, by the vertex shader and when textures are created.
// Because of that, what is drawn to a transparent target looks the same as if it were drawn directly.
static void SetBlendState(SDL_GPUColorTargetBlendState* state, RLBlendMode mode)
{
    state->enable_blend = true;
    state->color_blend_op = SDL_GPU_BLENDOP_ADD;
    state->alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    // Most modes only change the light and not how much of the target is covered
    state->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    state->dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;

    switch (mode)
    {
    case RLBM_ADD:
        state->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        state->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;

    case RLBM_MULTIPLY:
        state->src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_COLOR;
        state->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        break;

    case RLBM_SUBTRACT:
        state->color_blend_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
        state->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        state->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;

    case RLBM_REPLACE:
        state->enable_blend = false;
        break;

    default:
        state->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        state->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        state->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        state->dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    }
}

// A NULL shader is the one of the library. Returns NULL on failure.
static SDL_GPUGraphicsPipeline* GetPipeline(const RLGpuShader* shader, RLBlendMode mode, SDL_GPUSampleCount sampleCount, RLGpuDepthMode depthMode, SDL_GPUCullMode cull, bool hasHoles, bool hasMipmaps, RLGpuDrawKind kind)
{
    RLGpuPipelines* pipelines = shader ? shader->Pipelines : &Pipelines;
    SDL_GPUGraphicsPipeline** pipeline = &pipelines->Items[mode][sampleCount][depthMode][cull][hasHoles][hasMipmaps][kind];
    if (*pipeline)
        return *pipeline;

    // Otherwise the empty parts of a texture would hide what is behind them. Solid shapes have none, and are faster without it.
    bool isCutout = depthMode == DEPTH_TEST && hasHoles && mode != RLBM_REPLACE;
    bool isMesh = kind != DRAW_BATCH;
    bool isLit = kind == DRAW_LIT_MESH || kind == DRAW_LIT_BONE_MESH;
    bool hasBones = kind == DRAW_BONE_MESH || kind == DRAW_LIT_BONE_MESH;

    static const RLGpuOwnShader vertexShaders[DRAW_KINDS] = { SHADER_VERTEX, SHADER_MESH, SHADER_LIT_MESH, SHADER_BONE_MESH, SHADER_LIT_BONE_MESH };
    SDL_GPUShader* vertexShader = shader ? shader->Stages[!isMesh ? RLSS_VERTEX : hasBones ? RLSS_BONE_MESH : RLSS_MESH] : CreateShader(vertexShaders[kind]);
    RLGpuOwnShader pixelShader = isLit ? SHADER_LIT : hasMipmaps ? SHADER_MIPMAP : SHADER_FRAGMENT;
    if (isCutout)
        pixelShader = isLit ? SHADER_LIT_CUTOUT : hasMipmaps ? SHADER_MIPMAP_CUTOUT : SHADER_CUTOUT;
    SDL_GPUShader* fragmentShader = shader ? shader->Stages[RLSS_PIXEL] : CreateShader(pixelShader);

    if (vertexShader && fragmentShader)
    {
        static const SDL_GPUVertexBufferDescription batchBuffers[] =
        {
            { 0, sizeof(RLGpuVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0 }
        };
        static const SDL_GPUVertexBufferDescription meshBuffers[] =
        {
            { 0, sizeof(RLVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0 },
            { 1, sizeof(RLGpuInstance), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0 },
            { 2, sizeof(RLVertexBones), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0 }     // Has to be last, meshes without bones leave it out
        };

        // Location, buffer, format and offset
        static const SDL_GPUVertexAttribute batchAttributes[] =
        {
            { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(RLGpuVertex, X) },
            { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(RLGpuVertex, U) },
            { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(RLGpuVertex, Color) },
            { 3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(RLGpuVertex, TextureArea) }
        };
        static const SDL_GPUVertexAttribute meshAttributes[] =
        {
            { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(RLVertex, Position) },
            { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(RLVertex, TexCoord) },
            { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(RLVertex, Color) },
            { 3, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(RLGpuInstance, Rows) },
            { 4, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(RLGpuInstance, Rows) + 4 * sizeof(float) },
            { 5, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(RLGpuInstance, Rows) + 8 * sizeof(float) },
            { 6, 1, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(RLGpuInstance, Color) },
            { 7, 1, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(RLGpuInstance, Emission) },
            { 8, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(RLVertex, Normal) },

            // The same for these
            { 9, 2, SDL_GPU_VERTEXELEMENTFORMAT_USHORT4, offsetof(RLVertexBones, Bones) },
            { 10, 2, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(RLVertexBones, Weights) },
            { 11, 1, SDL_GPU_VERTEXELEMENTFORMAT_UINT, offsetof(RLGpuInstance, FirstBone) }
        };

        SDL_GPUColorTargetDescription target = { 0 };
        target.format = rlGpuState.TargetFormat;
        SetBlendState(&target.blend_state, mode);

        SDL_GPUGraphicsPipelineCreateInfo info = { 0 };
        info.vertex_shader = vertexShader;
        info.fragment_shader = fragmentShader;
        info.vertex_input_state.vertex_buffer_descriptions = isMesh ? meshBuffers : batchBuffers;
        info.vertex_input_state.num_vertex_buffers = isMesh ? SDL_arraysize(meshBuffers) - (hasBones ? 0 : 1) : SDL_arraysize(batchBuffers);
        info.vertex_input_state.vertex_attributes = isMesh ? meshAttributes : batchAttributes;
        info.vertex_input_state.num_vertex_attributes = isMesh ? SDL_arraysize(meshAttributes) - (hasBones ? 0 : 3) : SDL_arraysize(batchAttributes);
        info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        info.rasterizer_state.cull_mode = cull;
        info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        info.rasterizer_state.enable_depth_clip = true;
        info.multisample_state.sample_count = sampleCount;
        info.target_info.color_target_descriptions = &target;
        info.target_info.num_color_targets = 1;

        if (depthMode != DEPTH_NONE)
        {
            info.target_info.has_depth_stencil_target = true;
            info.target_info.depth_stencil_format = rlGpuState.DepthFormat;
        }

        if (depthMode == DEPTH_TEST)
        {
            info.depth_stencil_state.enable_depth_test = true;
            info.depth_stencil_state.enable_depth_write = true;
            info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        }

        *pipeline = SDL_CreateGPUGraphicsPipeline(rlGpuState.Device, &info);
    }

    // Custom ones are kept for the next pipeline
    if (vertexShader && !shader)
        SDL_ReleaseGPUShader(rlGpuState.Device, vertexShader);
    if (fragmentShader && !shader)
        SDL_ReleaseGPUShader(rlGpuState.Device, fragmentShader);

    return *pipeline;
}

static void ReleasePipelines(RLGpuPipelines* pipelines)
{
    SDL_GPUGraphicsPipeline** all = &pipelines->Items[0][0][0][0][0][0][0];
    for (size_t i = 0; i < sizeof(RLGpuPipelines) / sizeof(*all); i++)
    {
        if (all[i])
            SDL_ReleaseGPUGraphicsPipeline(rlGpuState.Device, all[i]);
        all[i] = NULL;
    }
}

static void ReleaseShaderStages(RLGpuShader* shader)
{
    ReleasePipelines(shader->Pipelines);
    for (int i = 0; i < RLSS_MAX; i++)
    {
        if (shader->Stages[i])
            SDL_ReleaseGPUShader(rlGpuState.Device, shader->Stages[i]);
        shader->Stages[i] = NULL;
    }
}

static void FreeShader(RLGpuShader* shader)
{
    SDL_free(shader->Pipelines);
    SDL_free(shader->Values);
    SDL_free(shader->ValueData);
    SDL_free(shader->Textures);
    SDL_free(shader);
}

static bool CreateDefaultResources(void)
{
    SDL_GPUSamplerCreateInfo samplerInfo = { 0 };
    samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samplerInfo.max_lod = 1000;     // All mipmaps the texture has

    static const SDL_GPUSamplerAddressMode addressModes[3] =
    {
        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT
    };

    for (int filter = 0; filter < 2; filter++)
    {
        bool isNearest = filter == RLTF_NEAREST;
        samplerInfo.min_filter = isNearest ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
        samplerInfo.mag_filter = samplerInfo.min_filter;
        samplerInfo.mipmap_mode = isNearest ? SDL_GPU_SAMPLERMIPMAPMODE_NEAREST : SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;

        for (int wrap = 0; wrap < 3; wrap++)
        {
            samplerInfo.address_mode_u = addressModes[wrap];
            samplerInfo.address_mode_v = addressModes[wrap];
            Samplers[filter][wrap] = SDL_CreateGPUSampler(rlGpuState.Device, &samplerInfo);
            if (!Samplers[filter][wrap])
                return false;
        }
    }

    uint32_t white = 0xffffffff;
    RLImage whiteImage = { &white, 1, 1, RLPF_RGBA8 };
    uint32_t mipmapCount = 0;
    WhiteTexture = rlGpuCreateTexture(&whiteImage, false, &mipmapCount);

    return WhiteTexture != NULL;
}

static SDL_GPUSampleCount GetSupportedSampleCount(SDL_GPUSampleCount wanted)
{
    while (wanted > SDL_GPU_SAMPLECOUNT_1
        && (!SDL_GPUTextureSupportsSampleCount(rlGpuState.Device, rlGpuState.TargetFormat, wanted)
            || !SDL_GPUTextureSupportsSampleCount(rlGpuState.Device, rlGpuState.DepthFormat, wanted)))
        wanted = (SDL_GPUSampleCount)(wanted - 1);
    return wanted;
}

void rlGpuSetVsync(bool enabled)
{
    if (!rlGpuState.Device || enabled == HasVsync)
        return;

    SDL_GPUPresentMode mode = enabled ? SDL_GPU_PRESENTMODE_VSYNC : SDL_GPU_PRESENTMODE_IMMEDIATE;
    if (!SDL_WindowSupportsGPUPresentMode(rlGpuState.Device, rlGpuState.Window, mode))
        return;

    if (SDL_SetGPUSwapchainParameters(rlGpuState.Device, rlGpuState.Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode))
        HasVsync = enabled;
}

bool rlGpuHasVsync(void)
{
    return HasVsync;
}

bool rlGpuInit(SDL_Window* window, bool vsync, bool antialiasing)
{
#if defined(REYLIB_GPU_DEBUG)
    bool debug = true;
#else
    bool debug = false;
#endif

    rlGpuState.Device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL, debug, NULL);
    if (!rlGpuState.Device)
        return false;

    ResourceLock = SDL_CreateMutex();
    if (!ResourceLock || !SDL_ClaimWindowForGPUDevice(rlGpuState.Device, window))
    {
        rlGpuShutdown();
        return false;
    }

    rlGpuState.Window = window;

    HasVsync = true;
    if (!vsync)
        rlGpuSetVsync(false);

    rlGpuState.TargetFormat = SDL_GetGPUSwapchainTextureFormat(rlGpuState.Device, window);
    Batch.ClearColor = (SDL_FColor){ 0, 0, 0, 1 };

    // Every GPU has at least one of these
    bool hasFloatDepth = SDL_GPUTextureSupportsFormat(rlGpuState.Device, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
    rlGpuState.DepthFormat = hasFloatDepth ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D24_UNORM;

    WindowSampleCount = antialiasing ? GetSupportedSampleCount(SDL_GPU_SAMPLECOUNT_4) : SDL_GPU_SAMPLECOUNT_1;

    if (!GetPipeline(NULL, RLBM_ALPHA, WindowSampleCount, DEPTH_NONE, SDL_GPU_CULLMODE_NONE, true, false, DRAW_BATCH) || !CreateDefaultResources())
    {
        rlGpuShutdown();
        return false;
    }

    return true;
}

// From any thread
static void AddPendingRelease(RLGpuPendingRelease release)
{
    SDL_LockMutex(ResourceLock);
    if (EnsureCapacity((void**)&PendingReleases, &PendingReleaseCapacity, PendingReleaseCount + 1, sizeof(RLGpuPendingRelease)))
        PendingReleases[PendingReleaseCount++] = release;
    SDL_UnlockMutex(ResourceLock);
}

static void ForgetReadTexture(const SDL_GPUTexture* texture);

// A new texture can get the same address as an old one, so nothing may remember it
static void ForgetTexture(const SDL_GPUTexture* texture)
{
    ForgetReadTexture(texture);

    for (RLGpuShader* shader = FirstShader; shader; shader = shader->Next)
    {
        for (int i = 0; i < RL_MAX_SHADER_TEXTURES; i++)
        {
            if (shader->TextureData[i].Texture == texture)
                shader->TextureData[i].Texture = NULL;
        }
    }
}

static void ReleasePending(void)
{
    SDL_LockMutex(ResourceLock);
    for (uint32_t i = 0; i < PendingReleaseCount; i++)
    {
        if (PendingReleases[i].Texture)
        {
            ForgetTexture(PendingReleases[i].Texture);
            SDL_ReleaseGPUTexture(rlGpuState.Device, PendingReleases[i].Texture);
        }
        if (PendingReleases[i].Buffer)
            SDL_ReleaseGPUBuffer(rlGpuState.Device, PendingReleases[i].Buffer);
        if (PendingReleases[i].Shader)
        {
            ReleaseShaderStages(PendingReleases[i].Shader);
            FreeShader(PendingReleases[i].Shader);
        }
    }

    PendingReleaseCount = 0;
    SDL_UnlockMutex(ResourceLock);
}

static void ResetBatch(void)
{
    Batch.VertexCount = 0;
    Batch.IndexCount = 0;
    Batch.InstanceCount = 0;
    Batch.BoneCount = 0;
    Batch.CallCount = 0;
    Batch.PassCount = 0;
    Batch.ViewCount = 0;
    Batch.LightsCount = 0;
    Batch.ShaderCount = 0;
    Batch.ShaderValuesSize = 0;
}

// NULL is all of them
static void ForgetReadTexture(const SDL_GPUTexture* texture)
{
    for (int i = 0; i < MAX_READ_TEXTURES; i++)
    {
        if (texture && ReadTextures[i].Texture != texture)
            continue;

        rlDestroyImage(ReadTextures[i].Image);
        ReadTextures[i] = (RLGpuReadTexture){ 0 };
    }
}

// Returns NULL if there are none
static const RLImage* GetTexturePixels(const RLTexture* texture)
{
    if (texture->Image)
        return IsUsable(texture->Image) ? texture->Image : NULL;

    SDL_GPUTexture* wanted = (SDL_GPUTexture*)texture->Texture;
    if (!wanted)
        return NULL;

    for (int i = 0; i < MAX_READ_TEXTURES; i++)
    {
        if (ReadTextures[i].Texture == wanted)
            return &ReadTextures[i].Image;
    }

    RLImage image = rlGpuReadTexture(texture);
    if (!image.Pixels)
        return NULL;

    RLGpuReadTexture* result = &ReadTextures[NextReadTexture++ % MAX_READ_TEXTURES];
    rlDestroyImage(result->Image);
    *result = (RLGpuReadTexture){ wanted, image };
    return &result->Image;
}

void rlGpuSetImage(const RLImage* image)
{
    if (image && IsUsable(image))
    {
        if (!CurrentImage.Pixels)
            StateBeforeImage = State;

        CurrentImage = *image;
        State = (RLGpuDrawState){ 0 };
    }
    else if (!image && CurrentImage.Pixels)
    {
        CurrentImage = (RLImage){ 0 };
        State = StateBeforeImage;
        ForgetReadTexture(NULL);
    }
}

void rlGpuBeginOwnImage(const RLImage* image)
{
    ImageBeforeOwn = CurrentImage;
    StateBeforeOwn = State;
    CurrentImage = *image;
    State = (RLGpuDrawState){ 0 };
}

void rlGpuEndOwnImage(void)
{
    CurrentImage = ImageBeforeOwn;
    State = StateBeforeOwn;

    // rlGpuSetImage does it later for the other image
    if (!CurrentImage.Pixels)
        ForgetReadTexture(NULL);
}

// For when drawing is not possible. The passes stay, so that new targets are still cleared.
static void DropDrawCalls(void)
{
    Batch.CallCount = 0;
    for (uint32_t i = 0; i < Batch.PassCount; i++)
        Batch.Passes[i].FirstCall = 0;
}

#if defined(SDL_PROP_GPU_DEVICE_NAME_STRING)
// Not every system knows all of these
static void LogDeviceProperty(const char* title, const char* property)
{
    const char* value = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(rlGpuState.Device), property, NULL);
    if (value)
        RL_LOG_INFO("    > %s %s", title, value);
}
#endif

void rlGpuLogDevice(void)
{
    RL_LOG_INFO("GPU: Device initialized successfully");
    RL_LOG_INFO("    > Backend:        SDL_GPU | %s", SDL_GetGPUDeviceDriver(rlGpuState.Device));
#if defined(SDL_PROP_GPU_DEVICE_NAME_STRING)
    LogDeviceProperty("Renderer:      ", SDL_PROP_GPU_DEVICE_NAME_STRING);
    LogDeviceProperty("Driver:        ", SDL_PROP_GPU_DEVICE_DRIVER_NAME_STRING);
    LogDeviceProperty("Driver version:", SDL_PROP_GPU_DEVICE_DRIVER_VERSION_STRING);
#endif
    RL_LOG_INFO("    > VSync:          %s", HasVsync ? "on" : "off");

    // The values of the enum are powers of 2
    if (WindowSampleCount == SDL_GPU_SAMPLECOUNT_1)
        RL_LOG_INFO("    > Antialiasing:   off");
    else
        RL_LOG_INFO("    > Antialiasing:   MSAA x%d", 1 << WindowSampleCount);
}

void rlGpuShutdown(void)
{
    rlGpuSetImage(NULL);

    if (!rlGpuState.Device)
        return;

    SDL_WaitForGPUIdle(rlGpuState.Device);

    ReleasePending();

    if (WhiteTexture)
        SDL_ReleaseGPUTexture(rlGpuState.Device, WhiteTexture);
    for (int filter = 0; filter < 2; filter++)
    {
        for (int wrap = 0; wrap < 3; wrap++)
        {
            if (Samplers[filter][wrap])
                SDL_ReleaseGPUSampler(rlGpuState.Device, Samplers[filter][wrap]);
            Samplers[filter][wrap] = NULL;
        }
    }
    if (MultisampleTexture)
        SDL_ReleaseGPUTexture(rlGpuState.Device, MultisampleTexture);
    if (DepthTexture)
        SDL_ReleaseGPUTexture(rlGpuState.Device, DepthTexture);
    ReleasePipelines(&Pipelines);

    // The program still has these, and frees them later
    for (RLGpuShader* shader = FirstShader; shader; shader = shader->Next)
        ReleaseShaderStages(shader);
    if (Batch.VertexBuffer)
        SDL_ReleaseGPUBuffer(rlGpuState.Device, Batch.VertexBuffer);
    if (Batch.IndexBuffer)
        SDL_ReleaseGPUBuffer(rlGpuState.Device, Batch.IndexBuffer);
    if (Batch.InstanceBuffer)
        SDL_ReleaseGPUBuffer(rlGpuState.Device, Batch.InstanceBuffer);
    if (Batch.BoneBuffer)
        SDL_ReleaseGPUBuffer(rlGpuState.Device, Batch.BoneBuffer);
    if (Batch.TransferBuffer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, Batch.TransferBuffer);
    if (UploadBuffer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, UploadBuffer);

    if (rlGpuState.Window)
        SDL_ReleaseWindowFromGPUDevice(rlGpuState.Device, rlGpuState.Window);

    SDL_DestroyGPUDevice(rlGpuState.Device);

    SDL_free(Batch.Vertices);
    SDL_free(Batch.Indices);
    SDL_free(Batch.Instances);
    SDL_free(Batch.Bones);
    SDL_free(Batch.Calls);
    SDL_free(Batch.Passes);
    SDL_free(Batch.Views);
    SDL_free(Batch.Lights);
    SDL_free(Batch.Shaders);
    SDL_free(Batch.ShaderValues);
    SDL_free(PendingReleases);

    Batch = (RLGpuBatch){ 0 };
    rlGpuState = (RLGpuState){ 0 };
    State = (RLGpuDrawState){ 0 };
    CurrentTarget = (RLGpuTarget){ 0 };
    CurrentTargetSource = NULL;
    WhiteTexture = NULL;
    UploadBuffer = NULL;
    UploadBufferSize = 0;
    MultisampleTexture = NULL;
    MultisampleWidth = 0;
    MultisampleHeight = 0;
    DepthTexture = NULL;
    IsWindow3D = false;
    IsDepthKept = false;
    PendingReleases = NULL;
    PendingReleaseCapacity = 0;

    SDL_DestroyMutex(ResourceLock);
    ResourceLock = NULL;
}

static RLGpuPass* AddPass(const RLGpuTarget* target)
{
    if (!EnsureCapacity((void**)&Batch.Passes, &Batch.PassCapacity, Batch.PassCount + 1, sizeof(RLGpuPass)))
        return NULL;

    // The first pass to the window always clears it, the window does not keep what was there
    bool isFirstToWindow = target->Texture == NULL;
    for (uint32_t i = 0; i < Batch.PassCount; i++)
    {
        if (!Batch.Passes[i].Target.Texture)
            isFirstToWindow = false;
    }

    RLGpuPass* pass = &Batch.Passes[Batch.PassCount++];
    pass->Target = *target;
    pass->Clear = isFirstToWindow;
    pass->ClearColor = Batch.ClearColor;
    pass->ClearDepth = isFirstToWindow && !IsDepthKept;
    pass->FirstCall = Batch.CallCount;
    pass->FirstIndex = Batch.IndexCount;
    pass->FirstVertex = Batch.VertexCount;
    pass->FirstInstance = Batch.InstanceCount;
    pass->FirstBone = Batch.BoneCount;
    return pass;
}

// Returns the pass that is being recorded. NULL if there is no memory for it.
static RLGpuPass* GetCurrentPass(void)
{
    RLGpuPass* last = Batch.PassCount > 0 ? &Batch.Passes[Batch.PassCount - 1] : NULL;
    if (last && last->Target.Texture == CurrentTarget.Texture)
        return last;

    return AddPass(&CurrentTarget);
}

void rlGpuClear(RLColor color)
{
    if (CurrentImage.Pixels)
    {
        uint32_t pixelSize = rlGetPixelFormatSize(CurrentImage.Format);
        size_t size = (size_t)CurrentImage.Width * CurrentImage.Height * pixelSize;
        for (size_t i = 0; i < size; i += pixelSize)
            WritePixel((uint8_t*)CurrentImage.Pixels + i, CurrentImage.Format, color);
        return;
    }

    if (!rlGpuState.Device)
        return;

    SDL_FColor clearColor = { color.R / 255.0f, color.G / 255.0f, color.B / 255.0f, color.A / 255.0f };
    if (CurrentTarget.Texture)
    {
        clearColor.r *= clearColor.a;
        clearColor.g *= clearColor.a;
        clearColor.b *= clearColor.a;
    }
    else
        Batch.ClearColor = clearColor;

    RLGpuPass* pass = GetCurrentPass();
    if (!pass)
        return;

    // Nobody will see what the pass has drawn so far
    Batch.CallCount = pass->FirstCall;
    Batch.IndexCount = pass->FirstIndex;
    Batch.VertexCount = pass->FirstVertex;
    Batch.InstanceCount = pass->FirstInstance;
    Batch.BoneCount = pass->FirstBone;
    pass->Clear = true;
    pass->ClearColor = clearColor;
    pass->ClearDepth = true;
}

void rlGpuClearDepth(void)
{
    if (!rlGpuState.Device || CurrentImage.Pixels)
        return;

    // It can only be cleared at the beginning of a pass
    RLGpuPass* pass = GetCurrentPass();
    if (pass && pass->FirstCall < Batch.CallCount)
        pass = AddPass(&CurrentTarget);
    if (pass)
        pass->ClearDepth = true;
}

static SDL_GPUTexture* CreateTargetTexture(uint32_t width, uint32_t height, SDL_GPUTextureUsageFlags usage, SDL_GPUSampleCount sampleCount)
{
    SDL_GPUTextureCreateInfo info = { 0 };
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = rlGpuState.TargetFormat;
    info.usage = usage;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = sampleCount;
    return SDL_CreateGPUTexture(rlGpuState.Device, &info);
}

static SDL_GPUTexture* CreateDepthTexture(uint32_t width, uint32_t height, SDL_GPUSampleCount sampleCount)
{
    SDL_GPUTextureCreateInfo info = { 0 };
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = rlGpuState.DepthFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = sampleCount;

    // Direct3D is faster if it knows the value that is always used to clear
    info.props = SDL_CreateProperties();
    SDL_SetFloatProperty(info.props, SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_DEPTH_FLOAT, 1);

    SDL_GPUTexture* texture = SDL_CreateGPUTexture(rlGpuState.Device, &info);
    if (!texture)
        RL_LOG_WARNING("GPU: Near things in 3D will not hide far ones: %s", SDL_GetError());

    SDL_DestroyProperties(info.props);
    return texture;
}

SDL_GPUSampleCount rlGpuGetWindowSampleCount(void)
{
    return WindowSampleCount;
}

RLGpuTarget* rlGpuCreateTarget(uint32_t width, uint32_t height, SDL_GPUSampleCount sampleCount)
{
    // The largest size that all GPUs of the supported backends have to allow
    const uint32_t maxSize = 16384;
    if (!rlGpuState.Device || width == 0 || height == 0 || width > maxSize || height > maxSize)
        return NULL;

    RLGpuTarget* target = (RLGpuTarget*)SDL_calloc(1, sizeof(RLGpuTarget));
    if (!target)
        return NULL;

    target->Width = width;
    target->Height = height;
    target->SampleCount = GetSupportedSampleCount(sampleCount);
    target->Texture = CreateTargetTexture(width, height, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, SDL_GPU_SAMPLECOUNT_1);
    if (target->Texture && target->SampleCount != SDL_GPU_SAMPLECOUNT_1)
        target->Multisample = CreateTargetTexture(width, height, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, target->SampleCount);

    bool isComplete = target->Texture && (target->Multisample || target->SampleCount == SDL_GPU_SAMPLECOUNT_1);

    // New textures can have anything in them
    RLGpuPass* pass = isComplete ? AddPass(target) : NULL;
    if (!pass)
    {
        rlGpuDestroyTarget(target);
        return NULL;
    }

    pass->Clear = true;
    pass->ClearColor = (SDL_FColor){ 0, 0, 0, 0 };
    return target;
}

void rlGpuDestroyTarget(RLGpuTarget* target)
{
    if (!target)
        return;

    if (CurrentTarget.Texture && CurrentTarget.Texture == target->Texture)
    {
        // An image that is drawn to goes on, and then returns to the window
        const RLImage image = CurrentImage;
        const RLGpuDrawState state = State;
        CurrentImage = (RLImage){ 0 };
        rlGpuSetTarget(NULL);

        if (image.Pixels)
        {
            StateBeforeImage = State;
            CurrentImage = image;
            State = state;
        }
    }

    rlGpuReleaseTexture(target->Texture);
    rlGpuReleaseTexture(target->Multisample);
    rlGpuReleaseTexture(target->Depth);
    SDL_free(target);
}

void rlGpuSetTarget(RLGpuTarget* target)
{
    rlGpuSetImage(NULL);

    if (target)
    {
        if (!CurrentTarget.Texture)
            WindowState = State;

        CurrentTarget = *target;
        CurrentTargetSource = target;
        State = (RLGpuDrawState){ 0 };
    }
    else if (CurrentTarget.Texture)
    {
        CurrentTarget = (RLGpuTarget){ 0 };
        CurrentTargetSource = NULL;
        State = WindowState;
    }
}

void rlGpuSetBlendMode(RLBlendMode mode)
{
    bool isValid = (int)mode >= 0 && mode < RLBM_MAX;
    State.Blend = isValid ? mode : RLBM_ALPHA;
}

void rlGpuSetShader(RLGpuShader* shader)
{
    // One from before rlShutdown can not be used
    State.Shader = shader && shader->Stages[RLSS_PIXEL] ? shader : NULL;
}

void rlGpuSetScissor(const RLRectangle2F* scissor)
{
    State.HasScissor = scissor != NULL;
    if (scissor)
        State.Scissor = *scissor;
}

void rlGpuSetTransform(const RLMatrix* transform)
{
    State.HasTransform = transform != NULL;
    if (transform)
        State.Transform = *transform;
}

const RLMatrix* rlGpuGetTransform(void)
{
    return State.HasTransform ? &State.Transform : NULL;
}

void rlGpuSetLights(const RLGpuLights* lights)
{
    State.HasLights = lights != NULL;
    if (lights)
        State.Lights = *lights;
}

void rlGpuSetView(const RLGpuView* view)
{
    State.HasTransform = false;
    State.HasView = view != NULL;
    if (!view)
        return;

    State.View = *view;

    if (!CurrentTargetSource || CurrentTarget.Depth || !rlGpuState.Device || CurrentImage.Pixels)
        return;

    RLGpuPass* pass = GetCurrentPass();
    if (!pass)
        return;

    CurrentTarget.Depth = CreateDepthTexture(CurrentTarget.Width, CurrentTarget.Height, CurrentTarget.SampleCount);
    CurrentTargetSource->Depth = CurrentTarget.Depth;
    pass->Target.Depth = CurrentTarget.Depth;
    pass->ClearDepth = true;    // New textures can have anything in them
}

const RLGpuView* rlGpuGetView(void)
{
    return State.HasView ? &State.View : NULL;
}

RLVector2F rlGpuGetTargetSize(void)
{
    if (CurrentImage.Pixels)
        return (RLVector2F){ (float)CurrentImage.Width, (float)CurrentImage.Height };

    if (CurrentTarget.Texture)
        return (RLVector2F){ (float)CurrentTarget.Width, (float)CurrentTarget.Height };

    int width = 0, height = 0;
    if (rlGpuState.Window)
        SDL_GetWindowSize(rlGpuState.Window, &width, &height);
    return (RLVector2F){ (float)width, (float)height };
}

float rlGpuGetTransformScale(void)
{
    if (State.HasView)
    {
        const float* m = State.Transform.M;
        RLVector3F x = { m[0], m[1], m[2] }, y = { m[4], m[5], m[6] }, z = { m[8], m[9], m[10] };
        float scale = State.HasTransform ? fmaxf(rlVector3FLength(x), fmaxf(rlVector3FLength(y), rlVector3FLength(z))) : 1;
        return scale / State.View.UnitsPerPixel;
    }

    if (!State.HasTransform)
        return 1;

    RLVector2F x = { State.Transform.M[0], State.Transform.M[1] };
    RLVector2F y = { State.Transform.M[4], State.Transform.M[5] };
    return fmaxf(rlVector2FLength(x), rlVector2FLength(y));
}

static bool IsMirrored(const RLMatrix* matrix)
{
    const float* m = matrix->M;
    RLVector3F x = { m[0], m[1], m[2] }, y = { m[4], m[5], m[6] }, z = { m[8], m[9], m[10] };
    return rlVector3FDot(rlVector3FCross(x, y), z) < 0;
}

// Neighbouring draws that have all of this in common become one draw call
static bool CanJoinDrawCall(const RLGpuDrawCall* call, SDL_GPUTexture* texture, RLTextureFilter filter, RLTextureWrap wrap, uint32_t view, uint32_t lights, uint32_t shader, SDL_GPUCullMode cull, const RLGpuMesh* mesh, bool hasBones)
{
    if (call->View != view || call->Lights != lights || call->Shader != shader || call->Cull != cull || call->MeshVertices != (mesh ? mesh->Vertices : NULL) || call->MeshBones != (hasBones ? mesh->Bones : NULL))
        return false;

    if (call->Texture != texture || call->Filter != filter || call->Wrap != wrap || call->Blend != State.Blend || call->HasScissor != State.HasScissor)
        return false;

    return !State.HasScissor || SDL_memcmp(&call->Scissor, &State.Scissor, sizeof(RLRectangle2F)) == 0;
}

// Returns the position of the current view in the batch, counted from 1. 0 without one, or if there is no memory for it.
static uint32_t GetBatchView(void)
{
    if (!State.HasView)
        return 0;

    const RLMatrix* matrix = &State.View.ViewProjection;
    if (Batch.ViewCount > 0 && SDL_memcmp(&Batch.Views[Batch.ViewCount - 1], matrix, sizeof(RLMatrix)) == 0)
        return Batch.ViewCount;

    if (!EnsureCapacity((void**)&Batch.Views, &Batch.ViewCapacity, Batch.ViewCount + 1, sizeof(RLMatrix)))
        return 0;

    Batch.Views[Batch.ViewCount++] = *matrix;
    return Batch.ViewCount;
}

// Without lights, for custom shaders
static const RLGpuLights NoLights = { { 0 }, { 1, 1, 1, 0 }, { { { 0 }, { 0 }, { 0 } } } };

// The same for the lights, which also depend on the view
static uint32_t GetBatchLights(bool isLit)
{
    RLGpuLights lights = isLit ? State.Lights : NoLights;

    // The view goes from the world to the camera, this is the way back
    const float* m = State.View.View.M;
    if (State.View.IsOrthographic)
    {
        lights.Viewer[0] = m[2];
        lights.Viewer[1] = m[6];
        lights.Viewer[2] = m[10];
        lights.Viewer[3] = 0;
    }
    else
    {
        for (int i = 0; i < 3; i++)
            lights.Viewer[i] = -(m[i * 4] * m[12] + m[i * 4 + 1] * m[13] + m[i * 4 + 2] * m[14]);
        lights.Viewer[3] = 1;
    }

    // Only those that are used
    size_t size = offsetof(RLGpuLights, Lights) + (size_t)lights.Ambient[3] * sizeof(RLGpuLight);
    if (Batch.LightsCount > 0 && SDL_memcmp(&Batch.Lights[Batch.LightsCount - 1], &lights, size) == 0)
        return Batch.LightsCount;

    if (!EnsureCapacity((void**)&Batch.Lights, &Batch.LightsCapacity, Batch.LightsCount + 1, sizeof(RLGpuLights)))
        return 0;

    Batch.Lights[Batch.LightsCount++] = lights;
    return Batch.LightsCount;
}

// The same for the custom shader
static uint32_t GetBatchShader(void)
{
    const RLGpuShader* shader = State.Shader;
    if (!shader)
        return 0;

    const RLGpuShaderState* last = Batch.ShaderCount > 0 ? &Batch.Shaders[Batch.ShaderCount - 1] : NULL;
    if (last && last->Shader == shader && SDL_memcmp(last->Textures, shader->TextureData, sizeof(last->Textures)) == 0
        && (shader->ValuesSize == 0 || SDL_memcmp(Batch.ShaderValues + last->FirstValue, shader->ValueData, shader->ValuesSize) == 0))
        return Batch.ShaderCount;

    if (!EnsureCapacity((void**)&Batch.Shaders, &Batch.ShaderCapacity, Batch.ShaderCount + 1, sizeof(RLGpuShaderState))
        || !EnsureCapacity((void**)&Batch.ShaderValues, &Batch.ShaderValuesCapacity, Batch.ShaderValuesSize + shader->ValuesSize, 1))
        return 0;

    RLGpuShaderState* state = &Batch.Shaders[Batch.ShaderCount++];
    state->Shader = State.Shader;
    state->FirstValue = Batch.ShaderValuesSize;
    SDL_memcpy(state->Textures, shader->TextureData, sizeof(state->Textures));

    if (shader->ValuesSize > 0)
        SDL_memcpy(Batch.ShaderValues + Batch.ShaderValuesSize, shader->ValueData, shader->ValuesSize);
    Batch.ShaderValuesSize += shader->ValuesSize;
    return Batch.ShaderCount;
}

// Returns the last draw call if it fits, or a new one that is still empty. A NULL mesh is for triangles in the batch.
// Everything else has to be ready for recording. Returns NULL if nothing can be drawn.
static RLGpuDrawCall* GetDrawCall(const RLTexture* source, SDL_GPUCullMode cull, const RLGpuMesh* mesh, bool hasBones)
{
    SDL_GPUTexture* texture = source ? (SDL_GPUTexture*)source->Texture : NULL;

    // This also covers values that are not in the enums
    RLTextureFilter filter = source && source->Filter == RLTF_NEAREST ? RLTF_NEAREST : RLTF_LINEAR;
    RLTextureWrap wrap = source && (source->Wrap == RLTW_REPEAT || source->Wrap == RLTW_MIRROR) ? source->Wrap : RLTW_CLAMP;

    // GPUs can not read a texture while they draw to it
    if (texture && texture == CurrentTarget.Texture)
        return NULL;

    for (uint32_t i = 0; State.Shader && CurrentTarget.Texture && i < RL_MAX_SHADER_TEXTURES; i++)
    {
        if (State.Shader->TextureData[i].Texture == CurrentTarget.Texture)
            return NULL;
    }

    if (!texture)
        texture = WhiteTexture;

    uint32_t view = GetBatchView();
    if (State.HasView && view == 0)
        return NULL;

    // Shapes have no normals, they always have plain colors
    bool isLit = mesh && State.HasLights;

    // Custom shaders always get them in 3D, for the place of the viewer
    bool needsLights = isLit || (State.Shader && view > 0);
    uint32_t lights = needsLights ? GetBatchLights(isLit) : 0;
    if (needsLights && lights == 0)
        return NULL;

    uint32_t shader = GetBatchShader();
    if (State.Shader && shader == 0)
        return NULL;

    if (!EnsureCapacity((void**)&Batch.Calls, &Batch.CallCapacity, Batch.CallCount + 1, sizeof(RLGpuDrawCall)))
        return NULL;

    const RLGpuPass* pass = GetCurrentPass();
    if (!pass)
        return NULL;

    if (view > 0 && !CurrentTarget.Texture)
        IsWindow3D = true;

    bool isFirstOfPass = Batch.CallCount == pass->FirstCall;
    if (isFirstOfPass || !CanJoinDrawCall(&Batch.Calls[Batch.CallCount - 1], texture, filter, wrap, view, lights, shader, cull, mesh, hasBones))
    {
        RLGpuDrawCall call = { 0 };
        call.Texture = texture;
        call.Filter = filter;
        call.Wrap = wrap;
        call.Blend = State.Blend;
        call.HasScissor = State.HasScissor;
        call.Scissor = State.Scissor;
        call.Cull = cull;
        call.HasHoles = mesh ? texture != WhiteTexture : cull == SDL_GPU_CULLMODE_NONE;
        call.HasMipmaps = !mesh && shader == 0 && source && source->MipmapCount > 1;
        call.View = view;
        call.Lights = lights;
        call.Shader = shader;
        call.IsLit = isLit;
        call.MeshVertices = mesh ? mesh->Vertices : NULL;
        call.MeshIndices = mesh ? mesh->Indices : NULL;
        call.MeshBones = hasBones ? mesh->Bones : NULL;
        call.FirstIndex = mesh ? 0 : Batch.IndexCount;
        call.IndexCount = mesh ? mesh->IndexCount : 0;
        call.FirstInstance = Batch.InstanceCount;
        Batch.Calls[Batch.CallCount++] = call;
    }

    return &Batch.Calls[Batch.CallCount - 1];
}

// A whole pixel that is inside of the target. What is not a number is 0.
static int GetScissorEdge(float position, int size)
{
    position = roundf(position);
    if (!(position > 0))
        return 0;
    return position >= (float)size ? size : (int)position;
}

// Does what RecordTriangles does for an image, but right away
static void DrawToImage(const RLTexture* texture, const RLGpuVertex* vertices, const uint32_t* indices, uint32_t indexCount)
{
    if (State.HasView)
        return;

    // An image can not be drawn to itself, the same as a render target
    const RLImage* source = texture ? GetTexturePixels(texture) : NULL;
    if (texture && (!source || source->Pixels == CurrentImage.Pixels))
        return;

    ImageTarget target = { CurrentImage, { 0, 0, (int)SDL_min(CurrentImage.Width, INT_MAX), (int)SDL_min(CurrentImage.Height, INT_MAX) }, State.Blend };
    if (State.HasScissor)
    {
        int left = GetScissorEdge(State.Scissor.X, target.Area.w);
        int top = GetScissorEdge(State.Scissor.Y, target.Area.h);
        int right = GetScissorEdge(State.Scissor.X + State.Scissor.Width, target.Area.w);
        int bottom = GetScissorEdge(State.Scissor.Y + State.Scissor.Height, target.Area.h);
        target.Area = (SDL_Rect){ left, top, right - left, bottom - top };
    }

    DrawImageTriangles(&target, texture, source, State.HasTransform ? &State.Transform : NULL, vertices, indices, indexCount);
}

static void RecordTriangles(const RLTexture* texture, const RLGpuVertex* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, uint32_t flags)
{
    if (CurrentImage.Pixels)
    {
        DrawToImage(texture, vertices, indices, indexCount);
        return;
    }

    // Those that only have an image are not on the GPU
    if (!rlGpuState.Device || indexCount == 0 || (texture && !texture->Texture))
        return;

    bool isSolid = (flags & RLGD_SOLID) != 0;
    bool isTransformed = State.HasTransform && !(flags & RLGD_IN_WORLD);

    if (!EnsureCapacity((void**)&Batch.Vertices, &Batch.VertexCapacity, Batch.VertexCount + vertexCount, sizeof(RLGpuVertex))
        || !EnsureCapacity((void**)&Batch.Indices, &Batch.IndexCapacity, Batch.IndexCount + indexCount, sizeof(uint32_t)))
        return;

    RLGpuDrawCall* call = GetDrawCall(texture, isSolid ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE, NULL, false);
    if (!call)
        return;

    call->IndexCount += indexCount;

    for (uint32_t i = 0; i < indexCount; i++)
        Batch.Indices[Batch.IndexCount + i] = Batch.VertexCount + indices[i];

    // A transform that mirrors also turns the triangles around
    if (isSolid && isTransformed && IsMirrored(&State.Transform))
    {
        for (uint32_t i = 0; i + 2 < indexCount; i += 3)
        {
            Batch.Indices[Batch.IndexCount + i + 1] = Batch.VertexCount + indices[i + 2];
            Batch.Indices[Batch.IndexCount + i + 2] = Batch.VertexCount + indices[i + 1];
        }
    }

    RLGpuVertex* newVertices = Batch.Vertices + Batch.VertexCount;
    SDL_memcpy(newVertices, vertices, vertexCount * sizeof(RLGpuVertex));

    // Done here and not in the shader, so that changing the camera does not split the batch
    for (uint32_t i = 0; isTransformed && i < vertexCount; i++)
    {
        RLVector3F position = rlVector3FTransform((RLVector3F){ vertices[i].X, vertices[i].Y, vertices[i].Z }, &State.Transform);
        newVertices[i].X = position.X;
        newVertices[i].Y = position.Y;
        newVertices[i].Z = position.Z;
    }

    Batch.IndexCount += indexCount;
    Batch.VertexCount += vertexCount;
}

RLGpuBone* rlGpuAddBones(uint32_t count, uint32_t* first)
{
    // They have to fit in one buffer, also when that grows
    uint64_t needed = (uint64_t)Batch.BoneCount + count;
    if (needed > UINT32_MAX / 2 / sizeof(RLGpuBone) || !EnsureCapacity((void**)&Batch.Bones, &Batch.BoneCapacity, (uint32_t)needed, sizeof(RLGpuBone)))
        return NULL;

    *first = Batch.BoneCount;
    Batch.BoneCount += count;
    return Batch.Bones + *first;
}

static SDL_GPUCullMode GetCullMode(const RLMaterial* material, const RLMatrix* matrix)
{
    // A transform that mirrors shows the triangles from their other side
    return material->IsTwoSided ? SDL_GPU_CULLMODE_NONE : IsMirrored(matrix) ? SDL_GPU_CULLMODE_FRONT : SDL_GPU_CULLMODE_BACK;
}

static RLGpuInstance MakeInstance(const RLMatrix* matrix, const RLMaterial* material, uint32_t firstBone)
{
    RLGpuInstance instance;
    for (int row = 0; row < 3; row++)
    {
        for (int column = 0; column < 4; column++)
            instance.Rows[row][column] = matrix->M[column * 4 + row];
    }
    instance.Color = material->Color;
    instance.Emission = material->Emission;
    instance.Emission.A = (uint8_t)(SDL_clamp(material->Shininess, 0.0f, 1.0f) * 255 + 0.5f);
    instance.FirstBone = firstBone;
    return instance;
}

void rlGpuDrawMesh(const RLGpuMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count, const RLGpuBoneRange* bones)
{
    if (!rlGpuState.Device || !State.HasView || CurrentImage.Pixels)
        return;

    if (!EnsureCapacity((void**)&Batch.Instances, &Batch.InstanceCapacity, Batch.InstanceCount + count, sizeof(RLGpuInstance)))
        return;

    bool hasBones = bones && mesh->Bones && mesh->BoneCount <= bones->Count;
    for (uint32_t i = 0; i < count; i++)
    {
        RLMatrix matrix = State.HasTransform ? rlMatrixMultiply(&State.Transform, &transforms[i]) : transforms[i];
        RLGpuDrawCall* call = GetDrawCall(&material->Texture, GetCullMode(material, &matrix), mesh, hasBones);
        if (!call)
            return;

        Batch.Instances[Batch.InstanceCount++] = MakeInstance(&matrix, material, hasBones ? bones->First + i * bones->Stride : 0);
        call->InstanceCount++;
    }
}

// Neighbouring instances that can be in the same draw call
typedef struct RLGpuMeshListItem
{
    RLGpuMesh Mesh;             // A copy
    RLTexture Texture;
    SDL_GPUCullMode Cull;
    bool HasBones;
    uint32_t FirstInstance;
    uint32_t InstanceCount;
}RLGpuMeshListItem;

// Nothing in here is shared, so every thread can fill its own without a lock
struct RLGpuMeshList
{
    RLGpuMeshListItem* Items;
    uint32_t ItemCount;
    uint32_t ItemCapacity;

    RLGpuInstance* Instances;
    uint32_t InstanceCount;
    uint32_t InstanceCapacity;

    RLGpuBone* Bones;           // The instances have their positions in here
    uint32_t BoneCount;
    uint32_t BoneCapacity;
};

RLGpuMeshList* rlGpuCreateMeshList(void)
{
    return (RLGpuMeshList*)SDL_calloc(1, sizeof(RLGpuMeshList));
}

void rlGpuDestroyMeshList(RLGpuMeshList* list)
{
    if (!list)
        return;

    SDL_free(list->Items);
    SDL_free(list->Instances);
    SDL_free(list->Bones);
    SDL_free(list);
}

void rlGpuClearMeshList(RLGpuMeshList* list)
{
    list->ItemCount = 0;
    list->InstanceCount = 0;
    list->BoneCount = 0;
}

// They have to fit in one buffer, also when that grows
static bool EnsureInstances(RLGpuInstance** instances, uint32_t* capacity, uint32_t used, uint32_t count)
{
    uint64_t needed = (uint64_t)used + count;
    return needed <= UINT32_MAX / 2 / sizeof(RLGpuInstance) && EnsureCapacity((void**)instances, capacity, (uint32_t)needed, sizeof(RLGpuInstance));
}

RLGpuBone* rlGpuAddMeshListBones(RLGpuMeshList* list, uint32_t count, uint32_t* first)
{
    uint64_t needed = (uint64_t)list->BoneCount + count;
    if (needed > UINT32_MAX / 2 / sizeof(RLGpuBone) || !EnsureCapacity((void**)&list->Bones, &list->BoneCapacity, (uint32_t)needed, sizeof(RLGpuBone)))
        return NULL;

    *first = list->BoneCount;
    list->BoneCount += count;
    return list->Bones + *first;
}

void rlGpuAddToMeshList(RLGpuMeshList* list, const RLGpuMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count, const RLGpuBoneRange* bones)
{
    if (!EnsureInstances(&list->Instances, &list->InstanceCapacity, list->InstanceCount, count))
        return;

    bool hasBones = bones && mesh->Bones && mesh->BoneCount <= bones->Count;
    const RLTexture* texture = &material->Texture;
    for (uint32_t i = 0; i < count; i++)
    {
        SDL_GPUCullMode cull = GetCullMode(material, &transforms[i]);
        RLGpuMeshListItem* item = list->ItemCount > 0 ? &list->Items[list->ItemCount - 1] : NULL;
        if (!item || item->Mesh.Vertices != mesh->Vertices || item->HasBones != hasBones || item->Cull != cull
            || item->Texture.Texture != texture->Texture || item->Texture.Filter != texture->Filter || item->Texture.Wrap != texture->Wrap)
        {
            if (!EnsureCapacity((void**)&list->Items, &list->ItemCapacity, list->ItemCount + 1, sizeof(RLGpuMeshListItem)))
                return;
            item = &list->Items[list->ItemCount++];
            *item = (RLGpuMeshListItem){ *mesh, *texture, cull, hasBones, list->InstanceCount, 0 };
        }

        list->Instances[list->InstanceCount++] = MakeInstance(&transforms[i], material, hasBones ? bones->First + i * bones->Stride : 0);
        item->InstanceCount++;
    }
}

// The transform comes after what the instance already has
static void TransformInstance(RLGpuInstance* instance, const RLMatrix* transform)
{
    const RLGpuInstance old = *instance;
    const float* m = transform->M;
    for (int row = 0; row < 3; row++)
    {
        for (int column = 0; column < 4; column++)
            instance->Rows[row][column] = m[row] * old.Rows[0][column] + m[4 + row] * old.Rows[1][column] + m[8 + row] * old.Rows[2][column];
        instance->Rows[row][3] += m[12 + row];
    }
}

void rlGpuDrawMeshList(const RLGpuMeshList* list)
{
    if (!rlGpuState.Device || !State.HasView || CurrentImage.Pixels || list->InstanceCount == 0)
        return;

    if (!EnsureInstances(&Batch.Instances, &Batch.InstanceCapacity, Batch.InstanceCount, list->InstanceCount))
        return;

    uint32_t firstBone = 0;
    if (list->BoneCount > 0)
    {
        RLGpuBone* bones = rlGpuAddBones(list->BoneCount, &firstBone);
        if (!bones)
            return;
        SDL_memcpy(bones, list->Bones, list->BoneCount * sizeof(RLGpuBone));
    }

    bool isMirrored = State.HasTransform && IsMirrored(&State.Transform);
    for (uint32_t i = 0; i < list->ItemCount; i++)
    {
        const RLGpuMeshListItem* item = &list->Items[i];
        SDL_GPUCullMode cull = item->Cull;
        if (isMirrored && cull != SDL_GPU_CULLMODE_NONE)
            cull = cull == SDL_GPU_CULLMODE_BACK ? SDL_GPU_CULLMODE_FRONT : SDL_GPU_CULLMODE_BACK;

        RLGpuDrawCall* call = GetDrawCall(&item->Texture, cull, &item->Mesh, item->HasBones);
        if (!call)
            continue;

        RLGpuInstance* instances = Batch.Instances + Batch.InstanceCount;
        SDL_memcpy(instances, list->Instances + item->FirstInstance, item->InstanceCount * sizeof(RLGpuInstance));
        for (uint32_t k = 0; State.HasTransform && k < item->InstanceCount; k++)
            TransformInstance(&instances[k], &State.Transform);
        for (uint32_t k = 0; item->HasBones && k < item->InstanceCount; k++)
            instances[k].FirstBone += firstBone;

        Batch.InstanceCount += item->InstanceCount;
        call->InstanceCount += item->InstanceCount;
    }
}

void rlGpuDrawTriangles(const RLTexture* texture, const RLGpuVertex* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount)
{
    RecordTriangles(texture, vertices, vertexCount, indices, indexCount, RLGD_NONE);
}

void rlGpuDrawTriangles3D(const RLGpuVertex* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, uint32_t flags)
{
    if (State.HasView)
        RecordTriangles(NULL, vertices, vertexCount, indices, indexCount, flags);
}

static const uint32_t QuadIndices[6] = { 0, 1, 2, 0, 2, 3 };

void rlGpuDrawQuad(const RLGpuVertex corners[4])
{
    rlGpuDrawTriangles(NULL, corners, 4, QuadIndices, 6);
}

// Half a texel inside of the edges, so that filtering does not reach the neighbours either
static void GetTextureArea(float a, float b, float textureSize, RLTextureWrap wrap, float* smallest, float* largest)
{
    // What is outside of the texture is meant to be seen
    if (wrap != RLTW_CLAMP && (fminf(a, b) < 0 || fmaxf(a, b) > 1))
    {
        *smallest = -1e9f;
        *largest = 1e9f;
        return;
    }

    float halfTexel = 0.5f / textureSize;
    *smallest = fminf(a, b) + halfTexel;
    *largest = fmaxf(a, b) - halfTexel;

    if (*smallest > *largest)
        *smallest = *largest = (a + b) / 2;
}

void rlGpuDrawTexturedQuad(const RLTexture* texture, const RLGpuVertex corners[4], uint32_t flags)
{
    float area[4];
    GetTextureArea(corners[0].U, corners[2].U, texture->Bounds.Width, texture->Wrap, &area[0], &area[2]);
    GetTextureArea(corners[0].V, corners[2].V, texture->Bounds.Height, texture->Wrap, &area[1], &area[3]);

    RLGpuVertex vertices[4];
    for (int i = 0; i < 4; i++)
    {
        vertices[i] = corners[i];
        SDL_memcpy(vertices[i].TextureArea, area, sizeof(area));
    }

    RecordTriangles(texture, vertices, 4, QuadIndices, 6, flags);
}

static bool EnsureBuffer(SDL_GPUBuffer** buffer, uint32_t* size, uint32_t needed, SDL_GPUBufferUsageFlags usage)
{
    if (*buffer && needed <= *size)
        return true;

    if (*buffer)
        SDL_ReleaseGPUBuffer(rlGpuState.Device, *buffer);

    SDL_GPUBufferCreateInfo info = { 0 };
    info.usage = usage;
    info.size = needed;
    *buffer = SDL_CreateGPUBuffer(rlGpuState.Device, &info);
    *size = *buffer ? needed : 0;

    return *buffer != NULL;
}

static bool EnsureTransferBuffer(uint32_t needed)
{
    if (Batch.TransferBuffer && needed <= Batch.TransferBufferSize)
        return true;

    if (Batch.TransferBuffer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, Batch.TransferBuffer);

    SDL_GPUTransferBufferCreateInfo info = { 0 };
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size = needed;
    Batch.TransferBuffer = SDL_CreateGPUTransferBuffer(rlGpuState.Device, &info);
    Batch.TransferBufferSize = Batch.TransferBuffer ? needed : 0;

    return Batch.TransferBuffer != NULL;
}

bool rlGpuUploadBatch(SDL_GPUCommandBuffer* commands)
{
    if (Batch.IndexCount == 0 && Batch.InstanceCount == 0)
        return true;

    // Everything that is sent, one after another. The GPU buffers have the CPU capacity, so they grow just as rarely.
    const struct
    {
        const void* Items;
        uint32_t Size;
        uint32_t CapacitySize;
        SDL_GPUBufferUsageFlags Usage;
        SDL_GPUBuffer** Buffer;
        uint32_t* BufferSize;
    }parts[4] =
    {
        { Batch.Vertices, Batch.VertexCount * (uint32_t)sizeof(RLGpuVertex), Batch.VertexCapacity * (uint32_t)sizeof(RLGpuVertex), SDL_GPU_BUFFERUSAGE_VERTEX, &Batch.VertexBuffer, &Batch.VertexBufferSize },
        { Batch.Indices, Batch.IndexCount * (uint32_t)sizeof(uint32_t), Batch.IndexCapacity * (uint32_t)sizeof(uint32_t), SDL_GPU_BUFFERUSAGE_INDEX, &Batch.IndexBuffer, &Batch.IndexBufferSize },
        { Batch.Instances, Batch.InstanceCount * (uint32_t)sizeof(RLGpuInstance), Batch.InstanceCapacity * (uint32_t)sizeof(RLGpuInstance), SDL_GPU_BUFFERUSAGE_VERTEX, &Batch.InstanceBuffer, &Batch.InstanceBufferSize },
        { Batch.Bones, Batch.BoneCount * (uint32_t)sizeof(RLGpuBone), Batch.BoneCapacity * (uint32_t)sizeof(RLGpuBone), SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, &Batch.BoneBuffer, &Batch.BoneBufferSize }
    };

    uint32_t capacitySize = 0;
    for (int i = 0; i < 4; i++)
    {
        if (parts[i].Size > 0 && !EnsureBuffer(parts[i].Buffer, parts[i].BufferSize, parts[i].CapacitySize, parts[i].Usage))
            return false;
        capacitySize += parts[i].CapacitySize;
    }

    if (!EnsureTransferBuffer(capacitySize))
        return false;

    uint8_t* mapped = (uint8_t*)SDL_MapGPUTransferBuffer(rlGpuState.Device, Batch.TransferBuffer, true);
    if (!mapped)
        return false;

    uint32_t offset = 0;
    for (int i = 0; i < 4; i++)
    {
        if (parts[i].Size > 0)
            SDL_memcpy(mapped + offset, parts[i].Items, parts[i].Size);
        offset += parts[i].Size;
    }
    SDL_UnmapGPUTransferBuffer(rlGpuState.Device, Batch.TransferBuffer);

    SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commands);

    offset = 0;
    for (int i = 0; i < 4; i++)
    {
        SDL_GPUTransferBufferLocation source = { Batch.TransferBuffer, offset };
        SDL_GPUBufferRegion destination = { *parts[i].Buffer, 0, parts[i].Size };
        if (parts[i].Size > 0)
            SDL_UploadToGPUBuffer(copyPass, &source, &destination, true);
        offset += parts[i].Size;
    }

    SDL_EndGPUCopyPass(copyPass);
    return true;
}

static bool EnsureMultisampleTexture(uint32_t width, uint32_t height)
{
    if (MultisampleTexture && MultisampleWidth == width && MultisampleHeight == height)
        return true;

    if (MultisampleTexture)
        SDL_ReleaseGPUTexture(rlGpuState.Device, MultisampleTexture);

    MultisampleTexture = CreateTargetTexture(width, height, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, WindowSampleCount);
    MultisampleWidth = width;
    MultisampleHeight = height;
    return MultisampleTexture != NULL;
}

static bool EnsureDepthTexture(uint32_t width, uint32_t height)
{
    if (DepthTexture && DepthWidth == width && DepthHeight == height && DepthSampleCount == WindowSampleCount)
        return true;

    if (DepthTexture)
        SDL_ReleaseGPUTexture(rlGpuState.Device, DepthTexture);

    DepthTexture = CreateDepthTexture(width, height, WindowSampleCount);
    DepthWidth = width;
    DepthHeight = height;
    DepthSampleCount = WindowSampleCount;

    // There is nothing in it to go on from
    for (uint32_t i = 0; i < Batch.PassCount; i++)
    {
        if (!Batch.Passes[i].Target.Texture)
        {
            Batch.Passes[i].ClearDepth = true;
            break;
        }
    }

    return DepthTexture != NULL;
}

// Goes on without antialiasing of the window, for example if there is not enough memory for it
static void DisableAntialiasing(void)
{
    RL_LOG_WARNING("GPU: Antialiasing is turned off: %s", SDL_GetError());

    SDL_LockMutex(ResourceLock);
    WindowSampleCount = SDL_GPU_SAMPLECOUNT_1;
    SDL_UnlockMutex(ResourceLock);
}

// Returns false if there is nothing left to draw in
static bool GetScissorPixels(const RLGpuDrawCall* call, const RLGpuTarget* target, float width, float height, SDL_Rect* result)
{
    *result = (SDL_Rect){ 0, 0, (int)target->Width, (int)target->Height };
    if (!call->HasScissor)
        return true;

    float scaleX = target->Width / width;
    float scaleY = target->Height / height;

    int left = GetScissorEdge(call->Scissor.X * scaleX, (int)target->Width);
    int top = GetScissorEdge(call->Scissor.Y * scaleY, (int)target->Height);
    int right = GetScissorEdge((call->Scissor.X + call->Scissor.Width) * scaleX, (int)target->Width);
    int bottom = GetScissorEdge((call->Scissor.Y + call->Scissor.Height) * scaleY, (int)target->Height);

    *result = (SDL_Rect){ left, top, right - left, bottom - top };
    return right > left && bottom > top;
}

// Everything that custom shaders have besides what the others also have.
// FrameData is what the last custom shader got, it is not sent again if the GPU still has it.
static void PrepareShader(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* renderPass, const RLGpuDrawCall* call, const RLGpuTarget* target, RLGpuShaderFrame* frameData, bool isFrameKept)
{
    const RLGpuShaderState* state = &Batch.Shaders[call->Shader - 1];

    RLGpuShaderFrame frame = { 0 };
    frame.Lights = call->Lights > 0 ? Batch.Lights[call->Lights - 1] : NoLights;
    frame.TargetSize[0] = (float)target->Width;
    frame.TargetSize[1] = (float)target->Height;
    frame.HasHoles = call->View > 0 && call->Blend != RLBM_REPLACE ? 1.0f : 0.0f;
    frame.IsLit = call->IsLit ? 1.0f : 0.0f;
    if (!isFrameKept || SDL_memcmp(&frame, frameData, sizeof(frame)) != 0)
    {
        SDL_PushGPUFragmentUniformData(commands, 0, &frame, sizeof(frame));
        *frameData = frame;
    }

    if (state->Shader->ValuesSize > 0)
    {
        const uint8_t* values = Batch.ShaderValues + state->FirstValue;
        SDL_PushGPUVertexUniformData(commands, 1, values, state->Shader->ValuesSize);
        SDL_PushGPUFragmentUniformData(commands, 1, values, state->Shader->ValuesSize);
    }

    SDL_GPUTextureSamplerBinding bindings[RL_MAX_SHADER_TEXTURES];
    for (int i = 0; i < RL_MAX_SHADER_TEXTURES; i++)
    {
        const RLGpuShaderTexture* texture = &state->Textures[i];
        bindings[i].texture = texture->Texture ? texture->Texture : WhiteTexture;
        bindings[i].sampler = Samplers[texture->Filter][texture->Wrap];
    }

    if (state->Shader->TextureSlots > 0)
        SDL_BindGPUFragmentSamplers(renderPass, 1, bindings, state->Shader->TextureSlots);
}

// Width and height are the size of the target in the coordinates that are used for drawing.
// IsLast says that nothing else will be drawn to it, and isDepthNeeded that its depth is still used later.
static void RenderPass(SDL_GPUCommandBuffer* commands, const RLGpuPass* pass, uint32_t endCall, const RLGpuTarget* target, float width, float height, bool isLast, bool isDepthNeeded)
{
    SDL_GPUColorTargetInfo targetInfo = { 0 };
    targetInfo.texture = target->Texture;
    targetInfo.clear_color = pass->ClearColor;
    targetInfo.load_op = pass->Clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
    targetInfo.store_op = SDL_GPU_STOREOP_STORE;

    if (target->SampleCount != SDL_GPU_SAMPLECOUNT_1)
    {
        // The samples are only needed for as long as more is drawn on top of them
        targetInfo.texture = target->Multisample;
        targetInfo.resolve_texture = target->Texture;
        targetInfo.store_op = isLast ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_RESOLVE_AND_STORE;
    }

    SDL_GPUDepthStencilTargetInfo depthInfo = { 0 };
    depthInfo.texture = target->Depth;
    depthInfo.clear_depth = 1;
    depthInfo.load_op = pass->ClearDepth ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
    depthInfo.store_op = isDepthNeeded ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
    depthInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depthInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

    SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commands, &targetInfo, 1, target->Depth ? &depthInfo : NULL);

    if (endCall > pass->FirstCall && width > 0 && height > 0)
    {
        // Coordinates have their origin at the top left with Y going down
        const RLMatrix projection = rlMatrixOrtho(0, width, height, 0, 0, 1);

        SDL_GPUBuffer* previousVertices = NULL;
        SDL_GPUBuffer* previousBones = NULL;
        SDL_GPUGraphicsPipeline* previousPipeline = NULL;
        uint32_t previousView = 0;
        uint32_t previousLights = 0;
        RLGpuShaderFrame shaderFrame;
        bool isShaderFrameKept = false;

        for (uint32_t i = pass->FirstCall; i < endCall; i++)
        {
            const RLGpuDrawCall* call = &Batch.Calls[i];

            SDL_Rect scissor;
            if (!GetScissorPixels(call, target, width, height, &scissor))
                continue;

            RLGpuDepthMode depthMode = !target->Depth ? DEPTH_NONE : call->View > 0 ? DEPTH_TEST : DEPTH_IGNORE;
            RLGpuDrawKind kind = !call->MeshVertices ? DRAW_BATCH : call->MeshBones ? (call->IsLit ? DRAW_LIT_BONE_MESH : DRAW_BONE_MESH) : call->IsLit ? DRAW_LIT_MESH : DRAW_MESH;
            SDL_GPUGraphicsPipeline* pipeline = GetPipeline(call->Shader > 0 ? Batch.Shaders[call->Shader - 1].Shader : NULL, call->Blend, target->SampleCount, depthMode, call->Cull, call->HasHoles, call->HasMipmaps, kind);
            if (!pipeline)
                continue;

            if (pipeline != previousPipeline)
            {
                SDL_BindGPUGraphicsPipeline(renderPass, pipeline);
                if (call->MeshBones)
                    SDL_BindGPUVertexStorageBuffers(renderPass, 0, &Batch.BoneBuffer, 1);
            }

            if (!previousPipeline || call->View != previousView)
            {
                const RLMatrix* matrix = call->View > 0 ? &Batch.Views[call->View - 1] : &projection;
                SDL_PushGPUVertexUniformData(commands, 0, matrix->M, sizeof(matrix->M));
            }

            if (call->Shader > 0)
            {
                PrepareShader(commands, renderPass, call, target, &shaderFrame, isShaderFrameKept);
                isShaderFrameKept = true;
                previousLights = 0;     // Its lights took their place
            }
            else if (call->Lights > 0 && call->Lights != previousLights)
            {
                SDL_PushGPUFragmentUniformData(commands, 0, &Batch.Lights[call->Lights - 1], sizeof(RLGpuLights));
                isShaderFrameKept = false;
                previousLights = call->Lights;
            }

            SDL_GPUBuffer* vertices = call->MeshVertices ? call->MeshVertices : Batch.VertexBuffer;
            if (vertices != previousVertices || call->MeshBones != previousBones)
            {
                // With D3D12, SDL keeps the old size of the vertices if only the pipeline changes and not the buffers.
                // That happens when a mesh is drawn with and without its bones, so another buffer goes in between.
                if (vertices == previousVertices)
                {
                    const SDL_GPUBufferBinding other = { Batch.InstanceBuffer, 0 };
                    SDL_BindGPUVertexBuffers(renderPass, 0, &other, 1);
                }

                const SDL_GPUBufferBinding vertexBindings[3] = { { vertices, 0 }, { Batch.InstanceBuffer, 0 }, { call->MeshBones, 0 } };
                const SDL_GPUBufferBinding indexBinding = { call->MeshIndices ? call->MeshIndices : Batch.IndexBuffer, 0 };
                SDL_BindGPUVertexBuffers(renderPass, 0, vertexBindings, call->MeshBones ? 3 : call->MeshVertices ? 2 : 1);
                SDL_BindGPUIndexBuffer(renderPass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            }

            SDL_GPUTextureSamplerBinding textureBinding = { call->Texture, Samplers[call->Filter][call->Wrap] };
            SDL_SetGPUScissor(renderPass, &scissor);
            SDL_BindGPUFragmentSamplers(renderPass, 0, &textureBinding, 1);
            SDL_DrawGPUIndexedPrimitives(renderPass, call->IndexCount, call->MeshVertices ? call->InstanceCount : 1, call->FirstIndex, 0, call->MeshVertices ? call->FirstInstance : 0);
            previousPipeline = pipeline;
            previousView = call->View;
            previousVertices = vertices;
            previousBones = call->MeshBones;
        }
    }

    SDL_EndGPURenderPass(renderPass);
}

static void RenderBatch(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target, uint32_t pixelWidth, uint32_t pixelHeight, float width, float height, bool isDepthNeeded)
{
    if (target && WindowSampleCount != SDL_GPU_SAMPLECOUNT_1 && !EnsureMultisampleTexture(pixelWidth, pixelHeight))
        DisableAntialiasing();

    bool hasDepth = target && IsWindow3D && EnsureDepthTexture(pixelWidth, pixelHeight);
    const RLGpuTarget window = { target, MultisampleTexture, hasDepth ? DepthTexture : NULL, WindowSampleCount, pixelWidth, pixelHeight };

    uint32_t windowPasses = 0;
    for (uint32_t i = 0; i < Batch.PassCount; i++)
    {
        if (!Batch.Passes[i].Target.Texture)
            windowPasses++;
    }

    // The window is always cleared, even if nothing was drawn
    if (target && windowPasses == 0)
    {
        const RLGpuPass empty = { { 0 }, true, Batch.ClearColor, true, 0, 0, 0, 0, 0 };
        RenderPass(commands, &empty, 0, &window, width, height, true, false);
    }

    for (uint32_t i = 0; i < Batch.PassCount; i++)
    {
        const RLGpuPass* pass = &Batch.Passes[i];
        uint32_t endCall = i + 1 < Batch.PassCount ? pass[1].FirstCall : Batch.CallCount;

        if (pass->Target.Texture)
            RenderPass(commands, pass, endCall, &pass->Target, (float)pass->Target.Width, (float)pass->Target.Height, false, true);
        else if (--windowPasses, target)
            RenderPass(commands, pass, endCall, &window, width, height, windowPasses == 0, windowPasses > 0 || isDepthNeeded);
    }
}

void rlGpuRenderBatch(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target, uint32_t pixelWidth, uint32_t pixelHeight, float width, float height)
{
    RenderBatch(commands, target, pixelWidth, pixelHeight, width, height, false);
}

static bool AcquireSwapchain(SDL_GPUCommandBuffer* commands, SDL_GPUTexture** texture, uint32_t* width, uint32_t* height)
{
    // Since SDL 3.2 the plain acquire no longer waits for a free frame
#if SDL_VERSION_ATLEAST(3, 2, 0)
    return SDL_WaitAndAcquireGPUSwapchainTexture(commands, rlGpuState.Window, texture, width, height);
#else
    return SDL_AcquireGPUSwapchainTexture(commands, rlGpuState.Window, texture, width, height);
#endif
}

void rlGpuPresent(void)
{
    rlGpuSetImage(NULL);
    CurrentTarget = (RLGpuTarget){ 0 };
    CurrentTargetSource = NULL;
    State = (RLGpuDrawState){ 0 };

    if (!rlGpuState.Device)
        return;

    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(rlGpuState.Device);
    if (commands)
    {
        bool uploaded = rlGpuUploadBatch(commands);
        if (!uploaded)
            DropDrawCalls();

        SDL_GPUTexture* swapchain = NULL;
        uint32_t pixelWidth = 0, pixelHeight = 0;
        if (!AcquireSwapchain(commands, &swapchain, &pixelWidth, &pixelHeight))
            RL_LOG_WARNING("GPU: Could not get the window to draw to: %s", SDL_GetError());

        // Render targets are drawn even without a window to show them in
        int width = 0, height = 0;
        SDL_GetWindowSize(rlGpuState.Window, &width, &height);
        rlGpuRenderBatch(commands, swapchain, pixelWidth, pixelHeight, (float)width, (float)height);

        SDL_SubmitGPUCommandBuffer(commands);

        // Nothing to draw to (minimized), so vsync is not limiting the loop
        if (!swapchain)
            SDL_Delay(10);
    }

    ResetBatch();
    ReleasePending();
    IsWindow3D = false;
    IsDepthKept = false;
}

// Exactly (value * alpha + 127) / 255, but faster
static inline uint8_t MultiplyByAlpha(uint32_t value, uint32_t alpha)
{
    uint32_t product = value * alpha + 128;
    return (uint8_t)((product + (product >> 8)) >> 8);
}

// GPUs have no 3 channel textures, so everything is sent as RGBA.
// The colors are multiplied by the alpha, see SetBlendState. This also keeps the colors
// of transparent pixels from showing at the edges when a texture is scaled.
static void CopyPixelsForGpu(uint8_t* destination, const RLImage* image)
{
    const uint8_t* source = (const uint8_t*)image->Pixels;
    const uint8_t* end = source + (size_t)image->Width * image->Height * rlGetPixelFormatSize(image->Format);

    // Every pixel is written at once, as this memory can be slow to write to
    uint8_t pixel[4];
    switch (image->Format)
    {
    case RLPF_RGBA8:
        while (source < end)
        {
            // Most pixels are opaque, and stay the same
            const uint8_t* first = source;
            while (source < end && source[3] == 255)
                source += 4;
            SDL_memcpy(destination, first, (size_t)(source - first));
            destination += source - first;

            for (; source < end && source[3] != 255; source += 4, destination += 4)
            {
                pixel[0] = MultiplyByAlpha(source[0], source[3]);
                pixel[1] = MultiplyByAlpha(source[1], source[3]);
                pixel[2] = MultiplyByAlpha(source[2], source[3]);
                pixel[3] = source[3];
                SDL_memcpy(destination, pixel, 4);
            }
        }
        break;

    case RLPF_RGB8:
        pixel[3] = 255;
        for (; source < end; source += 3, destination += 4)
        {
            pixel[0] = source[0];
            pixel[1] = source[1];
            pixel[2] = source[2];
            SDL_memcpy(destination, pixel, 4);
        }
        break;

    case RLPF_GRAY_ALPHA8:
        for (; source < end; source += 2, destination += 4)
        {
            pixel[0] = pixel[1] = pixel[2] = MultiplyByAlpha(source[0], source[1]);
            pixel[3] = source[1];
            SDL_memcpy(destination, pixel, 4);
        }
        break;

    default:
        pixel[3] = 255;
        for (; source < end; source++, destination += 4)
        {
            pixel[0] = pixel[1] = pixel[2] = source[0];
            SDL_memcpy(destination, pixel, 4);
        }
        break;
    }
}

static SDL_GPUTransferBuffer* CreateUploadBuffer(uint32_t size)
{
    SDL_GPUTransferBufferCreateInfo info = { 0 };
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size = size;
    return SDL_CreateGPUTransferBuffer(rlGpuState.Device, &info);
}

static SDL_GPUTransferBuffer* GetKeptUploadBuffer(uint32_t size)
{
    if (UploadBuffer && size <= UploadBufferSize)
        return UploadBuffer;

    if (UploadBuffer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, UploadBuffer);
    UploadBuffer = CreateUploadBuffer(size);
    UploadBufferSize = UploadBuffer ? size : 0;
    return UploadBuffer;
}

// Fills a part of the texture as large as the image, and makes the mipmaps again if there are any
static bool UploadPixels(SDL_GPUTexture* texture, const RLImage* image, uint32_t x, uint32_t y, bool hasMipmaps, bool isUpdate)
{
    uint64_t uploadSize = (uint64_t)image->Width * image->Height * 4;
    if (uploadSize == 0 || uploadSize > UINT32_MAX)
        return false;

    bool isKept = isUpdate && uploadSize <= MAX_KEPT_UPLOAD;
    SDL_GPUTransferBuffer* transfer = isKept ? GetKeptUploadBuffer((uint32_t)uploadSize) : CreateUploadBuffer((uint32_t)uploadSize);
    uint8_t* mapped = transfer ? (uint8_t*)SDL_MapGPUTransferBuffer(rlGpuState.Device, transfer, isKept) : NULL;

    bool uploaded = false;
    if (mapped)
    {
        CopyPixelsForGpu(mapped, image);
        SDL_UnmapGPUTransferBuffer(rlGpuState.Device, transfer);

        SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(rlGpuState.Device);
        if (commands)
        {
            SDL_GPUTextureTransferInfo source = { 0 };
            source.transfer_buffer = transfer;

            SDL_GPUTextureRegion destination = { 0 };
            destination.texture = texture;
            destination.x = x;
            destination.y = y;
            destination.w = image->Width;
            destination.h = image->Height;
            destination.d = 1;

            SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commands);
            SDL_UploadToGPUTexture(copyPass, &source, &destination, false);
            SDL_EndGPUCopyPass(copyPass);

            // With Direct3D, SDL keeps what it needs for this in a list that it does not lock
            if (hasMipmaps)
            {
                SDL_LockMutex(ResourceLock);
                SDL_GenerateMipmapsForGPUTexture(commands, texture);
                SDL_UnlockMutex(ResourceLock);
            }

            uploaded = SDL_SubmitGPUCommandBuffer(commands);
        }
    }

    if (transfer && !isKept)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, transfer);

    return uploaded;
}

static bool IsUsableImage(const RLImage* image)
{
    return image->Pixels && image->Width > 0 && image->Height > 0 && rlGetPixelFormatSize(image->Format) > 0;
}

SDL_GPUTexture* rlGpuCreateTexture(const RLImage* image, bool hasMipmaps, uint32_t* mipmapCount)
{
    *mipmapCount = 0;
    if (!rlGpuState.Device || !IsUsableImage(image))
        return NULL;

    // Each one is half the size, down to a single pixel
    uint32_t levels = 1;
    for (uint32_t size = SDL_max(image->Width, image->Height); hasMipmaps && size > 1; size /= 2)
        levels++;

    SDL_GPUTextureCreateInfo textureInfo = { 0 };
    textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
    textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    if (levels > 1)
        textureInfo.usage |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;     // The GPU draws the smaller ones
    textureInfo.width = image->Width;
    textureInfo.height = image->Height;
    textureInfo.layer_count_or_depth = 1;
    textureInfo.num_levels = levels;

    SDL_GPUTexture* texture = SDL_CreateGPUTexture(rlGpuState.Device, &textureInfo);
    if (!texture)
        return NULL;

    if (!UploadPixels(texture, image, 0, 0, levels > 1, false))
    {
        SDL_ReleaseGPUTexture(rlGpuState.Device, texture);
        return NULL;
    }

    *mipmapCount = levels;
    return texture;
}

// Draws what was recorded so far to a texture, and starts a new recording that begins with that texture.
// The frame looks the same as without this. Returns NULL on failure, the texture is released with the frame.
static SDL_GPUTexture* FlushFrame(uint32_t* pixelWidth, uint32_t* pixelHeight)
{
    int width = 0, height = 0, widthInPixels = 0, heightInPixels = 0;
    SDL_GetWindowSize(rlGpuState.Window, &width, &height);
    SDL_GetWindowSizeInPixels(rlGpuState.Window, &widthInPixels, &heightInPixels);
    if (width <= 0 || height <= 0 || widthInPixels <= 0 || heightInPixels <= 0)
        return NULL;

    *pixelWidth = (uint32_t)widthInPixels;
    *pixelHeight = (uint32_t)heightInPixels;

    SDL_GPUTexture* frame = CreateTargetTexture(*pixelWidth, *pixelHeight, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, SDL_GPU_SAMPLECOUNT_1);
    SDL_GPUCommandBuffer* commands = frame ? SDL_AcquireGPUCommandBuffer(rlGpuState.Device) : NULL;
    if (!commands)
    {
        if (frame)
            SDL_ReleaseGPUTexture(rlGpuState.Device, frame);
        return NULL;
    }

    if (!rlGpuUploadBatch(commands))
        DropDrawCalls();
    RenderBatch(commands, frame, *pixelWidth, *pixelHeight, (float)width, (float)height, true);
    SDL_SubmitGPUCommandBuffer(commands);
    ResetBatch();

    // What comes later still has to be hidden by what is in front of it
    IsDepthKept = IsWindow3D && DepthTexture;

    const RLGpuTarget target = CurrentTarget;
    const RLGpuDrawState state = State;
    const RLImage image = CurrentImage;
    CurrentImage = (RLImage){ 0 };
    CurrentTarget = (RLGpuTarget){ 0 };
    State = (RLGpuDrawState){ 0 };
    State.Blend = RLBM_REPLACE;

    RLTexture texture = { 0 };
    texture.Texture = frame;
    texture.Bounds.Width = (float)widthInPixels;
    texture.Bounds.Height = (float)heightInPixels;
    texture.Filter = RLTF_NEAREST;

    const RLGpuVertex corners[4] =
    {
        { 0, 0, 0, 0, 0, WHITE, { 0 } },
        { (float)width, 0, 0, 1, 0, WHITE, { 0 } },
        { (float)width, (float)height, 0, 1, 1, WHITE, { 0 } },
        { 0, (float)height, 0, 0, 1, WHITE, { 0 } }
    };
    rlGpuDrawTexturedQuad(&texture, corners, RLGD_NONE);

    CurrentImage = image;
    CurrentTarget = target;
    State = state;

    rlGpuReleaseTexture(frame);
    return frame;
}

static bool IsInBatch(const SDL_GPUTexture* texture)
{
    for (uint32_t i = 0; i < Batch.CallCount; i++)
    {
        if (Batch.Calls[i].Texture == texture)
            return true;
    }

    for (uint32_t i = 0; i < Batch.ShaderCount * RL_MAX_SHADER_TEXTURES; i++)
    {
        if (Batch.Shaders[i / RL_MAX_SHADER_TEXTURES].Textures[i % RL_MAX_SHADER_TEXTURES].Texture == texture)
            return true;
    }
    return false;
}

bool rlGpuUpdateTexture(const RLTexture* texture, const RLImage* image, uint32_t x, uint32_t y)
{
    if (!rlGpuState.Device || !texture->Texture || texture->MipmapCount == 0 || !IsUsableImage(image))
        return false;

    if ((uint64_t)x + image->Width > (uint64_t)texture->Bounds.Width || (uint64_t)y + image->Height > (uint64_t)texture->Bounds.Height)
        return false;

    // The frame is only drawn at its end, and then the old pixels would be gone
    uint32_t width = 0, height = 0;
    if (IsInBatch((SDL_GPUTexture*)texture->Texture) && !FlushFrame(&width, &height))
        return false;

    ForgetReadTexture((SDL_GPUTexture*)texture->Texture);
    return UploadPixels((SDL_GPUTexture*)texture->Texture, image, x, y, texture->MipmapCount > 1, true);
}

// Copies pixels of the GPU to an image, and undoes that the colors were multiplied by the alpha
static void CopyPixelsFromGpu(const RLImage* image, const uint8_t* source, bool isBlueFirst)
{
    uint8_t* destination = (uint8_t*)image->Pixels;
    size_t pixelCount = (size_t)image->Width * image->Height;

    for (size_t i = 0; i < pixelCount; i++, source += 4)
    {
        uint32_t colors[3] = { source[isBlueFirst ? 2 : 0], source[1], source[isBlueFirst ? 0 : 2] };
        uint32_t alpha = image->Format == RLPF_RGBA8 ? source[3] : 255;

        // Most pixels are opaque, and stay the same
        if (alpha == 255)
        {
            destination[0] = (uint8_t)colors[0];
            destination[1] = (uint8_t)colors[1];
            destination[2] = (uint8_t)colors[2];
            destination += 3;
            if (image->Format == RLPF_RGBA8)
                *destination++ = 255;
            continue;
        }

        for (int channel = 0; channel < 3; channel++)
            *destination++ = (uint8_t)(alpha > 0 ? SDL_min((colors[channel] * 255 + alpha / 2) / alpha, 255) : 0);

        if (image->Format == RLPF_RGBA8)
            *destination++ = (uint8_t)alpha;
    }
}

static RLImage ReadPixels(SDL_GPUTexture* texture, SDL_GPUTextureFormat format, uint32_t width, uint32_t height, bool hasAlpha)
{
    const RLImage empty = { 0 };

    bool isBlueFirst = format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    uint64_t size = (uint64_t)width * height * 4;
    if ((!isBlueFirst && format != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM) || size == 0 || size > UINT32_MAX)
        return empty;

    SDL_GPUTransferBufferCreateInfo transferInfo = { 0 };
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transferInfo.size = (uint32_t)size;

    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(rlGpuState.Device, &transferInfo);
    SDL_GPUCommandBuffer* commands = transfer ? SDL_AcquireGPUCommandBuffer(rlGpuState.Device) : NULL;
    SDL_GPUFence* fence = NULL;
    if (commands)
    {
        SDL_GPUTextureRegion source = { 0 };
        source.texture = texture;
        source.w = width;
        source.h = height;
        source.d = 1;

        SDL_GPUTextureTransferInfo destination = { 0 };
        destination.transfer_buffer = transfer;

        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commands);
        SDL_DownloadFromGPUTexture(copyPass, &source, &destination);
        SDL_EndGPUCopyPass(copyPass);
        fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    }

    RLImage image = empty;
    if (fence && SDL_WaitForGPUFences(rlGpuState.Device, true, &fence, 1))
    {
        const uint8_t* mapped = (const uint8_t*)SDL_MapGPUTransferBuffer(rlGpuState.Device, transfer, false);
        if (mapped)
        {
            image = rlNewImage(width, height, hasAlpha, BLANK);
            if (image.Pixels)
                CopyPixelsFromGpu(&image, mapped, isBlueFirst);
            SDL_UnmapGPUTransferBuffer(rlGpuState.Device, transfer);
        }
    }

    if (fence)
        SDL_ReleaseGPUFence(rlGpuState.Device, fence);
    if (transfer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, transfer);
    return image;
}

RLImage rlGpuReadTexture(const RLTexture* texture)
{
    const RLImage empty = { 0 };
    if (!rlGpuState.Device || !texture->Texture)
        return empty;

    // What was drawn to a render target this frame has not reached the GPU yet
    bool isRenderTarget = texture->MipmapCount == 0;
    uint32_t width = 0, height = 0;
    if (isRenderTarget && Batch.PassCount > 0 && !FlushFrame(&width, &height))
        return empty;

    SDL_GPUTextureFormat format = isRenderTarget ? rlGpuState.TargetFormat : SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    return ReadPixels((SDL_GPUTexture*)texture->Texture, format, (uint32_t)texture->Bounds.Width, (uint32_t)texture->Bounds.Height, true);
}

RLImage rlGpuReadWindow(void)
{
    const RLImage empty = { 0 };
    if (!rlGpuState.Device)
        return empty;

    uint32_t width = 0, height = 0;
    SDL_GPUTexture* frame = FlushFrame(&width, &height);
    return frame ? ReadPixels(frame, rlGpuState.TargetFormat, width, height, false) : empty;
}

void rlGpuReleaseTexture(SDL_GPUTexture* texture)
{
    if (!rlGpuState.Device || !texture)
        return;

    // Only the main thread can do this right away, for other threads it happens when the texture is released
    if (SDL_IsMainThread())
    {
        SDL_LockMutex(ResourceLock);
        ForgetTexture(texture);
        SDL_UnlockMutex(ResourceLock);
    }

    AddPendingRelease((RLGpuPendingRelease){ texture, NULL, NULL });
}

static void ReleaseBuffer(SDL_GPUBuffer* buffer)
{
    if (buffer)
        AddPendingRelease((RLGpuPendingRelease){ NULL, buffer, NULL });
}

static bool UploadToBuffer(SDL_GPUBuffer* buffer, const void* data, uint32_t size, uint32_t offset)
{
    SDL_GPUTransferBufferCreateInfo transferInfo = { 0 };
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferInfo.size = size;

    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(rlGpuState.Device, &transferInfo);
    void* mapped = transfer ? SDL_MapGPUTransferBuffer(rlGpuState.Device, transfer, false) : NULL;

    bool uploaded = false;
    if (mapped)
    {
        SDL_memcpy(mapped, data, size);
        SDL_UnmapGPUTransferBuffer(rlGpuState.Device, transfer);

        SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(rlGpuState.Device);
        if (commands)
        {
            SDL_GPUTransferBufferLocation source = { transfer, 0 };
            SDL_GPUBufferRegion destination = { buffer, offset, size };
            SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commands);
            SDL_UploadToGPUBuffer(copyPass, &source, &destination, false);
            SDL_EndGPUCopyPass(copyPass);
            uploaded = SDL_SubmitGPUCommandBuffer(commands);
        }
    }

    if (transfer)
        SDL_ReleaseGPUTransferBuffer(rlGpuState.Device, transfer);
    return uploaded;
}

RLGpuMesh* rlGpuCreateMesh(const RLMeshData* data)
{
    uint64_t vertexSize = (uint64_t)data->VertexCount * sizeof(RLVertex);
    uint64_t indexSize = (uint64_t)data->IndexCount * sizeof(uint32_t);
    if (!rlGpuState.Device || vertexSize == 0 || indexSize == 0 || vertexSize > UINT32_MAX || indexSize > UINT32_MAX)
        return NULL;

    RLGpuMesh* mesh = (RLGpuMesh*)SDL_calloc(1, sizeof(RLGpuMesh));
    if (!mesh)
        return NULL;

    uint32_t unused = 0;
    mesh->VertexCount = data->VertexCount;
    mesh->IndexCount = data->IndexCount;
    if (!EnsureBuffer(&mesh->Vertices, &unused, (uint32_t)vertexSize, SDL_GPU_BUFFERUSAGE_VERTEX)
        || !EnsureBuffer(&mesh->Indices, &unused, (uint32_t)indexSize, SDL_GPU_BUFFERUSAGE_INDEX)
        || !UploadToBuffer(mesh->Vertices, data->Vertices, (uint32_t)vertexSize, 0)
        || !UploadToBuffer(mesh->Indices, data->Indices, (uint32_t)indexSize, 0))
    {
        rlGpuDestroyMesh(mesh);
        return NULL;
    }

    if (data->Bones)
    {
        for (uint32_t i = 0; i < data->VertexCount * 4; i++)
            mesh->BoneCount = SDL_max(mesh->BoneCount, data->Bones[i / 4].Bones[i % 4] + 1u);

        unused = 0;
        uint32_t boneSize = data->VertexCount * (uint32_t)sizeof(RLVertexBones);    // Smaller than the vertices
        if (!EnsureBuffer(&mesh->Bones, &unused, boneSize, SDL_GPU_BUFFERUSAGE_VERTEX) || !UploadToBuffer(mesh->Bones, data->Bones, boneSize, 0))
        {
            rlGpuDestroyMesh(mesh);
            return NULL;
        }
    }

    return mesh;
}

void rlGpuDestroyMesh(RLGpuMesh* mesh)
{
    // After rlShutdown the device is gone, and the buffers with it
    if (mesh && rlGpuState.Device)
    {
        ReleaseBuffer(mesh->Vertices);
        ReleaseBuffer(mesh->Indices);
        ReleaseBuffer(mesh->Bones);
    }
    SDL_free(mesh);
}

bool rlGpuUpdateMesh(const RLGpuMesh* mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex)
{
    if (!rlGpuState.Device || vertexCount == 0 || firstVertex > mesh->VertexCount || vertexCount > mesh->VertexCount - firstVertex)
        return false;

    // The frame is only drawn at its end, and then the old vertices would be gone
    for (uint32_t i = 0; i < Batch.CallCount; i++)
    {
        uint32_t width = 0, height = 0;
        if (Batch.Calls[i].MeshVertices == mesh->Vertices && !FlushFrame(&width, &height))
            return false;
    }

    return UploadToBuffer(mesh->Vertices, vertices, vertexCount * (uint32_t)sizeof(RLVertex), firstVertex * (uint32_t)sizeof(RLVertex));
}

static void* CopyItems(const void* items, size_t size)
{
    void* copy = SDL_malloc(size > 0 ? size : 1);
    if (copy && size > 0)
        SDL_memcpy(copy, items, size);
    return copy;
}

static bool CreateShaderStages(RLGpuShader* shader, const RLShaderData* data)
{
    static const char* const names[RLSS_MAX] = { "RLBatchEntry", "RLMeshEntry", "RLBoneMeshEntry", "RLPixelEntry" };

    SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(rlGpuState.Device);
    RLShaderFormat format = formats & SDL_GPU_SHADERFORMAT_DXIL ? RLSF_DXIL : formats & SDL_GPU_SHADERFORMAT_SPIRV ? RLSF_SPIRV : RLSF_MSL;
    static const SDL_GPUShaderFormat sdlFormats[RLSF_MAX] = { SDL_GPU_SHADERFORMAT_DXIL, SDL_GPU_SHADERFORMAT_SPIRV, SDL_GPU_SHADERFORMAT_MSL };

    for (int i = 0; i < RLSS_MAX; i++)
    {
        const RLShaderCode* code = &data->Codes[format][i];
        if (!code->Code || code->Size == 0)
            return SDL_SetError("it was not compiled for %s", SDL_GetGPUDeviceDriver(rlGpuState.Device));

        bool isPixel = i == RLSS_PIXEL;
        SDL_GPUShaderCreateInfo info = { 0 };
        info.stage = isPixel ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX;
        info.format = sdlFormats[format];
        info.code = (const Uint8*)code->Code;
        info.code_size = code->Size;
        info.entrypoint = names[i];
        info.num_uniform_buffers = shader->ValuesSize > 0 ? 2 : 1;
        info.num_samplers = isPixel ? 1 + shader->TextureSlots : 0;
        info.num_storage_buffers = i == RLSS_BONE_MESH ? 1 : 0;

        shader->Stages[i] = SDL_CreateGPUShader(rlGpuState.Device, &info);
        if (!shader->Stages[i])
            return false;
    }

    // Direct3D only looks at the code now. It is better to know here than when something is drawn.
    SDL_LockMutex(ResourceLock);
    SDL_GPUSampleCount sampleCount = WindowSampleCount;
    SDL_UnlockMutex(ResourceLock);
    return GetPipeline(shader, RLBM_ALPHA, sampleCount, DEPTH_NONE, SDL_GPU_CULLMODE_NONE, true, false, DRAW_BATCH) != NULL;
}

RLGpuShader* rlGpuCreateShader(const RLShaderData* data)
{
    if (!rlGpuState.Device)
        return NULL;

    RLGpuShader* shader = (RLGpuShader*)SDL_calloc(1, sizeof(RLGpuShader));
    if (!shader)
        return NULL;

    shader->Pipelines = (RLGpuPipelines*)SDL_calloc(1, sizeof(RLGpuPipelines));
    shader->Values = (RLShaderValue*)CopyItems(data->Values, data->ValueCount * sizeof(RLShaderValue));
    shader->ValueCount = data->ValueCount;
    shader->ValueData = (uint8_t*)SDL_calloc(1, data->ValuesSize + 1);
    shader->ValuesSize = data->ValuesSize;
    shader->Textures = (RLShaderTexture*)CopyItems(data->Textures, data->TextureCount * sizeof(RLShaderTexture));
    shader->TextureCount = data->TextureCount;
    for (uint32_t i = 0; i < data->TextureCount; i++)
        shader->TextureSlots = SDL_max(shader->TextureSlots, data->Textures[i].Number);

    if (!shader->Pipelines || !shader->Values || !shader->ValueData || !shader->Textures)
    {
        FreeShader(shader);
        return NULL;
    }

    if (!CreateShaderStages(shader, data))
    {
        RL_LOG_WARNING("SHADER: Could not create a shader: %s", SDL_GetError());
        ReleaseShaderStages(shader);
        FreeShader(shader);
        return NULL;
    }

    SDL_LockMutex(ResourceLock);
    shader->Next = FirstShader;
    FirstShader = shader;
    SDL_UnlockMutex(ResourceLock);
    return shader;
}

void rlGpuDestroyShader(RLGpuShader* shader)
{
    if (!shader)
        return;

    SDL_LockMutex(ResourceLock);
    RLGpuShader** link = &FirstShader;
    while (*link && *link != shader)
        link = &(*link)->Next;
    if (*link)
        *link = shader->Next;
    SDL_UnlockMutex(ResourceLock);

    if (State.Shader == shader)
        State.Shader = NULL;
    if (WindowState.Shader == shader)
        WindowState.Shader = NULL;
    if (StateBeforeImage.Shader == shader)
        StateBeforeImage.Shader = NULL;

    // After rlShutdown there is nothing left to wait for
    if (!shader->Stages[RLSS_PIXEL])
        FreeShader(shader);
    else
        AddPendingRelease((RLGpuPendingRelease){ NULL, NULL, shader });
}

void rlGpuSetShaderTexture(RLGpuShader* shader, uint32_t number, const RLTexture* texture)
{
    // The same as in GetDrawCall
    RLGpuShaderTexture* slot = &shader->TextureData[number - 1];
    slot->Texture = (SDL_GPUTexture*)texture->Texture;
    slot->Filter = texture->Filter == RLTF_NEAREST ? RLTF_NEAREST : RLTF_LINEAR;
    slot->Wrap = texture->Wrap == RLTW_REPEAT || texture->Wrap == RLTW_MIRROR ? texture->Wrap : RLTW_CLAMP;
}
