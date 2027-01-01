// camera_2d.c : A camera that follows a player through a city

#include "examples.h"

#define BUILDINGS 100

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - camera 2d", RLWF_RESIZABLE))
        return 1;

    RLRectangle2F buildings[BUILDINGS];
    RLColor colors[BUILDINGS];
    float x = -6000;
    for (int i = 0; i < BUILDINGS; i++)
    {
        float width = (float)exRandom(50, 200), height = (float)exRandom(100, 500);
        buildings[i] = (RLRectangle2F){ x, 400 - height, width, height };
        colors[i] = rlColorFromHSV((float)exRandom(0, 360), 0.2f, 0.9f);
        x += width;
    }

    RLPoint2F player = (RLPoint2F){ 0, 360 };
    RLCamera2D camera = RLCamera2DIdentity;

    while (!rlWantExit())
    {
        rlBeginFrame();

        player.X += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 400 * rlGetFrameTime();

        camera.Target = player;
        camera.Offset = rlVector2FScale(rlGetWindowSize(), 0.5f);
        camera.Rotation = rlClamp(camera.Rotation + (rlIsPhysicalKeyDown(RLPK_E) - rlIsPhysicalKeyDown(RLPK_Q)) * 60 * rlGetFrameTime(), -40, 40);
        camera.Zoom = rlClamp(camera.Zoom * powf(1.1f, rlGetMouseWheelMove().Y), 0.1f, 3);
        if (rlIsPhysicalKeyPressed(RLPK_R))
        {
            camera.Zoom = 1;
            camera.Rotation = 0;
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera2D(camera);
        rlDrawRectangle((RLRectangle2F){ -7000, 400, 20000, 8000 }, DARKGRAY);
        for (int i = 0; i < BUILDINGS; i++)
            rlDrawRectangle(buildings[i], colors[i]);
        rlDrawRectangle((RLRectangle2F){ player.X - 20, player.Y - 40, 40, 80 }, RED);
        rlEndCamera2D();

        // Without the camera, so this stays where it is
        rlDrawRectangle((RLRectangle2F){ 10, 10, 270, 85 }, rlColorAlpha(SKYBLUE, 0.6f));
        rlDrawText(NULL, "Left and right: move", (RLPoint2F){ 20, 20 }, 10, BLACK);
        rlDrawText(NULL, "Mouse wheel: zoom", (RLPoint2F){ 20, 38 }, 10, BLACK);
        rlDrawText(NULL, "Q and E: turn", (RLPoint2F){ 20, 56 }, 10, BLACK);
        rlDrawText(NULL, "R: start again", (RLPoint2F){ 20, 74 }, 10, BLACK);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
