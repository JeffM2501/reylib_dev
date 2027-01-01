// box_collisions.c : A player that touches boxes and balls

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - box collisions", RLWF_RESIZABLE))
        return 1;

    RLPoint3F player = (RLPoint3F){ 0, 1, 2 };
    const RLVector3F size = { 1, 2, 1 };
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 10, 10 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        float distance = 4 * rlGetFrameTime();
        player.X += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * distance;
        player.Z += (rlIsPhysicalKeyDown(RLPK_DOWN) - rlIsPhysicalKeyDown(RLPK_UP)) * distance;

        RLVector3F half = rlVector3FScale(size, 0.5f);
        RLBoundingBox playerBox = { rlVector3FSubtract(player, half), rlVector3FAdd(player, half) };
        RLBoundingBox box = { { -5, 0, -1 }, { -3, 2, 1 } };
        RLPoint3F ball = { 4, 1, 0 };
        bool hitsBox = rlCheckCollisionBoxes(playerBox, box), hitsBall = rlCheckCollisionSphereBox(ball, 1.5f, playerBox);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);
        rlDrawCube((RLPoint3F){ -4, 1, 0 }, (RLVector3F){ 2, 2, 2 }, GRAY);
        rlDrawCubeOutline((RLPoint3F){ -4, 1, 0 }, (RLVector3F){ 2, 2, 2 }, 2, hitsBox ? RED : DARKGRAY);
        rlDrawSphere(ball, 1.5f, GRAY);
        rlDrawSphereOutline(ball, 1.5f, 12, 16, 1, hitsBall ? RED : DARKGRAY);
        rlDrawCube(player, size, hitsBox || hitsBall ? RED : LIME);
        rlDrawBoundingBox(playerBox, 2, DARKGREEN);
        rlEndCamera3D();
        rlDrawText(NULL, "Arrow keys: move the green box into the others", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
