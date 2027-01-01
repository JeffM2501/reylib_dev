#include "reylib_image_editing.h"
#include "reylib_gpu.h"
#include "reylib_image_pixels.h"
#include "reylib_math.h"
#include "reylib_memory.h"

#include <math.h>
#include <string.h>

// An image without anything in its pixels yet
static RLImage AllocImage(uint32_t width, uint32_t height, RLPixelFormat format)
{
    RLImage image = { 0 };

    uint32_t pixelSize = rlGetPixelFormatSize(format);
    if (width == 0 || height == 0 || pixelSize == 0 || width > SIZE_MAX / pixelSize / height)
        return image;

    image.Pixels = rlMemAlloc((size_t)width * height * pixelSize);
    if (!image.Pixels)
        return image;

    image.Width = width;
    image.Height = height;
    image.Format = format;
    return image;
}

static size_t GetPixelCount(const RLImage* image)
{
    return (size_t)image->Width * image->Height;
}

static uint8_t* GetPixelAt(const RLImage* image, size_t x, size_t y)
{
    return (uint8_t*)image->Pixels + (y * image->Width + x) * rlGetPixelFormatSize(image->Format);
}

// Returns false if the new one could not be made, and then keeps the old one
static bool ReplaceImage(RLImage* image, RLImage result)
{
    if (!result.Pixels)
        return false;

    rlDestroyImage(*image);
    *image = result;
    return true;
}

static bool IsUsablePointer(const RLImage* image)
{
    return image && IsUsable(image);
}

//----------------------------------------------------------------------------------
// Copies
//----------------------------------------------------------------------------------

RLImage rlCopyImage(RLImage image)
{
    const RLImage empty = { 0 };
    if (!IsUsable(&image))
        return empty;

    RLImage result = AllocImage(image.Width, image.Height, image.Format);
    if (result.Pixels)
        memcpy(result.Pixels, image.Pixels, GetPixelCount(&image) * rlGetPixelFormatSize(image.Format));
    return result;
}

// Rounds to a whole pixel that is inside. Also for what is not a number.
static uint32_t GetPixelPosition(float position, uint32_t size)
{
    double rounded = floor((double)position + 0.5);
    if (!(rounded > 0))
        return 0;
    return rounded >= size ? size : (uint32_t)rounded;
}

RLImage rlCopyImageArea(RLImage image, RLRectangle2F area)
{
    const RLImage empty = { 0 };
    if (!IsUsable(&image))
        return empty;

    uint32_t left = GetPixelPosition(area.X, image.Width);
    uint32_t top = GetPixelPosition(area.Y, image.Height);
    uint32_t right = GetPixelPosition(area.X + area.Width, image.Width);
    uint32_t bottom = GetPixelPosition(area.Y + area.Height, image.Height);
    if (right <= left || bottom <= top)
        return empty;

    RLImage result = AllocImage(right - left, bottom - top, image.Format);
    for (uint32_t y = 0; result.Pixels && y < result.Height; y++)
        memcpy(GetPixelAt(&result, 0, y), GetPixelAt(&image, left, (size_t)top + y), (size_t)result.Width * rlGetPixelFormatSize(image.Format));
    return result;
}

RLImage rlCopyImageChannel(RLImage image, uint32_t channel)
{
    const RLImage empty = { 0 };
    if (!IsUsable(&image) || channel > 3)
        return empty;

    RLImage result = AllocImage(image.Width, image.Height, RLPF_GRAY8);
    for (size_t i = 0; result.Pixels && i < GetPixelCount(&image); i++)
    {
        RLColor color = ReadPixel(GetPixelAt(&image, i, 0), image.Format);
        const uint8_t channels[4] = { color.R, color.G, color.B, color.A };
        ((uint8_t*)result.Pixels)[i] = channels[channel];
    }
    return result;
}

//----------------------------------------------------------------------------------
// New images
//----------------------------------------------------------------------------------

RLImage rlNewImageText(const RLFont* font, const char* text, float size, RLColor color)
{
    RLVector2F area = rlMeasureText(font, text, size);

    // More than any system could show, and NaN
    const RLImage empty = { 0 };
    if (!(area.X > 0 && area.X < 1000000 && area.Y > 0 && area.Y < 1000000))
        return empty;

    RLImage image = rlNewImage((uint32_t)ceilf(area.X), (uint32_t)ceilf(area.Y), true, BLANK);
    if (!image.Pixels)
        return image;

    rlGpuBeginOwnImage(&image);
    rlDrawText(font, text, RLPoint2FZeros, size, color);
    rlGpuEndOwnImage();
    return image;
}

