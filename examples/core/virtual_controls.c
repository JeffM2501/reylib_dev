// virtual_controls.c : Buttons on the screen that move the player

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - virtual controls", RLWF_RESIZABLE))
        return 1;

    const RLPoint2F center = { 130, 410 };
    const RLVector2F directions[] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    RLPoint2F player = (RLPoint2F){ 480, 270 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Hold the buttons with the mouse, or a finger", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        for (int i = 0; i < 4; i++)
        {
            RLPoint2F button = rlVector2FAdd(center, rlVector2FScale(directions[i], 55));
            bool isDown = rlIsMouseButtonDown(RLMB_LEFT) && rlCheckCollisionPointCircle(rlGetMousePosition(), button, 30);
            if (isDown)
                player = rlVector2FAdd(player, rlVector2FScale(directions[i], 200 * rlGetFrameTime()));
            rlDrawCircle(button, 30, isDown ? GRAY : LIGHTGRAY);
            rlDrawPolygon(button, 3, 14, i * 90.0f - 90, isDown ? WHITE : DARKGRAY);
        }
        rlDrawCircle(player, 30, MAROON);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
