// world_to_screen.c : A label in the window that stays above something in the 3d world

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - world to screen", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 8, 6, 8 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float angle = (float)rlGetTime();
        RLPoint3F enemy = (RLPoint3F){ cosf(angle) * 3, 1, sinf(angle) * 3 };

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlDrawCube(enemy, (RLVector3F){ 1.5f, 2, 1.5f }, RED);
        rlDrawCubeOutline(enemy, (RLVector3F){ 1.5f, 2, 1.5f }, 2, MAROON);
        rlEndCamera3D();

        // Z says if it is in front of the camera
        RLVector3F place = rlGetWorldToScreen3D((RLPoint3F){ enemy.X, enemy.Y + 1.6f, enemy.Z }, &camera);
        if (place.Z > 0)
        {
            exDrawTextCentered("Enemy: 70 / 100", place.X, place.Y - 22, 20, BLACK);
            rlDrawRectangle((RLRectangle2F){ place.X - 50, place.Y, 100, 8 }, LIGHTGRAY);
            rlDrawRectangle((RLRectangle2F){ place.X - 50, place.Y, 70, 8 }, LIME);
        }
        rlDrawText(NULL, "The text always has the same size", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
