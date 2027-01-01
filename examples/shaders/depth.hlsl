// How far away everything is, instead of its color
#include "reylib_shader.hlsl"

RL_VALUES
{
    float3 LightPosition;
    float3 LightDirection;
    float Range;
    bool IsVisible;         // As a gray picture that can be looked at
};

float4 PixelMain(RLPixel pixel)
{
    float depth = saturate(dot(pixel.Position - LightPosition, LightDirection) / Range);
    if (IsVisible)
        return float4(1.0f - depth.xxx, 1.0f);

    // One channel only has 256 steps, so it goes into three
    float3 parts = frac(depth * 0.9999f * float3(1.0f, 255.0f, 65025.0f));
    parts.xy -= parts.yz / 255.0f;
    return float4(parts, 1.0f);
}
