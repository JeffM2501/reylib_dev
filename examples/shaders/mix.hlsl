// Two textures, and a third one that says which of them is visible
#include "reylib_shader.hlsl"

RL_TEXTURE(Second, 1);
RL_TEXTURE(Map, 2);

RL_VALUES
{
    float Border;           // From 0 to 1, where one goes over into the other
    float Softness;
};

float4 PixelMain(RLPixel pixel)
{
    float value = rlSampleTexture(Map, pixel.TexCoord).r;
    float amount = smoothstep(Border - Softness, Border + Softness, value);
    return lerp(rlGetSurface(pixel), rlSampleTexture(Second, pixel.TexCoord) * pixel.Color, amount);
}
