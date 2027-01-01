// raw_data.c : Writes the pixels of a texture directly

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - raw data", RLWF_RESIZABLE))
        return 1;

    RLImage image = rlNewImage(480, 270, false, BLACK);
    RLTexture texture = rlLoadTextureFromImage(image);

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Three bytes for each pixel, row by row
        unsigned char* pixel = (unsigned char*)image.Pixels;
        int time = (int)(rlGetTime() * 60);
        for (uint32_t y = 0; y < image.Height; y++)
        {
            for (uint32_t x = 0; x < image.Width; x++)
            {
                *pixel++ = (unsigned char)((x ^ y) + time);
                *pixel++ = (unsigned char)((x + y) / 3);
                *pixel++ = (unsigned char)((x ^ y) * 2 - time);
            }
        }
        rlUpdateTexture(texture, image);

        rlClearBackground(BLACK);
        rlDrawTexture(texture, (RLRectangle2F){ 0, 0, 960, 540 }, WHITE);
        rlDrawFPS((RLPoint2F){ 860, 20 }, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlDestroyImage(image);
    rlShutdown();
    return 0;
}
