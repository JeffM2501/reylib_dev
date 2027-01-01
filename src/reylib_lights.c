#include "reylib_lights.h"
#include "reylib_gpu.h"
#include "reylib_math.h"

RLLight rlMakeDirectionalLight(RLVector3F direction, RLColor color)
{
    RLLight light = { 0 };
    light.Type = RLLT_DIRECTIONAL_LIGHT;
    light.Color = color;
    light.Brightness = 1;
    light.Direction = direction;
    return light;
}

RLLight rlMakePointLight(RLPoint3F position, float range, RLColor color)
{
    RLLight light = { 0 };
    light.Type = RLLT_POINT_LIGHT;
    light.Color = color;
    light.Brightness = 1;
    light.Position = position;
    light.Range = range;
    return light;
}

RLLight rlMakeSpotLight(RLPoint3F position, RLVector3F direction, float range, float angle, RLColor color)
{
    RLLight light = rlMakePointLight(position, range, color);
    light.Type = RLLT_SPOT_LIGHT;
    light.Direction = direction;
    light.Angle = angle;
    return light;
}

// Returns false if it would not be seen
static bool ConvertLight(const RLLight* light, RLGpuLight* result)
{
    RLVector3F direction = rlVector3FNormalize(light->Direction);
    bool hasDirection = rlVector3FLengthSqr(direction) > 0;
    if (!(light->Brightness > 0) || (light->Type != RLLT_POINT_LIGHT && !hasDirection) || (light->Type != RLLT_DIRECTIONAL_LIGHT && !(light->Range > 0)))
        return false;

    *result = (RLGpuLight){ 0 };
    result->Color[0] = light->Color.R / 255.0f * light->Brightness;
    result->Color[1] = light->Color.G / 255.0f * light->Brightness;
    result->Color[2] = light->Color.B / 255.0f * light->Brightness;

    result->Direction[0] = direction.X;
    result->Direction[1] = direction.Y;
    result->Direction[2] = direction.Z;
    if (light->Type == RLLT_DIRECTIONAL_LIGHT)
        return true;

    result->Position[0] = light->Position.X;
    result->Position[1] = light->Position.Y;
    result->Position[2] = light->Position.Z;
    result->Position[3] = 1 / light->Range;

    // A cone that is wider than everything
    result->Direction[3] = -2;
    result->Color[3] = 1;
    if (light->Type == RLLT_SPOT_LIGHT)
    {
        // The outer fifth is the soft edge
        float edge = SDL_clamp(light->Angle, 0.0f, 360.0f) / 2 * RL_DEG2RAD;
        result->Direction[3] = cosf(edge);
        result->Color[3] = 1 / SDL_max(cosf(edge * 0.8f) - cosf(edge), 0.0001f);
    }
    return true;
}

void rlBeginLights(const RLLight* lights, uint32_t count, RLColor ambient)
{
    RLGpuLights result = { 0 };
    uint32_t used = 0;
    for (uint32_t i = 0; lights && i < count && used < RL_MAX_LIGHTS; i++)
    {
        if (ConvertLight(&lights[i], &result.Lights[used]))
            used++;
    }

    result.Ambient[0] = ambient.R / 255.0f;
    result.Ambient[1] = ambient.G / 255.0f;
    result.Ambient[2] = ambient.B / 255.0f;
    result.Ambient[3] = (float)used;
    rlGpuSetLights(&result);
}

void rlEndLights(void)
{
    rlGpuSetLights(NULL);
}
