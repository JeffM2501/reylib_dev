// image_text.c : Text that is part of an image

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image text", RLWF_RESIZABLE))
        return 1;

    RLImage picture = exMakePicture(700, 420);
    RLImage label = rlNewImageText(NULL, "Greetings from reylib", 40, WHITE);
    rlRotateImage(&label, -8, BLANK);

    // A dark copy behind it is the shadow
    rlBeginImage(picture);
    rlDrawTextureAtPosition(rlMakeImageTexture(&label), (RLPoint2F){ 94, 44 }, rlColorAlpha(BLACK, 0.5f));
    rlDrawTextureAtPosition(rlMakeImageTexture(&label), (RLPoint2F){ 90, 40 }, GOLD);
    rlEndImage();
    rlDestroyImage(label);
    RLTexture texture = exMakeTexture(picture);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(texture, (RLPoint2F){ 130, 80 }, WHITE);
        rlDrawText(NULL, "The text was written to the image once, and not in every frame", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlShutdown();
    return 0;
}
