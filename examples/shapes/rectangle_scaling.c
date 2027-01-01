// rectangle_scaling.c : Pull the corner of a rectangle

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - rectangle scaling", RLWF_RESIZABLE))
        return 1;

    RLRectangle2F box = (RLRectangle2F){ 100, 100, 300, 150 };
    bool isPulling = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition(), corner = (RLPoint2F){ box.X + box.Width, box.Y + box.Height };
        bool isOnCorner = rlCheckCollisionPointRectangle(mouse, (RLRectangle2F){ corner.X - 24, corner.Y - 24, 30, 30 });
        if (isOnCorner && rlIsMouseButtonPressed(RLMB_LEFT))
            isPulling = true;
        if (!rlIsMouseButtonDown(RLMB_LEFT))
            isPulling = false;
        if (isPulling)
        {
            box.Width = fmaxf(mouse.X - box.X, 40);
            box.Height = fmaxf(mouse.Y - box.Y, 40);
            corner = (RLPoint2F){ box.X + box.Width, box.Y + box.Height };
        }
        rlSetMouseCursor(isOnCorner || isPulling ? RLMC_RESIZE_NWSE : RLMC_DEFAULT);

        rlClearBackground(RAYWHITE);
        rlDrawRectangle(box, rlColorAlpha(GREEN, 0.5f));
        if (isOnCorner || isPulling)
            rlDrawRectangleOutline(box, 2, RED);
        rlDrawTriangle((RLPoint2F){ corner.X - 24, corner.Y }, corner, (RLPoint2F){ corner.X, corner.Y - 24 }, isOnCorner || isPulling ? RED : LIME);
        rlDrawText(NULL, "Pull the lower right corner", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
