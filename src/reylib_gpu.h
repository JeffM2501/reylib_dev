#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "SDL3/SDL.h"

#include "reylib_colors.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"
#include "reylib_lights.h"
#include "reylib_meshes.h"
#include "reylib_render.h"
#include "reylib_shaders.h"
#include "reylib_textures.h"

// Internal SDL_GPU layer: owns the device and the batch, for 2D and 3D.
// Drawing only records triangles; they are sent to the GPU by rlGpuPresent.
//
// Everything is for the main thread, except what says that it is for any thread.

typedef struct RLGpuVertex
{
    float X, Y, Z;              // Z is only used in 3D
    float U, V;
    RLColor Color;

    // The part of the texture that can be seen: smallest U and V, largest U and V. Set by rlGpuDrawTexturedQuad.
    float TextureArea[4];
}RLGpuVertex;

typedef struct RLGpuState
{
    SDL_GPUDevice* Device;
    SDL_Window* Window;
    SDL_GPUTextureFormat TargetFormat;
    SDL_GPUTextureFormat DepthFormat;
}RLGpuState;
extern RLGpuState rlGpuState;

bool rlGpuInit(SDL_Window* window, bool vsync, bool antialiasing);
void rlGpuShutdown(void);

// Writes to the log what the device is and how it is used
void rlGpuLogDevice(void);

// Stays on if the system can only present with vsync
void rlGpuSetVsync(bool enabled);
bool rlGpuHasVsync(void);

// Clears the current target. For the window this is also the color that following frames start with.
void rlGpuClear(RLColor color);

// A texture to draw to, with another texture for the samples if there are several per pixel
typedef struct RLGpuTarget
{
    SDL_GPUTexture* Texture;
    SDL_GPUTexture* Multisample;
    SDL_GPUTexture* Depth;      // Created with the first 3D camera
    SDL_GPUSampleCount SampleCount;
    uint32_t Width;
    uint32_t Height;
}RLGpuTarget;

SDL_GPUSampleCount rlGpuGetWindowSampleCount(void);

// Uses fewer samples if the GPU does not support that many. Returns NULL on failure.
RLGpuTarget* rlGpuCreateTarget(uint32_t width, uint32_t height, SDL_GPUSampleCount sampleCount);

// Safe to call for a target that was used this frame
void rlGpuDestroyTarget(RLGpuTarget* target);

// These apply to everything recorded from now on, until the frame ends

// NULL is the window. Targets begin without transform, blend mode and scissor, those of the window come back after it.
void rlGpuSetTarget(RLGpuTarget* target);
void rlGpuSetBlendMode(RLBlendMode mode);

// Draws to an image in CPU memory until it is turned off with NULL, or until there is another target. This also works without a device.
// Begins without transform, blend mode and scissor, those from before come back after it. 3D and shaders do nothing.
void rlGpuSetImage(const RLImage* image);

// For functions of the library that draw to an image of their own. Everything is as before afterwards, also another image.
void rlGpuBeginOwnImage(const RLImage* image);
void rlGpuEndOwnImage(void);

// In coordinates of the target, the transform does not apply. NULL turns it off.
void rlGpuSetScissor(const RLRectangle2F* scissor);

// NULL turns it off
void rlGpuSetTransform(const RLMatrix* transform);
const RLMatrix* rlGpuGetTransform(void);

// How much larger the transform makes things, 1 without one. In 3D it is the size of one unit right in front of the camera.
float rlGpuGetTransformScale(void);

// A 3D camera
typedef struct RLGpuView
{
    RLMatrix View;              // From the world to the camera, which looks along -Z. It only moves and turns.
    RLMatrix ViewProjection;
    float NearPlane;
    float UnitsPerPixel;        // The height of a pixel in the world, in window coordinates. With perspective this is at a distance of 1.
    bool IsOrthographic;
}RLGpuView;

// Everything is in the world of the view until it is turned off with NULL, and hides what is behind it. Also turns off the transform.
void rlGpuSetView(const RLGpuView* view);

// NULL without one
const RLGpuView* rlGpuGetView(void);

// Forgets how far away everything is that was drawn so far
void rlGpuClearDepth(void);

// Of the current target, in the coordinates that are used for drawing
RLVector2F rlGpuGetTargetSize(void);

// Records triangles in window coordinates, or in those of the transform if there is one. A NULL texture draws the plain vertex colors.
void rlGpuDrawTriangles(const RLTexture* texture, const RLGpuVertex* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount);

typedef enum RLGpuDrawFlags
{
    RLGD_NONE = 0,
    RLGD_SOLID = 1,         // The back is never visible. From the front, the corners of the triangles go counter-clockwise.
    RLGD_IN_WORLD = 2       // The transform was already applied
}RLGpuDrawFlags;

// Does nothing without a view
void rlGpuDrawTriangles3D(const RLGpuVertex* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, uint32_t flags);

// A mesh in GPU memory
typedef struct RLGpuMesh
{
    SDL_GPUBuffer* Vertices;    // RLVertex
    SDL_GPUBuffer* Indices;     // 32 bit
    SDL_GPUBuffer* Bones;       // RLVertexBones, NULL if it does not bend
    uint32_t VertexCount;
    uint32_t IndexCount;
    uint32_t BoneCount;         // How many bones it needs at least
}RLGpuMesh;

// Returns NULL on failure. The data has to be complete. For any thread.
RLGpuMesh* rlGpuCreateMesh(const RLMeshData* data);

// Safe to call for a mesh that was drawn this frame. For any thread.
void rlGpuDestroyMesh(RLGpuMesh* mesh);

