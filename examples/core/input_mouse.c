// input_mouse.c : The position and the buttons of the mouse

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input mouse", RLWF_RESIZABLE))
        return 1;

    RLColor color = DARKBLUE;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonPressed(RLMB_LEFT)) color = MAROON;
        if (rlIsMouseButtonPressed(RLMB_MIDDLE)) color = LIME;
        if (rlIsMouseButtonPressed(RLMB_RIGHT)) color = DARKBLUE;
        if (rlIsMouseButtonPressed(RLMB_BACK)) color = PURPLE;
        if (rlIsMouseButtonPressed(RLMB_FORWARD)) color = ORANGE;

        if (rlIsPhysicalKeyPressed(RLPK_H))
        {
            if (rlIsCursorHidden())
                rlShowCursor();
            else
                rlHideCursor();
        }

        RLPoint2F mouse = rlGetMousePosition();
        rlClearBackground(RAYWHITE);
        rlDrawCircle(mouse, 40, color);
        rlDrawText(NULL, "Every mouse button has its own color", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Position: %.0f, %.0f", mouse.X, mouse.Y), (RLPoint2F){ 20, 50 }, 10, GRAY);
        rlDrawText(NULL, "Press H to hide or show the cursor", (RLPoint2F){ 20, 65 }, 10, rlIsCursorHidden() ? RED : GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
