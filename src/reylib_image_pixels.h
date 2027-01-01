#pragma once

#include <stdint.h>

#include "reylib_image.h"

// One pixel of an image for code that goes through many of them, without checking anything

static inline RLColor ReadPixel(const uint8_t* pixel, RLPixelFormat format)
{
    switch (format)
    {
    case RLPF_GRAY8:
        return (RLColor) { pixel[0], pixel[0], pixel[0], 255 };
    case RLPF_GRAY_ALPHA8:
        return (RLColor) { pixel[0], pixel[0], pixel[0], pixel[1] };
    case RLPF_RGB8:
        return (RLColor) { pixel[0], pixel[1], pixel[2], 255 };
    default:
        return (RLColor) { pixel[0], pixel[1], pixel[2], pixel[3] };
    }
}

static inline void WritePixel(uint8_t* pixel, RLPixelFormat format, RLColor color)
{
    if (format == RLPF_GRAY8 || format == RLPF_GRAY_ALPHA8)
    {
        // How bright each color looks to the eye
        pixel[0] = (uint8_t)((color.R * 299 + color.G * 587 + color.B * 114 + 500) / 1000);
        if (format == RLPF_GRAY_ALPHA8)
            pixel[1] = color.A;
        return;
    }

    pixel[0] = color.R;
    pixel[1] = color.G;
    pixel[2] = color.B;
    if (format == RLPF_RGBA8)
        pixel[3] = color.A;
}

static inline bool HasAlpha(RLPixelFormat format)
{
    return format == RLPF_GRAY_ALPHA8 || format == RLPF_RGBA8;
}

static inline bool IsUsable(const RLImage* image)
{
    return image->Pixels && image->Width > 0 && image->Height > 0 && rlGetPixelFormatSize(image->Format) > 0;
}

// From 0 to 1, with the colors multiplied by the alpha. Mixing such colors gives the right result when some are transparent.
typedef struct MixColor
{
    float R, G, B, A;
}MixColor;

static inline MixColor ToMixColor(RLColor color)
{
    float alpha = color.A * (1.0f / 255);
    float scale = alpha * (1.0f / 255);
    return (MixColor) { color.R * scale, color.G * scale, color.B * scale, alpha };
}

static inline uint8_t ToByte(float value)
{
    return (uint8_t)(value <= 0 ? 0 : value >= 1 ? 255 : value * 255 + 0.5f);
}

static inline RLColor FromMixColor(MixColor color)
{
    if (color.A < 0.5f / 255)
        return BLANK;

    float scale = 1 / color.A;
    return (RLColor) { ToByte(color.R * scale), ToByte(color.G * scale), ToByte(color.B * scale), ToByte(color.A) };
}
