#include "reylib_meshes.h"
#include "reylib_gpu.h"
#include "reylib_math.h"
#include "reylib_memory.h"

//----------------------------------------------------------------------------------
// Mesh data
//----------------------------------------------------------------------------------

RLMeshData rlNewMeshData(uint32_t vertexCount, uint32_t indexCount)
{
    RLMeshData data = { 0 };
    // The largest that fits in a buffer on the GPU
    if (vertexCount == 0 || (uint64_t)vertexCount * sizeof(RLVertex) > UINT32_MAX || (uint64_t)indexCount * sizeof(uint32_t) > UINT32_MAX)
        return data;

    data.Vertices = (RLVertex*)rlMemAlloc(vertexCount * sizeof(RLVertex));
    data.Indices = indexCount > 0 ? (uint32_t*)rlMemAlloc(indexCount * sizeof(uint32_t)) : NULL;
    if (!data.Vertices || (indexCount > 0 && !data.Indices))
    {
        rlDestroyMeshData(data);
        return (RLMeshData){ 0 };
    }

    SDL_memset(data.Vertices, 0, vertexCount * sizeof(RLVertex));
    if (indexCount > 0)
        SDL_memset(data.Indices, 0, indexCount * sizeof(uint32_t));

    data.VertexCount = vertexCount;
    data.IndexCount = indexCount;
    return data;
}

void rlDestroyMeshData(RLMeshData data)
{
    rlMemFree(data.Vertices);
    rlMemFree(data.Indices);
    rlMemFree(data.Bones);
}

RLBoundingBox rlGetMeshDataBounds(RLMeshData data)
{
    RLBoundingBox bounds = { { 0, 0, 0 }, { 0, 0, 0 } };
    for (uint32_t i = 0; data.Vertices && i < data.VertexCount; i++)
    {
        RLPoint3F position = data.Vertices[i].Position;
        bounds.Min = i == 0 ? position : rlVector3FMin(bounds.Min, position);
        bounds.Max = i == 0 ? position : rlVector3FMax(bounds.Max, position);
    }
    return bounds;
}

void rlCalculateMeshDataNormals(RLMeshData data)
{
    if (!data.Vertices)
        return;

    for (uint32_t i = 0; i < data.VertexCount; i++)
        data.Vertices[i].Normal = RLVector3FZeros;

    uint32_t count = data.Indices ? data.IndexCount : data.VertexCount;
    for (uint32_t i = 0; i + 2 < count; i += 3)
    {
        uint32_t corners[3];
        bool isInside = true;
        for (int k = 0; k < 3; k++)
        {
            corners[k] = data.Indices ? data.Indices[i + k] : i + k;
            isInside = isInside && corners[k] < data.VertexCount;
        }
        if (!isInside)
            continue;

        // The length is the size of the triangle, so that large ones count more
        RLPoint3F a = data.Vertices[corners[0]].Position;
        RLVector3F cross = rlVector3FCross(rlVector3FSubtract(data.Vertices[corners[1]].Position, a), rlVector3FSubtract(data.Vertices[corners[2]].Position, a));
        for (int k = 0; k < 3; k++)
            data.Vertices[corners[k]].Normal = rlVector3FAdd(data.Vertices[corners[k]].Normal, cross);
    }

    for (uint32_t i = 0; i < data.VertexCount; i++)
        data.Vertices[i].Normal = rlVector3FNormalize(data.Vertices[i].Normal);
}

//----------------------------------------------------------------------------------
// Ready-made meshes, all of them are made of bent grids
//----------------------------------------------------------------------------------

#define MAX_GRID_SIZE 4096

// Seen from outside, rows go down and columns to the right
typedef struct Grid
{
    uint32_t Rows;
    uint32_t Columns;
}Grid;

static uint32_t LimitCount(uint32_t count, uint32_t smallest)
{
    return count < smallest ? smallest : count > MAX_GRID_SIZE ? MAX_GRID_SIZE : count;
}

static uint32_t GetGridVertexCount(Grid grid)
{
    return (grid.Rows + 1) * (grid.Columns + 1);
}