// What was already drawn with the mesh this frame keeps its old vertices
bool rlGpuUpdateMesh(const RLGpuMesh* mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex);

// What the shader needs to know, in the same order. See reylib_2d.hlsl for what the last number of each means.
typedef struct RLGpuLight
{
    float Position[4];
    float Direction[4];
    float Color[4];
}RLGpuLight;

typedef struct RLGpuLights
{
    float Viewer[4];            // Filled in when something is drawn
    float Ambient[4];
    RLGpuLight Lights[RL_MAX_LIGHTS];
}RLGpuLights;

// For the meshes that are drawn from now on. NULL shows them in their plain colors.
void rlGpuSetLights(const RLGpuLights* lights);

// Moves the vertices of a mesh. The rows of the matrix, without the last one that is always 0 0 0 1.
typedef struct RLGpuBone
{
    float Rows[3][4];
}RLGpuBone;

// Room for bones, to be filled in right away. They can be used until the frame ends. Returns NULL without memory.
RLGpuBone* rlGpuAddBones(uint32_t count, uint32_t* first);

typedef struct RLGpuBoneRange
{
    uint32_t First;
    uint32_t Count;
    uint32_t Stride;            // From the bones of one instance to those of the next
}RLGpuBoneRange;

// Once for every transform, those come before the one that is set. Does nothing without a view.
// Without bones, or with fewer than the mesh needs, it does not bend.
void rlGpuDrawMesh(const RLGpuMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count, const RLGpuBoneRange* bones);

// Meshes to draw later. Any thread can use these, but only one at a time for each list. Only drawing it is for the main thread.
typedef struct RLGpuMeshList RLGpuMeshList;

// Returns NULL without memory
RLGpuMeshList* rlGpuCreateMeshList(void);
void rlGpuDestroyMeshList(RLGpuMeshList* list);
void rlGpuClearMeshList(RLGpuMeshList* list);

// The same as rlGpuAddBones and rlGpuDrawMesh, for a list
RLGpuBone* rlGpuAddMeshListBones(RLGpuMeshList* list, uint32_t count, uint32_t* first);
void rlGpuAddToMeshList(RLGpuMeshList* list, const RLGpuMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count, const RLGpuBoneRange* bones);

// Draws what is in the list as if rlGpuDrawMesh was called now. The list stays as it is.
void rlGpuDrawMeshList(const RLGpuMeshList* list);

// A texture of a custom shader, as the GPU needs it
typedef struct RLGpuShaderTexture
{
    SDL_GPUTexture* Texture;    // NULL is white
    RLTextureFilter Filter;
    RLTextureWrap Wrap;
}RLGpuShaderTexture;

// A custom shader
typedef struct RLGpuShader
{
    SDL_GPUShader* Stages[RLSS_MAX];            // All NULL after rlGpuShutdown
    struct RLGpuPipelines* Pipelines;           // Created when they are first used

    RLShaderValue* Values;
    uint32_t ValueCount;
    uint32_t ValuesSize;
    uint8_t* ValueData;                         // For what is drawn from now on

    RLShaderTexture* Textures;
    uint32_t TextureCount;
    uint32_t TextureSlots;                      // The largest number of a texture
    RLGpuShaderTexture TextureData[RL_MAX_SHADER_TEXTURES];     // The first has the number 1

    struct RLGpuShader* Next;                   // All shaders are in one list
}RLGpuShader;

// Returns NULL on failure. The values and textures in the data have to be valid. For any thread.
RLGpuShader* rlGpuCreateShader(const RLShaderData* data);

// Safe to call for a shader that was used this frame
void rlGpuDestroyShader(RLGpuShader* shader);

// Applies to everything recorded from now on, until the frame ends. NULL is without.
void rlGpuSetShader(RLGpuShader* shader);

void rlGpuSetShaderTexture(RLGpuShader* shader, uint32_t number, const RLTexture* texture);

// Records a quad without a texture, corners in order around the edge
void rlGpuDrawQuad(const RLGpuVertex corners[4]);

// The same with a texture. What is next to the quad in the texture never shows at its edges.
// Flags are from RLGpuDrawFlags.
void rlGpuDrawTexturedQuad(const RLTexture* texture, const RLGpuVertex corners[4], uint32_t flags);

// Draws everything that was recorded. Target takes the place of the window, NULL leaves out what is drawn there. Its size is given in pixels and in window coordinates,
// which are not the same on displays with a high pixel density.
// Upload must come first, and outside of any other pass.
bool rlGpuUploadBatch(SDL_GPUCommandBuffer* commands);
void rlGpuRenderBatch(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target, uint32_t pixelWidth, uint32_t pixelHeight, float width, float height);

// Renders the recorded batch to the window and starts a new one
void rlGpuPresent(void);

// Returns NULL on failure. mipmapCount gets the number of sizes it has, with the texture itself. For any thread.
SDL_GPUTexture* rlGpuCreateTexture(const RLImage* image, bool hasMipmaps, uint32_t* mipmapCount);

// What was already drawn with the texture this frame keeps its old pixels
bool rlGpuUpdateTexture(const RLTexture* texture, const RLImage* image, uint32_t x, uint32_t y);

// Both wait for the GPU, and return an image without pixels on failure
RLImage rlGpuReadTexture(const RLTexture* texture);
RLImage rlGpuReadWindow(void);

// Safe to call for a texture that was drawn this frame, it is released after the frame is sent. For any thread.
void rlGpuReleaseTexture(SDL_GPUTexture* texture);
