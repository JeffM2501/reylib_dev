// easing_curves.c : Compares the curves, for movements that do not look stiff

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - easing curves", RLWF_RESIZABLE))
        return 1;

    float seconds = 1.5f;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float amount = rlClamp(fmodf((float)rlGetTime(), seconds + 0.7f) / seconds, 0, 1);

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < EXE_MAX; i++)
        {
            RLRectangle2F place = { 30 + i % 4 * 230.0f, 70 + i / 4 * 235.0f, 150, 150 };
            RLColor color = rlColorFromHSV(i * 45.0f, 0.7f, 0.8f);
            rlDrawRectangle(place, WHITE);
            rlDrawRectangleOutline(place, 1, LIGHTGRAY);

            RLPoint2F curve[61];
            for (int j = 0; j <= 60; j++)
                curve[j] = (RLPoint2F){ place.X + place.Width * j / 60, place.Y + place.Height * (1 - exEase((ExEasing)i, j / 60.0f)) };
            rlDrawLineStrip(curve, 61, false, 2, color);

            float value = exEase((ExEasing)i, amount);
            rlDrawCircle((RLPoint2F){ place.X + place.Width * amount, place.Y + place.Height * (1 - value) }, 6, color);
            rlDrawCircle((RLPoint2F){ place.X + place.Width + 30, place.Y + place.Height * (1 - value) }, 12, color);
            rlDrawText(NULL, exGetEasingName((ExEasing)i), (RLPoint2F){ place.X, place.Y + 160 }, 10, DARKGRAY);
        }
        seconds = exSlider((RLRectangle2F){ 30, 15, 200, 24 }, "Seconds", seconds, 0.3f, 5);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
