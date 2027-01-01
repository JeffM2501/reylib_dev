// The sets of Mandelbrot and Julia
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 WindowSize;
    float2 Center;
    float Zoom;
    bool IsJulia;
    float2 Constant;        // Only for Julia
    int Steps;
};

float4 PixelMain(RLPixel pixel)
{
    float2 place = (pixel.Position.xy - WindowSize * 0.5f) / (WindowSize.y * 0.5f * Zoom) + Center;
    float2 z = IsJulia ? place : 0.0f, c = IsJulia ? Constant : place;

    // Counts how long it takes to fly away
    int i = 0;
    for (; i < Steps && dot(z, z) < 256.0f; i++)
        z = float2(z.x * z.x - z.y * z.y, 2.0f * z.x * z.y) + c;
    if (i >= Steps)
        return float4(0.0f, 0.0f, 0.0f, 1.0f);

    // With a part of a step there are no hard borders between the colors
    float smooth = i - log2(log2(dot(z, z)) * 0.5f);
    return float4(0.5f + 0.5f * cos(float3(3.0f, 3.6f, 4.3f) + smooth * 0.12f), 1.0f);
}
