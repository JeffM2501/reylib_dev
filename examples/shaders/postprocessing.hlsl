// Changes the whole picture, in one of several ways
#include "reylib_shader.hlsl"

RL_VALUES
{
    int Effect;
    float2 Pixel;           // The size of one pixel in the picture, from 0 to 1
};

float GetGray(float3 color)
{
    return dot(color, float3(0.3f, 0.59f, 0.11f));
}

float3 Get(RLPixel pixel, float x, float y)
{
    return rlGetSurfaceAt(pixel, pixel.TexCoord + Pixel * float2(x, y)).rgb;
}

float3 GetBlurred(RLPixel pixel, float distance, float darkest)
{
    float3 sum = 0.0f;
    for (int y = -3; y <= 3; y++)
        for (int x = -3; x <= 3; x++)
            sum += max(Get(pixel, x * distance, y * distance) - darkest, 0.0f);
    return sum / 49.0f;
}

// How much the picture changes around this pixel
float GetEdge(RLPixel pixel)
{
    float3 left = Get(pixel, -1, -1) + 2.0f * Get(pixel, -1, 0) + Get(pixel, -1, 1);
    float3 right = Get(pixel, 1, -1) + 2.0f * Get(pixel, 1, 0) + Get(pixel, 1, 1);
    float3 above = Get(pixel, -1, -1) + 2.0f * Get(pixel, 0, -1) + Get(pixel, 1, -1);
    float3 below = Get(pixel, -1, 1) + 2.0f * Get(pixel, 0, 1) + Get(pixel, 1, 1);
    return length(right - left) + length(below - above);
}

float4 PixelMain(RLPixel pixel)
{
    float3 color = Get(pixel, 0, 0);
    float gray = GetGray(color);
    float2 place = pixel.TexCoord / Pixel;

    if (Effect == 1)
        color = gray;
    else if (Effect == 2)                   // Few colors
        color = floor(color * 5.0f + 0.5f) / 5.0f;
    else if (Effect == 3)                   // Large pixels
    {
        float2 middle = (floor(place / 8.0f) + 0.5f) * 8.0f;
        color = Get(pixel, middle.x - place.x, middle.y - place.y);
    }
    else if (Effect == 4)                   // Blur
        color = GetBlurred(pixel, 1.5f, 0.0f);
    else if (Effect == 5)                   // Bright things glow
        color += GetBlurred(pixel, 3.0f, 0.6f) * 2.5f;
    else if (Effect == 6)                   // Only edges
        color = GetEdge(pixel);
    else if (Effect == 7)                   // Drawn with lines, more of them where it is dark
    {
        float ink = 1.0f;
        if (gray < 0.75f && frac((place.x + place.y) / 8.0f) < 0.2f) ink = 0.0f;
        if (gray < 0.55f && frac((place.x - place.y) / 8.0f) < 0.2f) ink = 0.0f;
        if (gray < 0.35f && frac((place.x + place.y) / 8.0f + 0.5f) < 0.2f) ink = 0.0f;
        color = ink * (GetEdge(pixel) > 0.8f ? 0.0f : 1.0f);
    }
    else if (Effect == 8)                   // Each color is its own grid of dots
    {
        float2 turned = float2(place.x + place.y, place.x - place.y) * 0.707f / 6.0f;
        float dots = 0.5f + 0.25f * (sin(turned.x * 6.283f) + sin(turned.y * 6.283f));
        color = smoothstep(dots - 0.1f, dots + 0.1f, color);
    }
    else if (Effect == 9)                   // A night vision device
        color = float3(0.1f, 1.0f, 0.2f) * (gray * 1.3f) * (0.8f + 0.2f * sin(place.y * 2.0f)) * saturate(1.4f - 1.6f * length(pixel.TexCoord - 0.5f));
    return float4(color, 1.0f);
}
