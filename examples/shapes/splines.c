// splines.c : All kinds of splines, with points that can be moved

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - splines", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "Straight", "Basis", "Catmull-Rom", "Bezier with one control point", "Bezier with two control points" };
    RLPoint2F points[16] = { { 60, 400 }, { 180, 160 }, { 330, 450 }, { 480, 180 }, { 620, 410 }, { 750, 150 }, { 880, 380 } };
    uint32_t count = 7;
    int kind = 2, held = -1;
    float thickness = 8;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition();
        int hovered = -1;
        for (uint32_t i = 0; i < count; i++)
            if (rlCheckCollisionPointCircle(mouse, points[i], 14))
                hovered = (int)i;
        if (rlIsMouseButtonPressed(RLMB_LEFT))
            held = hovered;
        if (!rlIsMouseButtonDown(RLMB_LEFT))
            held = -1;
        if (held >= 0)
            points[held] = mouse;
        if (rlIsMouseButtonPressed(RLMB_RIGHT) && count < 16)
            points[count++] = mouse;
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            kind = (kind + 1) % 5;
        thickness = rlClamp(thickness + rlGetMouseWheelMove().Y, 1, 40);

        rlClearBackground(RAYWHITE);
        rlDrawLineStrip(points, count, false, 1, LIGHTGRAY);
        switch (kind)
        {
            case 0: rlDrawLineStrip(points, count, false, thickness, RED); break;
            case 1: rlDrawSplineBasis(points, count, thickness, RED); break;
            case 2: rlDrawSplineCatmullRom(points, count, thickness, RED); break;
            case 3: rlDrawSplineBezierQuadratic(points, count, thickness, RED); break;
            default: rlDrawSplineBezierCubic(points, count, thickness, RED); break;
        }
        for (uint32_t i = 0; i < count; i++)
        {
            bool isControl = (kind == 3 && i % 2) || (kind == 4 && i % 3);
            rlDrawCircle(points[i], (int)i == hovered ? 12.0f : 7.0f, isControl ? GOLD : DARKBLUE);
        }
        rlDrawText(NULL, exText("Space: %s", names[kind]), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "Left button: move a point, right button: add one, wheel: thickness", (RLPoint2F){ 20, 50 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
