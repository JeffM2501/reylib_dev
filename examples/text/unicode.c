// unicode.c : Languages with other alphabets

#include "examples.h"

#define REYLIB_IO_FONT_IMPLEMENTATION
#include "reylib_io_font.h"

typedef struct Range
{
    const char* Name;
    uint32_t First, Last;
    const char* Sample;
}Range;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - unicode", RLWF_RESIZABLE))
        return 1;

    const Range ranges[] =
    {
        { "Latin", 0x20, 0x17f, "Gr\xc3\xbc\xc3\x9f" "e, se\xc3\xb1or, \xc5\x81\xc3\xb3" "d\xc5\xba" },
        { "Greek", 0x370, 0x3ff, "\xce\x9a\xce\xb1\xce\xbb\xce\xb7\xce\xbc\xce\xad\xcf\x81\xce\xb1" },
        { "Cyrillic", 0x400, 0x45f, "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82" }
    };

    // Fonts can have thousands of characters, so only those that are needed are loaded
    static uint32_t codepoints[1000];
    uint32_t count = 0;
    for (int i = 0; i < 3; i++)
        for (uint32_t codepoint = ranges[i].First; codepoint <= ranges[i].Last && count < 1000; codepoint++)
            codepoints[count++] = codepoint;
    const char* path = exFindFont();
    RLFont font = { 0 };
    if (path)
        font = rlLoadFontCodepoints(path, 32, codepoints, count);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (font.Texture.Texture)
        {
            for (int i = 0; i < 3; i++)
            {
                rlDrawText(NULL, ranges[i].Name, (RLPoint2F){ 40, 74 + i * 50.0f }, 20, GRAY);
                rlDrawText(&font, ranges[i].Sample, (RLPoint2F){ 220, 66 + i * 50.0f }, 32, MAROON);
            }
            rlDrawText(NULL, exText("%u of %u characters are in the font", font.GlyphCount, count), (RLPoint2F){ 40, 20 }, 20, DARKGRAY);
            RLRectangle2F size = font.Texture.Bounds;
            float scale = fminf(880 / size.Width, 290 / size.Height);
            rlDrawTexture(font.Texture, (RLRectangle2F){ 40, 230, size.Width * scale, size.Height * scale }, DARKBLUE);
        }
        else
        {
            exDrawTextCentered("No font was found on this system", 480, 260, 20, MAROON);
        }

        rlEndFrame();
    }

    rlDestroyFont(&font);
    rlShutdown();
    return 0;
}
