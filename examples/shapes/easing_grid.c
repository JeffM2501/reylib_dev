// easing_grid.c : Many boxes that turn and shrink, one after another

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - easing grid", RLWF_RESIZABLE))
        return 1;

    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time = fmodf(time + rlGetFrameTime(), 5);

        rlClearBackground(RAYWHITE);
        for (int y = 0; y < 9; y++)
        {
            for (int x = 0; x < 16; x++)
            {
                float delay = (x + y) * 0.06f;
                float part = exEase(EXE_CUBIC_IN_OUT, (time - 0.5f - delay) / 1) - exEase(EXE_CUBIC_IN_OUT, (time - 3 - delay) / 0.7f);
                float size = 58 * (1 - part * 0.65f);
                rlDrawRectangleRotated((RLRectangle2F){ x * 60 + 30 - size / 2, y * 60 + 30 - size / 2, size, size }, part * 180, (RLPoint2F){ size / 2, size / 2 }, rlColorLerp(RED, GOLD, (x + y) / 23.0f));
            }
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
