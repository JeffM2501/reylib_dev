// input_mouse_wheel.c : Move a box with the wheel

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input mouse wheel", RLWF_RESIZABLE))
        return 1;

    float y = 230;

    while (!rlWantExit())
    {
        rlBeginFrame();

        y = rlClamp(y - rlGetMouseWheelMove().Y * 30, 0, 460);

        rlClearBackground(RAYWHITE);
        rlDrawRectangleRounded((RLRectangle2F){ 440, y, 80, 80 }, 10, MAROON);
        rlDrawText(NULL, "Turn the mouse wheel to move the box", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Y: %.0f", y), (RLPoint2F){ 20, 50 }, 20, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
