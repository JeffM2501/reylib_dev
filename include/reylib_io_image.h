// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional image file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_IMAGE_IMPLEMENTATION
//     #include "reylib_io_image.h"
//
// That file also needs stb_image.h, from the external folder, in its include path.
// Reads PNG, JPG, BMP, TGA, GIF, PSD, HDR, PIC and PNM. To leave formats out,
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

#if !defined(REYLIB_IO_IMAGE_TYPES)
#define REYLIB_IO_IMAGE_TYPES
    // All pictures of an animated GIF, equally large and each complete on its own. Other files are an animation with one picture.
    typedef struct RLImageAnimation
    {
        RLImage* Images;            // NULL on failure
        float* Durations;           // How long to show each of them, in seconds
        uint32_t ImageCount;
    }RLImageAnimation;
#endif

    RLImageAnimation rlLoadImageAnimation(const char* filePath);
    RLImageAnimation rlLoadImageAnimationFromMemory(const void* fileData, size_t fileSize);
    void rlDestroyImageAnimation(RLImageAnimation animation);

    // Returns a texture with a NULL Texture on failure. Destroy textures with rlDestroyTexture.
    RLTexture rlLoadTexture(const char* filePath);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_IMAGE_IMPLEMENTATION) && !defined(REYLIB_IO_IMAGE_IMPLEMENTED)
#define REYLIB_IO_IMAGE_IMPLEMENTED

#include <limits.h>
#include <string.h>

#include "reylib_io_open.h"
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

// Adds a copy of a picture with 4 channels. Returns false without memory.
static bool rlIoImageAddFrame(RLImageAnimation* animation, const stbi_uc* pixels, int width, int height, float duration)
{
    size_t count = (size_t)animation->ImageCount + 1;
    RLImage* images = (RLImage*)rlMemRealloc(animation->Images, count * sizeof(RLImage));
    if (!images)
        return false;
    animation->Images = images;

    float* durations = (float*)rlMemRealloc(animation->Durations, count * sizeof(float));
    if (!durations)
        return false;
    animation->Durations = durations;

    size_t size = (size_t)width * (size_t)height * 4;
    stbi_uc* copy = (stbi_uc*)rlMemAlloc(size);
    if (!copy)
        return false;
    memcpy(copy, pixels, size);

    images[count - 1] = rlIoImageFromPixels(copy, width, height, 4);
    durations[count - 1] = duration;
    animation->ImageCount++;
    return true;
}

#if !defined(STBI_NO_GIF)
// stbi_load_gif_from_memory reads the wrong memory in files where a picture goes back to the one before the last
static bool rlIoImageAddGifFrames(RLImageAnimation* animation, const stbi_uc* data, int size)
{
    stbi__context context;
    stbi__start_mem(&context, data, size);

    stbi__gif* gif = (stbi__gif*)rlMemAlloc(sizeof(stbi__gif));
    if (!gif)
        return false;
    memset(gif, 0, sizeof(stbi__gif));

    bool isComplete = true;
    while (isComplete)
    {
        stbi_uc* twoBack = animation->ImageCount >= 2 ? (stbi_uc*)animation->Images[animation->ImageCount - 2].Pixels : NULL;
        int channels = 0;
        stbi_uc* pixels = stbi__gif_load_next(&context, gif, &channels, 4, twoBack);

        // At the end it returns the context. A damaged file keeps the pictures before the damage.
        if (!pixels || pixels == (stbi_uc*)&context)
            break;

        isComplete = rlIoImageAddFrame(animation, pixels, gif->w, gif->h, (float)gif->delay / 1000.0f);
    }

    rlMemFree(gif->out);
    rlMemFree(gif->history);
    rlMemFree(gif->background);
    rlMemFree(gif);
    return isComplete;
}
#endif

#if defined(__cplusplus)
extern "C" {
#endif

void rlDestroyImageAnimation(RLImageAnimation animation)
{
    for (uint32_t i = 0; i < animation.ImageCount; i++)
        rlDestroyImage(animation.Images[i]);
    rlMemFree(animation.Images);
    rlMemFree(animation.Durations);
}

RLImageAnimation rlLoadImageAnimationFromMemory(const void* fileData, size_t fileSize)
{
    RLImageAnimation animation = { NULL, NULL, 0 };
    if (!fileData || fileSize == 0 || fileSize > INT_MAX)
        return animation;

    bool isLoaded = false;

#if !defined(STBI_NO_GIF)
    bool isGif = fileSize >= 4 && memcmp(fileData, "GIF8", 4) == 0;
    if (isGif)
        isLoaded = rlIoImageAddGifFrames(&animation, (const stbi_uc*)fileData, (int)fileSize);
#else
    bool isGif = false;
#endif

    if (!isGif)
    {
        int width = 0, height = 0, channels = 0;
        stbi_uc* pixels = stbi_load_from_memory((const stbi_uc*)fileData, (int)fileSize, &width, &height, &channels, 4);
        isLoaded = pixels && rlIoImageAddFrame(&animation, pixels, width, height, 0);
        stbi_image_free(pixels);
    }

    if (!isLoaded || animation.ImageCount == 0)
    {
        rlDestroyImageAnimation(animation);
        animation.Images = NULL;
        animation.Durations = NULL;
        animation.ImageCount = 0;
    }
    return animation;
}

RLImageAnimation rlLoadImageAnimation(const char* filePath)
{
    RLImageAnimation animation = { NULL, NULL, 0 };
    FILE* file = rlIoOpenFile(filePath);
    if (!file)
        return animation;

    long size = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : 0;
    void* data = size > 0 && fseek(file, 0, SEEK_SET) == 0 ? rlMemAlloc((size_t)size) : NULL;
    if (data && fread(data, 1, (size_t)size, file) == (size_t)size)
        animation = rlLoadImageAnimationFromMemory(data, (size_t)size);

    rlMemFree(data);
    fclose(file);
    return animation;
}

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
