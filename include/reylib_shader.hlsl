// What every custom shader for reylib begins with. See reylib_shaders.h for how to use them in a program.
//
// Write what the color of a pixel is. It works for everything that reylib draws: textures, shapes, text, meshes and models.
//
//     #include "reylib_shader.hlsl"
//
//     RL_VALUES
//     {
//         float Strength;              // Set with rlSetShaderFloat(shader, "Strength", 0.5f)
//     };
//
//     float4 PixelMain(RLPixel pixel)
//     {
//         float4 color = rlGetSurface(pixel);
//         float gray = dot(color.rgb, float3(0.3f, 0.6f, 0.1f));
//         return float4(lerp(color.rgb, gray, Strength), color.a);
//     }
//
// To also move or change the corners of the triangles, add this. Then the tool calls it for every vertex:
//
//     void VertexMain(inout RLVertex vertex)
//     {
//         vertex.Position.y += sin(vertex.Position.x) * Strength;
//     }
//
// Compile it with tools/make_shader.py.
// Colors are never multiplied by their alpha here, that happens after PixelMain.

// The register spaces are fixed by SDL_GPU, see SDL_CreateGPUShader in SDL_gpu.h
#ifdef RL_VERTEX_STAGE
#define RL_VALUES_SPACE space1
#else
#define RL_VALUES_SPACE space3
#endif

// Vulkan wants a texture and its sampler in one binding
#ifdef __spirv__
#define RL_COMBINED_SAMPLER [[vk::combinedImageSampler]]
#else
#define RL_COMBINED_SAMPLER
#endif

// The values of a shader, which the program can set. Both PixelMain and VertexMain can use them.
// They can be float, int, uint, bool, vectors of these, float4x4, and arrays. Put arrays last.
#define RL_VALUES cbuffer RLShaderValues : register(b1, RL_VALUES_SPACE)

