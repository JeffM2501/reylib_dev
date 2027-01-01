// billboards.c : Flat pictures that turn to the camera

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - billboards", RLWF_RESIZABLE))
        return 1;

    RLTexture robots = exMakeTexture(exMakeRobotSheet());
    robots.Filter = RLTF_NEAREST;
    RLTexture glow = exMakeTexture(exMakeGlow(64));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 5, 4, 8 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();
        RLRectangle2F source = (RLRectangle2F){ (float)((int)(time * 8) % 6) * 32, 0, 32, 32 };

        rlClearBackground(DARKBLUE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, BLUE);

        // This one stays upright, and the other always faces the camera and turns
        rlDrawBillboardRotated(robots, source, (RLPoint3F){ -2, 0, 0 }, (RLVector2F){ 2, 2 }, (RLVector3F){ 0, 1, 0 }, (RLVector2F){ 0.5f, 1 }, 0, WHITE);
        rlDrawBillboardRotated(robots, source, (RLPoint3F){ 2, 1, 0 }, (RLVector2F){ 2, 2 }, (RLVector3F){ 0, 0, 0 }, (RLVector2F){ 0.5f, 0.5f }, time * 60, WHITE);

        // Light has no order, so it does not matter which one is in front
        rlBeginBlendMode(RLBM_ADD);
        for (int i = 0; i < 12; i++)
        {
            float angle = i * 2 * RL_PI / 12 + time * 0.5f;
            rlDrawBillboard(glow, (RLPoint3F){ cosf(angle) * 4, 1 + sinf(time * 2 + i) * 0.5f, sinf(angle) * 4 }, 0.8f, rlColorFromHSV(i * 30.0f, 0.6f, 1));
        }
        rlEndBlendMode();
        rlEndCamera3D();
        rlDrawText(NULL, "Drag to turn. The left one stays upright when you look from above.", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(robots);
    rlDestroyTexture(glow);
    rlShutdown();
    return 0;
}
