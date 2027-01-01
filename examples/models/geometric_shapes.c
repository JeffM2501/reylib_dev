// geometric_shapes.c : All shapes that can be drawn without a mesh

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - geometric shapes", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 9, 13 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(14, 1, LIGHTGRAY);

        rlDrawCube((RLPoint3F){ -5, 1, -3 }, (RLVector3F){ 2, 2, 2 }, RED);
        rlDrawCubeOutline((RLPoint3F){ -5, 1, -3 }, (RLVector3F){ 2, 2, 2 }, 2, MAROON);
        rlDrawCubeOutline((RLPoint3F){ -5, 1, 3 }, (RLVector3F){ 2, 2, 2 }, 2, MAROON);

        rlDrawSphere((RLPoint3F){ -1.5f, 1, -3 }, 1, LIME);
        rlDrawSphereOutline((RLPoint3F){ -1.5f, 1, 3 }, 1, 10, 16, 1, DARKGREEN);

        rlDrawCylinder((RLPoint3F){ 1.8f, 0, -3 }, (RLPoint3F){ 1.8f, 2, -3 }, 1, 0.5f, SKYBLUE);
        rlDrawCylinderOutline((RLPoint3F){ 1.8f, 0, 3 }, (RLPoint3F){ 1.8f, 2, 3 }, 1, 0, 16, 1, DARKBLUE);

        rlDrawCapsule((RLPoint3F){ 5, 0.6f, -3 }, (RLPoint3F){ 5, 1.8f, -3 }, 0.6f, VIOLET);
        rlDrawCapsuleOutline((RLPoint3F){ 4.6f, 0.6f, 3 }, (RLPoint3F){ 5.6f, 1.6f, 3 }, 0.6f, 5, 12, 1, DARKPURPLE);

        rlDrawPlane((RLPoint3F){ -3, 0.02f, 0 }, (RLVector2F){ 2, 1.5f }, ORANGE);
        rlDrawCircle3D((RLPoint3F){ 0, 0.02f, 0 }, 0.8f, (RLVector3F){ 0, 1, 0 }, GOLD);
        rlDrawCircleOutline3D((RLPoint3F){ 0, 1, 0 }, 0.8f, (RLVector3F){ 0, 0, 1 }, 3, GOLD);
        rlDrawTriangle3D((RLPoint3F){ 2.2f, 0, 0 }, (RLPoint3F){ 3.8f, 0, 0 }, (RLPoint3F){ 3, 1.6f, 0 }, PINK);
        rlDrawLine3D((RLPoint3F){ 5, 0, 0 }, (RLPoint3F){ 6, 2, 0 }, 3, BLACK);
        rlDrawPoint3D((RLPoint3F){ 6, 2, 0 }, 12, RED);
        rlEndCamera3D();
        rlDrawText(NULL, "3d shapes, drag to turn", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
