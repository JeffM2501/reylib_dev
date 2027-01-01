// font_filters.c : The same font with hard and with smooth pixels

#include "examples.h"

#define REYLIB_IO_FONT_IMPLEMENTATION
#include "reylib_io_font.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - font filters", RLWF_RESIZABLE))
        return 1;

    // NULL is the built-in font
    const char* path = exFindFont();
    RLFont loaded = { 0 };
    if (path)
        loaded = rlLoadFont(path, 32);
    RLFont font = loaded.Texture.Texture ? loaded : *rlGetDefaultFont();
    float size = 60;

    while (!rlWantExit())
    {
        rlBeginFrame();

        size = rlClamp(size + rlGetMouseWheelMove().Y * 4, 8, 200);

        rlClearBackground(RAYWHITE);
        font.Texture.Filter = RLTF_NEAREST;
        rlDrawText(NULL, "RLTF_NEAREST", (RLPoint2F){ 20, 70 }, 10, GRAY);
        rlDrawText(&font, "Loaded at 32", (RLPoint2F){ 20, 90 }, size, BLACK);
        font.Texture.Filter = RLTF_LINEAR;
        rlDrawText(NULL, "RLTF_LINEAR", (RLPoint2F){ 20, 300 }, 10, GRAY);
        rlDrawText(&font, "Loaded at 32", (RLPoint2F){ 20, 320 }, size, BLACK);
        rlDrawText(NULL, exText("The wheel changes the size: %.0f", size), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyFont(&loaded);
    rlShutdown();
    return 0;
}
