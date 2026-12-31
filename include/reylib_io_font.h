// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional font file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_FONT_IMPLEMENTATION
//     #include "reylib_io_font.h"
//
// That file also needs stb_truetype.h, from the external folder, in its include path.
// Reads TrueType and OpenType fonts (TTF, OTF, and the first font of a TTC).
//
// Only load fonts that you trust: stb_truetype.h does not protect against files made to do harm.

#include <stddef.h>

#include "reylib_text.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // All of these return a font with a NULL Texture.Texture on failure. Destroy fonts with rlDestroyFont.
    //
    // Text is sharpest when it is drawn at the size the font was loaded with. The size is the height
    // in pixels, from the top of the tallest letters to the bottom of the lowest.

    // Loads the characters of the western European languages
    RLFont rlLoadFont(const char* filePath, float size);

    // Loads the given characters. The ones that the font does not have are left out.
    RLFont rlLoadFontCodepoints(const char* filePath, float size, const uint32_t* codepoints, uint32_t codepointCount);

    // Codepoints can be NULL to load the same characters as rlLoadFont. The data is not needed afterwards.
    RLFont rlLoadFontFromMemory(const void* fileData, size_t fileSize, float size, const uint32_t* codepoints, uint32_t codepointCount);

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_FONT_IMPLEMENTATION) && !defined(REYLIB_IO_FONT_IMPLEMENTED)
#define REYLIB_IO_FONT_IMPLEMENTED

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reylib_image.h"
#include "reylib_io_open.h"
#include "reylib_memory.h"

// Private to this file, so a program can also use its own copy of stb_truetype
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION

#define STBTT_malloc(size, context) ((void)(context), rlMemAlloc(size))
#define STBTT_free(memory, context) ((void)(context), rlMemFree(memory))

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

#include "stb_truetype.h"

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// Kerning is looked up for every pair of characters, so only for alphabets (Latin, Greek and Cyrillic)
#define RL_IO_FONT_KERNING_END 0x530

// Empty pixels around every glyph, so that they do not bleed into each other
#define RL_IO_FONT_PADDING 1

#define RL_IO_FONT_MAX_TEXTURE_SIZE 8192

static int rlIoFontCompareCodepoints(const void* a, const void* b)
{
    uint32_t left = *(const uint32_t*)a;
    uint32_t right = *(const uint32_t*)b;
    return (left > right) - (left < right);
}

static uint32_t rlIoFontRead32(const unsigned char* data)
{
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) | ((uint32_t)data[2] << 8) | data[3];
}

// Returns where the font begins, or -1 if it is not a font or not all of it is there
static int rlIoFontFindStart(const unsigned char* data, size_t size)
{
    if (!data || size < 16 || size > 0x7fffffff)
        return -1;

    int start = stbtt_GetFontOffsetForIndex(data, 0);
    if (start < 0 || (size_t)start + 12 > size)
        return -1;

    size_t tableCount = ((size_t)data[start + 4] << 8) | data[start + 5];
    if ((size_t)start + 12 + tableCount * 16 > size)
        return -1;

    for (size_t i = 0; i < tableCount; i++)
    {
        const unsigned char* table = data + start + 12 + i * 16;
        if ((uint64_t)rlIoFontRead32(table + 8) + rlIoFontRead32(table + 12) > size)
            return -1;
    }

    return start;
}

// Returns a sorted list without repeats
static uint32_t* rlIoFontMakeCodepoints(const uint32_t* codepoints, uint32_t* count)
{
    // Dashes, quotes, bullet, ellipsis, euro and the replacement character
    static const uint32_t extra[] = { 0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2022, 0x2026, 0x20AC, 0xFFFD };
    const uint32_t extraCount = sizeof(extra) / sizeof(extra[0]);

    bool isDefault = !codepoints || *count == 0;
    uint32_t total = isDefault ? (127 - 32) + (0x180 - 0xA0) + extraCount : *count;

    uint32_t* list = (uint32_t*)rlMemAlloc(total * sizeof(uint32_t));
    if (!list)
        return NULL;

    if (isDefault)
    {
        uint32_t next = 0;
        for (uint32_t i = 32; i < 127; i++)
            list[next++] = i;
        for (uint32_t i = 0xA0; i < 0x180; i++)
            list[next++] = i;
        for (uint32_t i = 0; i < extraCount; i++)
            list[next++] = extra[i];
    }
    else
        memcpy(list, codepoints, total * sizeof(uint32_t));

    qsort(list, total, sizeof(uint32_t), rlIoFontCompareCodepoints);

    uint32_t unique = 0;
    for (uint32_t i = 0; i < total; i++)
    {
        if (unique == 0 || list[unique - 1] != list[i])
            list[unique++] = list[i];
    }

    *count = unique;
    return list;
}

