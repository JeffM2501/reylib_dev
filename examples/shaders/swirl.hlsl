// Turns a picture around a place, more in its middle
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 Center;          // In pixels of the picture
    float2 Size;            // Of the picture
    float Radius;
    float Angle;
};

float4 PixelMain(RLPixel pixel)
{
    float2 offset = pixel.TexCoord * Size - Center;
    float amount = saturate(1.0f - length(offset) / Radius);
    float sine, cosine;
    sincos(amount * amount * Angle, sine, cosine);
    offset = float2(offset.x * cosine - offset.y * sine, offset.x * sine + offset.y * cosine);
    return rlGetSurfaceAt(pixel, (offset + Center) / Size);
}