static RLColor MixGradient(RLColor start, RLColor end, float amount)
{
    return FromMixColor((MixColor)
    {
        rlLerp(ToMixColor(start).R, ToMixColor(end).R, amount),
        rlLerp(ToMixColor(start).G, ToMixColor(end).G, amount),
        rlLerp(ToMixColor(start).B, ToMixColor(end).B, amount),
        rlLerp(ToMixColor(start).A, ToMixColor(end).A, amount)
    });
}

RLImage rlNewImageGradient(uint32_t width, uint32_t height, float direction, RLColor start, RLColor end)
{
    RLImage image = AllocImage(width, height, RLPF_RGBA8);
    if (!image.Pixels)
        return image;

    // How far the middles of the pixels in the corners are apart in that direction
    float cosine = cosf(direction * RL_DEG2RAD);
    float sine = sinf(direction * RL_DEG2RAD);
    float length = (width - 1) * fabsf(cosine) + (height - 1) * fabsf(sine);

    for (uint32_t y = 0; y < height; y++)
    {
        for (uint32_t x = 0; x < width; x++)
        {
            float distance = (x - (width - 1) * 0.5f) * cosine + (y - (height - 1) * 0.5f) * sine;
            float amount = length > 0.001f ? rlClamp(distance / length + 0.5f, 0, 1) : 0;
            WritePixel(GetPixelAt(&image, x, y), image.Format, MixGradient(start, end, amount));
        }
    }
    return image;
}

static RLImage NewImageGradientAround(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer, bool isSquare)
{
    RLImage image = AllocImage(width, height, RLPF_RGBA8);
    if (!image.Pixels)
        return image;

    solid = rlClamp(solid, 0, 1);
    float halfWidth = width * 0.5f;
    float halfHeight = height * 0.5f;
    float radius = fminf(halfWidth, halfHeight);

    for (uint32_t y = 0; y < height; y++)
    {
        for (uint32_t x = 0; x < width; x++)
        {
            float toX = fabsf(x + 0.5f - halfWidth);
            float toY = fabsf(y + 0.5f - halfHeight);
            float distance = isSquare ? fmaxf(toX / halfWidth, toY / halfHeight) : sqrtf(toX * toX + toY * toY) / radius;

            float amount = distance <= solid ? 0 : solid >= 1 ? 1 : fminf((distance - solid) / (1 - solid), 1);
            WritePixel(GetPixelAt(&image, x, y), image.Format, MixGradient(inner, outer, amount));
        }
    }
    return image;
}

RLImage rlNewImageGradientRadial(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer)
{
    return NewImageGradientAround(width, height, solid, inner, outer, false);
}

RLImage rlNewImageGradientSquare(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer)
{
    return NewImageGradientAround(width, height, solid, inner, outer, true);
}

RLImage rlNewImageChecked(uint32_t width, uint32_t height, uint32_t checkWidth, uint32_t checkHeight, RLColor first, RLColor second)
{
    const RLImage empty = { 0 };
    if (checkWidth == 0 || checkHeight == 0)
        return empty;

    RLImage image = AllocImage(width, height, RLPF_RGBA8);
    for (size_t i = 0; image.Pixels && i < GetPixelCount(&image); i++)
    {
        bool isSecond = (i % width / checkWidth + i / width / checkHeight) % 2 != 0;
        WritePixel(GetPixelAt(&image, i, 0), image.Format, isSecond ? second : first);
    }
    return image;
}

// A number for a place that looks random, but is always the same
static uint32_t GetNoise(uint32_t x, uint32_t y, uint32_t seed)
{
    uint32_t value = seed * 0x9E3779B1u ^ x * 0x85EBCA77u ^ y * 0xC2B2AE3Du;
    value = (value ^ value >> 15) * 0x2C1B3C6Du;
    value = (value ^ value >> 12) * 0x297A2D39u;
    return value ^ value >> 15;
}

RLImage rlNewImageWhiteNoise(uint32_t width, uint32_t height, float amount, uint32_t seed)
{
    RLImage image = AllocImage(width, height, RLPF_GRAY8);
    for (size_t i = 0; image.Pixels && i < GetPixelCount(&image); i++)
    {
        uint32_t noise = GetNoise((uint32_t)(i % width), (uint32_t)(i / width), seed) >> 8;
        ((uint8_t*)image.Pixels)[i] = noise < amount * 16777216.0f ? 255 : 0;
    }
    return image;
}

// How high a slope is that starts at a whole position and goes in one of eight directions
static float GetSlope(int64_t x, int64_t y, uint32_t seed, float toX, float toY)
{
    static const float directions[8][2] =
    {
        { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 0.70710678f, 0.70710678f }, { -0.70710678f, 0.70710678f }, { 0.70710678f, -0.70710678f }, { -0.70710678f, -0.70710678f }
    };
    const float* direction = directions[GetNoise((uint32_t)x, (uint32_t)y, seed) >> 29];
    return direction[0] * toX + direction[1] * toY;
}

