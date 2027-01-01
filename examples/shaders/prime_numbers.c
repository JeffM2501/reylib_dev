// prime_numbers.c : Finds prime numbers, a hundred thousand in every frame

#include "examples.h"
#include "primes.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - prime numbers", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&PrimesShader);
    int columns = 120, first = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        columns = (int)rlClamp((float)columns + (rlIsPhysicalKeyPressed(RLPK_RIGHT) - rlIsPhysicalKeyPressed(RLPK_LEFT)), 10, 480);
        RLVector2F window = rlGetWindowSize();
        float size = window.X / columns;
        first = (int)fmaxf(0, first - rlGetMouseWheelMove().Y * columns * 2);
        rlSetShaderInt(shader, "Columns", columns);
        rlSetShaderInt(shader, "First", first);
        rlSetShaderFloat(shader, "SquareSize", size);

        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, 40 }, BLACK);
        RLPoint2F mouse = rlGetMousePosition();
        rlDrawText(NULL, exText("Under the mouse: %d. The wheel goes on, left and right change the %d columns.", first + (int)(mouse.Y / size) * columns + (int)(mouse.X / size), columns), (RLPoint2F){ 20, 10 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
