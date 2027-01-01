#include "reylib_text.h"
#include "reylib_app.h"
#include "reylib_gpu.h"
#include "reylib_math.h"
#include "reylib_memory.h"
#include "reylib_core_data.h"

#include "reylib_default_font.h"
#include "reylib_log.h"

#define REPLACEMENT_CODEPOINT 0xFFFD

//----------------------------------------------------------------------------------
// Fonts
//----------------------------------------------------------------------------------

static RLFont DefaultFont = { 0 };
static RLImage DefaultFontImage = { 0 };        // For drawing to images

static bool IsDefaultFontPixel(uint32_t glyph, uint32_t x, uint32_t y)
{
    return (DefaultFontRows[glyph][y] >> (DEFAULT_FONT_WIDTH - 1 - x)) & 1;
}

static bool CreateDefaultFont(void)
{
    const uint32_t cellWidth = DEFAULT_FONT_WIDTH + 1;

    RLImage image = rlNewImage(cellWidth * DEFAULT_FONT_COUNT, DEFAULT_FONT_HEIGHT, true, (RLColor){ 255, 255, 255, 0 });
    RLGlyph* glyphs = (RLGlyph*)rlMemAlloc(DEFAULT_FONT_COUNT * sizeof(RLGlyph));

    for (uint32_t i = 0; image.Pixels && glyphs && i < DEFAULT_FONT_COUNT; i++)
    {
        uint32_t left = DEFAULT_FONT_WIDTH;
        uint32_t right = 0;

        for (uint32_t y = 0; y < DEFAULT_FONT_HEIGHT; y++)
        {
            for (uint32_t x = 0; x < DEFAULT_FONT_WIDTH; x++)
            {
                if (!IsDefaultFontPixel(i, x, y))
                    continue;

                ((RLColor*)image.Pixels)[y * image.Width + i * cellWidth + x].A = 255;
                left = SDL_min(left, x);
                right = SDL_max(right, x + 1);
            }
        }

        // Numbers are all equally wide, so that changing ones do not jump around
        uint32_t codepoint = DEFAULT_FONT_FIRST + i;
        if (codepoint >= '0' && codepoint <= '9')
        {
            left = 0;
            right = DEFAULT_FONT_WIDTH;
        }
        else if (right == 0)
        {
            left = 0;
            right = 3;
        }

        glyphs[i].Codepoint = codepoint;
        glyphs[i].Source = (RLRectangle2F){ (float)(i * cellWidth + left), 0, (float)(right - left), DEFAULT_FONT_HEIGHT };
        glyphs[i].Offset = RLVector2FZeros;
        glyphs[i].Advance = (float)(right - left + 1);
    }

    if (!image.Pixels || !glyphs)
    {
        rlDestroyImage(image);
        rlMemFree(glyphs);
        return false;
    }

    DefaultFontImage = image;
    DefaultFont.Texture = rlMakeImageTexture(&DefaultFontImage);
    DefaultFont.Texture.Filter = RLTF_NEAREST;
    DefaultFont.Size = 10;
    DefaultFont.LineHeight = 12;
    DefaultFont.Glyphs = glyphs;
    DefaultFont.GlyphCount = DEFAULT_FONT_COUNT;

    RL_LOG_INFO("FONT: Default font loaded successfully (%d glyphs)", (int)DEFAULT_FONT_COUNT);
    return true;
}

const RLFont* rlGetDefaultFont(void)
{
    if (!DefaultFont.Glyphs && !CreateDefaultFont())
        return NULL;

    // Without a window it can only be drawn to images
    if (!DefaultFont.Texture.Texture && rlGpuState.Device)
    {
        RLTexture texture = rlLoadTextureFromImage(DefaultFontImage);
        DefaultFont.Texture.Texture = texture.Texture;
        DefaultFont.Texture.MipmapCount = texture.MipmapCount;
    }

    return &DefaultFont;
}

