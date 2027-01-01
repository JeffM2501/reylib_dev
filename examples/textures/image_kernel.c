// image_kernel.c : Filters that use the pixels around each pixel

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image kernel", RLWF_RESIZABLE))
        return 1;

    const float kernels[4][9] =
    {
        { 0, 0, 0, 0, 1, 0, 0, 0, 0 },
        { 0, -1, 0, -1, 5, -1, 0, -1, 0 },
        { -1, -1, -1, -1, 8, -1, -1, -1, -1 },
        { -2, -1, 0, -1, 1, 1, 0, 1, 2 }
    };
    const char* const names[4] = { "Original", "Sharper", "Edges", "Relief" };
    RLTexture textures[4];
    for (int i = 0; i < 4; i++)
    {
        RLImage image = exMakePicture(400, 200);
        rlFilterImage(image, kernels[i], 3);
        textures[i] = exMakeTexture(image);
    }

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 4; i++)
        {
            RLPoint2F place = (RLPoint2F){ 60 + i % 2 * 440.0f, 30 + i / 2 * 255.0f };
            rlDrawTextureAtPosition(textures[i], place, WHITE);
            rlDrawText(NULL, names[i], (RLPoint2F){ place.X, place.Y + 208 }, 20, DARKGRAY);
        }

        rlEndFrame();
    }

    for (int i = 0; i < 4; i++)
        rlDestroyTexture(textures[i]);
    rlShutdown();
    return 0;
}
