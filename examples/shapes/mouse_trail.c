// mouse_trail.c : A trail behind the mouse

#include "examples.h"

#define LENGTH 40

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - mouse trail", RLWF_RESIZABLE))
        return 1;

    RLPoint2F trail[LENGTH] = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Everything follows what is in front of it
        trail[0] = rlGetMousePosition();
        for (int i = 1; i < LENGTH; i++)
            trail[i] = rlVector2FLerp(trail[i], trail[i - 1], 1 - powf(0.000001f, fminf(rlGetFrameTime(), 0.05f) * 3));

        rlClearBackground((RLColor){ 20, 20, 30, 255 });
        for (int i = LENGTH - 1; i >= 0; i--)
        {
            float amount = 1 - (float)i / LENGTH;
            rlDrawCircle(trail[i], 3 + 15 * amount, rlColorAlpha(rlColorLerp(DARKBLUE, SKYBLUE, amount), amount));
        }
        rlDrawText(NULL, "Move the mouse", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