// Puts the glyphs into rows, in order. Returns the height that takes, or 0 if one is too wide.
static uint32_t rlIoFontPack(RLGlyph* glyphs, uint32_t count, uint32_t width)
{
    uint32_t x = RL_IO_FONT_PADDING, y = RL_IO_FONT_PADDING, rowHeight = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        uint32_t glyphWidth = (uint32_t)glyphs[i].Source.Width + RL_IO_FONT_PADDING;
        uint32_t glyphHeight = (uint32_t)glyphs[i].Source.Height + RL_IO_FONT_PADDING;

        if (glyphWidth + RL_IO_FONT_PADDING > width)
            return 0;

        if (x + glyphWidth > width)
        {
            x = RL_IO_FONT_PADDING;
            y += rowHeight;
            rowHeight = 0;
        }

        glyphs[i].Source.X = (float)x;
        glyphs[i].Source.Y = (float)y;
        x += glyphWidth;
        if (glyphHeight > rowHeight)
            rowHeight = glyphHeight;
    }

    return y + rowHeight;
}

// Draws all glyphs into one texture
static RLTexture rlIoFontMakeTexture(const stbtt_fontinfo* info, float scale, RLGlyph* glyphs, const int* glyphIndices, uint32_t count)
{
    RLTexture texture = { 0 };

    // The smallest width that makes the texture no higher than wide
    uint32_t width = 64;
    uint32_t height = rlIoFontPack(glyphs, count, width);
    while (height == 0 || height > width)
    {
        width *= 2;
        if (width > RL_IO_FONT_MAX_TEXTURE_SIZE)
            return texture;
        height = rlIoFontPack(glyphs, count, width);
    }

    size_t pixelCount = (size_t)width * height;
    unsigned char* coverage = (unsigned char*)rlMemAlloc(pixelCount);
    unsigned char* pixels = (unsigned char*)rlMemAlloc(pixelCount * 2);

    if (coverage && pixels)
    {
        memset(coverage, 0, pixelCount);
        for (uint32_t i = 0; i < count; i++)
        {
            const RLRectangle2F* source = &glyphs[i].Source;
            if (source->Width > 0 && source->Height > 0)
                stbtt_MakeGlyphBitmap(info, coverage + (size_t)source->Y * width + (size_t)source->X, (int)source->Width, (int)source->Height, (int)width, scale, scale, glyphIndices[i]);
        }

        for (size_t i = 0; i < pixelCount; i++)
        {
            pixels[i * 2] = 255;
            pixels[i * 2 + 1] = coverage[i];
        }

        RLImage image = { 0 };
        image.Pixels = pixels;
        image.Width = width;
        image.Height = height;
        image.Format = RLPF_GRAY_ALPHA8;
        texture = rlLoadTextureFromImage(image);
    }

    rlMemFree(coverage);
    rlMemFree(pixels);
    return texture;
}

static void rlIoFontLoadKernings(const stbtt_fontinfo* info, float scale, RLFont* font, const int* glyphIndices)
{
    if (!info->kern && !info->gpos)
        return;

    uint32_t glyphCount = 0;
    while (glyphCount < font->GlyphCount && font->Glyphs[glyphCount].Codepoint < RL_IO_FONT_KERNING_END)
        glyphCount++;

    uint32_t capacity = 0;
    for (uint32_t left = 0; left < glyphCount; left++)
    {
        for (uint32_t right = 0; right < glyphCount; right++)
        {
            int advance = stbtt_GetGlyphKernAdvance(info, glyphIndices[left], glyphIndices[right]);
            if (advance == 0)
                continue;

            if (font->KerningCount == capacity)
            {
                uint32_t newCapacity = capacity ? capacity * 2 : 256;
                RLKerning* kernings = (RLKerning*)rlMemRealloc(font->Kernings, newCapacity * sizeof(RLKerning));
                if (!kernings)
                    return;

                font->Kernings = kernings;
                capacity = newCapacity;
            }

            // Both loops go up, so the list is sorted
            RLKerning* kerning = &font->Kernings[font->KerningCount++];
            kerning->Left = font->Glyphs[left].Codepoint;
            kerning->Right = font->Glyphs[right].Codepoint;
            kerning->Advance = (float)advance * scale;
        }
    }
}

