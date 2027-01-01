// bezier_line.c : A curve between two points that can be moved

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - bezier line", RLWF_RESIZABLE))
        return 1;

    RLPoint2F points[2] = { { 100, 120 }, { 860, 440 } };
    int held = -1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition();
        for (int i = 0; i < 2; i++)
            if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointCircle(mouse, points[i], 20))
                held = i;
        if (!rlIsMouseButtonDown(RLMB_LEFT))
            held = -1;
        if (held >= 0)
            points[held] = mouse;

        // It leaves both points sideways
        float middle = (points[0].X + points[1].X) / 2;
        const RLPoint2F curve[4] = { points[0], { middle, points[0].Y }, { middle, points[1].Y }, points[1] };

        rlClearBackground(RAYWHITE);
        rlDrawSplineBezierCubic(curve, 4, 5, BLUE);
        for (int i = 0; i < 2; i++)
            rlDrawCircle(points[i], rlCheckCollisionPointCircle(mouse, points[i], 20) ? 18.0f : 12.0f, held == i ? RED : DARKBLUE);
        RLPoint2F dot = rlGetSplinePointBezierCubic(curve[0], curve[1], curve[2], curve[3], exEase(EXE_SINE_IN_OUT, fmodf((float)rlGetTime(), 2) / 2));
        rlDrawCircle(dot, 8, ORANGE);
        rlDrawText(NULL, "Move the ends with the mouse", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
