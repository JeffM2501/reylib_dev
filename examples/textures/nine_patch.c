// nine_patch.c : Panels of any size whose corners stay the same

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - nine patch", RLWF_RESIZABLE))
        return 1;

    RLImage image = rlNewImage(64, 64, true, BLANK);
    rlBeginImage(image);
    rlDrawRectangleRounded((RLRectangle2F){ 0, 0, 64, 64 }, 14, DARKBROWN);
    rlDrawRectangleRounded((RLRectangle2F){ 4, 4, 56, 56 }, 11, GOLD);
    rlDrawRectangleRounded((RLRectangle2F){ 8, 8, 48, 48 }, 8, BEIGE);
    for (int i = 0; i < 4; i++)
        rlDrawCircle((RLPoint2F){ i % 2 ? 50.0f : 14.0f, i / 2 ? 50.0f : 14.0f }, 3, BROWN);
    rlEndImage();
    RLTexture panel = exMakeTexture(image);
    const RLBorder border = { 20, 20, 20, 20 }, sides = { 20, 0, 20, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition();
        RLRectangle2F large = { 260, 90, rlClamp(mouse.X - 260, 40, 680), rlClamp(mouse.Y - 90, 40, 430) };

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(panel, (RLPoint2F){ 40, 90 }, WHITE);
        rlDrawTextureNinePatch(panel, panel.Bounds, border, large, WHITE);
        rlDrawTextureNinePatch(panel, panel.Bounds, border, (RLRectangle2F){ 40, 200, 64, 300 }, SKYBLUE);
        rlDrawTextureNinePatch(panel, panel.Bounds, sides, (RLRectangle2F){ 130, 90, 110, 64 }, GREEN);
        rlDrawText(NULL, "Move the mouse to change the size", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "The texture", (RLPoint2F){ 40, 165 }, 10, GRAY);

        rlEndFrame();
    }

    rlDestroyTexture(panel);
    rlShutdown();
    return 0;
}
