// Makes the whole picture look like an old television. Draw a render target with it.
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Strength;         // From 0 to 1
};

float4 PixelMain(RLPixel pixel)
{
    // Bend the picture, more towards the corners
    float2 fromCenter = pixel.TexCoord * 2.0f - 1.0f;
    float2 bent = fromCenter * (1.0f + dot(fromCenter, fromCenter) * 0.06f * Strength);
    float2 place = bent * 0.5f + 0.5f;

    // The colors are a little apart
    float2 shift = fromCenter * 0.003f * Strength;
    float4 color = rlGetSurfaceAt(pixel, place);
    color.r = rlGetSurfaceAt(pixel, place + shift).r;
    color.b = rlGetSurfaceAt(pixel, place - shift).b;

    // Dark lines, and darker corners
    float lines = 1.0f - 0.25f * Strength * (0.5f + 0.5f * sin(pixel.ScreenPosition.y * 3.14159f * 2.0f / 3.0f));
    float corners = 1.0f - 0.35f * Strength * dot(fromCenter, fromCenter) * 0.5f;
    bool isOutside = any(abs(bent) > 1.0f);
    return float4(isOutside ? 0.0f : color.rgb * lines * corners, 1.0f);
}
