// Moves a picture like water
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Time;
    float2 Waves;           // How many there are
    float2 Strength;
};

float4 PixelMain(RLPixel pixel)
{
    float2 place = pixel.TexCoord;
    place.x += sin(pixel.TexCoord.y * Waves.y * 6.28318f + Time * 2.0f) * Strength.x;
    place.y += cos(pixel.TexCoord.x * Waves.x * 6.28318f + Time * 3.0f) * Strength.y;
    return rlGetSurfaceAt(pixel, place);
}
