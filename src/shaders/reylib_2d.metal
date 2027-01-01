// reylib batch shaders for 2D and 3D, Metal version. Keep in step with reylib_2d.hlsl.
#include <metal_stdlib>
using namespace metal;

struct VertexUniforms
{
    float4x4 Projection;
};

struct VertexInput
{
    float3 Position [[attribute(0)]];
    float2 TexCoord [[attribute(1)]];
    float4 Color    [[attribute(2)]];
    float4 TextureArea [[attribute(3)]];
};

// Where antialiasing covers only part of a pixel, TexCoord can be a little outside of the triangle.
// TextureArea limits it, or sprites would show some of what is next to them in the texture.
// Do not use centroid for TexCoord, it makes the diagonal of quads visible.
struct FragmentInput
{
    float4 Position [[position]];
    float2 TexCoord;
    float4 Color [[centroid_perspective]];
    float4 TextureArea [[flat]];
};

vertex FragmentInput VertexMain(VertexInput input [[stage_in]], constant VertexUniforms& uniforms [[buffer(0)]])
{
    FragmentInput output;
    output.Position = uniforms.Projection * float4(input.Position, 1.0);
    output.TexCoord = input.TexCoord;
    // Textures and blend modes also have the colors multiplied by the alpha, see SetBlendState in reylib_gpu.c
    output.Color = float4(input.Color.rgb * input.Color.a, input.Color.a);
    output.TextureArea = input.TextureArea;
    return output;
}

fragment float4 FragmentMain(FragmentInput input [[stage_in]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    float2 texCoord = clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw);
    return Texture.sample(TextureSampler, texCoord) * input.Color;
}

// For 3D. Pixels that can not be seen do not hide what is behind them.
fragment float4 CutoutMain(FragmentInput input [[stage_in]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    float2 texCoord = clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw);
    float4 color = Texture.sample(TextureSampler, texCoord) * input.Color;
    if (color.a < 0.5 / 255.0)
        discard_fragment();
    return color;
}

// The same for triangles that have a texture with mipmaps. Meshes do not need this, as nothing is limited there.
fragment float4 MipmapMain(FragmentInput input [[stage_in]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    float2 texCoord = clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw);
    // The limit must not change which mipmap is used, so that is chosen from the original TexCoord
    return Texture.sample(TextureSampler, texCoord, gradient2d(dfdx(input.TexCoord), dfdy(input.TexCoord))) * input.Color;
}

fragment float4 MipmapCutoutMain(FragmentInput input [[stage_in]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    float2 texCoord = clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw);
    float4 color = Texture.sample(TextureSampler, texCoord, gradient2d(dfdx(input.TexCoord), dfdy(input.TexCoord))) * input.Color;
    if (color.a < 0.5 / 255.0)
        discard_fragment();
    return color;
}

// Meshes have their own vertices, and one Instance for every time they are drawn
struct MeshInput
{
    float3 Position [[attribute(0)]];
    float2 TexCoord [[attribute(1)]];
    float4 Color    [[attribute(2)]];

    // The rows of the matrix that moves it into the world, without the last one that is always 0 0 0 1
    float4 InstanceRow0  [[attribute(3)]];
    float4 InstanceRow1  [[attribute(4)]];
    float4 InstanceRow2  [[attribute(5)]];
    float4 InstanceColor [[attribute(6)]];

    // Only for light
    float4 InstanceEmission [[attribute(7)]];   // The alpha is how shiny it is
    float3 Normal [[attribute(8)]];
};

static FragmentInput GetMeshVertex(MeshInput input, constant VertexUniforms& uniforms)
{
    float4 position = float4(input.Position, 1.0);
    float4 color = input.Color * input.InstanceColor;

    FragmentInput output;
    output.Position = uniforms.Projection * float4(dot(input.InstanceRow0, position), dot(input.InstanceRow1, position), dot(input.InstanceRow2, position), 1.0);
    output.TexCoord = input.TexCoord;
    output.Color = float4(color.rgb * color.a, color.a);
    output.TextureArea = float4(-1e9, -1e9, 1e9, 1e9);  // All of it
    return output;
}

