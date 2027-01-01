// easing_box.c : A box that falls, turns and fills the window

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - easing box", RLWF_RESIZABLE))
        return 1;

    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time += rlGetFrameTime();
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            time = 0;

        float y = rlLerp(-100, 270, exEase(EXE_BOUNCE_OUT, time / 1.2f));
        float wide = exEase(EXE_BACK_OUT, (time - 1.4f) / 0.6f), turn = exEase(EXE_CUBIC_IN_OUT, (time - 2) / 1.2f), high = exEase(EXE_CUBIC_OUT, (time - 3.3f) / 0.8f);
        float width = rlLerp(80, 960, wide), height = rlLerp(rlLerp(80, 20, wide), 540, high);

        rlClearBackground(RAYWHITE);
        rlDrawRectangleRotated((RLRectangle2F){ 480 - width / 2, y - height / 2, width, height }, turn * 180, (RLPoint2F){ width / 2, height / 2 }, rlColorAlpha(MAROON, 1 - exEase(EXE_LINEAR, (time - 4.3f) / 0.8f)));
        rlDrawText(NULL, "Space starts it again", (RLPoint2F){ 20, 510 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
