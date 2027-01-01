// Light with shadows, from a picture of what the sun sees
#include "reylib_shader.hlsl"

RL_TEXTURE(Depths, 1);

RL_VALUES
{
    float3 LightPosition;
    float3 LightDirection;
    float3 LightRight;
    float3 LightUp;
    float ViewSize;         // How much of the world is in the picture
    float Range;
    float PictureSize;      // In pixels
};

float4 PixelMain(RLPixel pixel)
{
    float3 offset = pixel.Position - LightPosition;
    float2 place = float2(dot(offset, LightRight), -dot(offset, LightUp)) / ViewSize + 0.5f;
    float3 normal = rlGetNormal(pixel);

    // Where the sun only brushes the surface, it needs more distance
    float facing = saturate(dot(normal, -LightDirection));
    float depth = dot(offset, LightDirection) / Range - 0.002f - 0.004f * (1.0f - facing);

    // Nine places around it make the edge soft
    float light = 0.0f;
    for (int i = 0; i < 9; i++)
    {
        float2 around = place + float2(i % 3 - 1, i / 3 - 1) / PictureSize;
        float nearest = dot(Depths.SampleLevel(DepthsSampler, around, 0.0f).rgb, float3(1.0f, 1.0f / 255.0f, 1.0f / 65025.0f));
        light += depth < nearest || any(around != saturate(around)) ? 1.0f / 9.0f : 0.0f;
    }

    // In the shadow there is only the light that is everywhere
    float4 surface = rlGetSurface(pixel);
    float3 lit = rlGetLightWithNormal(pixel, surface, normal).rgb;
    return float4(lerp(surface.rgb * rlAmbient.rgb, lit, light), surface.a);
}
