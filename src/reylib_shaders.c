#include "reylib_shaders.h"

#include "reylib_gpu.h"
#include "reylib_memory.h"
#include "reylib_log.h"

// Arrays have every element at a multiple of this
#define ARRAY_ALIGNMENT 16

static uint32_t GetStride(const RLShaderValue* value)
{
    uint32_t size = value->Components * 4;
    return (size + ARRAY_ALIGNMENT - 1) / ARRAY_ALIGNMENT * ARRAY_ALIGNMENT;
}

static bool IsName(const char name[32])
{
    return name[0] && SDL_strnlen(name, 32) < 32;
}

// Files can have anything in them
static bool IsValid(const RLShaderData* data)
{
    if (data->ValuesSize > RL_MAX_SHADER_VALUES_SIZE || (data->ValueCount > 0 && !data->Values) || (data->TextureCount > 0 && !data->Textures))
        return false;

    if (data->ValueCount > RL_MAX_SHADER_VALUES_SIZE || data->TextureCount > RL_MAX_SHADER_TEXTURES)
        return false;

    for (uint32_t i = 0; i < data->ValueCount; i++)
    {
        const RLShaderValue* value = &data->Values[i];
        bool isComponents = (value->Components >= 1 && value->Components <= 4) || value->Components == 16;
        if (!isComponents || !IsName(value->Name) || value->Count == 0 || value->Count > RL_MAX_SHADER_VALUES_SIZE || value->Offset > data->ValuesSize)
            return false;

        if (value->Offset + (value->Count - 1) * GetStride(value) + value->Components * 4 > data->ValuesSize)
            return false;
    }

    for (uint32_t i = 0; i < data->TextureCount; i++)
    {
        if (!IsName(data->Textures[i].Name) || data->Textures[i].Number < 1 || data->Textures[i].Number > RL_MAX_SHADER_TEXTURES)
            return false;
    }

    // Text without an end
    for (int i = 0; i < RLSS_MAX; i++)
    {
        const RLShaderCode* code = &data->Codes[RLSF_MSL][i];
        if (code->Code && code->Size > 0 && ((const char*)code->Code)[code->Size - 1] != 0)
            return false;
    }

    return true;
}

void rlDestroyShaderData(RLShaderData data)
{
    rlMemFree(data.Memory);
}

RLShader rlLoadShaderFromData(const RLShaderData* data)
{
    RLShader shader = { 0 };
    if (data->Version != RL_SHADER_VERSION)
    {
        // Data that failed to load has the version 0, and was already reported
        if (data->Version != 0)
            RL_LOG_WARNING("SHADER: A shader was made for another version of reylib, compile it again");
        return shader;
    }

    if (IsValid(data))
        shader.Shader = rlGpuCreateShader(data);
    return shader;
}

void rlDestroyShader(RLShader shader)
{
    rlGpuDestroyShader((RLGpuShader*)shader.Shader);
}

void rlBeginShader(RLShader shader)
{
    rlGpuSetShader((RLGpuShader*)shader.Shader);
}

void rlEndShader(void)
{
    rlGpuSetShader(NULL);
}

static const RLShaderValue* FindValue(RLShader shader, const char* name)
{
    const RLGpuShader* gpuShader = (const RLGpuShader*)shader.Shader;
    for (uint32_t i = 0; gpuShader && name && i < gpuShader->ValueCount; i++)
    {
        if (SDL_strcmp(gpuShader->Values[i].Name, name) == 0)
            return &gpuShader->Values[i];
    }
    return NULL;
}

static bool SetValue(RLShader shader, const RLShaderValue* value, const void* elements, uint32_t count)
{
    uint32_t size = value->Components * 4;
    uint8_t* destination = ((RLGpuShader*)shader.Shader)->ValueData + value->Offset;
    for (uint32_t i = 0; i < count; i++)
        SDL_memcpy(destination + i * GetStride(value), (const uint8_t*)elements + i * size, size);
    return true;
}

static bool SetSingle(RLShader shader, const char* name, RLShaderValueType type, uint32_t components, const void* element)
{
    const RLShaderValue* value = FindValue(shader, name);
    if (!value || value->Type != type || value->Components != components || value->Count != 1)
        return false;

    return SetValue(shader, value, element, 1);
}

bool rlSetShaderFloat(RLShader shader, const char* name, float value)
{
    return SetSingle(shader, name, RLSV_FLOAT, 1, &value);
}

bool rlSetShaderInt(RLShader shader, const char* name, int32_t value)
{
    return SetSingle(shader, name, RLSV_INT, 1, &value);
}

bool rlSetShaderVector2F(RLShader shader, const char* name, RLVector2F value)
{
    return SetSingle(shader, name, RLSV_FLOAT, 2, &value);
}

bool rlSetShaderVector3F(RLShader shader, const char* name, RLVector3F value)
{
    return SetSingle(shader, name, RLSV_FLOAT, 3, &value);
}

bool rlSetShaderVector4F(RLShader shader, const char* name, RLVector4F value)
{
    return SetSingle(shader, name, RLSV_FLOAT, 4, &value);
}

bool rlSetShaderColor(RLShader shader, const char* name, RLColor value)
{
    const float color[4] = { value.R / 255.0f, value.G / 255.0f, value.B / 255.0f, value.A / 255.0f };
    return SetSingle(shader, name, RLSV_FLOAT, 4, color) || SetSingle(shader, name, RLSV_FLOAT, 3, color);
}

bool rlSetShaderMatrix(RLShader shader, const char* name, const RLMatrix* value)
{
    return SetSingle(shader, name, RLSV_FLOAT, 16, value->M);
}

bool rlSetShaderValues(RLShader shader, const char* name, const void* values, uint32_t count)
{
    const RLShaderValue* value = FindValue(shader, name);
    if (!value || !values || count > value->Count)
        return false;

    return SetValue(shader, value, values, count);
}

bool rlSetShaderTexture(RLShader shader, const char* name, RLTexture texture)
{
    RLGpuShader* gpuShader = (RLGpuShader*)shader.Shader;
    for (uint32_t i = 0; gpuShader && name && i < gpuShader->TextureCount; i++)
    {
        if (SDL_strcmp(gpuShader->Textures[i].Name, name) == 0)
        {
            rlGpuSetShaderTexture(gpuShader, gpuShader->Textures[i].Number, &texture);
            return true;
        }
    }
    return false;
}
