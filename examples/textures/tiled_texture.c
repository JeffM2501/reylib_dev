// tiled_texture.c : Fills an area with a small texture

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - tiled texture", RLWF_RESIZABLE))
        return 1;

    RLTexture tiles[3];
    for (int i = 0; i < 3; i++)
    {
        RLImage image = rlNewImage(64, 64, false, i == 0 ? MAROON : i == 1 ? DARKBLUE : BEIGE);
        rlBeginImage(image);
        for (int j = 0; i == 0 && j < 4; j++)
            for (int k = -1; k < 2; k++)
                rlDrawRectangle((RLRectangle2F){ k * 32.0f + j % 2 * 16 + 1, j * 16.0f + 1, 30, 14 }, (RLColor){ 200, 90, 70, 255 });
        if (i == 1)
            rlDrawPolygon((RLPoint2F){ 32, 32 }, 4, 24, 0, GOLD);
        for (int j = 0; i == 2 && j < 8; j++)
            rlDrawRectangle((RLRectangle2F){ 0, j * 8.0f, 64, 1.0f + j % 3 }, BROWN);
        rlEndImage();
        tiles[i] = exMakeTexture(image);
        tiles[i].Wrap = RLTW_REPEAT;
    }
    int shown = 0;
    float scale = 1;
    RLPoint2F offset = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_RIGHT))
            offset = rlVector2FSubtract(offset, rlVector2FScale(rlGetMouseDelta(), 1 / scale));

        // A source that is larger than the texture repeats it
        RLVector2F window = rlGetWindowSize();
        RLRectangle2F place = { 240, 20, window.X - 260, window.Y - 40 };
        rlClearBackground(RAYWHITE);
        rlDrawTextureRect(tiles[shown], (RLRectangle2F){ offset.X, offset.Y, place.Width / scale, place.Height / scale }, place, WHITE);

        for (int i = 0; i < 3; i++)
        {
            RLRectangle2F button = { 20 + i * 72.0f, 50, 64, 64 };
            rlDrawTexture(tiles[i], button, WHITE);
            if (i == shown)
                rlDrawRectangleOutline(button, 3, GREEN);
            if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointRectangle(rlGetMousePosition(), button))
                shown = i;
        }
        scale = exSlider((RLRectangle2F){ 20, 130, 200, 26 }, "Scale", scale, 0.25f, 4);
        rlDrawText(NULL, "Choose a pattern", (RLPoint2F){ 20, 20 }, 10, DARKGRAY);
        rlDrawText(NULL, "Drag with the right button", (RLPoint2F){ 20, 170 }, 10, DARKGRAY);

        rlEndFrame();
    }

    for (int i = 0; i < 3; i++)
        rlDestroyTexture(tiles[i]);
    rlShutdown();
    return 0;
}
