// image_file.c : Loads a picture from a file, and draws it

#include "examples.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image file", RLWF_RESIZABLE))
        return 1;

    // The path begins where the program is started. If the file is missing, Texture is NULL.
    RLTexture texture = rlLoadTexture("resources/parrots.png");

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (texture.Texture)
        {
            float scale = fminf(900 / texture.Bounds.Width, 440 / texture.Bounds.Height);
            RLVector2F size = (RLVector2F){ texture.Bounds.Width * scale, texture.Bounds.Height * scale };
            rlDrawTexture(texture, (RLRectangle2F){ 480 - size.X / 2, 290 - size.Y / 2, size.X, size.Y }, WHITE);
            rlDrawText(NULL, exText("%.0f x %.0f pixels", texture.Bounds.Width, texture.Bounds.Height), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        }
        else
        {
            exDrawTextCentered("resources/parrots.png was not found", 480, 260, 20, MAROON);
        }

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlShutdown();
    return 0;
}
