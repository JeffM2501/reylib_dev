// camera_2d_mouse_zoom.c : Zoom to the place under the mouse, and drag the world

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 2d mouse zoom", RLWF_RESIZABLE))
        return 1;

    RLCamera2D camera = RLCamera2DIdentity;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_LEFT))
            camera.Target = rlVector2FSubtract(camera.Target, rlVector2FScale(rlGetMouseDelta(), 1 / camera.Zoom));

        float wheel = rlGetMouseWheelMove().Y;
        if (wheel != 0)
        {
            // What is under the mouse now has to be there afterwards too
            camera.Target = rlGetScreenToWorld2D(rlGetMousePosition(), camera);
            camera.Offset = rlGetMousePosition();
            camera.Zoom = rlClamp(camera.Zoom * powf(1.2f, wheel), 0.1f, 50);
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera2D(camera);
        for (int i = -20; i <= 20; i++)
        {
            rlDrawLine((RLPoint2F){ i * 50.0f, -1000 }, (RLPoint2F){ i * 50.0f, 1000 }, 1 / camera.Zoom, i == 0 ? RED : LIGHTGRAY);
            rlDrawLine((RLPoint2F){ -1000, i * 50.0f }, (RLPoint2F){ 1000, i * 50.0f }, 1 / camera.Zoom, i == 0 ? RED : LIGHTGRAY);
        }
        rlDrawCircle((RLPoint2F){ 480, 270 }, 50, MAROON);
        for (int i = 0; i < 8; i++)
            rlDrawCircle(rlVector2FAdd((RLPoint2F){ 480, 270 }, rlVector2FRotate((RLPoint2F){ 100, 0 }, i * RL_PI / 4)), 3.0f + i, DARKBLUE);
        rlEndCamera2D();

        RLPoint2F world = rlGetScreenToWorld2D(rlGetMousePosition(), camera);
        rlDrawCircle(rlGetMousePosition(), 4, DARKGRAY);
        rlDrawText(NULL, exText("%.0f, %.0f", world.X, world.Y), (RLPoint2F){ rlGetMousePosition().X + 10, rlGetMousePosition().Y - 20 }, 20, BLACK);
        rlDrawText(NULL, "Drag with the left button, zoom with the wheel", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
