// A second texture says where things can be seen
#include "reylib_shader.hlsl"

RL_TEXTURE(Mask, 1);

RL_VALUES
{
    float2 Offset;
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetLight(pixel, rlGetSurface(pixel));
    return float4(color.rgb, color.a * rlSampleTexture(Mask, pixel.TexCoord + Offset).r);
}
