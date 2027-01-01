// font_file.c : Loads a font from a file

#include "examples.h"

#define REYLIB_IO_FONT_IMPLEMENTATION
#include "reylib_io_font.h"

int main(int argc, char** argv)
{
    if (!rlInitAppSimple(960, 540, "reylib text - font file", RLWF_RESIZABLE))
        return 1;

    // Fonts are sharpest at the size they were loaded with
    const char* path = argc > 1 ? argv[1] : exFindFont();
    RLFont small = { 0 }, large = { 0 };
    if (path)
    {
        small = rlLoadFont(path, 24);
        large = rlLoadFont(path, 72);
    }

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (large.Texture.Texture)
        {
            rlDrawText(&large, "Hello, fonts!", (RLPoint2F){ 40, 60 }, 72, MAROON);
            rlDrawText(&small, "The same font at a smaller size.\nA new line, and \xc3\xa4\xc3\xb6\xc3\xbc \xc3\xa9\xc3\xa8 \xc3\xb1 \xe2\x82\xac.", (RLPoint2F){ 40, 160 }, 24, DARKGRAY);
            rlDrawText(&small, path, (RLPoint2F){ 40, 260 }, 24, GRAY);

            // This is where the characters come from
            RLRectangle2F size = large.Texture.Bounds;
            float scale = fminf(880 / size.Width, 200 / size.Height);
            rlDrawTexture(large.Texture, (RLRectangle2F){ 40, 320, size.Width * scale, size.Height * scale }, BLUE);
        }
        else
        {
            exDrawTextCentered("Start the example with the path of a TTF or OTF file", 480, 260, 20, MAROON);
        }

        rlEndFrame();
    }

    rlDestroyFont(&small);
    rlDestroyFont(&large);
    rlShutdown();
    return 0;
}
