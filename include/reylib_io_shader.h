// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional loading of shader files, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_SHADER_IMPLEMENTATION
//     #include "reylib_io_shader.h"
//
// Reads the .rlshader files that tools/make_shader.py makes. They are programs, so only load those that you trust.

#include <stddef.h>

#include "reylib_shaders.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Returns a shader with a NULL Shader on failure. Destroy shaders with rlDestroyShader.
    RLShader rlLoadShader(const char* filePath);

    // Both return data with a Version of 0 on failure. Destroy it with rlDestroyShaderData.
    RLShaderData rlLoadShaderData(const char* filePath);
    RLShaderData rlLoadShaderDataFromMemory(const void* fileData, size_t fileSize);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_SHADER_IMPLEMENTATION) && !defined(REYLIB_IO_SHADER_IMPLEMENTED)
#define REYLIB_IO_SHADER_IMPLEMENTED

#include <stdio.h>
#include <string.h>

#include "reylib_io_open.h"
#include "reylib_memory.h"

// The rest of a file, in numbers of 4 bytes with the smallest first
typedef struct RLIoShaderReader
{
    const unsigned char* Data;
    size_t Size;
}RLIoShaderReader;

// NULL if there is not that much left
static const unsigned char* rlIoShaderRead(RLIoShaderReader* reader, size_t size)
{
    if (size > reader->Size)
        return NULL;

    const unsigned char* data = reader->Data;
    reader->Data += size;
    reader->Size -= size;
    return data;
}

static uint32_t rlIoShaderNumber(const unsigned char* data)
{
    return data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

// Takes the file, which has to come from rlMemAlloc
static RLShaderData rlIoShaderParse(unsigned char* file, size_t fileSize)
{
    const size_t nameSize = sizeof(((RLShaderValue*)0)->Name);
    const size_t valueSize = nameSize + 16, textureSize = nameSize + 4;

    RLShaderData data = { 0 };
    RLIoShaderReader reader = { file, fileSize };
    const unsigned char* header = rlIoShaderRead(&reader, 28);
    if (!header || memcmp(header, "RLSH", 4) != 0)
    {
        rlMemFree(file);
        return data;
    }

    // The library says what is wrong with another version, it may be completely different after this
    uint32_t version = rlIoShaderNumber(header + 4);
    if (version != RL_SHADER_VERSION)
    {
        data.Version = version;
        data.Memory = file;
        return data;
    }

    uint32_t checksum = 0x811c9dc5u;
    for (size_t i = 12; i < fileSize; i++)
        checksum = (checksum ^ file[i]) * 0x01000193u;

    uint32_t valueCount = rlIoShaderNumber(header + 16);
    uint32_t textureCount = rlIoShaderNumber(header + 20);
    uint32_t codeCount = rlIoShaderNumber(header + 24);
    bool isValid = checksum == rlIoShaderNumber(header + 8) && valueCount <= reader.Size / valueSize && textureCount <= reader.Size / textureSize;

    // The code stays in the file, the values and textures come after it
    size_t listStart = (fileSize + 15) / 16 * 16;
    size_t listSize = isValid ? valueCount * sizeof(RLShaderValue) + textureCount * sizeof(RLShaderTexture) : 0;
    unsigned char* memory = isValid ? (unsigned char*)rlMemRealloc(file, listStart + listSize + 1) : NULL;
    if (!memory)
    {
        rlMemFree(file);
        return data;
    }

    reader.Data = memory + 28;
    RLShaderValue* values = (RLShaderValue*)(memory + listStart);
    RLShaderTexture* textures = (RLShaderTexture*)(values + valueCount);

    for (uint32_t i = 0; isValid && i < valueCount; i++)
    {
        const unsigned char* item = rlIoShaderRead(&reader, valueSize);
        isValid = item && rlIoShaderNumber(item + nameSize) <= RLSV_INT;
        if (!isValid)
            break;

        memcpy(values[i].Name, item, nameSize);
        values[i].Type = (RLShaderValueType)rlIoShaderNumber(item + nameSize);
        values[i].Components = rlIoShaderNumber(item + nameSize + 4);
        values[i].Count = rlIoShaderNumber(item + nameSize + 8);
        values[i].Offset = rlIoShaderNumber(item + nameSize + 12);
    }

    for (uint32_t i = 0; isValid && i < textureCount; i++)
    {
        const unsigned char* item = rlIoShaderRead(&reader, textureSize);
        isValid = item != NULL;
        if (!isValid)
            break;

        memcpy(textures[i].Name, item, nameSize);
        textures[i].Number = rlIoShaderNumber(item + nameSize);
    }

    for (uint32_t i = 0; isValid && i < codeCount; i++)
    {
        const unsigned char* item = rlIoShaderRead(&reader, 12);
        uint32_t format = item ? rlIoShaderNumber(item) : 0;
        uint32_t stage = item ? rlIoShaderNumber(item + 4) : 0;
        uint32_t size = item ? rlIoShaderNumber(item + 8) : 0;
        const unsigned char* code = item && size % 4 == 0 ? rlIoShaderRead(&reader, size) : NULL;
        isValid = code && stage < RLSS_MAX;

        // Formats that are not known can be ignored
        if (isValid && format < RLSF_MAX)
        {
            data.Codes[format][stage].Code = code;
            data.Codes[format][stage].Size = size;
        }
    }

    if (!isValid)
    {
        RLShaderData empty = { 0 };
        rlMemFree(memory);
        return empty;
    }

    data.Version = version;
    data.Values = values;
    data.ValueCount = valueCount;
    data.ValuesSize = rlIoShaderNumber(memory + 12);
    data.Textures = textures;
    data.TextureCount = textureCount;
    data.Memory = memory;
    return data;
}

#if defined(__cplusplus)
extern "C" {
#endif

RLShaderData rlLoadShaderDataFromMemory(const void* fileData, size_t fileSize)
{
    RLShaderData empty = { 0 };
    unsigned char* copy = fileData && fileSize > 0 ? (unsigned char*)rlMemAlloc(fileSize) : NULL;
    if (!copy)
        return empty;

    memcpy(copy, fileData, fileSize);
    return rlIoShaderParse(copy, fileSize);
}

RLShaderData rlLoadShaderData(const char* filePath)
{
    RLShaderData empty = { 0 };
    FILE* file = rlIoOpenFile(filePath);
    if (!file)
        return empty;

    unsigned char* data = NULL;
    size_t size = 0, count = 0;
    do
    {
        const size_t step = 65536;
        unsigned char* larger = (unsigned char*)rlMemRealloc(data, size + step);
        if (!larger)
            break;

        data = larger;
        count = fread(data + size, 1, step, file);
        size += count;
    } while (count > 0);

    bool isComplete = feof(file) && !ferror(file);
    fclose(file);
    if (!isComplete)
    {
        rlMemFree(data);
        return empty;
    }
    return rlIoShaderParse(data, size);
}

RLShader rlLoadShader(const char* filePath)
{
    RLShaderData data = rlLoadShaderData(filePath);
    RLShader shader = rlLoadShaderFromData(&data);
    rlDestroyShaderData(data);
    return shader;
}

#if defined(__cplusplus)
}
#endif

#endif
