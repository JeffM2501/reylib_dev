// penrose_tiles.c : A pattern that never repeats

#include "examples.h"

// Two kinds of triangles, and each can be cut into smaller ones of both kinds
#define GOLDEN 1.6180339887f

static void DrawTile(bool isThin, RLPoint2F a, RLPoint2F b, RLPoint2F c, int levels)
{
    if (levels == 0)
    {
        rlDrawTriangle(a, b, c, isThin ? GOLD : BLUE);
        rlDrawLine(a, b, 1.5f, DARKBLUE);
        rlDrawLine(a, c, 1.5f, DARKBLUE);
        return;
    }
    if (isThin)
    {
        RLPoint2F cut = rlVector2FLerp(a, b, 1 / GOLDEN);
        DrawTile(true, c, cut, b, levels - 1);
        DrawTile(false, cut, c, a, levels - 1);
    }
    else
    {
        RLPoint2F first = rlVector2FLerp(b, a, 1 / GOLDEN), second = rlVector2FLerp(b, c, 1 / GOLDEN);
        DrawTile(false, second, c, a, levels - 1);
        DrawTile(false, first, second, b, levels - 1);
        DrawTile(true, second, first, a, levels - 1);
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - penrose tiles", RLWF_RESIZABLE))
        return 1;

    float levels = 5;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(DARKBLUE);
        RLPoint2F center = rlVector2FScale(rlGetWindowSize(), 0.5f);
        for (int i = 0; i < 10; i++)
        {
            RLPoint2F b = rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 640, 0 }, (i * 2 - 1) * RL_PI / 10));
            RLPoint2F c = rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 640, 0 }, (i * 2 + 1) * RL_PI / 10));
            DrawTile(true, center, i % 2 ? b : c, i % 2 ? c : b, (int)levels);
        }
        levels = exSlider((RLRectangle2F){ 20, 20, 200, 26 }, "Levels", levels, 0, 7.9f);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
