// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional image file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_IMAGE_IMPLEMENTATION
//     #include "reylib_io_image.h"
//
// That file also needs stb_image.h, from the external folder, in its include path.
// Reads PNG, JPG, BMP, TGA, GIF (first frame), PSD, HDR, PIC and PNM. To leave formats out,
// define the STBI_NO_xxx or STBI_ONLY_xxx options of stb_image.h before the implementation.

#include <stddef.h>

#include "reylib_image.h"
#include "reylib_textures.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Both return an image with NULL Pixels on failure. Destroy images with rlDestroyImage.
    RLImage rlLoadImageFile(const char* filePath);
    RLImage rlLoadImageFromMemory(const void* fileData, size_t fileSize);

    // Returns a texture with a NULL Texture on failure. Destroy textures with rlDestroyTexture.
    RLTexture rlLoadTexture(const char* filePath);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_IMAGE_IMPLEMENTATION) && !defined(REYLIB_IO_IMAGE_IMPLEMENTED)
#define REYLIB_IO_IMAGE_IMPLEMENTED

#include <limits.h>

#include "reylib_memory.h"

// Private to this file, so a program can also use its own copy of stb_image
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION

// Paths are UTF-8 like all text in reylib
#if defined(_WIN32) && !defined(STBI_WINDOWS_UTF8)
#define STBI_WINDOWS_UTF8
#endif

// The pixels go straight into an RLImage, so they have to come from the library's memory functions
#define STBI_MALLOC(size) rlMemAlloc(size)
#define STBI_REALLOC(memory, size) rlMemRealloc(memory, size)
#define STBI_FREE(memory) rlMemFree(memory)

#include "stb_image.h"

static RLImage rlIoImageFromPixels(stbi_uc* pixels, int width, int height, int channels)
{
    static const RLPixelFormat formats[5] = { RLPF_NONE, RLPF_GRAY8, RLPF_GRAY_ALPHA8, RLPF_RGB8, RLPF_RGBA8 };

    RLImage image = { 0 };
    if (pixels)
    {
        image.Pixels = pixels;
        image.Width = (uint32_t)width;
        image.Height = (uint32_t)height;
        image.Format = formats[channels];
    }

    return image;
}

#if defined(__cplusplus)
extern "C" {
#endif

RLImage rlLoadImageFile(const char* filePath)
{
    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels = stbi_load(filePath, &width, &height, &channels, 0);
    return rlIoImageFromPixels(pixels, width, height, channels);
}

RLImage rlLoadImageFromMemory(const void* fileData, size_t fileSize)
{
    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels = NULL;
    if (fileData && fileSize <= INT_MAX)
        pixels = stbi_load_from_memory((const stbi_uc*)fileData, (int)fileSize, &width, &height, &channels, 0);

    return rlIoImageFromPixels(pixels, width, height, channels);
}

RLTexture rlLoadTexture(const char* filePath)
{
    RLImage image = rlLoadImageFile(filePath);
    RLTexture texture = rlLoadTextureFromImage(image);
    rlDestroyImage(image);
    return texture;
}

#if defined(__cplusplus)
}
#endif

#endif