static float GetPerlinNoise(double x, double y, uint32_t seed)
{
    double left = floor(x), top = floor(y);
    int64_t column = (int64_t)left, row = (int64_t)top;
    float toX = (float)(x - left), toY = (float)(y - top);

    // Without corners where the slopes meet
    float amountX = toX * toX * toX * (toX * (toX * 6 - 15) + 10);
    float amountY = toY * toY * toY * (toY * (toY * 6 - 15) + 10);

    float above = rlLerp(GetSlope(column, row, seed, toX, toY), GetSlope(column + 1, row, seed, toX - 1, toY), amountX);
    float below = rlLerp(GetSlope(column, row + 1, seed, toX, toY - 1), GetSlope(column + 1, row + 1, seed, toX - 1, toY - 1), amountX);
    return rlLerp(above, below, amountY);
}

RLImage rlNewImagePerlinNoise(uint32_t width, uint32_t height, RLPoint2F offset, float hillSize, uint32_t seed)
{
    // Outside of these there is only one color, or the positions are not exact any more
    const RLImage empty = { 0 };
    if (!(hillSize > 0 && fabsf(offset.X) < 1e9f && fabsf(offset.Y) < 1e9f))
        return empty;

    RLImage image = AllocImage(width, height, RLPF_GRAY8);
    double frequency = 1.0 / fmaxf(hillSize, 0.01f);
    for (size_t i = 0; image.Pixels && i < GetPixelCount(&image); i++)
    {
        double x = ((double)offset.X + (double)(i % width) + 0.5) * frequency;
        double y = ((double)offset.Y + (double)(i / width) + 0.5) * frequency;

        // Smaller and smaller hills on top of each other
        float sum = 0;
        float strength = 1;
        for (uint32_t layer = 0; layer < 6; layer++)
        {
            sum += GetPerlinNoise(x, y, seed + layer) * strength;
            strength *= 0.5f;
            x *= 2;
            y *= 2;
        }
        ((uint8_t*)image.Pixels)[i] = ToByte(0.5f + sum * 0.6f);
    }
    return image;
}

RLImage rlNewImageCellular(uint32_t width, uint32_t height, uint32_t cellSize, uint32_t seed)
{
    const RLImage empty = { 0 };
    if (cellSize == 0)
        return empty;

    RLImage image = AllocImage(width, height, RLPF_GRAY8);
    for (size_t i = 0; image.Pixels && i < GetPixelCount(&image); i++)
    {
        float x = (float)((i % width + 0.5) / cellSize);
        float y = (float)((i / width + 0.5) / cellSize);

        // Every square of the grid has one middle, and the nearest can also be in one next to it
        float nearest = 2;
        for (int cell = 0; cell < 9; cell++)
        {
            float column = floorf(x) + (float)(cell % 3) - 1;
            float row = floorf(y) + (float)(cell / 3) - 1;
            uint32_t noise = GetNoise((uint32_t)(int64_t)column, (uint32_t)(int64_t)row, seed);

            float toX = column + (noise & 0xFFFF) / 65536.0f - x;
            float toY = row + (noise >> 16) / 65536.0f - y;
            nearest = fminf(nearest, sqrtf(toX * toX + toY * toY));
        }
        ((uint8_t*)image.Pixels)[i] = ToByte(nearest);
    }
    return image;
}

//----------------------------------------------------------------------------------
// Size and format
//----------------------------------------------------------------------------------

bool rlConvertImage(RLImage* image, RLPixelFormat format)
{
    if (!IsUsablePointer(image) || rlGetPixelFormatSize(format) == 0)
        return false;
    if (image->Format == format)
        return true;

    RLImage result = AllocImage(image->Width, image->Height, format);
    for (size_t i = 0; result.Pixels && i < GetPixelCount(image); i++)
        WritePixel(GetPixelAt(&result, i, 0), format, ReadPixel(GetPixelAt(image, i, 0), image->Format));
    return ReplaceImage(image, result);
}

// What one row or column of the result is made of: the sum of some next to each other, each times a weight.
// Those outside of the image are the same as the one at its edge.
typedef struct Blend
{
    int64_t First;
    uint32_t Count;
    const float* Weights;
}Blend;

static MixColor AddMixColor(MixColor sum, MixColor color, float weight)
{
    return (MixColor) { sum.R + color.R * weight, sum.G + color.G * weight, sum.B + color.B * weight, sum.A + color.A * weight };
}

static size_t ClampIndex(int64_t index, uint32_t size)
{
    return (size_t)(index < 0 ? 0 : index >= size ? size - 1 : index);
}

