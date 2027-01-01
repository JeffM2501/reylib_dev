// vector_angle.c : The angle between two directions

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - vector angle", RLWF_RESIZABLE))
        return 1;

    RLVector2F first = (RLVector2F){ 160, -60 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        const RLPoint2F center = { 480, 280 };
        RLVector2F second = rlVector2FSubtract(rlGetMousePosition(), center);
        if (rlIsMouseButtonDown(RLMB_RIGHT))
            first = second;
        float start = atan2f(first.Y, first.X) * RL_RAD2DEG, angle = rlVector2FAngle(first, second) * RL_RAD2DEG;

        rlClearBackground(RAYWHITE);
        rlDrawCircleSector(center, 50, start, start + angle, rlColorAlpha(GREEN, 0.5f));
        rlDrawLine(center, rlVector2FAdd(center, first), 4, BLACK);
        rlDrawLine(center, rlVector2FAdd(center, second), 4, RED);
        rlDrawCircle(rlVector2FAdd(center, first), 7, BLACK);
        rlDrawCircle(rlVector2FAdd(center, second), 7, RED);
        rlDrawText(NULL, "Move the red line with the mouse, and the black one with the right button", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Angle: %.1f degrees", angle), (RLPoint2F){ 20, 50 }, 20, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