static void FreeFont(RLFont* font)
{
    rlDestroyTexture(font->Texture);
    rlMemFree(font->Glyphs);
    rlMemFree(font->Kernings);
    *font = (RLFont){ 0 };
}

void rlShutdownText(void)
{
    FreeFont(&DefaultFont);
    rlDestroyImage(DefaultFontImage);
    DefaultFontImage = (RLImage){ 0 };
}

void rlDestroyFont(RLFont* font)
{
    if (font && font != &DefaultFont)
        FreeFont(font);
}

static const RLGlyph* FindGlyph(const RLFont* font, uint32_t codepoint)
{
    uint32_t first = 0;
    uint32_t end = font->GlyphCount;
    while (first < end)
    {
        uint32_t middle = first + (end - first) / 2;
        if (font->Glyphs[middle].Codepoint == codepoint)
            return &font->Glyphs[middle];

        if (font->Glyphs[middle].Codepoint < codepoint)
            first = middle + 1;
        else
            end = middle;
    }

    return NULL;
}

static float FindKerning(const RLFont* font, uint32_t left, uint32_t right)
{
    uint32_t first = 0;
    uint32_t end = font->KerningCount;
    while (first < end)
    {
        uint32_t middle = first + (end - first) / 2;
        const RLKerning* kerning = &font->Kernings[middle];
        if (kerning->Left == left && kerning->Right == right)
            return kerning->Advance;

        if (kerning->Left < left || (kerning->Left == left && kerning->Right < right))
            first = middle + 1;
        else
            end = middle;
    }

    return 0;
}

const RLGlyph* rlGetGlyph(const RLFont* font, uint32_t codepoint)
{
    if (!font)
        font = rlGetDefaultFont();
    if (!font)
        return NULL;

    const RLGlyph* glyph = FindGlyph(font, codepoint);
    if (!glyph)
        glyph = FindGlyph(font, REPLACEMENT_CODEPOINT);
    if (!glyph)
        glyph = FindGlyph(font, '?');

    return glyph;
}

//----------------------------------------------------------------------------------
// Text
//----------------------------------------------------------------------------------

// Goes through a text one character at a time, at the original size of the font
typedef struct TextCursor
{
    const RLFont* Font;
    const char* Text;

    RLPoint2F Position;         // Behind the last character
    float Width;                // Of the longest line so far
    uint32_t Previous;          // The character before on this line, 0 if there is none
}TextCursor;

// Returns false at the end of the text. Glyph is NULL if there is nothing to draw.
static bool NextGlyph(TextCursor* cursor, const RLGlyph** glyph, RLPoint2F* position)
{
    *glyph = NULL;

    uint32_t codepoint = rlGetNextCodepoint(&cursor->Text);
    if (codepoint == 0)
        return false;

    if (codepoint == '\n')
    {
        cursor->Position.X = 0;
        cursor->Position.Y += cursor->Font->LineHeight;
        cursor->Previous = 0;
        return true;
    }

    if (codepoint == '\r')
        return true;

    bool isTab = codepoint == '\t';
    const RLGlyph* found = rlGetGlyph(cursor->Font, isTab ? ' ' : codepoint);
    if (!found)
        return true;

    if (cursor->Previous)
        cursor->Position.X += cursor->Font->LetterSpacing + FindKerning(cursor->Font, cursor->Previous, found->Codepoint);

    *position = cursor->Position;
    if (!isTab)
        *glyph = found;

    cursor->Position.X += found->Advance * (isTab ? 4 : 1);
    cursor->Width = fmaxf(cursor->Width, cursor->Position.X);
    cursor->Previous = found->Codepoint;
    return true;
}

// Where the text goes on the screen
typedef struct TextPlacement
{
    RLPoint2F Position;
    RLPoint2F Center;
    float Scale;
    float Sine;
    float Cosine;
    bool SnapToPixels;
}TextPlacement;