// Columns has one for each column of the result, and rows one for each row
static RLImage BlendImage(const RLImage* image, uint32_t width, uint32_t height, const Blend* columns, const Blend* rows)
{
    RLImage result = AllocImage(width, height, image->Format);
    MixColor* line = (MixColor*)rlMemAlloc((size_t)image->Width * sizeof(MixColor));
    MixColor* sums = (MixColor*)rlMemAlloc((size_t)width * sizeof(MixColor));
    MixColor* middle = NULL;
    if (width <= SIZE_MAX / sizeof(MixColor) / image->Height)
        middle = (MixColor*)rlMemAlloc((size_t)width * image->Height * sizeof(MixColor));

    if (!result.Pixels || !line || !sums || !middle)
    {
        rlDestroyImage(result);
        result = (RLImage){ 0 };
    }

    // First only the width changes, then the height
    for (uint32_t y = 0; result.Pixels && y < image->Height; y++)
    {
        for (uint32_t x = 0; x < image->Width; x++)
            line[x] = ToMixColor(ReadPixel(GetPixelAt(image, x, y), image->Format));

        for (uint32_t x = 0; x < width; x++)
        {
            MixColor sum = { 0 };
            for (uint32_t i = 0; i < columns[x].Count; i++)
                sum = AddMixColor(sum, line[ClampIndex(columns[x].First + i, image->Width)], columns[x].Weights[i]);
            middle[(size_t)y * width + x] = sum;
        }
    }

    for (uint32_t y = 0; result.Pixels && y < height; y++)
    {
        memset(sums, 0, width * sizeof(MixColor));
        for (uint32_t i = 0; i < rows[y].Count; i++)
        {
            const MixColor* from = middle + ClampIndex(rows[y].First + i, image->Height) * width;
            for (uint32_t x = 0; x < width; x++)
                sums[x] = AddMixColor(sums[x], from[x], rows[y].Weights[i]);
        }

        for (uint32_t x = 0; x < width; x++)
            WritePixel(GetPixelAt(&result, x, y), result.Format, FromMixColor(sums[x]));
    }

    rlMemFree(line);
    rlMemFree(sums);
    rlMemFree(middle);
    return result;
}

// The Catmull-Rom curve. It is 0 for all but the nearest pixels, and sharper than just mixing those.
static double GetResizeWeight(double distance)
{
    distance = fabs(distance);
    if (distance < 1)
        return (1.5 * distance - 2.5) * distance * distance + 1;
    if (distance < 2)
        return ((-0.5 * distance + 2.5) * distance - 4) * distance + 2;
    return 0;
}

// For one direction. The weights are in the same memory, behind the blends. Returns NULL on failure.
static Blend* NewResizeBlends(uint32_t oldSize, uint32_t newSize)
{
    double scale = (double)oldSize / newSize;
    double reach = scale > 1 ? scale : 1;       // When it gets smaller, every pixel of the old image still counts
    size_t count = (size_t)ceil(reach * 4) + 1;

    if (count > SIZE_MAX / 2 / sizeof(float) / newSize)
        return NULL;

    Blend* blends = (Blend*)rlMemAlloc(newSize * sizeof(Blend) + newSize * count * sizeof(float));
    if (!blends)
        return NULL;

    float* weights = (float*)(blends + newSize);
    for (uint32_t i = 0; i < newSize; i++, weights += count)
    {
        double middle = (i + 0.5) * scale - 0.5;
        int64_t first = (int64_t)ceil(middle - reach * 2);

        double sum = 0;
        for (size_t j = 0; j < count; j++)
            sum += GetResizeWeight((first + (double)j - middle) / reach);
        for (size_t j = 0; j < count; j++)
            weights[j] = (float)(GetResizeWeight((first + (double)j - middle) / reach) / sum);

        blends[i] = (Blend){ first, (uint32_t)count, weights };
    }
    return blends;
}

bool rlResizeImage(RLImage* image, uint32_t width, uint32_t height)
{
    if (!IsUsablePointer(image) || width == 0 || height == 0)
        return false;
    if (width == image->Width && height == image->Height)
        return true;

    Blend* columns = NewResizeBlends(image->Width, width);
    Blend* rows = NewResizeBlends(image->Height, height);
    RLImage result = { 0 };
    if (columns && rows)
        result = BlendImage(image, width, height, columns, rows);

    rlMemFree(columns);
    rlMemFree(rows);
    return ReplaceImage(image, result);
}

