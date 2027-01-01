// viewport_scaling.c : Ways to fit a game into the window

#include "examples.h"

#define GAME_WIDTH 64
#define GAME_HEIGHT 48

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - viewport scaling", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "Stretch", "Keep the shape", "Keep the shape, only whole numbers", "Fill the window, cut the edges" };
    RLRenderTarget screen = rlCreateRenderTargetMultisampled(GAME_WIDTH, GAME_HEIGHT, 1);
    screen.Texture.Filter = RLTF_NEAREST;
    int mode = 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE) || rlIsMouseButtonPressed(RLMB_LEFT))
            mode = (mode + 1) % 4;

        rlBeginRenderTarget(screen);
        rlClearBackground(SKYBLUE);
        for (int i = 0; i < GAME_WIDTH; i += 8)
            rlDrawRectangle((RLRectangle2F){ (float)i, 38, 7, 10 }, LIME);
        rlDrawRectangle((RLRectangle2F){ 28, 26, 8, 12 }, RED);
        rlDrawCircle((RLPoint2F){ 52, 9 }, 5, YELLOW);
        rlDrawRectangleOutline((RLRectangle2F){ 0, 0, GAME_WIDTH, GAME_HEIGHT }, 1, MAROON);
        rlEndRenderTarget();

        RLVector2F window = rlGetWindowSize(), size = window;
        float wide = window.X / GAME_WIDTH, high = window.Y / GAME_HEIGHT;
        if (mode > 0)
        {
            float scale = mode == 3 ? fmaxf(wide, high) : fminf(wide, high);
            if (mode == 2)
                scale = fmaxf(floorf(scale), 1);
            size = (RLVector2F){ GAME_WIDTH * scale, GAME_HEIGHT * scale };
        }

        rlClearBackground(BLACK);
        rlDrawTexture(screen.Texture, (RLRectangle2F){ (window.X - size.X) / 2, (window.Y - size.Y) / 2, size.X, size.Y }, WHITE);
        rlDrawRectangle((RLRectangle2F){ 10, 10, 400, 50 }, rlColorAlpha(BLACK, 0.6f));
        rlDrawText(NULL, names[mode], (RLPoint2F){ 20, 16 }, 20, WHITE);
        rlDrawText(NULL, "Click or press Space for the next, and resize the window", (RLPoint2F){ 20, 42 }, 10, LIGHTGRAY);

        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    rlShutdown();
    return 0;
}
