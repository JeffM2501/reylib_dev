// recursive_tree.c : A tree whose branches are smaller trees

#include "examples.h"

static float Angle = 28, Shrink = 0.72f;

static void DrawBranch(RLPoint2F start, float angle, float length, float thickness, int levels)
{
    RLPoint2F end = rlVector2FAdd(start, rlVector2FRotate((RLPoint2F){ length, 0 }, angle * RL_DEG2RAD));
    rlDrawLine(start, end, thickness, levels > 3 ? BROWN : LIME);
    if (levels > 1)
    {
        DrawBranch(end, angle - Angle, length * Shrink, thickness * 0.7f, levels - 1);
        DrawBranch(end, angle + Angle, length * Shrink, thickness * 0.7f, levels - 1);
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - recursive tree", RLWF_RESIZABLE))
        return 1;

    float levels = 10;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        DrawBranch((RLPoint2F){ 480, 530 }, -90 + sinf((float)rlGetTime()) * 2, 130, 14, (int)levels);

        Angle = exSlider((RLRectangle2F){ 20, 20, 200, 26 }, "Angle", Angle, 0, 90);
        Shrink = exSlider((RLRectangle2F){ 20, 52, 200, 26 }, "Shrink", Shrink, 0.4f, 0.8f);
        levels = exSlider((RLRectangle2F){ 20, 84, 200, 26 }, "Levels", levels, 1, 13);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
