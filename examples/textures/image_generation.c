// image_generation.c : Gradients, noise and patterns

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image generation", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "Gradient", "Diagonal gradient", "Radial gradient", "Square gradient", "Checked", "White noise", "Perlin noise", "Cellular" };
    const RLTexture textures[] =
    {
        exMakeTexture(rlNewImageGradient(200, 180, 90, RED, BLUE)),
        exMakeTexture(rlNewImageGradient(200, 180, 45, LIME, GOLD)),
        exMakeTexture(rlNewImageGradientRadial(200, 180, 0.2f, WHITE, BLACK)),
        exMakeTexture(rlNewImageGradientSquare(200, 180, 0, SKYBLUE, DARKBLUE)),
        exMakeTexture(rlNewImageChecked(200, 180, 20, 20, RED, BEIGE)),
        exMakeTexture(rlNewImageWhiteNoise(200, 180, 0.4f, 1)),
        exMakeTexture(rlNewImagePerlinNoise(200, 180, (RLPoint2F){ 0, 0 }, 50, 1)),
        exMakeTexture(rlNewImageCellular(200, 180, 32, 1))
    };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 8; i++)
        {
            RLPoint2F place = (RLPoint2F){ 40 + i % 4 * 225.0f, 60 + i / 4 * 235.0f };
            rlDrawTextureAtPosition(textures[i], place, WHITE);
            rlDrawText(NULL, names[i], (RLPoint2F){ place.X, place.Y + 190 }, 10, DARKGRAY);
        }
        rlDrawText(NULL, "Images that are made with one function", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    for (int i = 0; i < 8; i++)
        rlDestroyTexture(textures[i]);
    rlShutdown();
    return 0;
}
