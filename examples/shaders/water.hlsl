// Waves that go through a plane, with light
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Time;
    float Height;
    float4 DeepColor;
};

float GetHeight(float2 place)
{
    return (sin(place.x * 1.3f + Time * 1.5f) + sin(place.x * 0.6f + place.y * 1.1f + Time * 1.1f)) * Height * 0.5f;
}

void VertexMain(inout RLVertex vertex)
{
    // The normal comes from how much higher the water is right next to this place
    float2 place = vertex.Position.xz;
    float height = GetHeight(place);
    float slopeX = (GetHeight(place + float2(0.01f, 0.0f)) - height) / 0.01f;
    float slopeZ = (GetHeight(place + float2(0.0f, 0.01f)) - height) / 0.01f;

    vertex.Position.y += height;
    vertex.Normal = normalize(float3(-slopeX, 1.0f, -slopeZ));
}

float4 PixelMain(RLPixel pixel)
{
    // Water is darker where it is seen from straight above
    float3 normal = rlGetNormal(pixel);
    float straight = saturate(dot(normal, rlGetDirectionToViewer(pixel)));
    float4 color = lerp(pixel.Color, DeepColor, straight);
    return rlGetLightWithNormal(pixel, color, normal);
}
