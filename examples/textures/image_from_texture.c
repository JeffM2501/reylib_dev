// image_from_texture.c : Gets the pixels back from the GPU

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image from texture", RLWF_RESIZABLE))
        return 1;

    RLRenderTarget target = rlCreateRenderTarget(300, 300);
    RLTexture copy = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlBeginRenderTarget(target);
        rlClearBackground(DARKBLUE);
        rlDrawPolygon((RLPoint2F){ 150, 150 }, 5, 110, (float)rlGetTime() * 40, GOLD);
        rlDrawPolygon((RLPoint2F){ 150, 150 }, 3, 60, (float)rlGetTime() * -70, MAROON);
        rlEndRenderTarget();

        if (!copy.Texture || rlIsMouseButtonPressed(RLMB_LEFT))
        {
            RLImage image = rlLoadImageFromTexture(target.Texture);
            rlConvertImage(&image, RLPF_GRAY8);
            rlDestroyTexture(copy);
            copy = exMakeTexture(image);
        }

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(target.Texture, (RLPoint2F){ 130, 130 }, WHITE);
        rlDrawTextureAtPosition(copy, (RLPoint2F){ 530, 130 }, WHITE);
        rlDrawText(NULL, "Click to take a picture of the left side, and make it gray", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(copy);
    rlDestroyRenderTarget(target);
    rlShutdown();
    return 0;
}
