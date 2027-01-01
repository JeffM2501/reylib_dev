// window_letterbox.c : A game with a fixed resolution in a window of any size

#include "examples.h"

#define GAME_WIDTH 320
#define GAME_HEIGHT 180

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - window letterbox", RLWF_RESIZABLE))
        return 1;

    RLRenderTarget screen = rlCreateRenderTargetMultisampled(GAME_WIDTH, GAME_HEIGHT, 1);
    screen.Texture.Filter = RLTF_NEAREST;
    RLColor colors[9];
    for (int i = 0; i < 9; i++)
        colors[i] = rlColorFromHSV(i * 40.0f, 0.6f, 0.9f);

    while (!rlWantExit())
    {
        rlBeginFrame();

        // As large as it fits, in the middle
        RLVector2F window = rlGetWindowSize();
        float scale = fminf(window.X / GAME_WIDTH, window.Y / GAME_HEIGHT);
        RLRectangle2F place = { (window.X - GAME_WIDTH * scale) / 2, (window.Y - GAME_HEIGHT * scale) / 2, GAME_WIDTH * scale, GAME_HEIGHT * scale };

        // The mouse in the coordinates of the game
        RLPoint2F mouse = rlVector2FScale(rlVector2FSubtract(rlGetMousePosition(), (RLPoint2F){ place.X, place.Y }), 1 / scale);

        rlBeginRenderTarget(screen);
        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 9; i++)
            rlDrawRectangle((RLRectangle2F){ 0, i * 20.0f, GAME_WIDTH, 20 }, colors[i]);
        rlDrawText(NULL, "Resize the window", (RLPoint2F){ 10, 10 }, 10, BLACK);
        rlDrawText(NULL, exText("Mouse: %.0f, %.0f", mouse.X, mouse.Y), (RLPoint2F){ 10, 25 }, 10, BLACK);
        rlDrawCircle(mouse, 6, WHITE);
        rlEndRenderTarget();

        rlClearBackground(BLACK);
        rlDrawTexture(screen.Texture, place, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    rlShutdown();
    return 0;
}
