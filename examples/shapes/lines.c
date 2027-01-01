// lines.c : Lines of any thickness, with joined corners

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - lines", RLWF_RESIZABLE))
        return 1;

    RLPoint2F points[24];

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = (float)rlGetTime();
        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 8; i++)
            rlDrawLine((RLPoint2F){ 40, 80 + i * 22.0f }, (RLPoint2F){ 300, 80 + i * 22.0f }, i * 2 + 1.0f, DARKBLUE);

        for (int i = 0; i < 24; i++)
            points[i] = (RLPoint2F){ 360 + i * 24.0f, 170 + sinf(i * 1.2f + time) * 70 };
        rlDrawLineStrip(points, 24, false, 8, MAROON);

        for (int i = 0; i < 10; i++)
        {
            float radius = i % 2 ? 50.0f : 110.0f, angle = i * RL_PI / 5 + time * 0.3f;
            points[i] = (RLPoint2F){ 200 + cosf(angle) * radius, 400 + sinf(angle) * radius };
        }
        rlDrawLineStrip(points, 10, true, 6, GOLD);

        for (int i = 0; i < 36; i++)
        {
            RLVector2F way = rlVector2FRotate((RLPoint2F){ 1, 0 }, i * 10 * RL_DEG2RAD);
            rlDrawLine(rlVector2FAdd((RLPoint2F){ 650, 400 }, rlVector2FScale(way, 20)), rlVector2FAdd((RLPoint2F){ 650, 400 }, rlVector2FScale(way, 110)), 1, rlColorFromHSV(i * 10.0f, 0.8f, 0.8f));
        }
        rlDrawText(NULL, "rlDrawLine and rlDrawLineStrip", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
