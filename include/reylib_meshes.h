#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"
#include "reylib_textures.h"

// Meshes are shapes made of triangles that stay in GPU memory, so they are much faster to draw than the shapes in reylib_shapes_3d.h.
// They only draw between rlBeginCamera3D and rlEndCamera3D, see reylib_camera.h.
//
// First make or load the data, then a mesh from it, the same as with images and textures:
//
//     RLMeshData data = rlNewMeshDataSphere(1, 16, 32);
//     RLMesh ball = rlLoadMeshFromData(data);
//     rlDestroyMeshData(data);

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    typedef struct RLVertex
    {
        RLPoint3F Position;
        RLVector3F Normal;      // Points straight away from the surface, with a length of 1. For light.
        RLVector2F TexCoord;    // The place in the texture. 0, 0 is the upper left corner and 1, 1 the lower right one.
        RLColor Color;          // Multiplied with the color of the material, WHITE changes nothing
    }RLVertex;

    // The bones that move a vertex, and how much. For meshes that bend, see reylib_animation.h.
    typedef struct RLVertexBones
    {
        uint16_t Bones[4];      // Positions in the bones of the RLSkin that the mesh is drawn with
        float Weights[4];       // Together they have to be 1. Those that are not used are 0.
    }RLVertexBones;

    // A mesh in CPU memory. Every 3 indices are a triangle, they say which vertices it uses.
    // From the front, the corners of a triangle go counter-clockwise.
    // All arrays have to come from rlMemAlloc, rlDestroyMeshData frees them. Vertices is NULL in data that failed to load.
    typedef struct RLMeshData
    {
        RLVertex* Vertices;
        uint32_t* Indices;      // NULL if every 3 vertices are a triangle
        RLVertexBones* Bones;   // One for each vertex, or NULL if it does not bend

        uint32_t VertexCount;
        uint32_t IndexCount;
    }RLMeshData;

    // With everything set to 0, to fill it in. Without indices if their count is 0.
    RL_API RLMeshData rlNewMeshData(uint32_t vertexCount, uint32_t indexCount);
    RL_API void rlDestroyMeshData(RLMeshData data);

    // The smallest box that everything fits in
    RL_API RLBoundingBox rlGetMeshDataBounds(RLMeshData data);

    // Sets the normals from the triangles. Where triangles share a vertex the surface becomes smooth, otherwise it has hard edges.
    RL_API void rlCalculateMeshDataNormals(RLMeshData data);

    // Ready-made meshes. Unless it says something else the middle is at 0, 0, 0.
    // Slices go around the Y axis, rings are the rows from the top to the bottom.

    // The whole texture is on every side
    RL_API RLMeshData rlNewMeshDataCube(RLVector3F size);

    // Level like the ground, and only visible from above. The size is along X and Z, and squares is their number in each direction.
    RL_API RLMeshData rlNewMeshDataPlane(RLVector2F size, uint32_t squaresX, uint32_t squaresZ);

    // The texture goes around once, like a map of the world
    RL_API RLMeshData rlNewMeshDataSphere(float radius, uint32_t rings, uint32_t slices);

    // Stands on 0, 0, 0. With a radius of 0 at one end it is a cone.
    RL_API RLMeshData rlNewMeshDataCylinder(float bottomRadius, float topRadius, float height, uint32_t slices);

    // A ring that lies on its side. The radius is to the middle of the tube.
    RL_API RLMeshData rlNewMeshDataTorus(float radius, float tubeRadius, uint32_t tubeSides, uint32_t slices);

    // A landscape with one vertex for each pixel. Black is at 0 and white at the height of the size, the texture covers all of it.
    // The image needs at least 2 pixels in both directions, and the upper edge is far away.
    RL_API RLMeshData rlNewMeshDataHeightmap(RLImage image, RLVector3F size);

    typedef struct RLMesh
    {
        void* Mesh;             // NULL if it could not be created
        RLBoundingBox Bounds;
        uint32_t VertexCount;
        uint32_t IndexCount;
    }RLMesh;

    // The data is not needed afterwards. Loading and destroying works in any thread. To draw from other threads, see reylib_mesh_lists.h.
    RL_API RLMesh rlLoadMeshFromData(RLMeshData data);
    RL_API void rlDestroyMesh(RLMesh mesh);

    // Replaces some of the vertices, for example for water or a flag. Returns false on failure. The Bounds do not change with it.
    RL_API bool rlUpdateMesh(const RLMesh* mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex);

    // What the surface of a mesh looks like. For light, see reylib_lights.h.
    typedef struct RLMaterial
    {
        RLTexture Texture;      // Plain white if there is none
        RLColor Color;

        // Only with light
        RLColor Emission;       // Light that comes from the surface itself, also in the dark. The alpha is not used.
        float Shininess;        // From 0 to 1. Rough things have no highlight, on shiny ones it is small and bright.

        bool IsTwoSided;        // Also shows the back of triangles, for leaves, fences and cloth
    }RLMaterial;

    // White, without a texture
#define RLMaterialDefault  CLITERAL(RLMaterial){ { 0 }, { 255, 255, 255, 255 }, { 0, 0, 0, 0 }, 0, false }

    // The transform places it in the world, for example rlMatrixTranslate or rlMatrixCompose. NULL is the middle of the world.
    // rlBeginTransform3D also works, and is applied after it. Without a material it is RLMaterialDefault.
    RL_API void rlDrawMesh(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform);

    // The same mesh in many places. This is one draw call, so there can be thousands, like trees, grass or stones.
    // rlDrawMesh also does this if the same mesh and texture are drawn several times in a row.
    RL_API void rlDrawMeshInstanced(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count);

#if defined(__cplusplus)
}

static inline bool rlUpdateMesh(const RLMesh& mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex) { return rlUpdateMesh(&mesh, vertices, vertexCount, firstVertex); }
static inline void rlDrawMesh(const RLMesh& mesh, const RLMaterial& material, const RLMatrix& transform) { rlDrawMesh(&mesh, &material, &transform); }
static inline void rlDrawMeshInstanced(const RLMesh& mesh, const RLMaterial& material, const RLMatrix* transforms, uint32_t count) { rlDrawMeshInstanced(&mesh, &material, transforms, count); }
#endif
