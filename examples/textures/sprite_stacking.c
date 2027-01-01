// sprite_stacking.c : Flat pictures on top of each other look like a 3d thing

#include "examples.h"

#define LAYERS 20

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - sprite stacking", RLWF_RESIZABLE))
        return 1;

    // The layers of a small house, from the ground up
    RLImage image = rlNewImage(32 * LAYERS, 32, true, BLANK);
    rlBeginImage(image);
    for (int i = 0; i < LAYERS; i++)
    {
        float x = i * 32.0f;
        if (i < 11)
        {
            rlDrawRectangle((RLRectangle2F){ x + 5, 5, 22, 22 }, i < 2 ? GRAY : BEIGE);
            rlDrawRectangle((RLRectangle2F){ x + 7, 7, 18, 18 }, BROWN);
            if (i < 7)
                rlDrawRectangle((RLRectangle2F){ x + 14, 25, 5, 2 }, DARKBROWN);
            if (i > 3 && i < 8)
                rlDrawRectangle((RLRectangle2F){ x + 25, 13, 2, 6 }, SKYBLUE);
        }
        else
        {
            float in = (i - 11) * 1.6f;
            rlDrawRectangle((RLRectangle2F){ x + 3, 3 + in, 26, 26 - in * 2 }, i % 2 ? RED : MAROON);
        }
    }
    rlEndImage();
    RLTexture layers = exMakeTexture(image);
    layers.Filter = RLTF_NEAREST;
    float height = 5, angle = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        angle += 40 * rlGetFrameTime();
        height = rlClamp(height + rlGetMouseWheelMove().Y * 0.5f, 0, 12);

        rlClearBackground(LIME);
        for (int house = 0; house < 3; house++)
        {
            for (int i = 0; i < LAYERS; i++)
            {
                RLTransform2D transform = { { 60 + house * 290.0f, 220 - i * height }, angle + house * 30, { 8, 8 } };
                rlDrawTextureRectAtTransform(layers, (RLRectangle2F){ i * 32.0f, 0, 32, 32 }, transform, (RLPoint2F){ 128, 128 }, WHITE);
            }
        }
        rlDrawText(NULL, "The wheel changes the distance between the layers", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(layers);
    rlShutdown();
    return 0;
}
