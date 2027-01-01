#pragma once

#include <stddef.h>

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"
#include "reylib_textures.h"

// Shaders are small programs for the GPU, that decide the color of every pixel. They can also move vertices.
//
// They have to be compiled before the program runs, with tools/make_shader.py. See reylib_shader.hlsl for how to write them.
// The tool makes a C header, or a file for reylib_io_shader.h:
//
//     #include "glow.h"                                    // Made from glow.hlsl
//
//     RLShader glow = rlLoadShaderFromData(&GlowShader);
//     rlSetShaderFloat(glow, "Strength", 0.5f);
//
//     rlBeginShader(glow);
//     rlDrawTexture(texture, place, WHITE);
//     rlEndShader();

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Shaders that were compiled for another version can not be loaded, compile them again
#define RL_SHADER_VERSION 1

    // The size of all values of one shader together, in bytes
#define RL_MAX_SHADER_VALUES_SIZE 4096

    // Besides the one that is drawn
#define RL_MAX_SHADER_TEXTURES 7

    // What is in RLShaderData. The tool fills all of this in.

    typedef enum RLShaderFormat
    {
        RLSF_DXIL = 0,          // Direct3D 12
        RLSF_SPIRV,             // Vulkan
        RLSF_MSL,               // Metal, as text that ends with a 0

        RLSF_MAX
    }RLShaderFormat;

    typedef enum RLShaderStage
    {
        RLSS_VERTEX = 0,        // For shapes, textures and text
        RLSS_MESH,
        RLSS_BONE_MESH,
        RLSS_PIXEL,

        RLSS_MAX
    }RLShaderStage;

    typedef enum RLShaderValueType
    {
        RLSV_FLOAT = 0,
        RLSV_INT                // Also for uint and bool
    }RLShaderValueType;

    typedef struct RLShaderCode
    {
        const void* Code;
        uint32_t Size;
    }RLShaderCode;

    // A value in the shader that the program can set
    typedef struct RLShaderValue
    {
        char Name[32];
        RLShaderValueType Type;
        uint32_t Components;    // 1 to 4 for numbers and vectors, 16 for a matrix
        uint32_t Count;         // More than 1 for arrays
        uint32_t Offset;
    }RLShaderValue;

    typedef struct RLShaderTexture
    {
        char Name[32];
        uint32_t Number;
    }RLShaderTexture;

    // A compiled shader in CPU memory
    typedef struct RLShaderData
    {
        uint32_t Version;
        RLShaderCode Codes[RLSF_MAX][RLSS_MAX];     // A format that is missing has NULL for all of them

        const RLShaderValue* Values;
        uint32_t ValueCount;
        uint32_t ValuesSize;

        const RLShaderTexture* Textures;
        uint32_t TextureCount;

        void* Memory;           // From rlMemAlloc, and has everything else in it. NULL if it is part of the program.
    }RLShaderData;

    RL_API void rlDestroyShaderData(RLShaderData data);

    typedef struct RLShader
    {
        void* Shader;           // NULL if it could not be created
    }RLShader;

    // To load shaders from files, see reylib_io_shader.h. The data is not needed afterwards.
    RL_API RLShader rlLoadShaderFromData(const RLShaderData* data);
    RL_API void rlDestroyShader(RLShader shader);

    // Everything between these is drawn with the shader: textures, shapes, text, meshes and models.
    // A second rlBeginShader replaces the first. Also ends with the frame. Without a shader to use it changes nothing.
    // Render targets begin without one. To change a whole picture, draw it to a render target first, and then the texture of that with the shader.
    RL_API void rlBeginShader(RLShader shader);
    RL_API void rlEndShader(void);

    // These set the values of a shader, by their name in RL_VALUES. They begin as 0.
    // What was already drawn keeps the old values, so they can change between two things. Each change costs a draw call.
    // Returns false if the shader has no value with that name, or it has another type. Arrays need rlSetShaderValues.
    RL_API bool rlSetShaderFloat(RLShader shader, const char* name, float value);
    RL_API bool rlSetShaderInt(RLShader shader, const char* name, int32_t value);               // Also for bool
    RL_API bool rlSetShaderVector2F(RLShader shader, const char* name, RLVector2F value);
    RL_API bool rlSetShaderVector3F(RLShader shader, const char* name, RLVector3F value);
    RL_API bool rlSetShaderVector4F(RLShader shader, const char* name, RLVector4F value);
    RL_API bool rlSetShaderColor(RLShader shader, const char* name, RLColor value);             // For a float4, or a float3 without the alpha. From 0 to 1.
    RL_API bool rlSetShaderMatrix(RLShader shader, const char* name, const RLMatrix* value);

    // For arrays and everything else. Count is the number of elements, which can be fewer than the array has.
    // They have to be one after another without space between them, like an array of RLVector3F for a float3.
    RL_API bool rlSetShaderValues(RLShader shader, const char* name, const void* values, uint32_t count);

    // For RL_TEXTURE. The shader uses it until it is destroyed or another one is set, white takes its place if there is none.
    // Changes to the Filter and Wrap of the texture need another call.
    RL_API bool rlSetShaderTexture(RLShader shader, const char* name, RLTexture texture);

#if defined(__cplusplus)
}

static inline RLShader rlLoadShaderFromData(const RLShaderData& data) { return rlLoadShaderFromData(&data); }
static inline bool rlSetShaderMatrix(RLShader shader, const char* name, const RLMatrix& value) { return rlSetShaderMatrix(shader, name, &value); }
#endif
