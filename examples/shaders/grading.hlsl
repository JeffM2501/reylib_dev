// Contrast, colors and brightness of a picture
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Brightness;       // 0 changes nothing, for all of them
    float Contrast;
    float Saturation;
    float Warmth;
    float Gamma;
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetSurface(pixel);
    float3 result = color.rgb + Brightness;
    result = (result - 0.5f) * (1.0f + Contrast) + 0.5f;
    result = lerp(dot(result, float3(0.3f, 0.59f, 0.11f)), result, 1.0f + Saturation);
    result += float3(Warmth, 0.0f, -Warmth) * 0.3f;
    return float4(pow(saturate(result), exp2(-Gamma)), color.a);
}
