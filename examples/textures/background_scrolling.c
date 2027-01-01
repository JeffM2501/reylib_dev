// background_scrolling.c : Layers that move at different speeds

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - background scrolling", RLWF_RESIZABLE))
        return 1;

    // Each layer is as wide as it takes to begin again without a seam
    RLTexture layers[3];
    const RLColor colors[3] = { { 90, 80, 140, 255 }, { 60, 55, 110, 255 }, { 30, 30, 70, 255 } };
    for (int i = 0; i < 3; i++)
    {
        RLImage image = rlNewImage(480, 270, true, BLANK);
        rlBeginImage(image);
        for (int x = 0; x < 480; x++)
        {
            float a = x * 2 * RL_PI / 480, height = 150 - i * 45 + sinf(a * (2 + i)) * 18 + sinf(a * (5 + i * 2) + i) * 10;
            rlDrawRectangle((RLRectangle2F){ (float)x, 270 - height, 1, height }, colors[i]);
        }
        rlEndImage();
        layers[i] = exMakeTexture(image);
        layers[i].Filter = RLTF_NEAREST;
        layers[i].Wrap = RLTW_REPEAT;
    }
    RLTexture robot = exMakeTexture(exMakeRobotSheet());
    robot.Filter = RLTF_NEAREST;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = (float)rlGetTime();
        rlClearBackground(BLACK);
        rlDrawRectangleGradient((RLRectangle2F){ 0, 0, 960, 540 }, DARKPURPLE, DARKPURPLE, ORANGE, ORANGE);
        for (int i = 0; i < 3; i++)
            rlDrawTextureRect(layers[i], (RLRectangle2F){ fmodf(time * 20 * (i * 2 + 1), 480), 0, 480, 270 }, (RLRectangle2F){ 0, 0, 960, 540 }, WHITE);
        rlDrawTextureRect(robot, (RLRectangle2F){ (float)((int)(time * 10) % 6) * 32, 0, 32, 32 }, (RLRectangle2F){ 200, 390, 96, 96 }, WHITE);
        rlDrawText(NULL, "The layers in front move faster", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    for (int i = 0; i < 3; i++)
        rlDestroyTexture(layers[i]);
    rlDestroyTexture(robot);
    rlShutdown();
    return 0;
}
