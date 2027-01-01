// camera_3d_fixed.c : A cube, a grid and a camera that does not move

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 3d fixed", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 8, 10 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlDrawCube((RLPoint3F){ 0, 1, 0 }, (RLVector3F){ 2, 2, 2 }, RED);
        rlDrawCubeOutline((RLPoint3F){ 0, 1, 0 }, (RLVector3F){ 2, 2, 2 }, 2, MAROON);
        rlEndCamera3D();

        rlDrawText(NULL, "Welcome to the third dimension!", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