static TextPlacement MakePlacement(const RLFont* font, RLPoint2F position, float size, float rotation, RLPoint2F center)
{
    TextPlacement placement = { position, center, size / font->Size, 0, 1, false };
    if (rotation != 0)
    {
        placement.Sine = sinf(rotation * RL_DEG2RAD);
        placement.Cosine = cosf(rotation * RL_DEG2RAD);
    }

    // At its original size text is only sharp if the pixels of the glyphs are on those of the screen
    placement.SnapToPixels = rotation == 0 && placement.Scale == floorf(placement.Scale) && rlGpuGetTransformScale() == 1;
    return placement;
}

static void DrawGlyph(const RLFont* font, const RLGlyph* glyph, RLPoint2F position, const TextPlacement* placement, RLColor color)
{
    if (glyph->Source.Width <= 0 || glyph->Source.Height <= 0 || (!font->Texture.Texture && !font->Texture.Image))
        return;

    float left = (position.X + glyph->Offset.X) * placement->Scale;
    float top = (position.Y + glyph->Offset.Y) * placement->Scale;
    if (placement->SnapToPixels)
    {
        left = floorf(placement->Position.X + left + 0.5f) - placement->Position.X;
        top = floorf(placement->Position.Y + top + 0.5f) - placement->Position.Y;
    }

    float right = left + glyph->Source.Width * placement->Scale;
    float bottom = top + glyph->Source.Height * placement->Scale;

    float u0 = glyph->Source.X / font->Texture.Bounds.Width;
    float v0 = glyph->Source.Y / font->Texture.Bounds.Height;
    float u1 = (glyph->Source.X + glyph->Source.Width) / font->Texture.Bounds.Width;
    float v1 = (glyph->Source.Y + glyph->Source.Height) / font->Texture.Bounds.Height;

    RLGpuVertex corners[4] =
    {
        { left, top, 0, u0, v0, color, { 0 } },
        { right, top, 0, u1, v0, color, { 0 } },
        { right, bottom, 0, u1, v1, color, { 0 } },
        { left, bottom, 0, u0, v1, color, { 0 } }
    };

    for (int i = 0; i < 4; i++)
    {
        float x = corners[i].X - placement->Center.X;
        float y = corners[i].Y - placement->Center.Y;
        corners[i].X = placement->Position.X + placement->Center.X + x * placement->Cosine - y * placement->Sine;
        corners[i].Y = placement->Position.Y + placement->Center.Y + x * placement->Sine + y * placement->Cosine;
    }

    rlGpuDrawTexturedQuad(&font->Texture, corners, RLGD_NONE);
}

// Returns NULL if the font can not be used
static const RLFont* GetUsableFont(const RLFont* font)
{
    if (!font)
        font = rlGetDefaultFont();

    return font && font->Glyphs && font->Size > 0 ? font : NULL;
}

void rlDrawText(const RLFont* font, const char* text, RLPoint2F position, float size, RLColor color)
{
    rlDrawTextRotated(font, text, position, size, 0, RLPoint2FZeros, color);
}

void rlDrawTextRotated(const RLFont* font, const char* text, RLPoint2F position, float size, float rotation, RLPoint2F center, RLColor color)
{
    font = GetUsableFont(font);
    if (!font || !text || size <= 0)
        return;

    TextPlacement placement = MakePlacement(font, position, size, rotation, center);
    TextCursor cursor = { font, text, { 0, 0 }, 0, 0 };

    const RLGlyph* glyph;
    RLPoint2F glyphPosition;
    while (NextGlyph(&cursor, &glyph, &glyphPosition))
    {
        if (glyph)
            DrawGlyph(font, glyph, glyphPosition, &placement, color);
    }
}

