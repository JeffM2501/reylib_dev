#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // How the bytes of a pixel are laid out in memory, 8 bits per channel
    typedef enum RLPixelFormat
    {
        RLPF_NONE = 0,
        RLPF_GRAY8,             // 1 byte, gray
        RLPF_GRAY_ALPHA8,       // 2 bytes, gray then alpha
        RLPF_RGB8,              // 3 bytes, red, green, blue
        RLPF_RGBA8              // 4 bytes, red, green, blue, alpha
    }RLPixelFormat;

    // Pixels in CPU memory, rows from top to bottom with no padding between them.
    // Pixels has to come from rlMemAlloc, rlDestroyImage frees it. It is NULL in an image that failed to load.
    typedef struct RLImage
    {
        void* Pixels;

        uint32_t Width;
        uint32_t Height;

        RLPixelFormat Format;
    }RLImage;

    // To load images from files, see reylib_io_image.h
    RL_API RLImage rlNewImage(uint32_t width, uint32_t height, bool hasAlpha, RLColor background);

    RL_API void rlDestroyImage(RLImage image);

    // One pixel, from the top left. Outside of the image, get returns BLANK and set does nothing.
    // Images without alpha are opaque, and images without colors keep only how bright the color is.
    RL_API RLColor rlGetImagePixel(RLImage image, uint32_t x, uint32_t y);
    RL_API void rlSetImagePixel(RLImage image, uint32_t x, uint32_t y, RLColor color);

    // The size of one pixel in bytes
    RL_API uint32_t rlGetPixelFormatSize(RLPixelFormat format);

#if defined(__cplusplus)
}
#endif
