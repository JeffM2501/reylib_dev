// Moves the vertices of a mesh along their normals
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Time;
    float Strength;
};

float GetHeight(float3 place)
{
    float3 moved = place * 3.0f + Time * float3(0.5f, 0.7f, 0.3f);
    return sin(moved.x + sin(moved.y * 1.3f)) * sin(moved.y + sin(moved.z * 1.7f)) * sin(moved.z + sin(moved.x * 1.1f));
}

void VertexMain(inout RLVertex vertex)
{
    float height = GetHeight(vertex.MeshPosition);

    // Two places right next to it give the new normal
    float3 normal = vertex.Normal;
    float3 side = normalize(cross(normal, abs(normal.y) < 0.9f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f)));
    float3 other = cross(normal, side);
    float slopeSide = (GetHeight(vertex.MeshPosition + side * 0.01f) - height) / 0.01f;
    float slopeOther = (GetHeight(vertex.MeshPosition + other * 0.01f) - height) / 0.01f;
    vertex.Normal = normalize(normal - (side * slopeSide + other * slopeOther) * Strength);
    vertex.Position += normal * height * Strength;
    vertex.Color.rgb *= 0.7f + 0.5f * height;
}

float4 PixelMain(RLPixel pixel)
{
    return rlGetLight(pixel, rlGetSurface(pixel));
}
