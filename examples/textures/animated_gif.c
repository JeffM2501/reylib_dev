// animated_gif.c : Plays an animated GIF

#include "examples.h"
#include "animated_gif_file.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

int main(int argc, char** argv)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - animated gif", RLWF_RESIZABLE))
        return 1;

    // Start the program with the path of a file to see that one
    RLImageAnimation animation = argc > 1 ? rlLoadImageAnimation(argv[1]) : rlLoadImageAnimationFromMemory(GifFile, sizeof(GifFile));
    RLTexture texture = { 0 };
    if (animation.ImageCount > 0)
        texture = rlLoadTextureFromImage(animation.Images[0]);
    texture.Filter = RLTF_NEAREST;
    uint32_t shown = 0;
    float time = 0, speed = 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (animation.ImageCount > 1)
        {
            // Each picture has its own duration
            time += rlGetFrameTime() * speed;
            if (time >= animation.Durations[shown])
            {
                time = 0;
                shown = (shown + 1) % animation.ImageCount;
                rlUpdateTexture(texture, animation.Images[shown]);
            }
        }
        if (texture.Texture)
        {
            float scale = fminf(900 / texture.Bounds.Width, 400 / texture.Bounds.Height);
            rlDrawTexture(texture, (RLRectangle2F){ 480 - texture.Bounds.Width * scale / 2, 100, texture.Bounds.Width * scale, texture.Bounds.Height * scale }, WHITE);
        }
        rlDrawText(NULL, animation.ImageCount ? exText("Picture %u of %u", shown + 1, animation.ImageCount) : "This is not a picture", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        speed = exSlider((RLRectangle2F){ 20, 50, 240, 26 }, "Speed", speed, 0.1f, 4);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlDestroyImageAnimation(animation);
    rlShutdown();
    return 0;
}
