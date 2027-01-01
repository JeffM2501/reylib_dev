// easing_ball.c : A ball that flies in, grows and becomes the background

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - easing ball", RLWF_RESIZABLE))
        return 1;

    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time += rlGetFrameTime();
        if (rlIsPhysicalKeyPressed(RLPK_RETURN) && time > 4)
            time = 0;

        float x = rlLerp(-100, 480, exEase(EXE_ELASTIC_OUT, time / 2));
        float radius = rlLerp(40, 700, exEase(EXE_CUBIC_IN, (time - 2) / 1.2f));
        float fade = exEase(EXE_LINEAR, (time - 3.2f) / 0.6f);

        rlClearBackground(RAYWHITE);
        rlDrawCircle((RLPoint2F){ x, 270 }, radius, rlColorLerp(RED, LIME, fade));
        if (fade >= 1)
            exDrawTextCentered("Press Enter to play it again", 480, 260, 20, WHITE);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
