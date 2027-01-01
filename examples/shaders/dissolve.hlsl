// Takes things apart, with a glowing edge. Works for sprites and for meshes.
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Amount;           // From 0, where everything is there, to 1
    float4 EdgeColor;
};

RL_TEXTURE(Noise, 1);

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetLight(pixel, rlGetSurface(pixel));
    float left = rlSampleTexture(Noise, pixel.TexCoord).r - Amount * 1.1f + 0.05f;
    if (left < 0.0f)
        return 0.0f;

    float edge = saturate(1.0f - left / 0.05f) * (Amount > 0.0f ? 1.0f : 0.0f);
    return float4(lerp(color.rgb, EdgeColor.rgb, edge), color.a);
}