bool rlResizeImageNearest(RLImage* image, uint32_t width, uint32_t height)
{
    if (!IsUsablePointer(image))
        return false;

    RLImage result = AllocImage(width, height, image->Format);
    uint32_t pixelSize = rlGetPixelFormatSize(image->Format);
    for (uint32_t y = 0; result.Pixels && y < height; y++)
    {
        // The pixel that is under the middle of the new one
        size_t fromY = (size_t)(((uint64_t)y * 2 + 1) * image->Height / ((uint64_t)height * 2));
        for (uint32_t x = 0; x < width; x++)
        {
            size_t fromX = (size_t)(((uint64_t)x * 2 + 1) * image->Width / ((uint64_t)width * 2));
            memcpy(GetPixelAt(&result, x, y), GetPixelAt(image, fromX, fromY), pixelSize);
        }
    }
    return ReplaceImage(image, result);
}

bool rlResizeImageCanvas(RLImage* image, uint32_t width, uint32_t height, int32_t x, int32_t y, RLColor background)
{
    if (!IsUsablePointer(image))
        return false;

    RLImage result = AllocImage(width, height, image->Format);
    if (!result.Pixels)
        return false;

    for (size_t i = 0; i < GetPixelCount(&result); i++)
        WritePixel(GetPixelAt(&result, i, 0), result.Format, background);

    int64_t left = x > 0 ? x : 0, top = y > 0 ? y : 0;
    int64_t right = (int64_t)x + image->Width < width ? (int64_t)x + image->Width : width;
    int64_t bottom = (int64_t)y + image->Height < height ? (int64_t)y + image->Height : height;
    for (int64_t row = top; row < bottom && left < right; row++)
        memcpy(GetPixelAt(&result, (size_t)left, (size_t)row), GetPixelAt(image, (size_t)(left - x), (size_t)(row - y)), (size_t)(right - left) * rlGetPixelFormatSize(image->Format));

    return ReplaceImage(image, result);
}

bool rlCropImage(RLImage* image, RLRectangle2F area)
{
    return IsUsablePointer(image) && ReplaceImage(image, rlCopyImageArea(*image, area));
}

typedef struct PixelArea
{
    uint32_t Left, Top, Right, Bottom;      // Right and bottom are behind the last pixel
}PixelArea;

static PixelArea GetVisibleArea(const RLImage* image, uint8_t threshold)
{
    PixelArea area = { image->Width, image->Height, 0, 0 };
    for (uint32_t y = 0; y < image->Height; y++)
    {
        for (uint32_t x = 0; x < image->Width; x++)
        {
            if (ReadPixel(GetPixelAt(image, x, y), image->Format).A <= threshold)
                continue;

            area.Left = x < area.Left ? x : area.Left;
            area.Top = y < area.Top ? y : area.Top;
            area.Right = x >= area.Right ? x + 1 : area.Right;
            area.Bottom = y + 1;
        }
    }
    return area;
}

RLRectangle2F rlGetImageVisibleArea(RLImage image, uint8_t threshold)
{
    RLRectangle2F result = { 0, 0, 0, 0 };
    if (!IsUsable(&image))
        return result;

    PixelArea area = GetVisibleArea(&image, threshold);
    if (area.Right > area.Left)
        result = (RLRectangle2F){ (float)area.Left, (float)area.Top, (float)(area.Right - area.Left), (float)(area.Bottom - area.Top) };
    return result;
}

bool rlCropImageBorder(RLImage* image, uint8_t threshold)
{
    return IsUsablePointer(image) && rlCropImage(image, rlGetImageVisibleArea(*image, threshold));
}

static bool TurnImage(RLImage* image, bool isRight)
{
    if (!IsUsablePointer(image))
        return false;

    RLImage result = AllocImage(image->Height, image->Width, image->Format);
    uint32_t pixelSize = rlGetPixelFormatSize(image->Format);
    for (uint32_t y = 0; result.Pixels && y < image->Height; y++)
    {
        for (uint32_t x = 0; x < image->Width; x++)
        {
            size_t toX = isRight ? image->Height - 1 - y : y;
            size_t toY = isRight ? x : image->Width - 1 - x;
            memcpy(GetPixelAt(&result, toX, toY), GetPixelAt(image, x, y), pixelSize);
        }
    }
    return ReplaceImage(image, result);
}

bool rlRotateImageRight(RLImage* image)
{
    return TurnImage(image, true);
}

bool rlRotateImageLeft(RLImage* image)
{
    return TurnImage(image, false);
}

// Outside of the image is the background
static MixColor GetMixColorAt(const RLImage* image, int64_t x, int64_t y, MixColor background)
{
    if (x < 0 || y < 0 || x >= image->Width || y >= image->Height)
        return background;
    return ToMixColor(ReadPixel(GetPixelAt(image, (size_t)x, (size_t)y), image->Format));
}

