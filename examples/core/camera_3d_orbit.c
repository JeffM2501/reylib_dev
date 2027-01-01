// camera_3d_orbit.c : Look at something from all sides

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 3d orbit", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 8, 6, 8 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        // This is all in examples.h: it only calls rlOrbitCamera3D with the movement of the mouse
        exOrbitCamera(&camera);

        // Press Z to look at the middle again
        if (rlIsPhysicalKeyPressed(RLPK_Z))
            camera.Target = (RLPoint3F){ 0, 1, 0 };

        // Shift and the mouse move everything sideways
        if (rlIsPhysicalKeyDown(RLPK_LSHIFT))
            rlMoveCamera3D(&camera, (RLVector3F){ -rlGetMouseDelta().X * 0.01f, rlGetMouseDelta().Y * 0.01f, 0 }, false);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlDrawCube((RLPoint3F){ 0, 1, 0 }, (RLVector3F){ 2, 2, 2 }, RED);
        rlDrawCubeOutline((RLPoint3F){ 0, 1, 0 }, (RLVector3F){ 2, 2, 2 }, 2, MAROON);
        rlDrawSphere((RLPoint3F){ 3, 0.6f, 0 }, 0.6f, BLUE);
        rlDrawCylinder((RLPoint3F){ -3, 0, 0 }, (RLPoint3F){ -3, 2, 0 }, 0.7f, 0, GOLD);
        rlEndCamera3D();

        rlDrawText(NULL, "Drag to turn, wheel to zoom, Shift to move, Z to go back to the middle", (RLPoint2F){ 20, 20 }, 10, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
