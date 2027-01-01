// high_dpi.c : Sharp on screens with a scale of more than 100%

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - high dpi", RLWF_RESIZABLE | RLWF_HIGHDPI))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLVector2F size = rlGetWindowSize(), pixels = rlGetWindowPixelSize();

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, exText("Size for drawing: %.0f x %.0f", size.X, size.Y), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Size in pixels: %.0f x %.0f", pixels.X, pixels.Y), (RLPoint2F){ 20, 50 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Scale that the user wants: %.0f%%", rlGetWindowScale() * 100), (RLPoint2F){ 20, 80 }, 20, DARKGRAY);

        // The same length in both, so the lower one has more marks on a sharp screen
        float density = pixels.X / size.X;
        for (int i = 0; i <= 90; i++)
            rlDrawRectangle((RLRectangle2F){ 30 + i * 10.0f, 200, 1, i % 10 == 0 ? 30.0f : 15.0f }, BLUE);
        rlDrawText(NULL, "Every 10 units", (RLPoint2F){ 30, 180 }, 10, BLUE);
        for (int i = 0; i <= 90 * density; i++)
            rlDrawRectangle((RLRectangle2F){ 30 + i * 10.0f / density, 280, 1 / density, i % 10 == 0 ? 30.0f : 15.0f }, RED);
        rlDrawText(NULL, "Every 10 pixels", (RLPoint2F){ 30, 260 }, 10, RED);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
