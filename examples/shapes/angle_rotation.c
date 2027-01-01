// angle_rotation.c : Lines at fixed angles, and one that turns

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - angle rotation", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        const RLPoint2F center = { 480, 290 };
        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 12; i++)
        {
            RLVector2F way = rlVector2FRotate((RLPoint2F){ 1, 0 }, i * 30 * RL_DEG2RAD);
            rlDrawLine(center, rlVector2FAdd(center, rlVector2FScale(way, 170)), 4, rlColorFromHSV(i * 30.0f, 0.6f, 0.85f));
            RLPoint2F label = rlVector2FAdd(center, rlVector2FScale(way, 200));
            exDrawTextCentered(exText("%d", i * 30), label.X, label.Y - 10, 20, DARKGRAY);
        }
        rlDrawLine(center, rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 170, 0 }, (float)rlGetTime())), 6, BLACK);
        rlDrawCircle(center, 8, BLACK);
        rlDrawText(NULL, "rlVector2FRotate turns a vector, in radians and clockwise", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
