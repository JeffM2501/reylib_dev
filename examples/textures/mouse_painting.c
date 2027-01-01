// mouse_painting.c : Paints with the mouse, and saves the picture

#include "examples.h"

#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#include "reylib_io_image_save.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - mouse painting", RLWF_NONE))
        return 1;

    const RLColor colors[] = { RED, ORANGE, GOLD, LIME, SKYBLUE, BLUE, VIOLET, PINK, BROWN, BLACK, WHITE };
    RLRenderTarget canvas = rlCreateRenderTarget(960, 540);
    int color = 0;
    float size = 20, message = 0;
    bool isEmpty = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition(), before = rlVector2FSubtract(mouse, rlGetMouseDelta());
        size = rlClamp(size + rlGetMouseWheelMove().Y * 4, 2, 80);

        rlBeginRenderTarget(canvas);
        if (isEmpty || rlIsPhysicalKeyPressed(RLPK_C))
            rlClearBackground(RAYWHITE);
        isEmpty = false;
        bool isErasing = rlIsMouseButtonDown(RLMB_RIGHT);
        if ((rlIsMouseButtonDown(RLMB_LEFT) || isErasing) && mouse.Y > 50)
        {
            // The mouse jumps from frame to frame, so this is a line
            RLColor paint = isErasing ? RAYWHITE : colors[color];
            rlDrawLine(before, mouse, size, paint);
            rlDrawCircle(before, size / 2, paint);
            rlDrawCircle(mouse, size / 2, paint);
        }
        rlEndRenderTarget();

        if (rlIsPhysicalKeyPressed(RLPK_S))
        {
            RLImage image = rlLoadImageFromTexture(canvas.Texture);
            if (rlSaveImage(image, "my_painting.png"))
                message = 2;
            rlDestroyImage(image);
        }

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(canvas.Texture, (RLPoint2F){ 0, 0 }, WHITE);
        rlDrawCircleOutline(mouse, size / 2, 1, GRAY);
        rlDrawRectangle((RLRectangle2F){ 0, 0, 960, 50 }, LIGHTGRAY);
        for (int i = 0; i < 11; i++)
        {
            RLRectangle2F place = { 10 + i * 36.0f, 10, 30, 30 };
            rlDrawRectangle(place, colors[i]);
            if (i == color)
                rlDrawRectangleOutline(place, 3, BLACK);
            if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointRectangle(mouse, place))
                color = i;
        }
        rlDrawText(NULL, "Right button: erase, wheel: size, C: clear, S: save", (RLPoint2F){ 430, 20 }, 10, DARKGRAY);
        message -= rlGetFrameTime();
        if (message > 0)
            rlDrawText(NULL, "Saved as my_painting.png", (RLPoint2F){ 20, 500 }, 20, LIME);

        rlEndFrame();
    }

    rlDestroyRenderTarget(canvas);
    rlShutdown();
    return 0;
}