bool rlRotateImage(RLImage* image, float rotation, RLColor background)
{
    if (!IsUsablePointer(image) || !isfinite(rotation))
        return false;

    rotation = fmodf(rotation, 360);
    if (rotation < 0)
        rotation += 360;

    // These only move pixels to other places
    if (rotation == 0 || rotation == 360)
        return true;
    if (rotation == 90 || rotation == 270)
        return TurnImage(image, rotation == 90);
    if (rotation == 180)
    {
        rlFlipImageHorizontal(*image);
        rlFlipImageVertical(*image);
        return true;
    }

    double cosine = cos(rotation * (double)RL_DEG2RAD);
    double sine = sin(rotation * (double)RL_DEG2RAD);
    double newWidth = ceil(image->Width * fabs(cosine) + image->Height * fabs(sine) - 0.001);
    double newHeight = ceil(image->Width * fabs(sine) + image->Height * fabs(cosine) - 0.001);
    if (newWidth > UINT32_MAX || newHeight > UINT32_MAX)
        return false;

    RLImage result = AllocImage((uint32_t)newWidth, (uint32_t)newHeight, image->Format);
    MixColor outside = ToMixColor((RLColor) { background.R, background.G, background.B, HasAlpha(image->Format) ? background.A : 255 });

    for (uint32_t y = 0; result.Pixels && y < result.Height; y++)
    {
        for (uint32_t x = 0; x < result.Width; x++)
        {
            // Turns the place back to where it comes from
            double toX = x + 0.5 - newWidth * 0.5;
            double toY = y + 0.5 - newHeight * 0.5;
            double fromX = toX * cosine + toY * sine + image->Width * 0.5 - 0.5;
            double fromY = toY * cosine - toX * sine + image->Height * 0.5 - 0.5;

            int64_t left = (int64_t)floor(fromX), top = (int64_t)floor(fromY);
            float amountX = (float)(fromX - left), amountY = (float)(fromY - top);

            MixColor sum = { 0 };
            sum = AddMixColor(sum, GetMixColorAt(image, left, top, outside), (1 - amountX) * (1 - amountY));
            sum = AddMixColor(sum, GetMixColorAt(image, left + 1, top, outside), amountX * (1 - amountY));
            sum = AddMixColor(sum, GetMixColorAt(image, left, top + 1, outside), (1 - amountX) * amountY);
            sum = AddMixColor(sum, GetMixColorAt(image, left + 1, top + 1, outside), amountX * amountY);
            WritePixel(GetPixelAt(&result, x, y), result.Format, FromMixColor(sum));
        }
    }
    return ReplaceImage(image, result);
}

static void SwapPixels(uint8_t* a, uint8_t* b, size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        uint8_t temp = a[i];
        a[i] = b[i];
        b[i] = temp;
    }
}

void rlFlipImageHorizontal(RLImage image)
{
    if (!IsUsable(&image))
        return;

    for (uint32_t y = 0; y < image.Height; y++)
    {
        for (uint32_t x = 0; x < image.Width / 2; x++)
            SwapPixels(GetPixelAt(&image, x, y), GetPixelAt(&image, image.Width - 1 - x, y), rlGetPixelFormatSize(image.Format));
    }
}

void rlFlipImageVertical(RLImage image)
{
    if (!IsUsable(&image))
        return;

    for (uint32_t y = 0; y < image.Height / 2; y++)
        SwapPixels(GetPixelAt(&image, 0, y), GetPixelAt(&image, 0, image.Height - 1 - y), (size_t)image.Width * rlGetPixelFormatSize(image.Format));
}

//----------------------------------------------------------------------------------
// Colors
//----------------------------------------------------------------------------------

void rlTintImage(RLImage image, RLColor tint)
{
    for (size_t i = 0; IsUsable(&image) && i < GetPixelCount(&image); i++)
    {
        uint8_t* pixel = GetPixelAt(&image, i, 0);
        WritePixel(pixel, image.Format, rlColorTint(ReadPixel(pixel, image.Format), tint));
    }
}

// The same for all channels but the alpha, and what becomes of each of the 256 values is known before
static void ChangeChannels(const RLImage* image, const uint8_t values[256])
{
    if (!IsUsable(image))
        return;

    uint32_t pixelSize = rlGetPixelFormatSize(image->Format);
    uint32_t colorCount = pixelSize - (HasAlpha(image->Format) ? 1 : 0);
    for (size_t i = 0; i < GetPixelCount(image); i++)
    {
        uint8_t* pixel = (uint8_t*)image->Pixels + i * pixelSize;
        for (uint32_t channel = 0; channel < colorCount; channel++)
            pixel[channel] = values[pixel[channel]];
    }
}

void rlBrightenImage(RLImage image, float factor)
{
    uint8_t values[256];
    for (int i = 0; i < 256; i++)
        values[i] = rlColorBrightness((RLColor) { (uint8_t)i, 0, 0, 255 }, factor).R;
    ChangeChannels(&image, values);
}

