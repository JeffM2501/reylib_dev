// image_channels.c : Red, green and blue on their own

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image channels", RLWF_RESIZABLE))
        return 1;

    RLImage picture = exMakePicture(420, 210);
    RLTexture textures[4] = { rlLoadTextureFromImage(picture) };
    for (uint32_t i = 0; i < 3; i++)
        textures[i + 1] = exMakeTexture(rlCopyImageChannel(picture, i));
    rlDestroyImage(picture);
    const RLColor tints[4] = { WHITE, { 255, 0, 0, 255 }, { 0, 255, 0, 255 }, { 0, 80, 255, 255 } };
    const char* const names[4] = { "All", "Red", "Green", "Blue" };
    bool hasColor = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 4; i++)
        {
            RLPoint2F place = (RLPoint2F){ 40 + i % 2 * 460.0f, 50 + i / 2 * 240.0f };
            rlDrawTextureAtPosition(textures[i], place, hasColor ? tints[i] : WHITE);
            rlDrawText(NULL, names[i], (RLPoint2F){ place.X + 8, place.Y + 8 }, 20, WHITE);
        }
        hasColor = exCheckBox((RLPoint2F){ 40, 16 }, "With colors", hasColor);

        rlEndFrame();
    }

    for (int i = 0; i < 4; i++)
        rlDestroyTexture(textures[i]);
    rlShutdown();
    return 0;
}
