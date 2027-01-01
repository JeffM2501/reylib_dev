// codepoints_in_text.c : Loads only the characters that a text uses

#include "examples.h"

#define REYLIB_IO_FONT_IMPLEMENTATION
#include "reylib_io_font.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - codepoints in text", RLWF_RESIZABLE))
        return 1;

    const char* text = "\xce\x91 \xce\xb2 \xce\xb3  \xe2\x80\x93  reylib  \xe2\x80\x93  \xd0\x94 \xd0\x96 \xd0\xaf";

    uint32_t codepoints[256], count = 0;
    for (const char* next = text; *next && count < 256;)
    {
        uint32_t codepoint = rlGetNextCodepoint(&next), i = 0;
        while (i < count && codepoints[i] != codepoint)
            i++;
        if (i == count)
            codepoints[count++] = codepoint;
    }
    const char* path = exFindFont();
    RLFont font = { 0 };
    if (path)
        font = rlLoadFontCodepoints(path, 64, codepoints, count);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, exText("The text has %u characters, and %u different ones", rlGetCodepointCount(text), count), (RLPoint2F){ 40, 30 }, 20, DARKGRAY);
        if (font.Texture.Texture)
        {
            rlDrawText(&font, text, (RLPoint2F){ 40, 110 }, 64, MAROON);
            rlDrawText(NULL, "The texture of the font has nothing else in it:", (RLPoint2F){ 40, 250 }, 20, DARKGRAY);
            rlDrawRectangleOutline((RLRectangle2F){ 38, 288, font.Texture.Bounds.Width + 4, font.Texture.Bounds.Height + 4 }, 2, LIGHTGRAY);
            rlDrawTextureAtPosition(font.Texture, (RLPoint2F){ 40, 290 }, DARKBLUE);
        }
        for (uint32_t i = 0; i < count; i++)
            rlDrawText(NULL, exText("U+%04X", codepoints[i]), (RLPoint2F){ 560 + i % 4 * 90.0f, 290 + i / 4 * 25.0f }, 10, GRAY);

        rlEndFrame();
    }

    rlDestroyFont(&font);
    rlShutdown();
    return 0;
}
