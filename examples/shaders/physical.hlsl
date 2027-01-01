// Light that is calculated from how rough and how metallic a surface is
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Metalness;
    float Roughness;
};

float3 GetSky(float3 way, float roughness)
{
    // A simple sky and ground instead of a picture of the surroundings
    float soft = 0.05f + roughness * 0.9f;
    float3 sky = lerp(float3(0.8f, 0.85f, 0.95f), float3(0.25f, 0.45f, 0.8f), saturate(way.y));
    return lerp(float3(0.22f, 0.2f, 0.18f), sky, smoothstep(-soft, soft, way.y));
}

float4 PixelMain(RLPixel pixel)
{
    float4 surface = rlGetSurface(pixel);
    float3 base = pow(surface.rgb, 2.2f), normal = rlGetNormal(pixel), toViewer = rlGetDirectionToViewer(pixel);
    float rough = max(Roughness, 0.05f), alpha = rough * rough, toward = max(dot(normal, toViewer), 0.001f);

    // Metals mirror with their own color, everything else mirrors only 4 percent and that in white
    float3 mirror = lerp(0.04f, base, Metalness), plain = base * (1.0f - Metalness);
    float3 color = 0.0f;
    for (int i = 0; i < (int)rlAmbient.w; i++)
    {
        float3 toLight = -rlLights[i].Direction.xyz;
        float strength = 1.0f;
        if (rlLights[i].Position.w > 0.0f)
        {
            float3 offset = rlLights[i].Position.xyz - pixel.Position;
            toLight = normalize(offset);
            strength = saturate(1.0f - length(offset) * rlLights[i].Position.w);
            strength *= strength;
        }
        float facing = saturate(dot(normal, toLight));
        float3 middle = normalize(toLight + toViewer);
        float middleFacing = saturate(dot(normal, middle));

        // How many of the tiny mirrors look the right way, and how many of them are hidden
        float spread = middleFacing * middleFacing * (alpha * alpha - 1.0f) + 1.0f;
        float mirrors = alpha * alpha / (3.14159f * spread * spread);
        float k = (rough + 1.0f) * (rough + 1.0f) / 8.0f;
        float hidden = 1.0f / (4.0f * (toward * (1.0f - k) + k) * (facing * (1.0f - k) + k));
        float3 fresnel = mirror + (1.0f - mirror) * pow(1.0f - saturate(dot(middle, toViewer)), 5.0f);
        color += ((1.0f - fresnel) * plain / 3.14159f + fresnel * mirrors * hidden) * rlLights[i].Color.rgb * (facing * strength * 3.0f);
    }

    float3 grazing = mirror + (max(1.0f - rough, mirror) - mirror) * pow(1.0f - toward, 5.0f);
    color += plain * GetSky(normal, 1.0f) * 0.5f + grazing * GetSky(reflect(-toViewer, normal), rough);
    color = color / (color + 0.8f) * 1.5f;
    return float4(pow(saturate(color), 1.0f / 2.2f), surface.a);
}
