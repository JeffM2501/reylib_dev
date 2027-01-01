// A box with round corners, a border and a shadow, from one formula
#include "reylib_shader.hlsl"

RL_VALUES
{
    float4 Box;             // X, Y, width and height
    float4 Radii;           // Upper left, upper right, lower right, lower left
    float Border;
    float4 BorderColor;
    float Shadow;
};

// Negative inside of the box
float GetDistance(float2 place)
{
    float2 half = Box.zw * 0.5f, offset = place - Box.xy - half;
    float radius = offset.x < 0.0f ? (offset.y < 0.0f ? Radii.x : Radii.w) : (offset.y < 0.0f ? Radii.y : Radii.z);
    float2 corner = abs(offset) - half + radius;
    return length(max(corner, 0.0f)) + min(max(corner.x, corner.y), 0.0f) - radius;
}

float4 PixelMain(RLPixel pixel)
{
    float away = GetDistance(pixel.Position.xy);
    float inside = saturate(0.5f - away), border = saturate(0.5f + away + Border);
    float4 color = lerp(pixel.Color, BorderColor, border);

    float shadow = Shadow > 0.0f ? 0.4f * (1.0f - smoothstep(-Shadow, Shadow, GetDistance(pixel.Position.xy - Shadow * 0.4f))) : 0.0f;
    float alpha = lerp(shadow, 1.0f, inside * color.a);
    return float4(color.rgb * inside * color.a / max(alpha, 0.001f), alpha);
}