void rlDrawCodepoint(const RLFont* font, uint32_t codepoint, RLPoint2F position, float size, RLColor color)
{
    font = GetUsableFont(font);
    const RLGlyph* glyph = font ? rlGetGlyph(font, codepoint) : NULL;
    if (!glyph || size <= 0)
        return;

    TextPlacement placement = MakePlacement(font, position, size, 0, RLPoint2FZeros);
    DrawGlyph(font, glyph, RLPoint2FZeros, &placement, color);
}

RLVector2F rlMeasureText(const RLFont* font, const char* text, float size)
{
    font = GetUsableFont(font);
    if (!font || !text || size <= 0)
        return RLVector2FZeros;

    TextCursor cursor = { font, text, { 0, 0 }, 0, 0 };

    const RLGlyph* glyph;
    RLPoint2F glyphPosition;
    while (NextGlyph(&cursor, &glyph, &glyphPosition)) {}

    RLVector2F result = { cursor.Width, cursor.Position.Y + font->LineHeight };
    return rlVector2FScale(result, size / font->Size);
}

void rlDrawFPS(RLPoint2F position, RLColor color)
{
    char text[32];
    SDL_snprintf(text, sizeof(text), "%u FPS", (unsigned int)rlGetFPS());
    rlDrawText(NULL, text, position, 20, color);
}

//----------------------------------------------------------------------------------
// UTF-8
//----------------------------------------------------------------------------------

uint32_t rlGetNextCodepoint(const char** text)
{
    if (!text || !*text)
        return 0;

    const uint8_t* bytes = (const uint8_t*)*text;
    uint32_t codepoint = bytes[0];
    if (codepoint == 0)
        return 0;

    // The first byte says how many follow, and which numbers are too small to need that many
    uint32_t following = 0;
    uint32_t smallest = 0;
    if (codepoint >= 0xF0 && codepoint <= 0xF4)
    {
        following = 3;
        smallest = 0x10000;
        codepoint &= 0x07;
    }
    else if (codepoint >= 0xE0 && codepoint < 0xF0)
    {
        following = 2;
        smallest = 0x800;
        codepoint &= 0x0F;
    }
    else if (codepoint >= 0xC0 && codepoint < 0xE0)
    {
        following = 1;
        smallest = 0x80;
        codepoint &= 0x1F;
    }
    else if (codepoint >= 0x80)
    {
        *text += 1;
        return REPLACEMENT_CODEPOINT;
    }

    for (uint32_t i = 1; i <= following; i++)
    {
        // Also stops at the end of the text
        if ((bytes[i] & 0xC0) != 0x80)
        {
            *text += i;
            return REPLACEMENT_CODEPOINT;
        }
        codepoint = (codepoint << 6) | (bytes[i] & 0x3F);
    }

    *text += following + 1;

    bool isSurrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;
    if (codepoint < smallest || codepoint > 0x10FFFF || isSurrogate)
        return REPLACEMENT_CODEPOINT;

    return codepoint;
}

uint32_t rlGetCodepointCount(const char* text)
{
    uint32_t count = 0;
    while (rlGetNextCodepoint(&text) != 0)
        count++;
    return count;
}

uint32_t rlCodepointToUTF8(uint32_t codepoint, char buffer[5])
{
    if (codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF))
        codepoint = REPLACEMENT_CODEPOINT;

    uint32_t size = 0;
    if (codepoint < 0x80)
        buffer[size++] = (char)codepoint;
    else if (codepoint < 0x800)
        buffer[size++] = (char)(0xC0 | (codepoint >> 6));
    else if (codepoint < 0x10000)
        buffer[size++] = (char)(0xE0 | (codepoint >> 12));
    else
        buffer[size++] = (char)(0xF0 | (codepoint >> 18));

    if (codepoint >= 0x10000)
        buffer[size++] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
    if (codepoint >= 0x800)
        buffer[size++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
    if (codepoint >= 0x80)
        buffer[size++] = (char)(0x80 | (codepoint & 0x3F));

    buffer[size] = 0;
    return size;
}
