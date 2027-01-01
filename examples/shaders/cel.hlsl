// Light in a few steps, as in a cartoon. The second part makes the line around it.
#include "reylib_shader.hlsl"

RL_VALUES
{
    float LineWidth;        // Above 0 it draws the line, and not the light
    float Steps;
};

void VertexMain(inout RLVertex vertex)
{
    vertex.Position += vertex.Normal * LineWidth;
}

float4 PixelMain(RLPixel pixel)
{
    if (LineWidth > 0.0f)
    {
        // Only the far side stays, so it can be seen around the mesh
        bool isNear = dot(pixel.Normal, rlGetDirectionToViewer(pixel)) > 0.0f;
        return float4(0.05f, 0.05f, 0.1f, isNear ? 0.0f : 1.0f);
    }

    float4 color = rlGetSurface(pixel);
    float3 light = rlGetLight(pixel, float4(1.0f, 1.0f, 1.0f, 1.0f)).rgb;
    float brightness = max(light.r, max(light.g, light.b));
    float stepped = ceil(brightness * Steps) / Steps;
    return float4(color.rgb * stepped, color.a);
}
