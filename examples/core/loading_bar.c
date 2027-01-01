// loading_bar.c : Loads a little in every frame, so that the window does not freeze

#include "examples.h"

#define PICTURES 48

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - loading bar", RLWF_RESIZABLE))
        return 1;

    RLTexture pictures[PICTURES] = { 0 };
    int loaded = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // As many as fit into a part of the frame, and at least one
        double start = rlGetTime();
        while (loaded < PICTURES && (loaded == 0 || rlGetTime() - start < 0.008))
        {
            RLImage image = rlNewImagePerlinNoise(200, 200, (RLPoint2F){ loaded * 500.0f, 0 }, 60, 1);
            rlConvertImage(&image, RLPF_RGB8);
            rlTintImage(image, rlColorFromHSV(loaded * 360.0f / PICTURES, 0.6f, 1));
            pictures[loaded++] = exMakeTexture(image);
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < loaded; i++)
            rlDrawTexture(pictures[i], (RLRectangle2F){ 30 + i % 12 * 75.0f, 130 + i / 12 * 90.0f, 70, 80 }, WHITE);
        rlDrawText(NULL, loaded < PICTURES ? exText("Loading: %d%%", loaded * 100 / PICTURES) : "Done, press Space to do it again", (RLPoint2F){ 30, 30 }, 20, DARKGRAY);
        rlDrawRectangle((RLRectangle2F){ 30, 65, 895, 30 }, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ 30, 65, 895.0f * loaded / PICTURES, 30 }, BLUE);

        if (loaded == PICTURES && rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            for (int i = 0; i < PICTURES; i++)
                rlDestroyTexture(pictures[i]);
            loaded = 0;
        }

        rlEndFrame();
    }

    for (int i = 0; i < loaded; i++)
        rlDestroyTexture(pictures[i]);
    rlShutdown();
    return 0;
}
