// Draws a picture with characters
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 PictureSize;
    float CellSize;
};

float4 PixelMain(RLPixel pixel)
{
    // From dark to bright, with 5 x 5 pixels in the bits of each number
    static const uint characters[8] = { 0u, 4096u, 131200u, 14336u, 145536u, 11512810u, 15255086u, 33080895u };

    float2 place = pixel.TexCoord * PictureSize, cell = floor(place / CellSize);
    float3 color = rlGetSurfaceAt(pixel, (cell + 0.5f) * CellSize / PictureSize).rgb;
    float gray = dot(color, float3(0.3f, 0.59f, 0.11f));
    uint shape = characters[clamp((int)(gray * 8.0f), 0, 7)];

    int2 dot = (int2)floor((place / CellSize - cell) * 6.0f);
    bool isOn = dot.x < 5 && dot.y < 5 && (shape >> (uint)(dot.y * 5 + dot.x) & 1u) != 0u;
    return float4(isOn ? color / max(gray, 0.3f) : 0.05f, 1.0f);
}
