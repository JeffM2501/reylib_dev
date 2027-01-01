// Small bumps that only exist for the light
#include "reylib_shader.hlsl"

RL_TEXTURE(Normals, 1);

RL_VALUES
{
    float Strength;
};

float4 PixelMain(RLPixel pixel)
{
    float3 normal = rlGetNormal(pixel);

    // The directions in which the texture goes right and down on the surface
    float3 stepX = ddx(pixel.Position), stepY = ddy(pixel.Position);
    float2 texX = ddx(pixel.TexCoord), texY = ddy(pixel.TexCoord);
    float3 acrossX = cross(stepY, normal), acrossY = cross(normal, stepX);
    float3 right = acrossX * texX.x + acrossY * texY.x, down = acrossX * texX.y + acrossY * texY.y;
    float scale = 1.0f / sqrt(max(max(dot(right, right), dot(down, down)), 1e-20f));
    scale *= dot(cross(stepX, stepY), normal) < 0.0f ? -1.0f : 1.0f;

    float3 bump = rlSampleTexture(Normals, pixel.TexCoord).xyz * 2.0f - 1.0f;
    float3 bent = normal * bump.z + (right * bump.x - down * bump.y) * scale * Strength;
    return rlGetLightWithNormal(pixel, rlGetSurface(pixel), normalize(bent));
}
