// sine_and_cosine.c : What an angle has to do with waves

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - sine and cosine", RLWF_RESIZABLE))
        return 1;

    float angle = 50;
    bool isMoving = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (isMoving)
            angle = fmodf(angle + 30 * rlGetFrameTime(), 360);
        const RLPoint2F center = { 200, 290 };
        const float radius = 120;
        float a = angle * RL_DEG2RAD;
        RLPoint2F point = (RLPoint2F){ center.X + cosf(a) * radius, center.Y - sinf(a) * radius };

        rlClearBackground(RAYWHITE);
        rlDrawCircleOutline(center, radius, 2, GRAY);
        rlDrawLine((RLPoint2F){ center.X - 150, center.Y }, (RLPoint2F){ center.X + 150, center.Y }, 1, LIGHTGRAY);
        rlDrawLine((RLPoint2F){ center.X, center.Y - 150 }, (RLPoint2F){ center.X, center.Y + 150 }, 1, LIGHTGRAY);
        rlDrawCircleSector(center, 30, -angle, 0, rlColorAlpha(ORANGE, 0.5f));
        rlDrawLine(center, point, 3, BLACK);
        rlDrawLine(center, (RLPoint2F){ point.X, center.Y }, 4, BLUE);
        rlDrawLine((RLPoint2F){ point.X, center.Y }, point, 4, RED);
        rlDrawCircle(point, 8, BLACK);

        // The same values over the whole turn
        RLPoint2F sine[91], cosine[91];
        for (int i = 0; i <= 90; i++)
        {
            sine[i] = (RLPoint2F){ 420 + i * 5.5f, center.Y - sinf(i * 4 * RL_DEG2RAD) * radius };
            cosine[i] = (RLPoint2F){ 420 + i * 5.5f, center.Y - cosf(i * 4 * RL_DEG2RAD) * radius };
        }
        rlDrawLine((RLPoint2F){ 420, center.Y }, (RLPoint2F){ 915, center.Y }, 1, LIGHTGRAY);
        rlDrawLineStrip(sine, 91, false, 3, RED);
        rlDrawLineStrip(cosine, 91, false, 3, BLUE);
        float x = 420 + angle / 4 * 5.5f;
        rlDrawLineDashed(point, (RLPoint2F){ x, point.Y }, 1, 6, 4, GRAY);
        rlDrawCircle((RLPoint2F){ x, point.Y }, 7, RED);
        rlDrawCircle((RLPoint2F){ x, center.Y - cosf(a) * radius }, 7, BLUE);

        rlDrawText(NULL, exText("Sine: %.2f", sinf(a)), (RLPoint2F){ 420, 60 }, 20, RED);
        rlDrawText(NULL, exText("Cosine: %.2f", cosf(a)), (RLPoint2F){ 620, 60 }, 20, BLUE);
        float wanted = exSlider((RLRectangle2F){ 20, 20, 240, 26 }, "Angle", angle, 0, 359.9f);
        isMoving = exCheckBox((RLPoint2F){ 20, 56 }, "Move", isMoving) && wanted == angle;
        angle = wanted;

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
