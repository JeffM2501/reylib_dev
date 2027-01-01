// Hides what is far away
#include "reylib_shader.hlsl"

RL_VALUES
{
    float4 FogColor;
    float Density;
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetLight(pixel, rlGetSurface(pixel));
    float away = distance(pixel.Position, rlViewer.xyz) * Density;
    return float4(lerp(FogColor.rgb, color.rgb, exp(-away * away)), color.a);
}