static RLMeshData NewGridData(Grid grid, uint32_t gridCount)
{
    return rlNewMeshData(GetGridVertexCount(grid) * gridCount, grid.Rows * grid.Columns * 6 * gridCount);
}

// The indices of one of several grids that all have the same size
static void SetGridIndices(RLMeshData* data, Grid grid, uint32_t gridIndex)
{
    uint32_t* index = data->Indices + (size_t)gridIndex * grid.Rows * grid.Columns * 6;
    uint32_t firstVertex = gridIndex * GetGridVertexCount(grid);

    for (uint32_t row = 0; row < grid.Rows; row++)
    {
        for (uint32_t column = 0; column < grid.Columns; column++)
        {
            uint32_t topLeft = firstVertex + row * (grid.Columns + 1) + column;
            uint32_t bottomLeft = topLeft + grid.Columns + 1;
            const uint32_t quad[6] = { topLeft, bottomLeft, bottomLeft + 1, topLeft, bottomLeft + 1, topLeft + 1 };
            for (int i = 0; i < 6; i++)
                *index++ = quad[i];
        }
    }
}

static RLVertex MakeVertex(RLPoint3F position, RLVector3F normal, float u, float v)
{
    RLVertex vertex = { position, normal, { u, v }, WHITE };
    return vertex;
}

