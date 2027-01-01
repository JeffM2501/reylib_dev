// following_eyes.c : Eyes that look at the mouse

#include "examples.h"

static void DrawEye(RLPoint2F center, RLColor color)
{
    RLVector2F look = rlVector2FClampLength(rlVector2FSubtract(rlGetMousePosition(), center), 0, 55);
    rlDrawCircle(center, 90, LIGHTGRAY);
    rlDrawCircle(rlVector2FAdd(center, look), 30, color);
    rlDrawCircle(rlVector2FAdd(center, rlVector2FScale(look, 1.08f)), 13, BLACK);
    rlDrawCircle(rlVector2FAdd(rlVector2FAdd(center, look), (RLPoint2F){ 10, -10 }), 6, WHITE);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - following eyes", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        DrawEye((RLPoint2F){ 370, 270 }, BROWN);
        DrawEye((RLPoint2F){ 590, 270 }, DARKGREEN);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