#if defined(__cplusplus)
extern "C" {
#endif

RLFont rlLoadFontFromMemory(const void* fileData, size_t fileSize, float size, const uint32_t* codepoints, uint32_t codepointCount)
{
    RLFont font = { 0 };
    const unsigned char* data = (const unsigned char*)fileData;

    stbtt_fontinfo info;
    int start = rlIoFontFindStart(data, fileSize);
    if (start < 0 || !(size > 0) || !stbtt_InitFont(&info, data, start))
        return font;

    uint32_t* list = rlIoFontMakeCodepoints(codepoints, &codepointCount);
    int* glyphIndices = (int*)rlMemAlloc((codepointCount + (size_t)1) * sizeof(int));
    RLGlyph* glyphs = (RLGlyph*)rlMemAlloc((codepointCount + (size_t)1) * sizeof(RLGlyph));

    int ascent, descent, lineGap;
    stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
    float scale = stbtt_ScaleForPixelHeight(&info, size);
    float baseline = floorf((float)ascent * scale + 0.5f);

    uint32_t count = 0;
    for (uint32_t i = 0; list && glyphIndices && glyphs && i < codepointCount; i++)
    {
        int index = stbtt_FindGlyphIndex(&info, (int)list[i]);
        if (index == 0)
            continue;

        int advance, bearing, left = 0, top = 0, right = 0, bottom = 0;
        stbtt_GetGlyphHMetrics(&info, index, &advance, &bearing);
        if (!stbtt_IsGlyphEmpty(&info, index))
            stbtt_GetGlyphBitmapBox(&info, index, scale, scale, &left, &top, &right, &bottom);

        RLGlyph* glyph = &glyphs[count];
        glyph->Codepoint = list[i];
        glyph->Source.X = 0;
        glyph->Source.Y = 0;
        glyph->Source.Width = (float)(right - left);
        glyph->Source.Height = (float)(bottom - top);
        glyph->Offset.X = (float)left;
        glyph->Offset.Y = baseline + (float)top;
        glyph->Advance = (float)advance * scale;

        glyphIndices[count++] = index;
    }

    if (count > 0)
        font.Texture = rlIoFontMakeTexture(&info, scale, glyphs, glyphIndices, count);

    if (font.Texture.Texture)
    {
        font.Size = size;
        font.LineHeight = (float)(ascent - descent + lineGap) * scale;
        font.Glyphs = glyphs;
        font.GlyphCount = count;
        rlIoFontLoadKernings(&info, scale, &font, glyphIndices);
    }
    else
        rlMemFree(glyphs);

    rlMemFree(glyphIndices);
    rlMemFree(list);
    return font;
}

RLFont rlLoadFontCodepoints(const char* filePath, float size, const uint32_t* codepoints, uint32_t codepointCount)
{
    RLFont font = { 0 };

    FILE* file = rlIoOpenFile(filePath);
    if (!file)
        return font;

    long fileSize = -1;
    if (fseek(file, 0, SEEK_END) == 0)
        fileSize = ftell(file);

    if (fileSize > 0 && fseek(file, 0, SEEK_SET) == 0)
    {
        void* data = rlMemAlloc((size_t)fileSize);
        if (data && fread(data, 1, (size_t)fileSize, file) == (size_t)fileSize)
            font = rlLoadFontFromMemory(data, (size_t)fileSize, size, codepoints, codepointCount);
        rlMemFree(data);
    }

    fclose(file);
    return font;
}

RLFont rlLoadFont(const char* filePath, float size)
{
    return rlLoadFontCodepoints(filePath, size, NULL, 0);
}

#if defined(__cplusplus)
}
#endif

#endif
