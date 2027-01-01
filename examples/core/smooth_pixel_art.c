// smooth_pixel_art.c : Pixel art that moves smoothly, although its pixels stay large

#include "examples.h"

#define SCALE 6

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - smooth pixel art", RLWF_NONE))
        return 1;

    // One pixel more on each side, to fill the gap when the picture is moved by less than a large pixel
    RLRenderTarget screen = rlCreateRenderTargetMultisampled(960 / SCALE + 2, 540 / SCALE + 2, 1);
    screen.Texture.Filter = RLTF_NEAREST;
    bool isSmooth = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isSmooth = !isSmooth;

        float time = (float)rlGetTime();
        RLPoint2F wanted = (RLPoint2F){ sinf(time * 0.5f) * 30, cosf(time * 0.35f) * 12 };
        RLPoint2F whole = (RLPoint2F){ floorf(wanted.X), floorf(wanted.Y) };

        // The game is drawn from a whole pixel
        RLCamera2D camera = RLCamera2DIdentity;
        camera.Target = whole;
        camera.Offset = (RLPoint2F){ 81, 46 };
        rlBeginRenderTarget(screen);
        rlClearBackground(DARKBLUE);
        rlBeginCamera2D(camera);
        for (int i = 0; i < 40; i++)
            rlDrawRectangle((RLRectangle2F){ (float)(i * 53 % 200 - 100), (float)(i * 31 % 110 - 55), 1, 1 }, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ -30, 10, 60, 6 }, LIME);
        rlDrawRectangle((RLRectangle2F){ -5, 0, 8, 10 }, ORANGE);
        rlDrawRectangle((RLRectangle2F){ -60, -15, 25, 4 }, GREEN);
        rlDrawCircle((RLPoint2F){ 45, -20 }, 8, GOLD);
        rlEndCamera2D();
        rlEndRenderTarget();

        // And what is left is added here
        RLVector2F rest = isSmooth ? rlVector2FSubtract(wanted, whole) : RLVector2FZeros;
        rlClearBackground(BLACK);
        rlDrawTexture(screen.Texture, (RLRectangle2F){ -SCALE - rest.X * SCALE, -SCALE - rest.Y * SCALE, screen.Texture.Bounds.Width * SCALE, screen.Texture.Bounds.Height * SCALE }, WHITE);
        rlDrawText(NULL, isSmooth ? "Smooth, press Space to compare" : "In steps of whole pixels, press Space to compare", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    rlShutdown();
    return 0;
}
