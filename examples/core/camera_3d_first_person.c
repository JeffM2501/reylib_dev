// camera_3d_first_person.c : Walk through a field of columns, with several kinds of cameras

#include "examples.h"

#define COLUMNS 20

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 3d first person", RLWF_RESIZABLE))
        return 1;

    RLPoint3F positions[COLUMNS];
    float heights[COLUMNS];
    RLColor colors[COLUMNS];
    for (int i = 0; i < COLUMNS; i++)
    {
        heights[i] = exRandomFloat(1, 12);
        positions[i] = (RLPoint3F){ exRandomFloat(-15, 15), heights[i] / 2, exRandomFloat(-15, 15) };
        colors[i] = rlColorFromHSV((float)(i * 360 / COLUMNS), 0.6f, 0.7f);
    }

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 2, 10 };
    camera.Target = (RLPoint3F){ 0, 2, 0 };
    camera.FieldOfView = 60;
    bool canFly = false, isLocked = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonPressed(RLMB_LEFT) || rlIsPhysicalKeyPressed(RLPK_TAB))
        {
            isLocked = !isLocked;
            if (isLocked)
                rlLockCursor();
            else
                rlUnlockCursor();
        }
        if (rlIsPhysicalKeyPressed(RLPK_F))
            canFly = !canFly;
        if (rlIsPhysicalKeyPressed(RLPK_P))
            camera.Projection = camera.Projection == RLCP_PERSPECTIVE ? RLCP_ORTHOGRAPHIC : RLCP_PERSPECTIVE;
        camera.FieldOfView = camera.Projection == RLCP_PERSPECTIVE ? 60.0f : 20.0f;

        float distance = (rlIsPhysicalKeyDown(RLPK_LSHIFT) ? 12 : 5) * rlGetFrameTime();
        RLVector3F move = { 0 };
        move.X = (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * distance;
        move.Z = (rlIsPhysicalKeyDown(RLPK_W) - rlIsPhysicalKeyDown(RLPK_S)) * distance;
        rlMoveCamera3D(&camera, move, !canFly);
        if (isLocked)
            rlTurnCamera3D(&camera, rlGetMouseDelta().X * 0.15f, -rlGetMouseDelta().Y * 0.15f);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawPlane((RLPoint3F){ 0, 0, 0 }, (RLVector2F){ 32, 32 }, LIGHTGRAY);
        rlDrawCube((RLPoint3F){ -16, 2.5f, 0 }, (RLVector3F){ 1, 5, 32 }, BLUE);
        rlDrawCube((RLPoint3F){ 16, 2.5f, 0 }, (RLVector3F){ 1, 5, 32 }, LIME);
        rlDrawCube((RLPoint3F){ 0, 2.5f, -16 }, (RLVector3F){ 32, 5, 1 }, GOLD);
        for (int i = 0; i < COLUMNS; i++)
        {
            rlDrawCube(positions[i], (RLVector3F){ 2, heights[i], 2 }, colors[i]);
            rlDrawCubeOutline(positions[i], (RLVector3F){ 2, heights[i], 2 }, 2, MAROON);
        }
        rlEndCamera3D();

        rlDrawRectangle((RLRectangle2F){ 10, 10, 330, 85 }, rlColorAlpha(SKYBLUE, 0.6f));
        rlDrawText(NULL, isLocked ? "Click to free the mouse" : "Click to look around", (RLPoint2F){ 20, 20 }, 10, BLACK);
        rlDrawText(NULL, "WASD: move, Shift: run", (RLPoint2F){ 20, 38 }, 10, BLACK);
        rlDrawText(NULL, exText("F: %s", canFly ? "flying" : "walking"), (RLPoint2F){ 20, 56 }, 10, BLACK);
        rlDrawText(NULL, exText("P: %s", camera.Projection == RLCP_PERSPECTIVE ? "perspective" : "orthographic"), (RLPoint2F){ 20, 74 }, 10, BLACK);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
