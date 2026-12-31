#include "reylib_image.h"
#include "reylib_memory.h"

RLImage rlNewImage(uint32_t width, uint32_t height, bool hasAlpha, RLColor background)
{
    RLImage image = { 0 };

    RLPixelFormat format = hasAlpha ? RLPF_RGBA8 : RLPF_RGB8;
    uint32_t pixelSize = rlGetPixelFormatSize(format);

    if (width == 0 || height == 0 || width > SIZE_MAX / pixelSize / height)
        return image;

    size_t pixelCount = (size_t)width * height;
    uint8_t* pixels = (uint8_t*)rlMemAlloc(pixelCount * pixelSize);
    if (!pixels)
        return image;

    for (size_t i = 0; i < pixelCount; i++)
    {
        uint8_t* pixel = pixels + i * pixelSize;
        pixel[0] = background.R;
        pixel[1] = background.G;
        pixel[2] = background.B;
        if (hasAlpha)
            pixel[3] = background.A;
    }

    image.Pixels = pixels;
    image.Width = width;
    image.Height = height;
    image.Format = format;
    return image;
}

void rlDestroyImage(RLImage image)
{
    rlMemFree(image.Pixels);
}

static uint8_t* GetPixel(const RLImage* image, uint32_t x, uint32_t y)
{
    uint32_t pixelSize = rlGetPixelFormatSize(image->Format);
    if (!image->Pixels || pixelSize == 0 || x >= image->Width || y >= image->Height)
        return NULL;

    return (uint8_t*)image->Pixels + ((size_t)y * image->Width + x) * pixelSize;
}

RLColor rlGetImagePixel(RLImage image, uint32_t x, uint32_t y)
{
    const uint8_t* pixel = GetPixel(&image, x, y);
    if (!pixel)
        return BLANK;

    switch (image.Format)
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

void rlSetImagePixel(RLImage image, uint32_t x, uint32_t y, RLColor color)
{
    uint8_t* pixel = GetPixel(&image, x, y);
    if (!pixel)
        return;

    if (image.Format == RLPF_GRAY8 || image.Format == RLPF_GRAY_ALPHA8)
    {
        // How bright each color looks to the eye
        pixel[0] = (uint8_t)((color.R * 299 + color.G * 587 + color.B * 114 + 500) / 1000);
        if (image.Format == RLPF_GRAY_ALPHA8)
            pixel[1] = color.A;
        return;
    }

    pixel[0] = color.R;
    pixel[1] = color.G;
    pixel[2] = color.B;
    if (image.Format == RLPF_RGBA8)
        pixel[3] = color.A;
}

uint32_t rlGetPixelFormatSize(RLPixelFormat format)
{
    switch (format)
    {
    case RLPF_GRAY8:
        return 1;
    case RLPF_GRAY_ALPHA8:
        return 2;
    case RLPF_RGB8:
        return 3;
    case RLPF_RGBA8:
        return 4;
    default:
        return 0;
    }
}
