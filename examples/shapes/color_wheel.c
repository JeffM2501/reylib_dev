// color_wheel.c : Choose a color from a wheel

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - color wheel", RLWF_RESIZABLE))
        return 1;

    RLPoint2F picked = (RLPoint2F){ 60, -40 };
    float value = 1;
    const RLPoint2F center = { 300, 290 };
    const float radius = 200;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_LEFT) && rlCheckCollisionPointCircle(rlGetMousePosition(), center, radius + 20))
            picked = rlVector2FClampLength(rlVector2FSubtract(rlGetMousePosition(), center), 0, radius);

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 90; i++)
        {
            float start = i * 4 * RL_DEG2RAD, end = (i + 1) * 4 * RL_DEG2RAD;
            rlDrawTriangleGradient(center, rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ radius, 0 }, start)), rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ radius, 0 }, end)),
                rlColorFromHSV(0, 0, value), rlColorFromHSV(i * 4.0f, 1, value), rlColorFromHSV(i * 4 + 4.0f, 1, value));
        }

        float hue = fmodf(atan2f(picked.Y, picked.X) * RL_RAD2DEG + 360, 360);
        RLColor color = rlColorFromHSV(hue, rlVector2FLength(picked) / radius, value);
        rlDrawCircle(rlVector2FAdd(center, picked), 12, color);
        rlDrawCircleOutline(rlVector2FAdd(center, picked), 12, 3, value > 0.5f ? BLACK : WHITE);

        rlDrawRectangleRounded((RLRectangle2F){ 600, 90, 280, 160 }, 12, color);
        value = exSlider((RLRectangle2F){ 600, 270, 280, 26 }, "Value", value, 0, 1);
        rlDrawText(NULL, exText("Hue: %.0f", hue), (RLPoint2F){ 600, 320 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Red, green, blue: %d, %d, %d", color.R, color.G, color.B), (RLPoint2F){ 600, 350 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("#%06X", rlColorToInt(color) >> 8), (RLPoint2F){ 600, 380 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
