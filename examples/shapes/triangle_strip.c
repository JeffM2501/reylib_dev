// triangle_strip.c : A band of triangles that share their points

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - triangle strip", RLWF_RESIZABLE))
        return 1;

    float count = 24;
    bool hasOutline = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        int segments = (int)count;
        RLPoint2F points[130];
        for (int i = 0; i <= segments; i++)
        {
            float angle = i * 2 * RL_PI / segments, wave = sinf(angle * 5 + (float)rlGetTime() * 2) * 20;
            points[i * 2] = (RLPoint2F){ 360 + cosf(angle) * (110 + wave), 290 + sinf(angle) * (110 + wave) };
            points[i * 2 + 1] = (RLPoint2F){ 360 + cosf(angle) * (200 + wave), 290 + sinf(angle) * (200 + wave) };
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < segments; i++)
            rlDrawTriangleStrip(&points[i * 2], 4, rlColorFromHSV(i * 360.0f / segments, 0.7f, 0.95f));
        if (hasOutline)
            for (int i = 0; i < segments * 2; i++)
                rlDrawTriangleOutline(points[i], points[i + 1], points[i + 2], 1, DARKGRAY);

        count = exSlider((RLRectangle2F){ 680, 60, 240, 26 }, "Parts", count, 6, 60);
        hasOutline = exCheckBox((RLPoint2F){ 680, 100 }, "Show the triangles", hasOutline);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