RLMeshData rlNewMeshDataCube(RLVector3F size)
{
    static const RLVector3F normals[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    static const RLVector3F rights[6] = { { 0, 0, -1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 } };

    const Grid side = { 1, 1 };
    RLMeshData data = NewGridData(side, 6);
    if (!data.Vertices)
        return data;

    RLVector3F half = { fabsf(size.X) / 2, fabsf(size.Y) / 2, fabsf(size.Z) / 2 };
    for (uint32_t i = 0; i < 6; i++)
    {
        RLVector3F up = rlVector3FCross(normals[i], rights[i]);
        for (uint32_t corner = 0; corner < 4; corner++)
        {
            float u = (float)(corner % 2), v = (float)(corner / 2);
            RLVector3F position = rlVector3FAdd(normals[i], rlVector3FAdd(rlVector3FScale(rights[i], u * 2 - 1), rlVector3FScale(up, 1 - v * 2)));
            data.Vertices[i * 4 + corner] = MakeVertex(rlVector3FMultiply(position, half), normals[i], u, v);
        }
        SetGridIndices(&data, side, i);
    }
    return data;
}

RLMeshData rlNewMeshDataPlane(RLVector2F size, uint32_t squaresX, uint32_t squaresZ)
{
    const Grid grid = { LimitCount(squaresZ, 1), LimitCount(squaresX, 1) };
    RLMeshData data = NewGridData(grid, 1);
    if (!data.Vertices)
        return data;

    for (uint32_t i = 0; i < data.VertexCount; i++)
    {
        float u = (float)(i % (grid.Columns + 1)) / grid.Columns;
        float v = (float)(i / (grid.Columns + 1)) / grid.Rows;
        RLPoint3F position = { (u - 0.5f) * fabsf(size.X), 0, (v - 0.5f) * fabsf(size.Y) };
        data.Vertices[i] = MakeVertex(position, RLVector3FUnitY, u, v);
    }
    SetGridIndices(&data, grid, 0);
    return data;
}

// The direction of a column that goes around the Y axis. It begins towards +Z, and the last one is exactly the first.
static RLVector3F GetSliceDirection(uint32_t slice, uint32_t slices)
{
    float angle = slice == slices ? 0 : slice * 2 * RL_PI / slices;
    RLVector3F direction = { sinf(angle), 0, cosf(angle) };
    return direction;
}

RLMeshData rlNewMeshDataSphere(float radius, uint32_t rings, uint32_t slices)
{
    const Grid grid = { LimitCount(rings, 2), LimitCount(slices, 3) };
    RLMeshData data = NewGridData(grid, 1);
    if (!data.Vertices)
        return data;

    for (uint32_t i = 0; i < data.VertexCount; i++)
    {
        uint32_t row = i / (grid.Columns + 1), slice = i % (grid.Columns + 1);
        float angle = row * RL_PI / grid.Rows;
        float out = row == 0 || row == grid.Rows ? 0 : sinf(angle);

        RLVector3F normal = rlVector3FScale(GetSliceDirection(slice, grid.Columns), out);
        normal.Y = cosf(angle);
        data.Vertices[i] = MakeVertex(rlVector3FScale(normal, fabsf(radius)), normal, (float)slice / grid.Columns, (float)row / grid.Rows);
    }
    SetGridIndices(&data, grid, 0);
    return data;
}

RLMeshData rlNewMeshDataCylinder(float bottomRadius, float topRadius, float height, uint32_t slices)
{
    bottomRadius = fabsf(bottomRadius);
    topRadius = fabsf(topRadius);
    height = fabsf(height);

    // The top, the side and the bottom, each with an upper and a lower row
    const Grid grid = { 1, LimitCount(slices, 3) };
    const float radii[3][2] = { { 0, topRadius }, { topRadius, bottomRadius }, { bottomRadius, 0 } };
    const float heights[3][2] = { { height, height }, { height, 0 }, { 0, 0 } };

    RLMeshData data = NewGridData(grid, 3);
    if (!data.Vertices)
        return data;

    RLVertex* vertex = data.Vertices;
    for (uint32_t part = 0; part < 3; part++)
    {
        for (uint32_t i = 0; i < GetGridVertexCount(grid); i++)
        {
            uint32_t row = i / (grid.Columns + 1), slice = i % (grid.Columns + 1);
            RLVector3F direction = GetSliceDirection(slice, grid.Columns);
            RLPoint3F position = rlVector3FScale(direction, radii[part][row]);
            position.Y = heights[part][row];

            if (part == 1)
            {
                RLVector3F normal = rlVector3FScale(direction, height);
                normal.Y = bottomRadius - topRadius;
                *vertex++ = MakeVertex(position, rlVector3FNormalize(normal), (float)slice / grid.Columns, (float)row);
            }
            else
            {
                // A circle out of the texture
                float side = part == 0 ? 1.0f : -1.0f;
                RLVector2F place = radii[part][row] > 0 ? (RLVector2F){ direction.X, direction.Z * side } : RLVector2FZeros;
                *vertex++ = MakeVertex(position, rlVector3FScale(RLVector3FUnitY, side), 0.5f + place.X / 2, 0.5f + place.Y / 2);
            }
        }
        SetGridIndices(&data, grid, part);
    }
    return data;
}

RLMeshData rlNewMeshDataTorus(float radius, float tubeRadius, uint32_t tubeSides, uint32_t slices)
{
    const Grid grid = { LimitCount(tubeSides, 3), LimitCount(slices, 3) };
    RLMeshData data = NewGridData(grid, 1);
    if (!data.Vertices)
        return data;

    for (uint32_t i = 0; i < data.VertexCount; i++)
    {
        uint32_t row = i / (grid.Columns + 1), slice = i % (grid.Columns + 1);
        float angle = row == grid.Rows ? 0 : row * -2.0f * RL_PI / grid.Rows;

        RLVector3F direction = GetSliceDirection(slice, grid.Columns);
        RLVector3F normal = rlVector3FScale(direction, cosf(angle));
        normal.Y = sinf(angle);
        RLPoint3F position = rlVector3FAdd(rlVector3FScale(direction, fabsf(radius)), rlVector3FScale(normal, fabsf(tubeRadius)));
        data.Vertices[i] = MakeVertex(position, normal, (float)slice / grid.Columns, (float)row / grid.Rows);
    }
    SetGridIndices(&data, grid, 0);
    return data;
}

// From 0 to 1. Pixels outside of the image are the same as at its edge.
static float GetBrightness(RLImage image, int64_t x, int64_t y)
{
    x = SDL_clamp(x, 0, (int64_t)image.Width - 1);
    y = SDL_clamp(y, 0, (int64_t)image.Height - 1);
    RLColor color = rlGetImagePixel(image, (uint32_t)x, (uint32_t)y);
    return (color.R * 0.299f + color.G * 0.587f + color.B * 0.114f) / 255;
}

RLMeshData rlNewMeshDataHeightmap(RLImage image, RLVector3F size)
{
    if (!image.Pixels || image.Width < 2 || image.Height < 2 || image.Width > MAX_GRID_SIZE + 1 || image.Height > MAX_GRID_SIZE + 1)
        return (RLMeshData){ 0 };

    // The image is seen from above
    RLVector2F area = { size.X, size.Z };
    RLMeshData data = rlNewMeshDataPlane(area, image.Width - 1, image.Height - 1);

    for (uint32_t i = 0; i < data.VertexCount; i++)
    {
        int64_t x = i % image.Width, y = i / image.Width;
        data.Vertices[i].Position.Y = GetBrightness(image, x, y) * size.Y;

        // How steep it is between the neighbours, which are only one step apart at the edges
        float stepsX = x == 0 || x == (int64_t)image.Width - 1 ? 1.0f : 2.0f;
        float stepsZ = y == 0 || y == (int64_t)image.Height - 1 ? 1.0f : 2.0f;
        float riseX = (GetBrightness(image, x + 1, y) - GetBrightness(image, x - 1, y)) * size.Y;
        float riseZ = (GetBrightness(image, x, y + 1) - GetBrightness(image, x, y - 1)) * size.Y;
        float slopeX = riseX * (image.Width - 1) / (stepsX * fabsf(size.X));
        float slopeZ = riseZ * (image.Height - 1) / (stepsZ * fabsf(size.Z));
        data.Vertices[i].Normal = rlVector3FNormalize((RLVector3F){ -slopeX, 1, -slopeZ });
    }
    return data;
}

//----------------------------------------------------------------------------------
// Meshes
//----------------------------------------------------------------------------------

RLMesh rlLoadMeshFromData(RLMeshData data)
{
    RLMesh result = { 0 };
    if (!data.Vertices || data.VertexCount == 0 || (data.Indices && data.IndexCount == 0))
        return result;

    // The GPU would read other memory
    for (uint32_t i = 0; data.Indices && i < data.IndexCount; i++)
    {
        if (data.Indices[i] >= data.VertexCount)
            return result;
    }

    RLMeshData complete = data;
    if (!data.Indices)
    {
        complete.IndexCount = data.VertexCount;
        complete.Indices = (uint32_t*)SDL_malloc((size_t)data.VertexCount * sizeof(uint32_t));
        if (!complete.Indices)
            return result;
        for (uint32_t i = 0; i < data.VertexCount; i++)
            complete.Indices[i] = i;
    }
    complete.IndexCount -= complete.IndexCount % 3;

    RLGpuMesh* mesh = rlGpuCreateMesh(&complete);
    if (!data.Indices)
        SDL_free(complete.Indices);
    if (!mesh)
        return result;

    result.Mesh = mesh;
    result.Bounds = rlGetMeshDataBounds(data);
    result.VertexCount = mesh->VertexCount;
    result.IndexCount = mesh->IndexCount;
    return result;
}

void rlDestroyMesh(RLMesh mesh)
{
    rlGpuDestroyMesh((RLGpuMesh*)mesh.Mesh);
}

bool rlUpdateMesh(const RLMesh* mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex)
{
    return mesh->Mesh && vertices && rlGpuUpdateMesh((const RLGpuMesh*)mesh->Mesh, vertices, vertexCount, firstVertex);
}

void rlDrawMesh(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform)
{
    const RLMatrix identity = RLMatrixIdentity;
    rlDrawMeshInstanced(mesh, material, transform ? transform : &identity, 1);
}

void rlDrawMeshInstanced(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count)
{
    const RLMaterial plain = RLMaterialDefault;
    if (mesh->Mesh && transforms)
        rlGpuDrawMesh((const RLGpuMesh*)mesh->Mesh, material ? material : &plain, transforms, count, NULL);
}
