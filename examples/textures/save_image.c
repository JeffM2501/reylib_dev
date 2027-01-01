// save_image.c : Draws a picture, saves it to a file and loads it again

#include "examples.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#include "reylib_io_image_save.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - save image", RLWF_RESIZABLE))
        return 1;

    RLImage picture = exMakePicture(400, 300);
    bool isSaved = rlSaveImage(picture, "save_image_example.png");
    rlDestroyImage(picture);
    RLTexture texture = rlLoadTexture("save_image_example.png");

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_S))
        {
            RLImage copy = rlLoadImageFromTexture(texture);
            rlSaveImage(copy, "save_image_example.jpg");
            rlDestroyImage(copy);
        }

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(texture, (RLPoint2F){ 280, 120 }, WHITE);
        rlDrawText(NULL, isSaved ? "This went through save_image_example.png" : "The file could not be written", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, "S also saves it as a JPG", (RLPoint2F){ 20, 50 }, 20, GRAY);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlShutdown();
    return 0;
}
