// image_rotate.c : Turned copies of an image

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image rotate", RLWF_RESIZABLE))
        return 1;

    RLTexture textures[3];
    const float angles[3] = { 45, 90, -60 };
    for (int i = 0; i < 3; i++)
    {
        RLImage image = exMakeRobotSheet();
        rlCropImage(&image, (RLRectangle2F){ 0, 0, 32, 32 });
        rlResizeImageNearest(&image, 256, 256);
        rlRotateImage(&image, angles[i], rlColorAlpha(SKYBLUE, 0.3f));
        textures[i] = exMakeTexture(image);
    }
    int shown = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonPressed(RLMB_LEFT) || rlIsPhysicalKeyPressed(RLPK_RIGHT))
            shown = (shown + 1) % 3;
        RLRectangle2F size = textures[shown].Bounds;

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(textures[shown], (RLPoint2F){ 480 - size.Width / 2, 290 - size.Height / 2 }, WHITE);
        rlDrawText(NULL, exText("%.0f degrees, now %.0f x %.0f pixels", angles[shown], size.Width, size.Height), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "Click for the next one", (RLPoint2F){ 20, 50 }, 20, GRAY);

        rlEndFrame();
    }

    for (int i = 0; i < 3; i++)
        rlDestroyTexture(textures[i]);
    rlShutdown();
    return 0;
}
