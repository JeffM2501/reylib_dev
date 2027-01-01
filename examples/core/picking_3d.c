// picking_3d.c : Select things in the 3d world with the mouse

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - picking 3d", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 10, 9, 10 };
    const RLVector3F size = { 1.6f, 1.6f, 1.6f };
    int selected = -1;
    RLRay ray = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_RIGHT))
            rlOrbitCamera3D(&camera, rlGetMouseDelta().X * 0.3f, -rlGetMouseDelta().Y * 0.3f, 1);

        int hovered = -1;
        float nearest = 1e9f;
        RLRay mouse = rlGetScreenToWorldRay(rlGetMousePosition(), &camera);
        for (int i = 0; i < 9; i++)
        {
            RLPoint3F center = { (i % 3 - 1) * 3.0f, 0.8f, (i / 3 - 1) * 3.0f };
            RLBoundingBox box = { rlVector3FSubtract(center, rlVector3FScale(size, 0.5f)), rlVector3FAdd(center, rlVector3FScale(size, 0.5f)) };
            RLRayCollision hit = rlGetRayCollisionBox(mouse, box);
            if (hit.Hit && hit.Distance < nearest)
            {
                nearest = hit.Distance;
                hovered = i;
            }
        }
        if (rlIsMouseButtonPressed(RLMB_LEFT))
        {
            selected = hovered;
            ray = mouse;
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);
        for (int i = 0; i < 9; i++)
        {
            RLPoint3F center = { (i % 3 - 1) * 3.0f, 0.8f, (i / 3 - 1) * 3.0f };
            rlDrawCube(center, size, i == selected ? RED : i == hovered ? ORANGE : GRAY);
            rlDrawCubeOutline(center, size, i == selected ? 4.0f : 1.0f, i == selected ? GOLD : DARKGRAY);
        }
        rlDrawRay(ray, 2, MAROON);
        rlEndCamera3D();

        rlDrawText(NULL, "Click a box to select it, drag with the right button to turn", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        if (selected >= 0)
            rlDrawText(NULL, exText("Box %d is selected", selected + 1), (RLPoint2F){ 20, 50 }, 20, RED);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
