// Everything is dark, except for some places. In 2D.
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Darkness;
    int Count;
    float4 Spots[8];        // X, Y, the radius that is fully lit, and the one where the light ends
};

float4 PixelMain(RLPixel pixel)
{
    float light = 0.0f;
    for (int i = 0; i < Count; i++)
        light = max(light, 1.0f - smoothstep(Spots[i].z, Spots[i].w, distance(pixel.Position.xy, Spots[i].xy)));
    return float4(0.0f, 0.0f, 0.0f, (1.0f - light) * Darkness);
}
