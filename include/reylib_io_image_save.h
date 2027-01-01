// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional image file saving, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
//     #include "reylib_io_image_save.h"
//
// That file also needs stb_image_write.h, from the external folder, in its include path.

#include <stddef.h>

#include "reylib_image.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // The end of the path decides the format: .png, .bmp, .tga or .jpg. Only PNG and TGA always keep the alpha.
    // Replaces a file that is already there. Returns false on failure.
    bool rlSaveImage(RLImage image, const char* filePath);

    // The same file in memory, for example to send it somewhere. The format is the end of a path, such as ".png".
    // Size gets the number of bytes. Returns NULL on failure. Free it with rlMemFree.
    void* rlSaveImageToMemory(RLImage image, const char* format, size_t* size);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION) && !defined(REYLIB_IO_IMAGE_SAVE_IMPLEMENTED)
#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTED

#include <limits.h>
#include <string.h>

#include "reylib_memory.h"

// Private to this file, so a program can also use its own copy of stb_image_write
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION

// Paths are UTF-8 like all text in reylib
#if defined(_WIN32) && !defined(STBIW_WINDOWS_UTF8)
#define STBIW_WINDOWS_UTF8
#endif

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

#include "stb_image_write.h"

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// Ignores the case, extension has to be in lower case
static bool rlIoImageHasExtension(const char* filePath, const char* extension)
{
    size_t pathLength = strlen(filePath);
    size_t length = strlen(extension);
    if (pathLength < length)
        return false;

    const char* end = filePath + pathLength - length;
    for (size_t i = 0; i < length; i++)
    {
        char letter = end[i];
        if (letter >= 'A' && letter <= 'Z')
            letter = (char)(letter - 'A' + 'a');
        if (letter != extension[i])
            return false;
    }
    return true;
}

typedef struct rlIoImageFile
{
    unsigned char* Data;
    size_t Size;
    size_t Capacity;
    bool HasFailed;
}rlIoImageFile;

static void rlIoImageAppend(void* context, void* data, int size)
{
    rlIoImageFile* file = (rlIoImageFile*)context;
    if (file->HasFailed || size <= 0)
        return;

    size_t needed = file->Size + (size_t)size;
    if (needed > file->Capacity)
    {
        size_t capacity = needed * 2;
        unsigned char* larger = (unsigned char*)rlMemRealloc(file->Data, capacity);
        if (!larger)
        {
            file->HasFailed = true;
            return;
        }
        file->Data = larger;
        file->Capacity = capacity;
    }

    memcpy(file->Data + file->Size, data, (size_t)size);
    file->Size = needed;
}

// stb_image_write counts bytes with int
static bool rlIoImageCanSave(const RLImage* image)
{
    return image->Pixels && rlGetPixelFormatSize(image->Format) > 0 && image->Width > 0 && image->Height > 0 && image->Width <= INT_MAX / 8 / image->Height;
}

#if defined(__cplusplus)
extern "C" {
#endif

void* rlSaveImageToMemory(RLImage image, const char* format, size_t* size)
{
    if (size)
        *size = 0;
    if (!size || !format || !rlIoImageCanSave(&image))
        return NULL;

    rlIoImageFile file = { NULL, 0, 0, false };
    int width = (int)image.Width;
    int height = (int)image.Height;
    int channels = (int)rlGetPixelFormatSize(image.Format);
    int result = 0;

    if (rlIoImageHasExtension(format, ".png"))
        result = stbi_write_png_to_func(rlIoImageAppend, &file, width, height, channels, image.Pixels, width * channels);
    else if (rlIoImageHasExtension(format, ".bmp"))
        result = stbi_write_bmp_to_func(rlIoImageAppend, &file, width, height, channels, image.Pixels);
    else if (rlIoImageHasExtension(format, ".tga"))
        result = stbi_write_tga_to_func(rlIoImageAppend, &file, width, height, channels, image.Pixels);
    else if (rlIoImageHasExtension(format, ".jpg") || rlIoImageHasExtension(format, ".jpeg"))
        result = stbi_write_jpg_to_func(rlIoImageAppend, &file, width, height, channels, image.Pixels, 90);

    if (!result || file.HasFailed)
    {
        rlMemFree(file.Data);
        return NULL;
    }

    *size = file.Size;
    return file.Data;
}

bool rlSaveImage(RLImage image, const char* filePath)
{
    int channels = (int)rlGetPixelFormatSize(image.Format);
    if (!filePath || !rlIoImageCanSave(&image))
        return false;

    int width = (int)image.Width;
    int height = (int)image.Height;

    if (rlIoImageHasExtension(filePath, ".png"))
        return stbi_write_png(filePath, width, height, channels, image.Pixels, width * channels) != 0;
    if (rlIoImageHasExtension(filePath, ".bmp"))
        return stbi_write_bmp(filePath, width, height, channels, image.Pixels) != 0;
    if (rlIoImageHasExtension(filePath, ".tga"))
        return stbi_write_tga(filePath, width, height, channels, image.Pixels) != 0;
    if (rlIoImageHasExtension(filePath, ".jpg") || rlIoImageHasExtension(filePath, ".jpeg"))
        return stbi_write_jpg(filePath, width, height, channels, image.Pixels, 90) != 0;

    return false;
}

#if defined(__cplusplus)
}
#endif

#endif
