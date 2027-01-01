// camera_2d_split_screen.c : Two players, each with half of the window

#include "examples.h"

#define CELL 60

static void DrawWorld(const RLPoint2F* players)
{
    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 30; x++)
        {
            RLRectangle2F cell = { x * (float)CELL, y * (float)CELL, CELL - 1, CELL - 1 };
            rlDrawRectangle(cell, (x + y) % 2 ? RAYWHITE : LIGHTGRAY);
            rlDrawText(NULL, exText("%d,%d", x, y), (RLPoint2F){ cell.X + 8, cell.Y + 8 }, 10, GRAY);
        }
    }
    rlDrawRectangleRounded((RLRectangle2F){ players[0].X - 15, players[0].Y - 15, 30, 30 }, 6, RED);
    rlDrawRectangleRounded((RLRectangle2F){ players[1].X - 15, players[1].Y - 15, 30, 30 }, 6, BLUE);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 2d split screen", RLWF_NONE))
        return 1;

    RLPoint2F players[2] = { { 300, 300 }, { 500, 400 } };
    RLRenderTarget views[2];
    for (int i = 0; i < 2; i++)
        views[i] = rlCreateRenderTarget(480, 540);

    while (!rlWantExit())
    {
        rlBeginFrame();

        float distance = 250 * rlGetFrameTime();
        players[0].X += (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * distance;
        players[0].Y += (rlIsPhysicalKeyDown(RLPK_S) - rlIsPhysicalKeyDown(RLPK_W)) * distance;
        players[1].X += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * distance;
        players[1].Y += (rlIsPhysicalKeyDown(RLPK_DOWN) - rlIsPhysicalKeyDown(RLPK_UP)) * distance;

        for (int i = 0; i < 2; i++)
        {
            RLCamera2D camera = RLCamera2DIdentity;
            camera.Target = players[i];
            camera.Offset = (RLPoint2F){ 240, 270 };

            rlBeginRenderTarget(views[i]);
            rlClearBackground(DARKGRAY);
            rlBeginCamera2D(camera);
            DrawWorld(players);
            rlEndCamera2D();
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