void rlContrastImage(RLImage image, float contrast)
{
    uint8_t values[256];
    for (int i = 0; i < 256; i++)
        values[i] = rlColorContrast((RLColor) { (uint8_t)i, 0, 0, 255 }, contrast).R;
    ChangeChannels(&image, values);
}

void rlInvertImage(RLImage image)
{
    uint8_t values[256];
    for (int i = 0; i < 256; i++)
        values[i] = (uint8_t)(255 - i);
    ChangeChannels(&image, values);
}

void rlReplaceImageColor(RLImage image, RLColor color, RLColor replacement)
{
    for (size_t i = 0; IsUsable(&image) && i < GetPixelCount(&image); i++)
    {
        uint8_t* pixel = GetPixelAt(&image, i, 0);
        if (rlColorToInt(ReadPixel(pixel, image.Format)) == rlColorToInt(color))
            WritePixel(pixel, image.Format, replacement);
    }
}

bool rlDitherImage(RLImage image, uint32_t redBits, uint32_t greenBits, uint32_t blueBits, uint32_t alphaBits)
{
    const uint32_t bits[4] = { redBits, greenBits, blueBits, alphaBits };
    bool isPossible = IsUsable(&image);
    for (int i = 0; i < 4; i++)
        isPossible = isPossible && bits[i] >= 1 && bits[i] <= 8;
    if (!isPossible)
        return false;

    // What the pixels of this row and the next have too little or too much, with room for one on both sides
    size_t rowSize = ((size_t)image.Width + 2) * 4 * sizeof(float);
    float* errors = (float*)rlMemAlloc(rowSize * 2);
    if (!errors)
        return false;
    memset(errors, 0, rowSize * 2);

    float* current = errors;
    float* next = errors + ((size_t)image.Width + 2) * 4;
    for (uint32_t y = 0; y < image.Height; y++)
    {
        for (uint32_t x = 0; x < image.Width; x++)
        {
            uint8_t* pixel = GetPixelAt(&image, x, y);
            RLColor color = ReadPixel(pixel, image.Format);
            uint8_t channels[4] = { color.R, color.G, color.B, color.A };
            size_t index = ((size_t)x + 1) * 4;

            for (int i = 0; i < 4; i++)
            {
                float largest = (float)((1 << bits[i]) - 1);
                float wanted = channels[i] + current[index + i];
                float rounded = floorf(rlClamp(wanted / 255, 0, 1) * largest + 0.5f) / largest * 255;
                channels[i] = (uint8_t)(rounded + 0.5f);

                // The pixels that come later make up for it
                float error = wanted - rounded;
                current[index + 4 + i] += error * (7 / 16.0f);
                next[index - 4 + i] += error * (3 / 16.0f);
                next[index + i] += error * (5 / 16.0f);
                next[index + 4 + i] += error * (1 / 16.0f);
            }

            WritePixel(pixel, image.Format, (RLColor) { channels[0], channels[1], channels[2], channels[3] });
        }

        float* done = current;
        current = next;
        next = done;
        memset(next, 0, rowSize);
    }

    rlMemFree(errors);
    return true;
}

uint32_t rlGetImagePalette(RLImage image, RLColor* colors, uint32_t maxCount)
{
    if (!IsUsable(&image) || !colors)
        return 0;

    uint32_t count = 0;
    uint32_t last = 0;
    for (size_t i = 0; i < GetPixelCount(&image) && count < maxCount; i++)
    {
        RLColor color = ReadPixel(GetPixelAt(&image, i, 0), image.Format);
        uint32_t value = rlColorToInt(color);
        if (i > 0 && value == last)
            continue;
        last = value;

        uint32_t found = 0;
        while (found < count && rlColorToInt(colors[found]) != value)
            found++;
        if (found == count)
            colors[count++] = color;
    }
    return count;
}

//----------------------------------------------------------------------------------
// Transparency
//----------------------------------------------------------------------------------

bool rlMaskImage(RLImage* image, RLImage mask)
{
    if (!IsUsablePointer(image) || !IsUsable(&mask) || mask.Width != image->Width || mask.Height != image->Height)
        return false;

    bool isGray = image->Format == RLPF_GRAY8 || image->Format == RLPF_GRAY_ALPHA8;
    if (!rlConvertImage(image, isGray ? RLPF_GRAY_ALPHA8 : RLPF_RGBA8))
        return false;

    for (size_t i = 0; i < GetPixelCount(image); i++)
    {
        uint8_t* pixel = GetPixelAt(image, i, 0);
        RLColor color = ReadPixel(pixel, image->Format);
        uint8_t brightness[2];
        WritePixel(brightness, RLPF_GRAY_ALPHA8, ReadPixel(GetPixelAt(&mask, i, 0), mask.Format));

        uint32_t visible = (brightness[0] * brightness[1] + 127) / 255;
        color.A = (uint8_t)((color.A * visible + 127) / 255);
        WritePixel(pixel, image->Format, color);
    }
    return true;
}

