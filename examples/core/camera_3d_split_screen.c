// camera_3d_split_screen.c : Two players in the same 3d world

#include "examples.h"

static void DrawWorld(const RLCamera3D* cameras, int viewer)
{
    rlDrawPlane((RLPoint3F){ 0, 0, 0 }, (RLVector2F){ 50, 50 }, BEIGE);
    for (int x = -4; x <= 4; x++)
    {
        for (int z = -4; z <= 4; z++)
        {
            rlDrawCylinder((RLPoint3F){ x * 5.0f, 0, z * 5.0f }, (RLPoint3F){ x * 5.0f, 1, z * 5.0f }, 0.25f, 0.2f, BROWN);
            rlDrawSphere((RLPoint3F){ x * 5.0f, 1.6f, z * 5.0f }, 0.9f, LIME);
        }
    }

    // Everybody sees the other one
    RLPoint3F other = cameras[1 - viewer].Position;
    rlDrawCapsule((RLPoint3F){ other.X, 0.5f, other.Z }, (RLPoint3F){ other.X, 1.3f, other.Z }, 0.5f, viewer == 0 ? BLUE : RED);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 3d split screen", RLWF_NONE))
        return 1;

    RLCamera3D cameras[2] = { 0 };
    cameras[0].Position = (RLPoint3F){ 0, 1.5f, 8 };
    cameras[0].Target = (RLPoint3F){ 0, 1.5f, 0 };
    cameras[1].Position = (RLPoint3F){ -8, 1.5f, 2.5f };
    cameras[1].Target = (RLPoint3F){ 0, 1.5f, 2.5f };
    RLRenderTarget views[2];
    for (int i = 0; i < 2; i++)
        views[i] = rlCreateRenderTarget(480, 540);

    while (!rlWantExit())
    {
        rlBeginFrame();

        float distance = 6 * rlGetFrameTime(), angle = 90 * rlGetFrameTime();
        rlMoveCamera3D(&cameras[0], (RLVector3F){ 0, 0, (rlIsPhysicalKeyDown(RLPK_W) - rlIsPhysicalKeyDown(RLPK_S)) * distance }, true);
        rlTurnCamera3D(&cameras[0], (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * angle, 0);
        rlMoveCamera3D(&cameras[1], (RLVector3F){ 0, 0, (rlIsPhysicalKeyDown(RLPK_UP) - rlIsPhysicalKeyDown(RLPK_DOWN)) * distance }, true);
        rlTurnCamera3D(&cameras[1], (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * angle, 0);

        for (int i = 0; i < 2; i++)
        {
            rlBeginRenderTarget(views[i]);
            rlClearBackground(SKYBLUE);
            rlBeginCamera3D(&cameras[i]);
            DrawWorld(cameras, i);
            rlEndCamera3D();
            rlDrawRectangle((RLRectangle2F){ 0, 0, 480, 40 }, rlColorAlpha(RAYWHITE, 0.7f));
            rlDrawText(NULL, i == 0 ? "Player 1: WASD" : "Player 2: arrow keys", (RLPoint2F){ 10, 10 }, 20, i == 0 ? MAROON : DARKBLUE);
            rlEndRenderTarget();
        }

        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(views[0].Texture, (RLPoint2F){ 0, 0 }, WHITE);
        rlDrawTextureAtPosition(views[1].Texture, (RLPoint2F){ 480, 0 }, WHITE);
        rlDrawRectangle((RLRectangle2F){ 478, 0, 4, 540 }, BLACK);

        rlEndFrame();
    }

    rlDestroyRenderTarget(views[0]);
    rlDestroyRenderTarget(views[1]);
    rlShutdown();
    return 0;
}
