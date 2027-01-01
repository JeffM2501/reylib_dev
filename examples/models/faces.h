// Builds meshes out of square sides, for boxes that touch each other
#pragma once

#include "examples.h"

// Room for a number of sides. The counts begin at 0 and grow with each one that is added.
static inline RLMeshData NewFaces(uint32_t maxFaces)
{
    RLMeshData data = rlNewMeshData(maxFaces * 4, maxFaces * 6);
    data.VertexCount = data.IndexCount = 0;
    return data;
}

// A square of 1 x 1 that looks along the normal, which is one of the axes. The area is its part of the texture, from 0 to 1.
static inline void AddFace(RLMeshData* data, RLPoint3F center, RLVector3F normal, RLRectangle2F area, RLColor color)
{
    if (!data->Vertices)
        return;

    RLVector3F up = normal.Y == 0 ? (RLVector3F){ 0, 1, 0 } : (RLVector3F){ 0, 0, -normal.Y };
    RLVector3F right = rlVector3FCross(up, normal);
    const uint32_t order[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++)
        data->Indices[data->IndexCount++] = data->VertexCount + order[i];
    for (int i = 0; i < 4; i++)
    {
        // Counter-clockwise from the lower left corner
        float x = i == 1 || i == 2 ? 1.0f : 0.0f, y = i >= 2 ? 1.0f : 0.0f;
        RLVertex* vertex = &data->Vertices[data->VertexCount++];
        vertex->Position = rlVector3FAdd(center, rlVector3FAdd(rlVector3FScale(right, x - 0.5f), rlVector3FScale(up, y - 0.5f)));
        vertex->Normal = normal;
        vertex->TexCoord = (RLVector2F){ area.X + area.Width * x, area.Y + area.Height * (1 - y) };
        vertex->Color = color;
    }
}
