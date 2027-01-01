// One step of the Game of Life
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 Pixel;           // The size of one cell, from 0 to 1
};

float4 PixelMain(RLPixel pixel)
{
    int neighbors = 0;
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++)
            if (x != 0 || y != 0)
                neighbors += rlGetSurfaceAt(pixel, frac(pixel.TexCoord + float2(x, y) * Pixel)).r > 0.5f ? 1 : 0;

    bool isAlive = rlGetSurface(pixel).r > 0.5f;
    bool staysAlive = neighbors == 3 || (isAlive && neighbors == 2);
    return float4(staysAlive ? float3(1.0f, 1.0f, 1.0f) : float3(0.0f, 0.0f, 0.0f), 1.0f);
}