void rlReplaceImageTransparency(RLImage image, RLColor color, uint8_t threshold)
{
    for (size_t i = 0; IsUsable(&image) && i < GetPixelCount(&image); i++)
    {
        uint8_t* pixel = GetPixelAt(&image, i, 0);
        if (ReadPixel(pixel, image.Format).A <= threshold)
            WritePixel(pixel, image.Format, color);
    }
}

void rlPremultiplyImage(RLImage image)
{
    if (!IsUsable(&image) || !HasAlpha(image.Format))
        return;

    uint32_t pixelSize = rlGetPixelFormatSize(image.Format);
    for (size_t i = 0; i < GetPixelCount(&image); i++)
    {
        uint8_t* pixel = (uint8_t*)image.Pixels + i * pixelSize;
        for (uint32_t channel = 0; channel < pixelSize - 1; channel++)
            pixel[channel] = (uint8_t)((pixel[channel] * pixel[pixelSize - 1] + 127) / 255);
    }
}

//----------------------------------------------------------------------------------
// Filters
//----------------------------------------------------------------------------------

// Writes the pixels of the result to those of the image, and destroys the result
static bool MovePixels(const RLImage* image, RLImage result)
{
    if (!result.Pixels)
        return false;

    memcpy(image->Pixels, result.Pixels, GetPixelCount(image) * rlGetPixelFormatSize(image->Format));
    rlDestroyImage(result);
    return true;
}

bool rlBlurImage(RLImage image, float radius)
{
    if (!IsUsable(&image) || isnan(radius))
        return false;
    if (radius <= 0)
        return true;

    // A bell curve. Further away than this nothing of it is left, and a larger one than the image has no more effect.
    uint32_t longest = image.Width > image.Height ? image.Width : image.Height;
    double spread = fmin(radius, longest) * 0.5;
    uint32_t reach = (uint32_t)ceil(spread * 3);
    uint32_t count = reach * 2 + 1;

    Blend* blends = (Blend*)rlMemAlloc((size_t)longest * sizeof(Blend) + count * sizeof(float));
    if (!blends)
        return false;

    float* weights = (float*)(blends + longest);
    double sum = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        double distance = ((double)i - reach) / spread;
        weights[i] = (float)exp(-0.5 * distance * distance);
        sum += weights[i];
    }
    for (uint32_t i = 0; i < count; i++)
        weights[i] = (float)(weights[i] / sum);
    for (uint32_t i = 0; i < longest; i++)
        blends[i] = (Blend){ (int64_t)i - reach, count, weights };

    RLImage result = BlendImage(&image, image.Width, image.Height, blends, blends);
    rlMemFree(blends);
    return MovePixels(&image, result);
}

bool rlFilterImage(RLImage image, const float* kernel, uint32_t size)
{
    // Larger ones would take longer than anyone waits
    if (!IsUsable(&image) || !kernel || size % 2 == 0 || size > 255)
        return false;

    RLImage result = AllocImage(image.Width, image.Height, image.Format);
    int64_t reach = size / 2;
    for (size_t i = 0; result.Pixels && i < GetPixelCount(&image); i++)
    {
        int64_t x = (int64_t)(i % image.Width), y = (int64_t)(i / image.Width);
        RLColor middle = ReadPixel(GetPixelAt(&image, i, 0), image.Format);

        float sum[3] = { 0, 0, 0 };
        for (uint32_t j = 0; j < size * size; j++)
        {
            size_t fromX = ClampIndex(x + j % size - reach, image.Width);
            size_t fromY = ClampIndex(y + j / size - reach, image.Height);
            RLColor color = ReadPixel(GetPixelAt(&image, fromX, fromY), image.Format);

            // Nobody can see the color of a transparent pixel, so the one in the middle takes its place
            float amount = color.A / 255.0f;
            sum[0] += (middle.R + (color.R - middle.R) * amount) * kernel[j];
            sum[1] += (middle.G + (color.G - middle.G) * amount) * kernel[j];
            sum[2] += (middle.B + (color.B - middle.B) * amount) * kernel[j];
        }

        RLColor color = { ToByte(sum[0] / 255), ToByte(sum[1] / 255), ToByte(sum[2] / 255), middle.A };
        WritePixel(GetPixelAt(&result, i, 0), image.Format, color);
    }
    return MovePixels(&image, result);
}