// Another texture, with a number from 1 to 7. Set it with rlSetShaderTexture, until then it is white. Only for PixelMain.
//
//     RL_TEXTURE(Noise, 1);
//     float4 noise = rlSampleTexture(Noise, pixel.TexCoord);
#define RL_TEXTURE(name, number) \
    RL_COMBINED_SAMPLER Texture2D<float4> name : register(t##number, space2); \
    RL_COMBINED_SAMPLER SamplerState name##Sampler : register(s##number, space2)

#define rlSampleTexture(name, texCoord) rlRemoveAlpha(name.Sample(name##Sampler, texCoord))

// What is being drawn
RL_COMBINED_SAMPLER Texture2D<float4> rlTexture : register(t0, space2);
RL_COMBINED_SAMPLER SamplerState rlTextureSampler : register(s0, space2);

struct RLPixel
{
    float2 TexCoord;        // The place in the texture, from 0 to 1
    float4 Color;           // The color it is drawn with, without the texture
    float2 ScreenPosition;  // In pixels of the window or render target, see rlTargetSize
    float3 Position;        // In the world. In 2D these are the coordinates that are used for drawing.
    float3 MeshPosition;    // The same place before the mesh was moved, so patterns can stick to it. Without a mesh it is Position.
    float3 Normal;          // Use rlGetNormal, this can point to the inside. It is 0 if there is none, only meshes have normals.
    float3 Emission;        // From the material
    float Shininess;

    float4 TextureArea;     // The part of the texture that can be seen: smallest and largest TexCoord
};

struct RLVertex
{
    float3 Position;        // These are the same as in RLPixel
    float3 Normal;
    float2 TexCoord;
    float4 Color;
    float3 MeshPosition;
};

// What a shader has to have
float4 PixelMain(RLPixel pixel);

#ifdef RL_HAS_VERTEX_MAIN
void VertexMain(inout RLVertex vertex);
#endif

// The same as RLGpuShaderFrame in reylib_gpu.h
#define RL_MAX_LIGHTS 16

struct RLShaderLight
{
    float4 Position;        // W is 1 divided by the range, or 0 for a sun
    float4 Direction;       // W is the cosine at the edge of the cone
    float4 Color;           // W is how sharp that edge is
};

cbuffer RLShaderFrame : register(b0, space3)
{
    float4 rlViewer;        // With 1 as W it is a position, with 0 the direction to the viewer. Use rlGetDirectionToViewer.
    float4 rlAmbient;       // W is the number of lights
    RLShaderLight rlLights[RL_MAX_LIGHTS];

    float2 rlTargetSize;    // Of the window or render target, in pixels
    float rlHasHoles;       // Invisible pixels must not hide what is behind them
    float rlIsLit;          // 1 for meshes with lights, otherwise 0
};

// Textures are stored with their colors multiplied by the alpha. This undoes it, for colors that were read with Sample or Load.
// To blur, add up the colors first and do this at the end.
float4 rlRemoveAlpha(float4 color)
{
    return float4(color.a > 0.0f ? color.rgb / color.a : 0.0f, color.a);
}

// The color of the texture at another place than that of the pixel, with the color it is drawn with.
// Stays in the part of the texture that is drawn, so nothing next to it can be seen.
float4 rlGetSurfaceAt(RLPixel pixel, float2 texCoord)
{
    float2 inside = clamp(texCoord, pixel.TextureArea.xy, pixel.TextureArea.zw);
    // The limit must not change which mipmap is used, so that is chosen from the original place
    return rlRemoveAlpha(rlTexture.SampleGrad(rlTextureSampler, inside, ddx(texCoord), ddy(texCoord))) * pixel.Color;
}

// The color that the pixel has without a custom shader, before light
float4 rlGetSurface(RLPixel pixel)
{
    return rlGetSurfaceAt(pixel, pixel.TexCoord);
}

// Only in 3D
float3 rlGetDirectionToViewer(RLPixel pixel)
{
    return normalize(rlViewer.xyz - pixel.Position * rlViewer.w);
}

// Points straight away from the side of the surface that is seen, with a length of 1. 0 if there is none.
float3 rlGetNormal(RLPixel pixel)
{
    float3 normal = pixel.Normal / max(length(pixel.Normal), 1e-6f);
    float3 flatNormal = cross(ddx(pixel.Position), ddy(pixel.Position));
    return dot(flatNormal, rlGetDirectionToViewer(pixel)) * dot(flatNormal, normal) < 0.0f ? -normal : normal;
}

// Adds the light of rlBeginLights to a color, the same way as without a custom shader.
// Without lights, and for things without normals, it only returns the color.
float4 rlGetLightWithNormal(RLPixel pixel, float4 surface, float3 normal)
{
    if (rlIsLit == 0.0f)
        return surface;

    float3 toViewer = rlGetDirectionToViewer(pixel);
    float3 light = rlAmbient.rgb;
    float3 highlight = 0.0f;
    int count = (int)rlAmbient.w;
    for (int i = 0; i < count; i++)
    {
        float3 toLight = -rlLights[i].Direction.xyz;
        float strength = 1.0f;
        if (rlLights[i].Position.w > 0.0f)
        {
            float3 offset = rlLights[i].Position.xyz - pixel.Position;
            float distance = length(offset);
            toLight = offset / max(distance, 1e-6f);

            // Fades to nothing at the range, and at the edge of the cone
            float reach = distance * rlLights[i].Position.w;
            strength = saturate(1.0f - reach * reach);
            strength *= strength * saturate((dot(-toLight, rlLights[i].Direction.xyz) - rlLights[i].Direction.w) * rlLights[i].Color.w);
        }

        float facing = saturate(dot(normal, toLight));
        light += rlLights[i].Color.rgb * facing * strength;

        // The brightest place is where the surface mirrors the light to the viewer
        float3 middle = toLight + toViewer;
        float mirrored = saturate(dot(normal, middle / max(length(middle), 1e-6f)));
        highlight += rlLights[i].Color.rgb * (strength * min(facing * 8.0f, 1.0f) * pixel.Shininess * pow(max(mirrored, 1e-4f), exp2(1.0f + pixel.Shininess * 9.0f)));
    }

    return float4(surface.rgb * light + highlight + pixel.Emission, surface.a);
}

float4 rlGetLight(RLPixel pixel, float4 surface)
{
    return rlGetLightWithNormal(pixel, surface, rlGetNormal(pixel));
}

// From here on it is only for reylib itself

struct RLVaryings
{
    float4 ScreenPosition : SV_Position;
    float2 TexCoord : TEXCOORD0;
    centroid float4 Color : TEXCOORD1;      // Multiplied by the alpha
    nointerpolation float4 TextureArea : TEXCOORD2;
    float3 Position : TEXCOORD3;
    float3 Normal : TEXCOORD4;
    float3 MeshPosition : TEXCOORD5;
    nointerpolation float4 Emission : TEXCOORD6;
};

#ifdef RL_VERTEX_STAGE

cbuffer RLVertexUniforms : register(b0, space1)
{
    float4x4 rlProjection;
};

// Three rows for each bone
ByteAddressBuffer rlBoneMatrices : register(t0, space0);

// Triangles that are sent every frame
struct RLBatchInput
{
    float3 Position : TEXCOORD0;
    float2 TexCoord : TEXCOORD1;
    float4 Color    : TEXCOORD2;
    float4 TextureArea : TEXCOORD3;
};

// Meshes, with one Instance for every time they are drawn
struct RLMeshInput
{
    float3 Position : TEXCOORD0;
    float2 TexCoord : TEXCOORD1;
    float4 Color    : TEXCOORD2;
    float4 InstanceRow0  : TEXCOORD3;
    float4 InstanceRow1  : TEXCOORD4;
    float4 InstanceRow2  : TEXCOORD5;
    float4 InstanceColor : TEXCOORD6;
    float4 InstanceEmission : TEXCOORD7;
    float3 Normal : TEXCOORD8;
};

struct RLBoneInput
{
    uint4 Bones    : TEXCOORD9;
    float4 Weights : TEXCOORD10;
    uint InstanceFirstBone : TEXCOORD11;
};

RLVaryings rlFinishVertex(RLVertex vertex, float4 textureArea, float4 emission)
{
#ifdef RL_HAS_VERTEX_MAIN
    VertexMain(vertex);
#endif

    RLVaryings output;
    output.ScreenPosition = mul(rlProjection, float4(vertex.Position, 1.0f));
    output.TexCoord = vertex.TexCoord;
    output.Color = float4(vertex.Color.rgb * vertex.Color.a, vertex.Color.a);
    output.TextureArea = textureArea;
    output.Position = vertex.Position;
    output.Normal = vertex.Normal;
    output.MeshPosition = vertex.MeshPosition;
    output.Emission = emission;
    return output;
}

// Keeps normals straight on the surface when the sides are scaled differently. Mirrored they point inside, rlGetNormal turns them around.
float3 rlTurnNormal(float3 row0, float3 row1, float3 row2, float3 normal)
{
    return float3(dot(cross(row1, row2), normal), dot(cross(row2, row0), normal), dot(cross(row0, row1), normal));
}

RLVaryings RLBatchEntry(RLBatchInput input)
{
    RLVertex vertex;
    vertex.Position = input.Position;
    vertex.Normal = 0.0f;
    vertex.TexCoord = input.TexCoord;
    vertex.Color = input.Color;
    vertex.MeshPosition = input.Position;
    return rlFinishVertex(vertex, input.TextureArea, 0.0f);
}

RLVaryings rlGetMeshVertex(RLMeshInput input, float3 meshPosition)
{
    float4 position = float4(input.Position, 1.0f);
    float3 normal = rlTurnNormal(input.InstanceRow0.xyz, input.InstanceRow1.xyz, input.InstanceRow2.xyz, input.Normal);

    RLVertex vertex;
    vertex.Position = float3(dot(input.InstanceRow0, position), dot(input.InstanceRow1, position), dot(input.InstanceRow2, position));
    vertex.Normal = normal / max(length(normal), 1e-20f);
    vertex.TexCoord = input.TexCoord;
    vertex.Color = input.Color * input.InstanceColor;
    vertex.MeshPosition = meshPosition;
    return rlFinishVertex(vertex, float4(-1e9f, -1e9f, 1e9f, 1e9f), input.InstanceEmission);
}

RLVaryings RLMeshEntry(RLMeshInput input)
{
    return rlGetMeshVertex(input, input.Position);
}

RLVaryings RLBoneMeshEntry(RLMeshInput input, RLBoneInput bones)
{
    float4 row0 = 0.0f, row1 = 0.0f, row2 = 0.0f;
    for (int i = 0; i < 4; i++)
    {
        uint address = (bones.InstanceFirstBone + bones.Bones[i]) * 48;
        row0 += asfloat(rlBoneMatrices.Load4(address)) * bones.Weights[i];
        row1 += asfloat(rlBoneMatrices.Load4(address + 16)) * bones.Weights[i];
        row2 += asfloat(rlBoneMatrices.Load4(address + 32)) * bones.Weights[i];
    }

    float3 meshPosition = input.Position;
    float4 position = float4(input.Position, 1.0f);
    input.Position = float3(dot(row0, position), dot(row1, position), dot(row2, position));
    input.Normal = rlTurnNormal(row0.xyz, row1.xyz, row2.xyz, input.Normal);
    return rlGetMeshVertex(input, meshPosition);
}

#else

float4 RLPixelEntry(RLVaryings input) : SV_Target0
{
    RLPixel pixel;
    pixel.TexCoord = input.TexCoord;
    pixel.Color = rlRemoveAlpha(input.Color);
    pixel.ScreenPosition = input.ScreenPosition.xy;
    pixel.Position = input.Position;
    pixel.MeshPosition = input.MeshPosition;
    pixel.Normal = input.Normal;
    pixel.Emission = input.Emission.rgb;
    pixel.Shininess = input.Emission.a;
    pixel.TextureArea = input.TextureArea;

    float4 color = PixelMain(pixel);
    color.a = saturate(color.a);
    if (rlHasHoles > 0.0f && color.a < 0.5f / 255.0f)
        discard;

    return float4(max(color.rgb, 0.0f) * color.a, color.a);
}

#endif
