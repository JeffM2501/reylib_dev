// Uses everything that a shader can have. For api_test.
#include "reylib_shader.hlsl"

RL_VALUES
{
    float4x4 Turn;              // Of the red, green and blue of Tint
    float4 Tint;
    float3 Offset;              // Moves the vertices
    float Single;
    float2 Pair;
    int Mode;                   // What PixelMain shows
    bool Flag;
    int2 Whole;
    float NotUsed;
    float3 Triples[2];
    float List[3];
};

RL_TEXTURE(Second, 1);
RL_TEXTURE(Third, 3);

void VertexMain(inout RLVertex vertex)
{
    vertex.Position += Offset;
}

float4 PixelMain(RLPixel pixel)
{
    switch (Mode)
    {
    case 0: return float4(mul(Turn, float4(Tint.rgb, 1.0f)).rgb, Tint.a);
    case 1: return float4(Single, Pair, 1.0f);
    case 2: return float4(Whole / 255.0f, Flag ? 1.0f : 0.0f, 1.0f);
    case 3: return float4(Triples[1], 1.0f);
    case 4: return float4(List[0], List[1], List[2], 1.0f);
    case 5: return rlSampleTexture(Second, pixel.TexCoord);
    case 6: return rlSampleTexture(Third, pixel.TexCoord);
    case 7: return float4(pixel.ScreenPosition / 255.0f, rlTargetSize.x / 255.0f, 1.0f);
    case 8: return float4(pixel.Position.xy / 255.0f, 0.0f, 1.0f);
    case 9: return float4(pixel.MeshPosition + 0.5f, 1.0f);
    case 10: return float4(rlGetNormal(pixel) * 0.5f + 0.5f, 1.0f);
    default: return rlGetSurface(pixel);
    }
}