vertex FragmentInput MeshMain(MeshInput input [[stage_in]], constant VertexUniforms& uniforms [[buffer(0)]])
{
    return GetMeshVertex(input, uniforms);
}

// Meshes with bones. The first part has to be the same as MeshInput.
struct BoneMeshInput
{
    float3 Position [[attribute(0)]];
    float2 TexCoord [[attribute(1)]];
    float4 Color    [[attribute(2)]];
    float4 InstanceRow0  [[attribute(3)]];
    float4 InstanceRow1  [[attribute(4)]];
    float4 InstanceRow2  [[attribute(5)]];
    float4 InstanceColor [[attribute(6)]];
    float4 InstanceEmission [[attribute(7)]];
    float3 Normal [[attribute(8)]];

    uint4 Bones    [[attribute(9)]];
    float4 Weights [[attribute(10)]];
    uint InstanceFirstBone [[attribute(11)]];
};

// Moves a vertex to where its bones are. After this it is the same as any other.
// The matrices of all bones in the frame are in one buffer, as three rows for each like those of an instance.
static MeshInput ApplyBones(BoneMeshInput input, device const float4* matrices)
{
    float4 row0 = float4(0.0), row1 = float4(0.0), row2 = float4(0.0);
    for (int i = 0; i < 4; i++)
    {
        uint first = (input.InstanceFirstBone + input.Bones[i]) * 3;
        row0 += matrices[first] * input.Weights[i];
        row1 += matrices[first + 1] * input.Weights[i];
        row2 += matrices[first + 2] * input.Weights[i];
    }

    float4 position = float4(input.Position, 1.0);

    MeshInput output;
    output.Position = float3(dot(row0, position), dot(row1, position), dot(row2, position));
    output.TexCoord = input.TexCoord;
    output.Color = input.Color;
    output.InstanceRow0 = input.InstanceRow0;
    output.InstanceRow1 = input.InstanceRow1;
    output.InstanceRow2 = input.InstanceRow2;
    output.InstanceColor = input.InstanceColor;
    output.InstanceEmission = input.InstanceEmission;
    output.Normal = float3(dot(cross(row1.xyz, row2.xyz), input.Normal), dot(cross(row2.xyz, row0.xyz), input.Normal), dot(cross(row0.xyz, row1.xyz), input.Normal));
    return output;
}

vertex FragmentInput BoneMeshMain(BoneMeshInput input [[stage_in]], constant VertexUniforms& uniforms [[buffer(0)]], device const float4* matrices [[buffer(1)]])
{
    return GetMeshVertex(ApplyBones(input, matrices), uniforms);
}

// The same as RLGpuLights in reylib_gpu.h
#define MAX_LIGHTS 16

struct Light
{
    float4 Position;        // W is 1 divided by the range, or 0 for a sun
    float4 Direction;       // W is the cosine at the edge of the cone
    float4 Color;           // W is how sharp that edge is
};

struct LightUniforms
{
    float4 Viewer;          // With 1 as W it is a position, with 0 the direction to the viewer
    float4 Ambient;         // W is the number of lights
    Light Lights[MAX_LIGHTS];
};

struct LitInput
{
    float4 Position [[position]];
    float2 TexCoord;
    float4 Color [[centroid_perspective]];
    float3 WorldPosition;
    float3 Normal;
    float4 Emission [[flat]];
};

