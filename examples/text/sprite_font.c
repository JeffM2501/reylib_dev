// sprite_font.c : A font whose letters are drawn in an image

#include "examples.h"

// 5 x 5 pixels for each letter, as rows of bits
static const unsigned char Letters[26][5] =
{
    { 14, 17, 31, 17, 17 }, { 30, 17, 30, 17, 30 }, { 15, 16, 16, 16, 15 }, { 30, 17, 17, 17, 30 }, { 31, 16, 30, 16, 31 }, { 31, 16, 30, 16, 16 },
    { 15, 16, 19, 17, 15 }, { 17, 17, 31, 17, 17 }, { 31, 4, 4, 4, 31 }, { 7, 1, 1, 17, 14 }, { 17, 18, 28, 18, 17 }, { 16, 16, 16, 16, 31 },
    { 17, 27, 21, 17, 17 }, { 17, 25, 21, 19, 17 }, { 14, 17, 17, 17, 14 }, { 30, 17, 30, 16, 16 }, { 14, 17, 21, 18, 13 }, { 30, 17, 30, 18, 17 },
    { 15, 16, 14, 1, 30 }, { 31, 4, 4, 4, 4 }, { 17, 17, 17, 17, 14 }, { 17, 17, 17, 10, 4 }, { 17, 17, 21, 27, 17 }, { 17, 10, 4, 10, 17 },
    { 17, 10, 4, 4, 4 }, { 31, 2, 4, 8, 31 }
};

static RLFont MakeFont(void)
{
    // Each letter is 7 x 7 with an outline. They can have colors, as text that is drawn in white keeps them.
    RLImage image = rlNewImage(27 * 9, 9, true, BLANK);
    RLFont font = { 0 };
    font.Glyphs = (RLGlyph*)rlMemAlloc(27 * sizeof(RLGlyph));
    if (!font.Glyphs)
        return font;

    for (uint32_t i = 0; i < 27; i++)
    {
        // The space comes first, because glyphs are sorted
        RLGlyph glyph = { i == 0 ? ' ' : 'A' + i - 1, { i * 9.0f + 1, 1, 7, 7 }, { 0, 0 }, 7 };
        font.Glyphs[font.GlyphCount++] = glyph;
        for (uint32_t pass = 0; i > 0 && pass < 2; pass++)
        {
            for (uint32_t j = 0; j < 25; j++)
            {
                if (!(Letters[i - 1][j / 5] >> (4 - j % 5) & 1))
                    continue;
                uint32_t x = i * 9 + 2 + j % 5, y = 2 + j / 5;
                for (uint32_t k = 0; pass == 0 && k < 9; k++)
                    rlSetImagePixel(image, x + k % 3 - 1, y + k / 3 - 1, MAROON);
                if (pass == 1)
                    rlSetImagePixel(image, x, y, rlColorLerp(YELLOW, ORANGE, j / 5 / 4.0f));
            }
        }
    }
    font.Texture = exMakeTexture(image);
    font.Texture.Filter = RLTF_NEAREST;
    font.Size = 7;
    font.LineHeight = 9;
    return font;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - sprite font", RLWF_RESIZABLE))
        return 1;

    RLFont font = MakeFont();

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(DARKBLUE);
        rlDrawText(&font, "THIS FONT WAS MADE\nFROM AN IMAGE", (RLPoint2F){ 60, 60 }, 49, WHITE);
        float x = 60;
        for (const char* letter = "WAVING LETTERS"; *letter; letter++, x += 49)
            rlDrawCodepoint(&font, (uint32_t)*letter, (RLPoint2F){ x, 260 + sinf((float)rlGetTime() * 4 + x * 0.01f) * 20 }, 49, WHITE);
        rlDrawTexture(font.Texture, (RLRectangle2F){ 60, 400, font.Texture.Bounds.Width * 3.4f, font.Texture.Bounds.Height * 3.4f }, WHITE);

        rlEndFrame();
    }

    rlDestroyFont(&font);
    rlShutdown();
    return 0;
}
