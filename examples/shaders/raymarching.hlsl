// A whole 3d world without any triangles
#include "reylib_shader.hlsl"

RL_VALUES
{
    float2 WindowSize;
    float Time;
    float3 Eye;
    float3 Right;           // These three are what the camera sees as right, up and forward
    float3 Up;
    float3 Forward;
};

// How far it is to the nearest thing
float GetDistance(float3 place)
{
    float ground = place.y;
    float3 repeated = float3(frac(place.x / 4.0f + 0.5f) * 4.0f - 2.0f, place.y, frac(place.z / 4.0f + 0.5f) * 4.0f - 2.0f);
    float ball = length(repeated - float3(0.0f, 0.9f + 0.3f * sin(Time + floor(place.x / 4.0f + 0.5f) + floor(place.z / 4.0f + 0.5f)), 0.0f)) - 0.7f;
    float3 corner = abs(repeated - float3(0.0f, 0.25f, 0.0f)) - float3(0.8f, 0.2f, 0.8f);
    float box = length(max(corner, 0.0f)) + min(max(corner.x, max(corner.y, corner.z)), 0.0f) - 0.05f;

    // A smooth minimum melts the ball and the box together
    float mixed = saturate(0.5f + 0.5f * (box - ball) / 0.3f);
    float thing = lerp(box, ball, mixed) - 0.3f * mixed * (1.0f - mixed);

    // Only the thing in this square of the world was checked. Those in the next ones are at least 1.1 behind its border.
    float next = 2.0f - max(abs(repeated.x), abs(repeated.z)) + 1.1f;
    return min(ground, min(thing, next));
}

float3 GetNormal(float3 place)
{
    float2 step = float2(0.001f, 0.0f);
    return normalize(float3(GetDistance(place + step.xyy) - GetDistance(place - step.xyy), GetDistance(place + step.yxy) - GetDistance(place - step.yxy), GetDistance(place + step.yyx) - GetDistance(place - step.yyx)));
}

// Goes as far as there is certainly nothing, again and again
float March(float3 start, float3 way, float furthest, out float nearest)
{
    float away = 0.02f;
    nearest = 1.0f;
    for (int i = 0; i < 110 && away < furthest; i++)
    {
        float free = GetDistance(start + way * away);
        nearest = min(nearest, free * 12.0f / away);
        if (free < 0.001f * (1.0f + away))
            return away;
        away += free;
    }
    return furthest;
}

float4 PixelMain(RLPixel pixel)
{
    float2 place = (pixel.Position.xy * 2.0f - WindowSize) / WindowSize.y;
    float3 way = normalize(Forward * 1.8f + Right * place.x - Up * place.y);
    float3 sky = lerp(float3(0.75f, 0.85f, 0.95f), float3(0.25f, 0.5f, 0.85f), saturate(way.y * 2.0f));
    float nearest;
    float away = March(Eye, way, 50.0f, nearest);
    if (away >= 50.0f)
        return float4(sky, 1.0f);

    float3 hit = Eye + way * away, normal = GetNormal(hit), toSun = normalize(float3(0.6f, 0.7f, 0.4f));
    float tile = lerp(0.35f, 0.55f, fmod(abs(floor(hit.x) + floor(hit.z)), 2.0f));
    float3 color = hit.y < 0.002f * (1.0f + away) ? lerp(0.45f, tile, exp(-away * 0.06f)) : 0.5f + 0.4f * cos(float3(0.0f, 2.0f, 4.0f) + floor(hit.x / 4.0f + 0.5f) * 1.7f + floor(hit.z / 4.0f + 0.5f));
    float shadow;
    March(hit + normal * 0.01f, toSun, 12.0f, shadow);
    float light = saturate(dot(normal, toSun)) * smoothstep(0.0f, 1.0f, shadow);
    color *= light * float3(1.0f, 0.95f, 0.85f) + 0.25f * (0.6f + 0.4f * normal.y) * sky;
    return float4(lerp(sky, color, exp(-away * away * 0.0012f)), 1.0f);
}
