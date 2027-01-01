// The red of the texture is a number in a list of colors
#include "reylib_shader.hlsl"

RL_VALUES
{
    float4 Colors[8];
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetSurface(pixel);
    int index = clamp((int)(color.r * 8.0f), 0, 7);
    return float4(Colors[index].rgb, color.a);
}
