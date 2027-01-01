// blend_modes.c : What each way to mix colors looks like

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - blend modes", RLWF_RESIZABLE))
        return 1;

    const char* const names[RLBM_MAX] = { "Alpha", "Add", "Multiply", "Subtract", "Replace" };
    RLTexture picture = exMakeTexture(exMakePicture(960, 540));
    RLTexture glow = exMakeTexture(rlNewImageGradientRadial(160, 160, 0.3f, ORANGE, rlColorAlpha(ORANGE, 0)));

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        for (int i = 0; i < RLBM_MAX; i++)
        {
            RLPoint2F place = (RLPoint2F){ 20 + i * 190.0f, 190 + sinf((float)rlGetTime() + i) * 60 };
            rlBeginBlendMode((RLBlendMode)i);
            rlDrawTextureAtPosition(glow, place, WHITE);
            rlDrawRectangle((RLRectangle2F){ place.X + 100, place.Y + 90, 60, 60 }, (RLColor){ 80, 160, 255, 160 });
            rlEndBlendMode();
            exDrawTextCentered(names[i], 100 + i * 190.0f, 440, 20, WHITE);
        }
        rlDrawText(NULL, "A glow and a half transparent box in every blend mode", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyTexture(glow);
    rlShutdown();
    return 0;
}
