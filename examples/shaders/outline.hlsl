// A line around everything that is not transparent
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 Pixel;           // The size of one pixel in the texture, from 0 to 1
    float Width;            // In pixels of the texture
    float4 LineColor;
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetSurface(pixel);
    float around = 0.0f;
    for (int i = 0; i < 16; i++)
    {
        float angle = i * 6.28318f / 16.0f;
        around = max(around, rlGetSurfaceAt(pixel, pixel.TexCoord + float2(cos(angle), sin(angle)) * Width * Pixel).a);
    }
    float alpha = max(color.a, around * LineColor.a);
    return float4(lerp(LineColor.rgb, color.rgb, color.a), alpha);
}
