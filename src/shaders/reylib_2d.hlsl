// reylib batch shaders, for 2D and 3D. Source for the D3D12 (DXIL) and Vulkan (SPIR-V) versions.
// Keep reylib_2d.metal in step with this file, then run tools/compile_shaders.py.
//
// The register spaces are fixed by SDL_GPU, see SDL_CreateGPUShader in SDL_gpu.h.

cbuffer VertexUniforms : register(b0, space1)
{
    float4x4 Projection;
};

// Vulkan wants the texture and its sampler in one binding
#ifdef __spirv__
#define COMBINED_SAMPLER [[vk::combinedImageSampler]]
#else
#define COMBINED_SAMPLER
#endif

COMBINED_SAMPLER Texture2D<float4> Texture : register(t0, space2);
COMBINED_SAMPLER SamplerState TextureSampler : register(s0, space2);

struct VertexInput
{
    float3 Position : TEXCOORD0;
    float2 TexCoord : TEXCOORD1;
    float4 Color    : TEXCOORD2;
    float4 TextureArea : TEXCOORD3;
};

// Where antialiasing covers only part of a pixel, TexCoord can be a little outside of the triangle.
// TextureArea limits it, or sprites would show some of what is next to them in the texture.
// Do not use centroid for TexCoord, it makes the diagonal of quads visible.
struct FragmentInput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD0;
    centroid float4 Color : TEXCOORD1;
    nointerpolation float4 TextureArea : TEXCOORD2;
};

FragmentInput VertexMain(VertexInput input)
{
    FragmentInput output;
    output.Position = mul(Projection, float4(input.Position, 1.0f));
    output.TexCoord = input.TexCoord;
    // Textures and blend modes also have the colors multiplied by the alpha, see SetBlendState in reylib_gpu.c
    output.Color = float4(input.Color.rgb * input.Color.a, input.Color.a);
    output.TextureArea = input.TextureArea;
    return output;
}

float4 FragmentMain(FragmentInput input) : SV_Target0
{
    return Texture.Sample(TextureSampler, clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw)) * input.Color;
}

// The same for triangles that have a texture with mipmaps. Meshes do not need this, as nothing is limited there.
float4 MipmapMain(FragmentInput input) : SV_Target0
{
    float2 texCoord = clamp(input.TexCoord, input.TextureArea.xy, input.TextureArea.zw);
    // The limit must not change which mipmap is used, so that is chosen from the original TexCoord
    return Texture.SampleGrad(TextureSampler, texCoord, ddx(input.TexCoord), ddy(input.TexCoord)) * input.Color;
}

// For 3D. Pixels that can not be seen do not hide what is behind them.
float4 CutoutMain(FragmentInput input) : SV_Target0
{
    float4 color = FragmentMain(input);
    if (color.a < 0.5f / 255.0f)
        discard;
    return color;
}

float4 MipmapCutoutMain(FragmentInput input) : SV_Target0
{
    float4 color = MipmapMain(input);
    if (color.a < 0.5f / 255.0f)
        discard;
    return color;
}

// Meshes have their own vertices, and one Instance for every time they are drawn
struct MeshInput
{
    float3 Position : TEXCOORD0;
    float2 TexCoord : TEXCOORD1;
    float4 Color    : TEXCOORD2;

    // The rows of the matrix that moves it into the world, without the last one that is always 0 0 0 1
    float4 InstanceRow0  : TEXCOORD3;
    float4 InstanceRow1  : TEXCOORD4;
    float4 InstanceRow2  : TEXCOORD5;
    float4 InstanceColor : TEXCOORD6;

    // Only for light
    float4 InstanceEmission : TEXCOORD7;    // The alpha is how shiny it is
    float3 Normal : TEXCOORD8;
};

FragmentInput MeshMain(MeshInput input)
{
    float4 position = float4(input.Position, 1.0f);
    float4 color = input.Color * input.InstanceColor;

    FragmentInput output;
    output.Position = mul(Projection, float4(dot(input.InstanceRow0, position), dot(input.InstanceRow1, position), dot(input.InstanceRow2, position), 1.0f));
    output.TexCoord = input.TexCoord;
    output.Color = float4(color.rgb * color.a, color.a);
    output.TextureArea = float4(-1e9f, -1e9f, 1e9f, 1e9f);  // All of it
    return output;
}

// Meshes with bones. The matrices of all bones in the frame are in one buffer, as three rows for each like those of an instance.
ByteAddressBuffer BoneMatrices : register(t0, space0);

struct BoneInput
{
    uint4 Bones    : TEXCOORD9;
    float4 Weights : TEXCOORD10;
    uint InstanceFirstBone : TEXCOORD11;
};

