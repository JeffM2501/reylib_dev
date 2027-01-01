// collision_area.c : Where two boxes overlap

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - collision area", RLWF_RESIZABLE))
        return 1;

    RLRectangle2F moving = (RLRectangle2F){ 0, 220, 200, 120 };
    float speed = 250;
    bool isPaused = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isPaused = !isPaused;
        if (!isPaused)
            moving.X += speed * rlGetFrameTime();
        if ((moving.X < 0 && speed < 0) || (moving.X > 760 && speed > 0))
            speed = -speed;

        RLRectangle2F mouse = { rlGetMousePosition().X - 40, rlGetMousePosition().Y - 40, 80, 80 };
        bool isHit = rlCheckCollisionRectangles(moving, mouse);
        RLRectangle2F overlap = rlGetCollisionRectangle(moving, mouse);

        rlClearBackground(RAYWHITE);
        rlDrawRectangle((RLRectangle2F){ 0, 0, 960, 50 }, isHit ? RED : BLACK);
        rlDrawRectangle(moving, GOLD);
        rlDrawRectangle(mouse, BLUE);
        rlDrawRectangle(overlap, LIME);
        if (isHit)
            exDrawTextCentered(exText("They overlap by %.0f pixels", overlap.Width * overlap.Height), 480, 15, 20, WHITE);
        rlDrawText(NULL, "Move the blue box with the mouse. Space stops the other one.", (RLPoint2F){ 20, 500 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
