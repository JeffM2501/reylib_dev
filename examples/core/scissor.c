// scissor.c : Draws only inside of a rectangle

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - scissor", RLWF_RESIZABLE))
        return 1;

    bool isOn = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_S))
            isOn = !isOn;
        RLRectangle2F area = { rlGetMousePosition().X - 150, rlGetMousePosition().Y - 100, 300, 200 };

        rlClearBackground(RAYWHITE);
        if (isOn)
            rlBeginScissor(area);
        rlDrawRectangleGradient((RLRectangle2F){ 0, 0, rlGetWindowSize().X, rlGetWindowSize().Y }, RED, GOLD, LIME, BLUE);
        exDrawTextCentered("Move the mouse to find this text!", 480, 250, 30, WHITE);
        if (isOn)
            rlEndScissor();

        rlDrawRectangleOutline(area, 2, BLACK);
        rlDrawText(NULL, "Press S to turn it on and off", (RLPoint2F){ 20, 20 }, 20, BLACK);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