// Moves a vertex to where its bones are. After this it is the same as any other.
MeshInput ApplyBones(MeshInput input, BoneInput bones)
{
    float4 row0 = 0.0f, row1 = 0.0f, row2 = 0.0f;
    for (int i = 0; i < 4; i++)
    {
        uint address = (bones.InstanceFirstBone + bones.Bones[i]) * 48;
        row0 += asfloat(BoneMatrices.Load4(address)) * bones.Weights[i];
        row1 += asfloat(BoneMatrices.Load4(address + 16)) * bones.Weights[i];
        row2 += asfloat(BoneMatrices.Load4(address + 32)) * bones.Weights[i];
    }

    float4 position = float4(input.Position, 1.0f);
    input.Position = float3(dot(row0, position), dot(row1, position), dot(row2, position));
    input.Normal = float3(dot(cross(row1.xyz, row2.xyz), input.Normal), dot(cross(row2.xyz, row0.xyz), input.Normal), dot(cross(row0.xyz, row1.xyz), input.Normal));
    return input;
}

FragmentInput BoneMeshMain(MeshInput input, BoneInput bones)
{
    return MeshMain(ApplyBones(input, bones));
}

// The same as RLGpuLights in reylib_gpu.h
#define MAX_LIGHTS 16

struct Light
{
    float4 Position;        // W is 1 divided by the range, or 0 for a sun
    float4 Direction;       // W is the cosine at the edge of the cone
    float4 Color;           // W is how sharp that edge is
};

cbuffer LightUniforms : register(b0, space3)
{
    float4 Viewer;          // With 1 as W it is a position, with 0 the direction to the viewer
    float4 Ambient;         // W is the number of lights
    Light Lights[MAX_LIGHTS];
};

struct LitInput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD0;
    centroid float4 Color : TEXCOORD1;
    float3 WorldPosition : TEXCOORD2;
    float3 Normal : TEXCOORD3;
    nointerpolation float4 Emission : TEXCOORD4;
};

LitInput LitMeshMain(MeshInput input)
{
    float4 position = float4(input.Position, 1.0f);
    float4 color = input.Color * input.InstanceColor;
    float3 row0 = input.InstanceRow0.xyz, row1 = input.InstanceRow1.xyz, row2 = input.InstanceRow2.xyz;

    LitInput output;
    output.WorldPosition = float3(dot(input.InstanceRow0, position), dot(input.InstanceRow1, position), dot(input.InstanceRow2, position));
    output.Position = mul(Projection, float4(output.WorldPosition, 1.0f));
    output.TexCoord = input.TexCoord;
    output.Color = float4(color.rgb * color.a, color.a);

    // This keeps it straight on the surface when the sides are scaled differently. Mirrored it points inside, LitMain turns it around.
    float3 normal = float3(dot(cross(row1, row2), input.Normal), dot(cross(row2, row0), input.Normal), dot(cross(row0, row1), input.Normal));
    output.Normal = normal / max(length(normal), 1e-20f);
    output.Emission = input.InstanceEmission;
    return output;
}

LitInput LitBoneMeshMain(MeshInput input, BoneInput bones)
{
    return LitMeshMain(ApplyBones(input, bones));
}

float4 LitMain(LitInput input) : SV_Target0
{
    float4 surface = Texture.Sample(TextureSampler, input.TexCoord) * input.Color;
    float3 toViewer = normalize(Viewer.xyz - input.WorldPosition * Viewer.w);
    float3 normal = input.Normal / max(length(input.Normal), 1e-6f);

    // The normal has to be on the side that is seen, which can be the back of a leaf
    float3 flatNormal = cross(ddx(input.WorldPosition), ddy(input.WorldPosition));
    if (dot(flatNormal, toViewer) * dot(flatNormal, normal) < 0.0f)
        normal = -normal;

    float shininess = input.Emission.a;
    float3 light = Ambient.rgb;
    float3 highlight = 0.0f;
    int count = (int)Ambient.w;
    for (int i = 0; i < count; i++)
    {
        float3 toLight = -Lights[i].Direction.xyz;
        float strength = 1.0f;
        if (Lights[i].Position.w > 0.0f)
        {
            float3 offset = Lights[i].Position.xyz - input.WorldPosition;
            float distance = length(offset);
            toLight = offset / max(distance, 1e-6f);

            // Fades to nothing at the range, and at the edge of the cone
            float reach = distance * Lights[i].Position.w;
            strength = saturate(1.0f - reach * reach);
            strength *= strength * saturate((dot(-toLight, Lights[i].Direction.xyz) - Lights[i].Direction.w) * Lights[i].Color.w);
        }

        float facing = saturate(dot(normal, toLight));
        light += Lights[i].Color.rgb * facing * strength;

        // The brightest place is where the surface mirrors the light to the viewer
        float3 middle = toLight + toViewer;
        float mirrored = saturate(dot(normal, middle / max(length(middle), 1e-6f)));
        highlight += Lights[i].Color.rgb * (strength * min(facing * 8.0f, 1.0f) * shininess * pow(max(mirrored, 1e-4f), exp2(1.0f + shininess * 9.0f)));
    }

    // The color is already multiplied by the alpha
    return float4(surface.rgb * light + (highlight + input.Emission.rgb) * surface.a, surface.a);
}

float4 LitCutoutMain(LitInput input) : SV_Target0
{
    float4 color = LitMain(input);
    if (color.a < 0.5f / 255.0f)
        discard;
    return color;
}