static LitInput GetLitMeshVertex(MeshInput input, constant VertexUniforms& uniforms)
{
    float4 position = float4(input.Position, 1.0);
    float4 color = input.Color * input.InstanceColor;
    float3 row0 = input.InstanceRow0.xyz, row1 = input.InstanceRow1.xyz, row2 = input.InstanceRow2.xyz;

    LitInput output;
    output.WorldPosition = float3(dot(input.InstanceRow0, position), dot(input.InstanceRow1, position), dot(input.InstanceRow2, position));
    output.Position = uniforms.Projection * float4(output.WorldPosition, 1.0);
    output.TexCoord = input.TexCoord;
    output.Color = float4(color.rgb * color.a, color.a);

    // This keeps it straight on the surface when the sides are scaled differently. Mirrored it points inside, GetLight turns it around.
    float3 normal = float3(dot(cross(row1, row2), input.Normal), dot(cross(row2, row0), input.Normal), dot(cross(row0, row1), input.Normal));
    output.Normal = normal / max(length(normal), 1e-20f);
    output.Emission = input.InstanceEmission;
    return output;
}

vertex LitInput LitMeshMain(MeshInput input [[stage_in]], constant VertexUniforms& uniforms [[buffer(0)]])
{
    return GetLitMeshVertex(input, uniforms);
}

vertex LitInput LitBoneMeshMain(BoneMeshInput input [[stage_in]], constant VertexUniforms& uniforms [[buffer(0)]], device const float4* matrices [[buffer(1)]])
{
    return GetLitMeshVertex(ApplyBones(input, matrices), uniforms);
}

static float4 GetLight(LitInput input, constant LightUniforms& uniforms, texture2d<float> Texture, sampler TextureSampler)
{
    float4 surface = Texture.sample(TextureSampler, input.TexCoord) * input.Color;
    float3 toViewer = normalize(uniforms.Viewer.xyz - input.WorldPosition * uniforms.Viewer.w);
    float3 normal = input.Normal / max(length(input.Normal), 1e-6f);

    // The normal has to be on the side that is seen, which can be the back of a leaf
    float3 flatNormal = cross(dfdx(input.WorldPosition), dfdy(input.WorldPosition));
    if (dot(flatNormal, toViewer) * dot(flatNormal, normal) < 0.0f)
        normal = -normal;

    float shininess = input.Emission.a;
    float3 light = uniforms.Ambient.rgb;
    float3 highlight = float3(0.0f);
    int count = int(uniforms.Ambient.w);
    for (int i = 0; i < count; i++)
    {
        float4 position = uniforms.Lights[i].Position;
        float4 direction = uniforms.Lights[i].Direction;
        float4 color = uniforms.Lights[i].Color;

        float3 toLight = -direction.xyz;
        float strength = 1.0f;
        if (position.w > 0.0f)
        {
            float3 offset = position.xyz - input.WorldPosition;
            float distance = length(offset);
            toLight = offset / max(distance, 1e-6f);

            // Fades to nothing at the range, and at the edge of the cone
            float reach = distance * position.w;
            strength = saturate(1.0f - reach * reach);
            strength *= strength * saturate((dot(-toLight, direction.xyz) - direction.w) * color.w);
        }

        float facing = saturate(dot(normal, toLight));
        light += color.rgb * facing * strength;

        // The brightest place is where the surface mirrors the light to the viewer
        float3 middle = toLight + toViewer;
        float mirrored = saturate(dot(normal, middle / max(length(middle), 1e-6f)));
        highlight += color.rgb * (strength * min(facing * 8.0f, 1.0f) * shininess * pow(max(mirrored, 1e-4f), exp2(1.0f + shininess * 9.0f)));
    }

    // The color is already multiplied by the alpha
    return float4(surface.rgb * light + (highlight + input.Emission.rgb) * surface.a, surface.a);
}

fragment float4 LitMain(LitInput input [[stage_in]], constant LightUniforms& uniforms [[buffer(0)]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    return GetLight(input, uniforms, Texture, TextureSampler);
}

fragment float4 LitCutoutMain(LitInput input [[stage_in]], constant LightUniforms& uniforms [[buffer(0)]], texture2d<float> Texture [[texture(0)]], sampler TextureSampler [[sampler(0)]])
{
    float4 color = GetLight(input, uniforms, Texture, TextureSampler);
    if (color.a < 0.5f / 255.0f)
        discard_fragment();
    return color;
}
