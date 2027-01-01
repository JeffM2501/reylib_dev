// Has to look the same as drawing without a shader
#include "reylib_shader.hlsl"

float4 PixelMain(RLPixel pixel)
{
    return rlGetLight(pixel, rlGetSurface(pixel));
}
