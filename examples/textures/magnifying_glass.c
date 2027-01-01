// magnifying_glass.c : Shows what is under the mouse, only larger

#include "examples.h"

#define SIZE 220

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - magnifying glass", RLWF_RESIZABLE))
        return 1;

    RLTexture picture = exMakeTexture(exMakePicture(960, 540));
    RLRenderTarget lens = rlCreateRenderTarget(SIZE, SIZE);
    float zoom = 3;

    while (!rlWantExit())
    {
        rlBeginFrame();

        zoom = rlClamp(zoom + rlGetMouseWheelMove().Y * 0.5f, 1, 10);
        RLPoint2F mouse = rlGetMousePosition();

        RLCamera2D camera = { mouse, { SIZE / 2, SIZE / 2 }, 0, zoom };
        rlBeginRenderTarget(lens);
        rlClearBackground(BLANK);
        rlBeginCamera2D(camera);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        rlDrawText(NULL, "Very small text can be read with this", (RLPoint2F){ 120, 300 }, 10, WHITE);
        rlEndCamera2D();
        rlEndRenderTarget();

        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        rlDrawText(NULL, "Very small text can be read with this", (RLPoint2F){ 120, 300 }, 10, WHITE);

        // Thin rows of different widths make the texture round
        rlDrawCircle(mouse, SIZE / 2 + 4, DARKGRAY);
        for (int y = 0; y < SIZE; y += 2)
        {
            float half = sqrtf(fmaxf((SIZE / 2) * (SIZE / 2) - (y + 1 - SIZE / 2.0f) * (y + 1 - SIZE / 2.0f), 0));
            rlDrawTextureRect(lens.Texture, (RLRectangle2F){ SIZE / 2 - half, (float)y, half * 2, 2 }, (RLRectangle2F){ mouse.X - half, mouse.Y - SIZE / 2 + y, half * 2, 2 }, WHITE);
        }
        rlDrawLine(rlVector2FAdd(mouse, (RLPoint2F){ 80, 80 }), rlVector2FAdd(mouse, (RLPoint2F){ 140, 140 }), 16, DARKGRAY);
        rlDrawText(NULL, "The wheel changes how much larger", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(lens);
    rlDestroyTexture(picture);
    rlShutdown();
    return 0;
}
