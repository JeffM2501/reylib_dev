// source_rectangle.c : Parts of a texture, at any size and angle

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - source rectangle", RLWF_RESIZABLE))
        return 1;

    RLTexture sheet = exMakeTexture(exMakeRobotSheet());
    sheet.Filter = RLTF_NEAREST;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = (float)rlGetTime();
        RLRectangle2F source = (RLRectangle2F){ (float)((int)(time * 8) % 6) * 32, 0, 32, 32 };

        rlClearBackground(RAYWHITE);
        rlDrawTexture(sheet, (RLRectangle2F){ 30, 60, 384, 64 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 30 + source.X * 2, 60, 64, 64 }, 2, RED);

        rlDrawTextureRect(sheet, source, (RLRectangle2F){ 60, 220, 256, 256 }, WHITE);
        rlDrawTextureRect(sheet, (RLRectangle2F){ source.X, 0, -32, 32 }, (RLRectangle2F){ 360, 348, 128, 128 }, SKYBLUE);

        RLTransform2D transform = { { 620, 220 }, time * 40, { 7, 7 } };
        rlDrawTextureRectAtTransform(sheet, source, transform, (RLPoint2F){ 112, 112 }, WHITE);
        rlDrawCircle((RLPoint2F){ 732, 332 }, 4, RED);

        rlDrawText(NULL, "The red part of the texture, larger, flipped and turned around its middle", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(sheet);
    rlShutdown();
    return 0;
}
