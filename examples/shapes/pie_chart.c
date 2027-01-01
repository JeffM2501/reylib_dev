// pie_chart.c : A chart with slices that can be changed

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - pie chart", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "Apples", "Pears", "Plums", "Cherries", "Grapes" };
    const RLColor colors[] = { RED, LIME, VIOLET, MAROON, GOLD };
    float values[] = { 30, 22, 14, 25, 9 };
    bool isRing = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float sum = 0;
        for (int i = 0; i < 5; i++)
            sum += values[i];

        const RLPoint2F center = { 320, 280 };
        RLVector2F mouse = rlVector2FSubtract(rlGetMousePosition(), center);
        float mouseAngle = fmodf(atan2f(mouse.Y, mouse.X) * RL_RAD2DEG + 450, 360);

        rlClearBackground(RAYWHITE);
        float angle = 0;
        for (int i = 0; i < 5; i++)
        {
            float size = values[i] / sum * 360;
            bool isHovered = rlVector2FLength(mouse) < 200 && mouseAngle >= angle && mouseAngle < angle + size;
            float radius = isHovered ? 215.0f : 200.0f;
            if (isRing)
                rlDrawRing(center, 100, radius, angle - 90, angle + size - 90, colors[i]);
            else
                rlDrawCircleSector(center, radius, angle - 90, angle + size - 90, colors[i]);

            RLPoint2F label = rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 150, 0 }, (angle + size / 2 - 90) * RL_DEG2RAD));
            if (size > 15)
                exDrawTextCentered(exText("%.0f%%", values[i] / sum * 100), label.X, label.Y - 10, 20, WHITE);
            angle += size;

            rlDrawRectangle((RLRectangle2F){ 640, 60 + i * 40.0f, 26, 26 }, colors[i]);
            values[i] = exSlider((RLRectangle2F){ 680, 60 + i * 40.0f, 240, 26 }, names[i], values[i], 1, 60);
        }
        isRing = exCheckBox((RLPoint2F){ 680, 280 }, "With a hole", isRing);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
