#pragma once

#include <stdint.h>
#include <string.h>

#include "reylib_image.h"

// One pixel of an image for code that goes through many of them, without checking anything

// The same as rlGetPixelFormatSize, but fast enough to call for every pixel
static inline uint32_t GetPixelSize(RLPixelFormat format)
{
    return format >= RLPF_GRAY8 && format <= RLPF_RGBA8 ? (uint32_t)format - RLPF_GRAY8 + 1 : 0;
}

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
    return image->Pixels && image->Width > 0 && image->Height > 0 && GetPixelSize(image->Format) > 0;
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

// Four numbers at once. The plain version does the same steps in the same order, so the results are equal to the last bit.
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>

typedef __m128 MixVector;

static inline MixVector LoadMix(const MixColor* color) { return _mm_loadu_ps(&color->R); }
static inline void StoreMix(MixColor* color, MixVector value) { _mm_storeu_ps(&color->R, value); }
static inline MixVector MakeMix(float value) { return _mm_set1_ps(value); }
static inline MixVector AddMix(MixVector a, MixVector b) { return _mm_add_ps(a, b); }
static inline MixVector SubtractMix(MixVector a, MixVector b) { return _mm_sub_ps(a, b); }
static inline MixVector MultiplyMix(MixVector a, MixVector b) { return _mm_mul_ps(a, b); }
static inline float GetMixAlpha(MixVector value) { return _mm_cvtss_f32(_mm_shuffle_ps(value, value, _MM_SHUFFLE(3, 3, 3, 3))); }

// The same number for the colors, and another one for the alpha
static inline MixVector MakeMixWithAlpha(float color, float alpha) { return _mm_setr_ps(color, color, color, alpha); }

// From 0 to 255, not multiplied by the alpha
static inline MixVector ColorToVector(RLColor color)
{
    int bytes;
    memcpy(&bytes, &color, 4);
    const __m128i zero = _mm_setzero_si128();
    return _mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(bytes), zero), zero));
}

// Does ToByte for all four
static inline RLColor VectorToColor(MixVector value)
{
    value = _mm_min_ps(_mm_max_ps(value, _mm_setzero_ps()), _mm_set1_ps(1));
    __m128i numbers = _mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(value, _mm_set1_ps(255)), _mm_set1_ps(0.5f)));
    numbers = _mm_packs_epi32(numbers, numbers);
    int bytes = _mm_cvtsi128_si32(_mm_packus_epi16(numbers, numbers));

    RLColor color;
    memcpy(&color, &bytes, 4);
    return color;
}
#else
typedef MixColor MixVector;

static inline MixVector LoadMix(const MixColor* color) { return *color; }
static inline void StoreMix(MixColor* color, MixVector value) { *color = value; }
static inline MixVector MakeMix(float value) { return (MixColor) { value, value, value, value }; }
static inline MixVector AddMix(MixVector a, MixVector b) { return (MixColor) { a.R + b.R, a.G + b.G, a.B + b.B, a.A + b.A }; }
static inline MixVector SubtractMix(MixVector a, MixVector b) { return (MixColor) { a.R - b.R, a.G - b.G, a.B - b.B, a.A - b.A }; }
static inline MixVector MultiplyMix(MixVector a, MixVector b) { return (MixColor) { a.R * b.R, a.G * b.G, a.B * b.B, a.A * b.A }; }
static inline float GetMixAlpha(MixVector value) { return value.A; }

// The same number for the colors, and another one for the alpha
static inline MixVector MakeMixWithAlpha(float color, float alpha) { return (MixColor) { color, color, color, alpha }; }

// From 0 to 255, not multiplied by the alpha
static inline MixVector ColorToVector(RLColor color) { return (MixColor) { color.R, color.G, color.B, color.A }; }

// Does ToByte for all four
static inline RLColor VectorToColor(MixVector value) { return (RLColor) { ToByte(value.R), ToByte(value.G), ToByte(value.B), ToByte(value.A) }; }
#endif

// Adds a color times a weight
static inline MixVector AddMixWeighted(MixVector sum, MixVector color, float weight)
{
    return AddMix(sum, MultiplyMix(color, MakeMix(weight)));
}

// These do what ToMixColor and FromMixColor do
static inline MixVector ToMixVector(RLColor color)
{
    float alpha = color.A * (1.0f / 255);
    return MultiplyMix(ColorToVector(color), MakeMixWithAlpha(alpha * (1.0f / 255), 1.0f / 255));
}

static inline RLColor FromMixVector(MixVector color)
{
    float alpha = GetMixAlpha(color);
    if (alpha < 0.5f / 255)
        return BLANK;
    return VectorToColor(MultiplyMix(color, MakeMixWithAlpha(1 / alpha, 1)));
}

// The same as floor, which is a slow call with some compilers. Only for numbers that fit.
static inline int64_t FloorToInteger(double value)
{
    int64_t whole = (int64_t)value;
    return whole - (value < (double)whole);
}
